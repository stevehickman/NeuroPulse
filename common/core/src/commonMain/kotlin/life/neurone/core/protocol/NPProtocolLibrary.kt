package life.neurone.core.protocol

import life.neurone.core.platform.secureRandomBytes
import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.JsonPrimitive
import kotlinx.serialization.json.boolean
import kotlinx.serialization.json.buildJsonArray
import kotlinx.serialization.json.put
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.booleanOrNull
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.contentOrNull
import kotlinx.serialization.json.put
import life.neurone.core.common.HeldChanges
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.PresenceLock
import life.neurone.core.common.PresenceState
import life.neurone.core.common.SecretKeyUnavailableException
import life.neurone.core.common.UUID
import life.neurone.core.npps.NppsCore
import life.neurone.core.npps.namedZoneRefs
import life.neurone.core.npps.toNppsCoreItem
import life.neurone.core.npps.toNppsCoreJson

// Ported from the NPProtocolLibrary of the retired SwiftUI app, OI-UI-KMP-05.
// Pure-JVM: bundled + user protocol store, device-tier/EEG-consent availability, and
// validation integration. On iOS this is an @MainActor ObservableObject; on Android the
// UI layer observes it (a ViewModel wraps it). Persistence is via KeyValueStore using the
// NPPS text format (round-tripped through the existing serializer/parser) instead of the format of the retired SwiftUI app
// JSON file — the on-device format is an implementation detail, behavior is identical.

// MARK: - Modality tier helpers (port of NPModalityType.tier / t1Set / t2Set) -----------

enum class NPModalityTier { T1, T2, ACCESSORY }

val NPModalityType.tier: NPModalityTier
    get() = when (this) {
        NPModalityType.PBM_TRANSCRANIAL, NPModalityType.PBM_INTRANASAL,
        NPModalityType.EEG_NEUROFEEDBACK, NPModalityType.BES_TACS, NPModalityType.TDCS,
        NPModalityType.VNS_HRV, NPModalityType.AUDIO_ENTRAINMENT, NPModalityType.VISUAL_STIMULATION ->
            NPModalityTier.T1
        NPModalityType.QEEG_21CH, NPModalityType.TMS, NPModalityType.PBM_DEEP_1170NM,
        NPModalityType.CLINICAL_TACS, NPModalityType.HD_TDCS, NPModalityType.CERVICAL_VNS ->
            NPModalityTier.T2
        NPModalityType.VIBROTACTILE_40HZ -> NPModalityTier.ACCESSORY
    }

val NP_T1_MODALITY_SET: Set<NPModalityType> = setOf(
    NPModalityType.PBM_TRANSCRANIAL, NPModalityType.PBM_INTRANASAL, NPModalityType.EEG_NEUROFEEDBACK,
    NPModalityType.BES_TACS, NPModalityType.TDCS, NPModalityType.VNS_HRV,
    NPModalityType.AUDIO_ENTRAINMENT, NPModalityType.VISUAL_STIMULATION,
)

val NP_T2_MODALITY_SET: Set<NPModalityType> = NP_T1_MODALITY_SET + setOf(
    NPModalityType.QEEG_21CH, NPModalityType.TMS, NPModalityType.PBM_DEEP_1170NM,
    NPModalityType.CLINICAL_TACS, NPModalityType.HD_TDCS, NPModalityType.CERVICAL_VNS,
)

// MARK: - NPProtocolEntry / NPProtocolDefinition computed helpers ------------------------

val NPProtocolEntry.id: UUID
    get() = when (this) {
        is NPProtocolEntry.Single -> protocol.id
        is NPProtocolEntry.Composite -> composite.id
        is NPProtocolEntry.Limits -> limits.id
        // Definitions are namespace entries, not library items: they are keyed
        // by name and never appear in a protocol list, so a stable synthetic id
        // is enough and must at least be distinct per name.
        is NPProtocolEntry.Zone -> UUID.nameUUIDFromBytes("zone:${zone.name}".encodeToByteArray())
        is NPProtocolEntry.Condition ->
            UUID.nameUUIDFromBytes("condition:${condition.name}".encodeToByteArray())
        is NPProtocolEntry.PulseShape -> UUID.nameUUIDFromBytes("pulse_shape:${shape.name}".encodeToByteArray())
    }

val NPProtocolEntry.name: String
    get() = when (this) {
        is NPProtocolEntry.Single -> protocol.name
        is NPProtocolEntry.Composite -> composite.name
        is NPProtocolEntry.Limits -> limits.name
        is NPProtocolEntry.Zone -> zone.name
        is NPProtocolEntry.Condition -> condition.name
        is NPProtocolEntry.PulseShape -> shape.name
    }

val NPProtocolEntry.isReadOnly: Boolean
    get() = when (this) {
        is NPProtocolEntry.Single -> protocol.isReadOnly
        is NPProtocolEntry.Composite -> composite.isReadOnly
        is NPProtocolEntry.Limits -> false
        // A shipped definition carries an id; a user-authored one does not.
        is NPProtocolEntry.Zone -> zone.isPredefined
        is NPProtocolEntry.Condition -> condition.id != null
        is NPProtocolEntry.PulseShape -> shape.id != null
    }

val NPProtocolEntry.isComposite: Boolean get() = this is NPProtocolEntry.Composite

val NPProtocolDefinition.requiredModalityTypes: Set<NPModalityType>
    get() = modalities.filter { it.enabled }.map { it.modalityType }.toSet()

fun NPProtocolDefinition.requires1064SmartModule(): Boolean =
    modalities.filter { it.enabled }.any {
        val p = it.params
        p is NPModalityParams.PbmTranscranial && p.params.wavelength.requiresSmartModule
    }

// MARK: - Availability ------------------------------------------------------------------

enum class DeviceTier { NONE, T1, T2 }

/**
 * The tier the protocol menu offers protocols for (OI-HWFIT-01). No helmet connected is [DeviceTier.NONE]. A connected
 * helmet is T2 only when the hub says T2 (its safety MCU's verified tier identity), and T1 in every other case: the hub
 * says T1, says unknown because no valid report has arrived, or is firmware that has no DEVICE_TIER characteristic (null).
 * Never T2 on any doubt (REQ-UPG-01: fail-closed to T1). The hub gates a T2 protocol whatever this says.
 */
fun deviceTierFor(connected: Boolean, hub: life.neurone.core.ble.HubTier?): DeviceTier = when {
    !connected -> DeviceTier.NONE
    hub == life.neurone.core.ble.HubTier.T2 -> DeviceTier.T2
    else -> DeviceTier.T1
}

/** Port of ProtocolAvailability from the retired SwiftUI app, incl. the ISC-90 `.eegConsentRequired` case. */
sealed class ProtocolAvailability {
    object Available : ProtocolAvailability()
    /**
     * The helmet cannot run it: [missingModalities] its tier or modules lack, or (empty) no helmet is connected. [missingSockets]
     * are 1-based sockets a named PBM zone needs that the helmet reports empty (`SWR-TC-05` (c)).
     */
    data class Unavailable(
        val missingModalities: List<NPModalityType>,
        val missingSockets: List<Int> = emptyList(),
    ) : ProtocolAvailability()
    object EegConsentRequired : ProtocolAvailability()

    val isAvailable: Boolean get() = this is Available
}

/**
 * The four states the protocol menu shows for a protocol (`NP-SW-001` `SWR-TC-05`; the principal, 2026-12-03). When more than one
 * applies the worst is shown: red, then grey, then yellow, then green.
 */
enum class ProtocolStatusColour {
    /** It breaks a legal or medical limit: the validator gives it an error, so it is never sent. */
    RED,
    /** It needs a modality, or a module in a socket, the connected helmet does not have, or no helmet is connected. */
    GREY,
    /** It uses a modality the person has not consented to (treatment consent, or the EEG biometric consent). */
    YELLOW,
    /** It can be run completely. */
    GREEN,
}

/** Why a protocol shows the colour it does. Each part is reported, whichever colour wins, so a screen can say all of it. */
data class ProtocolStatus(
    val colour: ProtocolStatusColour,
    val hardware: ProtocolAvailability,
    val unconsented: List<NPModalityType>,
    val eegConsentRequired: Boolean,
    val errorCount: Int,
    /** A draft whose pulse shape no longer fits (`REQ-NPPS-38` (o)); it is counted in [errorCount], so the colour is red. */
    val shapeError: NPProtocolLibrary.ShapeDraftError? = null,
) {
    companion object {
        fun of(
            hardware: ProtocolAvailability,
            unconsented: List<NPModalityType>,
            eegConsentRequired: Boolean,
            errorCount: Int,
            shapeError: NPProtocolLibrary.ShapeDraftError? = null,
        ): ProtocolStatus = ProtocolStatus(
            colour = when {
                errorCount > 0 -> ProtocolStatusColour.RED
                hardware is ProtocolAvailability.Unavailable -> ProtocolStatusColour.GREY
                eegConsentRequired || unconsented.isNotEmpty() -> ProtocolStatusColour.YELLOW
                else -> ProtocolStatusColour.GREEN
            },
            hardware = hardware,
            unconsented = unconsented,
            eegConsentRequired = eegConsentRequired,
            errorCount = errorCount,
            shapeError = shapeError,
        )
    }
}

// MARK: - NPProtocolLibrary -------------------------------------------------------------

class NPProtocolLibrary(
    private val kv: KeyValueStore,
    // The random bytes a share export's new ids are made from (SWR-WO-07).
    private val randomBytes: (Int) -> ByteArray = ::secureRandomBytes,
    /**
     * The presence lock when the host gates UHDR (`NP-APP-PRESENCE-001`), or null when it does not. With a lock this library holds
     * none of the person's protocols or family state while locked and reads them again at each unlock (`REQ-PRES-01` (d),
     * `OI-PRIV-19`): built locked it read "absent", and the first save wrote the library and the family state from empty over the
     * sealed ones. All it keeps through a lock is the ID of a family it has a change to make to: one asked for while locked ([held]), or one
     * that waits for the outcome of an upload ([awaited]). Used from one thread.
     */
    private val lock: PresenceLock? = null,
    /**
     * The held-change record of a gated host (`REQ-PRES-12` (a)), or null. A family archived, unarchived or used while locked, or
     * whose upload failed then, is written there by its family key, and kept in memory only when it cannot be. Each adds a key to
     * a set or takes it out, so applying the same list twice changes nothing. The library is built lazily, so it may be built after
     * an unlock: it takes its changes then, and they wait in the record until it does.
     */
    private val heldChanges: HeldChanges? = null,
    /**
     * The families the warranty owner does not offer on the connected helmet (`SWR-WO-01`), asked each time it is needed. They are
     * the owner's, kept in `WarrantyOwnerStore` per helmet, and this library never stores them: the person's own archive
     * ([ARCHIVED_FAMILIES_KEY]) travels with the person's protocols and the owner's choices never do (`REQ-SHDR-10`, `OI-PRIV-60`).
     * None by default, and none with no helmet connected.
     */
    private val ownerWithdrawn: () -> Set<String> = { emptySet() },
    /**
     * The pulse shapes the warranty owner does not offer on the connected helmet, by name (`REQ-NPPS-40`): the owner's, kept in
     * `WarrantyOwnerStore`, never stored here. A shape not offered acts as inactive for a new protocol. None by default.
     */
    private val ownerWithdrawnShapes: () -> Set<String> = { emptySet() },
    /**
     * The shipped library (`REQ-NPPS-34`): loaded whole, or failed and offering none of itself. [NPBundledProtocols] in every app;
     * a test stands in for it to fail on purpose.
     */
    private val shipped: NPShippedLibrary = NPBundledProtocols,
) {
    companion object {
        /** This library's name in the held-change record. */
        const val HELD_STORE = "protocolLibrary"
        const val USER_PROTOCOLS_KEY = "np.user-protocols.npps"

        /** The shapes the person has inactivated (`REQ-NPPS-38`): a JSON array of names, the person's own list, moved with the person's protocols. */
        const val INACTIVE_SHAPES_KEY = "np.shapes.inactive"
        const val BIPA_ACCEPTED_KEY = "np.onboarding.bipa-accepted"

        /** The families that have been used (SWR-WO-02): a list of `{"familyId"}` records, the family id and nothing else. */
        const val USED_FAMILIES_KEY = "np.used-families"

        /**
         * The families sent to a helmet whose outcome is not known yet (SWR-UP-02): records like [USED_FAMILIES_KEY]'s, the family id and
         * nothing else, and no value at all while there is none. One of a family this run waits for no upload of was left by a run that ended
         * first, or came with a restore.
         */
        const val PENDING_UPLOADS_KEY = "np.pending-uploads"

        /**
         * The families the person has archived from their own list (SWR-FM-05): a list of family ids. A list state, never a deletion.
         * The person's, carried with their protocols; the warranty owner's offered set is not kept here (`OI-PRIV-60`).
         */
        const val ARCHIVED_FAMILIES_KEY = "np.archived-families"

        /** Clone entry id → the entry it was cloned from, for the unmodified-clone check at upload (SWR-PL-06). */
        const val CLONE_SOURCES_KEY = "np.clone-sources"
    }

    /** BIPA biometric consent (ISC-90). Seeded from the shared onboarding key. */
    var eegConsentGranted: Boolean = false
        private set

    /**
     * Whether the user protocols and the family state are what the library holds. False while locked: the bundled protocols still
     * show, and nothing the person made or recorded is shown, changed or written (`OI-PRIV-19`).
     */
    val isReadable: Boolean get() = loaded

    private var loaded = false

    /** The family changes made while locked, replayed on the family state read at the unlock. */
    private val held = mutableListOf<() -> Unit>()

    var connectedDeviceTier: DeviceTier = DeviceTier.NONE
        private set
    var has1064SmartModules: Boolean = false
        private set
    var availableModalities: Set<NPModalityType> = NP_T1_MODALITY_SET
        private set

    /**
     * The shipped protocols and composites: all of them, or none while the shipped library has failed to load (`REQ-NPPS-34` (c)).
     * Zone and condition definitions load into the same namespace (NP-NPPS-REF-001 §1.6) but are not library items: they are
     * referenced by name, never run, so they are filtered out here rather than shown in a protocol list.
     */
    val bundledProtocols: List<NPProtocolEntry>
        get() = shipped.namespace.runnableEntries

    /**
     * Why the shipped library did not load, each file named with its reason, or empty when it loaded (`REQ-NPPS-34` (b), (c)).
     * While it is not empty nothing of the shipped library is offered, and the protocol menu says so.
     */
    val predefinedLoadFailures: List<String>
        get() = (shipped.load() as? NPBundledProtocols.Load.Failed)?.failures.orEmpty()

    /**
     * Try the shipped library again after a failed load, from its manifest (`REQ-NPPS-34` (d)), and say whether it is loaded now.
     * What was checked against the empty library is checked again, and zones resolve against what loaded.
     */
    fun retryPredefinedLoad(): Boolean {
        val loadedNow = shipped.retry() is NPBundledProtocols.Load.Loaded
        validationCache.clear()
        publishZoneNamespace()
        return loadedNow
    }

    private val _userProtocols: MutableList<NPProtocolEntry> = mutableListOf()
    val userProtocols: List<NPProtocolEntry> get() = _userProtocols

    val allProtocols: List<NPProtocolEntry> get() = bundledProtocols + _userProtocols

    private val validationCache: MutableMap<UUID, NPValidationResult> = mutableMapOf()
    /** The helmet hardware version [validationCache] was filled for: a result is a reading against one version's profile. */
    private var validationCacheHardwareVersion: Int = NPProtocolValidator.DEFAULT_HARDWARE_VERSION

    // The state the library rules decide over (declared before `init`, which loads it).
    private val usedFamilies: MutableSet<String> = linkedSetOf()
    private val pendingFamilies: MutableSet<String> = linkedSetOf()
    private val archivedFamilies: MutableSet<String> = linkedSetOf()
    private val cloneSources: MutableMap<String, String> = linkedMapOf()

    /**
     * How many uploads of each family this run waits for the outcome of. It tells this run's own records from those another run left, so a lock
     * does not empty it: a family's ID and a count, for as long as the helmet has to answer, as a change made while locked is kept by the
     * family's ID (`REQ-PRES-01` (b)).
     */
    private val awaited: MutableMap<String, Int> = linkedMapOf()

    /**
     * Duplicate zone/condition names between the shipped library and the user's
     * own scripts. Empty in the normal case; a non-empty list means those names
     * are undefined and any protocol referencing one will not resolve.
     *
     * Declared BEFORE `init`: Kotlin runs property initializers and init blocks
     * in declaration order, so below the init block `= emptyList()` would run
     * after [publishZoneNamespace] and wipe what it had just stored.
     */
    var zoneNamespaceErrors: List<String> = emptyList()
        private set

    init {
        if (lock == null || lock.isUnlocked) {
            readSealed()
            applyHeld()
            settlePendingUploads()
        }
        // Unconditional: loadFromStore() returns early when nothing is stored,
        // and the registry must be pointed at a namespace either way.
        publishZoneNamespace()
        lock?.onStateChanged { state ->
            if (state == PresenceState.LOCKED) {
                _userProtocols.clear()
                usedFamilies.clear()
                pendingFamilies.clear()
                archivedFamilies.clear()
                cloneSources.clear()
                validationCache.clear()
                eegConsentGranted = false
                loaded = false
            } else {
                readSealed()
                applyHeld()
                settlePendingUploads()
            }
            publishZoneNamespace()
        }
    }

    /**
     * Read the stored protocols and family state again, for after a restore wrote them under this library (`OI-PRIV-19`): the library
     * reads once, so without this the restored protocols would not show and the next save would write over them. Does nothing while locked.
     */
    fun reloadFromStorage() {
        if (!loaded) return
        _userProtocols.clear()
        validationCache.clear()
        readSealed()
        settlePendingUploads()
        publishZoneNamespace()
    }

    /**
     * Another profile was opened, or none (`REQ-SW03-47` (a)): the biometric release is each person's own (BIPA 740 ILCS 14/15(b): a
     * release is the subject's), so the newly open person's is read, and with no profile open there is none. The protocols are the
     * install's and stay. Does nothing while locked.
     */
    fun personChanged() {
        if (!loaded) return
        eegConsentGranted = kv.getBoolean(BIPA_ACCEPTED_KEY)
        validationCache.clear()
    }

    /** Run what was held while locked, from the held-change record first, then from memory, and empty the record's slots for it. */
    private fun applyHeld() {
        heldChanges?.takeFor(HELD_STORE)?.forEach { change ->
            val key = change.args["family"]?.jsonPrimitive?.contentOrNull ?: return@forEach
            when (change.op) {
                "archive" -> archiveKey(key)
                "unarchive" -> unarchiveKey(key)
                "used" -> usedKey(key)
                "upload-failed" -> failedKey(key)
            }
        }
        val operations = held.toList()
        held.clear()
        operations.forEach { it() }
        if (writable()) heldChanges?.done(HELD_STORE)
    }

    /** Hold the family change [op] of [key] for the next unlock if the family state cannot be read now. True if it was held. */
    private fun deferred(op: String, key: String, run: () -> Unit): Boolean {
        if (loaded) return false
        if (heldChanges?.hold(HELD_STORE, op, buildJsonObject { put("family", key) }) != true) held += run
        return true
    }

    private fun archiveKey(key: String) {
        if (deferred("archive", key) { archiveKey(key) }) return
        if (archivedFamilies.add(key)) saveFamilyState()
    }

    private fun unarchiveKey(key: String) {
        if (deferred("unarchive", key) { unarchiveKey(key) }) return
        if (archivedFamilies.remove(key)) saveFamilyState()
    }

    private fun usedKey(key: String) {
        awaited.remove(key)
        if (deferred("used", key) { usedKey(key) }) return
        if (!usedFamilies.add(key) && key !in pendingFamilies) return
        // The record goes only once the mark is stored, so that one of the two is there whenever the app ends.
        if (saveFamilyState() && pendingFamilies.remove(key)) savePendingUploads()
    }

    private fun failedKey(key: String) {
        if (deferred("upload-failed", key) { failedKey(key) }) return
        if (pendingFamilies.remove(key)) savePendingUploads()
    }

    /**
     * The state was read. A record of a family this run waits for no upload of was left by a run that ended before the outcome was known, or
     * came with a restore: the helmet may hold the protocol, so the family is used (SWR-UP-02). Where a restore replaced the records of this
     * run's own uploads, they are put back.
     */
    private fun settlePendingUploads() {
        for (family in pendingFamilies - awaited.keys) {
            try {
                usedKey(family)
            } catch (ignored: Exception) {
                // The mark cannot be stored now. That must not keep the library from opening, and the record stays for the next launch.
            }
        }
        if (pendingFamilies.addAll(awaited.keys)) savePendingUploads()
    }

    private fun readSealed() {
        eegConsentGranted = kv.getBoolean(BIPA_ACCEPTED_KEY)
        loadFromStore()
        loadFamilyState()
        loaded = true
    }

    private fun writable(): Boolean = loaded && (lock == null || lock.isUnlocked)

    // MARK: Availability

    fun availability(entry: NPProtocolEntry): ProtocolAvailability {
        // BIPA gate (ISC-90) runs before hardware/tier — as in the retired SwiftUI app.
        if (eegConsentRequired(entry)) return ProtocolAvailability.EegConsentRequired
        return hardwareAvailability(entry)
    }

    private fun eegConsentRequired(entry: NPProtocolEntry): Boolean =
        !eegConsentGranted && ProtocolConsentGate.isEEGDependent(entry, ::findSingle)

    /**
     * The colour and the reasons the protocol menu shows for [entry] (`SWR-TC-05`). [errorCount] is the validator's error count for
     * it under the limits in force; [unconsented] gives the modalities the person has not consented to (`TreatmentConsentStore.missing`).
     */
    fun status(
        entry: NPProtocolEntry,
        errorCount: Int,
        unconsented: (Collection<NPModalityType>) -> List<NPModalityType>,
    ): ProtocolStatus {
        val shapeError = (entry as? NPProtocolEntry.Single)?.let { e ->
            shapeDraftErrors().firstOrNull { it.protocolId == e.protocol.id.toString() }
        }
        return statusWith(entry, errorCount, unconsented, shapeError)
    }

    private fun statusWith(
        entry: NPProtocolEntry,
        errorCount: Int,
        unconsented: (Collection<NPModalityType>) -> List<NPModalityType>,
        shapeError: ShapeDraftError?,
    ): ProtocolStatus = ProtocolStatus.of(
        hardware = hardwareAvailability(entry),
        unconsented = unconsented(modalitiesOf(entry)),
        eegConsentRequired = eegConsentRequired(entry),
        // A draft that names a shape now missing, inactive, not offered or edited is erroneous, never re-pointed (REQ-NPPS-38 (o)).
        errorCount = errorCount + (if (shapeError != null) 1 else 0),
        shapeError = shapeError,
    )

    /** Every modality [entry] runs, a composite's layers included, in the order they first appear. */
    fun modalitiesOf(entry: NPProtocolEntry): List<NPModalityType> = when (entry) {
        is NPProtocolEntry.Single -> entry.protocol.modalities.filter { it.enabled }.map { it.modalityType }.distinct()
        is NPProtocolEntry.Composite -> entry.composite.layers
            .mapNotNull { findSingle(it.protocolName) }
            .flatMap { def -> def.modalities.filter { it.enabled }.map { it.modalityType } }
            .distinct()
        is NPProtocolEntry.Limits, is NPProtocolEntry.Zone, is NPProtocolEntry.Condition, is NPProtocolEntry.PulseShape -> emptyList()
    }

    /**
     * The 1-based sockets the helmet reports holding a module, or null while it has reported nothing. Null is "not known", and
     * marks no socket missing: the helmet refuses a protocol for a socket it lacks at load (`NP_HUB_ERR_BAD_ADDRESS`) whatever
     * this says.
     */
    var presentSockets: Set<Int>? = null
        private set

    /** The helmet's module inventory changed (`NeurOneGattManager.zoneModules`); null when nothing has been reported. */
    fun updateModuleInventory(present: Set<Int>?) {
        presentSockets = present
    }

    private fun hardwareAvailability(entry: NPProtocolEntry): ProtocolAvailability {
        if (connectedDeviceTier == DeviceTier.NONE) {
            return ProtocolAvailability.Unavailable(emptyList())
        }
        return when (entry) {
            is NPProtocolEntry.Composite -> {
                val missing = linkedSetOf<NPModalityType>()
                val sockets = mutableSetOf<Int>()
                for (layer in entry.composite.layers) {
                    val def = findSingle(layer.protocolName) ?: continue
                    val sub = hardwareAvailability(NPProtocolEntry.Single(def))
                    if (sub is ProtocolAvailability.Unavailable) {
                        missing.addAll(sub.missingModalities)
                        sockets.addAll(sub.missingSockets)
                    }
                }
                if (missing.isEmpty() && sockets.isEmpty()) ProtocolAvailability.Available
                else ProtocolAvailability.Unavailable(missing.toList(), sockets.sorted())
            }
            is NPProtocolEntry.Single -> {
                val missing = mutableListOf<NPModalityType>()
                val def = entry.protocol
                if (def.requires1064SmartModule() && !has1064SmartModules) {
                    missing.add(NPModalityType.PBM_TRANSCRANIAL)
                }
                for (modality in def.requiredModalityTypes) {
                    if (!isModalityAvailable(modality) && !missing.contains(modality)) missing.add(modality)
                }
                val emptySockets = emptySocketsFor(def)
                if (emptySockets.isNotEmpty() && !missing.contains(NPModalityType.PBM_TRANSCRANIAL)) {
                    missing.add(NPModalityType.PBM_TRANSCRANIAL)
                }
                if (missing.isEmpty()) ProtocolAvailability.Available
                else ProtocolAvailability.Unavailable(missing, emptySockets)
            }
            // A definition needs no hardware — it is referenced by protocols,
            // never run.
            is NPProtocolEntry.Limits,
            is NPProtocolEntry.Zone,
            is NPProtocolEntry.Condition,
            is NPProtocolEntry.PulseShape -> ProtocolAvailability.Available
        }
    }

    /**
     * The sockets [def]'s named PBM zones need that the helmet reports empty (`SWR-TC-05` (c)). A clinician-selected target names
     * its sockets at upload, and a zone that does not resolve is the validator's error, so neither is counted here.
     */
    private fun emptySocketsFor(def: NPProtocolDefinition): List<Int> {
        val present = presentSockets ?: return emptyList()
        val needed = mutableSetOf<Int>()
        for (block in def.modalities) {
            if (!block.enabled) continue
            val p = block.params as? NPModalityParams.PbmTranscranial ?: continue
            val target = p.params.target as? NPPBMTarget.Named ?: continue
            needed.addAll(runCatching { target.resolveSockets() }.getOrNull() ?: continue)
        }
        return needed.sorted().filterNot { it in present }
    }

    private fun isModalityAvailable(modality: NPModalityType): Boolean = when (modality.tier) {
        NPModalityTier.T1 -> connectedDeviceTier == DeviceTier.T1 || connectedDeviceTier == DeviceTier.T2
        NPModalityTier.T2 -> connectedDeviceTier == DeviceTier.T2
        NPModalityTier.ACCESSORY -> true
    }

    fun updateAvailability(tier: DeviceTier, smartModules: Boolean) {
        connectedDeviceTier = tier
        has1064SmartModules = smartModules
        availableModalities = when (tier) {
            DeviceTier.NONE -> emptySet()
            DeviceTier.T1 -> NP_T1_MODALITY_SET
            DeviceTier.T2 -> NP_T2_MODALITY_SET
        }
    }

    /** Push the BIPA consent state from onboarding (ISC-90), parity with updateEEGConsent of the retired SwiftUI app. */
    fun updateEEGConsent(granted: Boolean) {
        eegConsentGranted = granted
    }

    // MARK: Validation integration

    /**
     * [entry] checked against [limits] for a helmet of [hardwareVersion] (the connected helmet's, SWR-HV-08; its hardware
     * profile gives the pad areas the charge checks divide by). A different version than the cached results were for clears
     * them: the same protocol reads differently on another version's pads.
     */
    fun validationResult(
        entry: NPProtocolEntry,
        limits: NPLimitsSet = NPLimitsSet(name = "unlimited"),
        hardwareVersion: Int = NPProtocolValidator.DEFAULT_HARDWARE_VERSION,
    ): NPValidationResult {
        forHardwareVersion(hardwareVersion)
        validationCache[entry.id]?.let { return it }
        // Against the shapes this library has, the shipped and the person's own (`REQ-NPPS-43` (e)).
        val result = NPProtocolValidator(limits, hardwareVersion = hardwareVersion, pulseShapes = pulseShapes).validate(entry, ::findSingle)
        validationCache[entry.id] = result
        return result
    }

    private fun forHardwareVersion(hardwareVersion: Int) {
        if (hardwareVersion == validationCacheHardwareVersion) return
        validationCache.clear()
        validationCacheHardwareVersion = hardwareVersion
    }

    fun issueCount(entry: NPProtocolEntry): Pair<Int, Int> {
        val result = validationCache[entry.id] ?: return 0 to 0
        return result.errors.size to result.warnings.size
    }

    fun revalidateAll(
        limits: NPLimitsSet = NPLimitsSet(name = "unlimited"),
        hardwareVersion: Int = NPProtocolValidator.DEFAULT_HARDWARE_VERSION,
    ) {
        validationCache.clear()
        validationCacheHardwareVersion = hardwareVersion
        val validator = NPProtocolValidator(limits, hardwareVersion = hardwareVersion, pulseShapes = pulseShapes)
        for (entry in allProtocols) validationCache[entry.id] = validator.validate(entry, ::findSingle)
    }

    // MARK: Read-only guards

    fun canEdit(entry: NPProtocolEntry): Boolean = !entry.isReadOnly
    fun canDelete(entry: NPProtocolEntry): Boolean = !entry.isReadOnly

    // MARK: Mutations

    /**
     * Save [entry]. The rules are the core's (SWR-PL-02/03, SWR-FM-03/06): a predefined protocol is never saved over; a
     * protocol of a used family is refused, nothing is written, and a clone of the whole family is offered; an unused one
     * saves in place. A new protocol joining a used family is a new variant, allowed only for a hardware version the
     * family has no variant for.
     */
    fun save(entry: NPProtocolEntry): SaveResult {
        if (!loaded) return SaveResult.Locked
        if (bundledProtocols.any { it.id == entry.id }) return SaveResult.ReadOnly // never overwrite a bundled entry
        val idx = _userProtocols.indexOfFirst { it.id == entry.id }
        if (idx >= 0) {
            val check = NPLibraryRules.saveCheck(familySummaries(withVersions = false), entry.id.toString())
            if (check["allowed"]?.jsonPrimitive?.boolean != true) {
                return SaveResult.RefusedFamilyUsed(
                    familyId = NPLibraryRules.string(check, "familyId") ?: entry.familyKey(),
                    memberIds = check["members"]?.jsonArray?.map { it.jsonPrimitive.content } ?: emptyList(),
                )
            }
            _userProtocols[idx] = entry
        } else {
            if (entry.isRunnable && entry.familyId != null && isFixed(entry)) {
                val version = NPLibraryRules.supportedVersions(entry).firstOrNull() ?: 1
                val check = NPLibraryRules.addVariantCheck(familySummaries(withVersions = true), entry.familyKey(), version)
                if (check["allowed"]?.jsonPrimitive?.boolean != true) return SaveResult.RefusedVariantExists
            }
            _userProtocols.add(entry)
        }
        saveToStore()
        publishZoneNamespace()
        return SaveResult.Saved
    }

    // MARK: User zones (NP-NPPS-REF-001 §8 *User-defined zones*)

    /** The outcome of [addUserZone]. */
    sealed interface ZoneSaveResult {
        data object Saved : ZoneSaveResult
        data object NameEmpty : ZoneSaveResult

        /** The presence lock is closed: the library is not readable, so no zone is defined (`OI-PRIV-19`). */
        data object Locked : ZoneSaveResult
        /** A shipped or an earlier user zone already has the name: a name defined twice is undefined for every protocol. */
        data object NameTaken : ZoneSaveResult
        data object NoSockets : ZoneSaveResult
        data class InvalidSockets(val sockets: List<Int>) : ZoneSaveResult
    }

    /** The outcome of [deleteUserZone]. */
    sealed interface ZoneDeleteResult {
        data object Deleted : ZoneDeleteResult
        data object NotFound : ZoneDeleteResult

        /** The presence lock is closed: the library is not readable, so no zone is deleted (`OI-PRIV-19`). */
        data object Locked : ZoneDeleteResult
        /** A user protocol names the zone, so deleting it would leave that protocol unresolvable. */
        data class InUse(val protocols: List<String>) : ZoneDeleteResult
    }

    /** The zones the user defined, in the order they were made. */
    val userZones: List<NPZoneDefinition>
        get() = _userProtocols.filterIsInstance<NPProtocolEntry.Zone>().map { it.zone }

    /**
     * Define a zone as a name and a socket list, saved with the user's own scripts so it resolves exactly as a shipped zone
     * does: the registry is re-pointed at the namespace that now holds it. Nothing is saved on any refusal.
     */
    fun addUserZone(name: String, sockets: List<Int>): ZoneSaveResult {
        if (!loaded) return ZoneSaveResult.Locked
        val trimmed = name.trim()
        if (trimmed.isEmpty()) return ZoneSaveResult.NameEmpty
        val set = NPSocketSet.union(sockets)
        if (sockets.isEmpty()) return ZoneSaveResult.NoSockets
        val bad = sockets.filterNot(SocketLattice::isValid)
        if (bad.isNotEmpty()) return ZoneSaveResult.InvalidSockets(bad.distinct())
        if (NPZoneRegistry.zones.containsKey(trimmed) || _userProtocols.any { it is NPProtocolEntry.Zone && it.zone.name == trimmed }) {
            return ZoneSaveResult.NameTaken
        }
        _userProtocols.add(NPProtocolEntry.Zone(NPZoneDefinition(name = trimmed, sockets = set)))
        saveToStore()
        publishZoneNamespace()
        return ZoneSaveResult.Saved
    }

    /** The pulse shapes the person has made or imported, in the order they were added (they live with the person's own protocols, REQ-NPPS-38). */
    val userPulseShapes: List<NPPulseShapeDefinition>
        get() = _userProtocols.filterIsInstance<NPProtocolEntry.PulseShape>().map { it.shape }

    /** Every shape a protocol may name: the shipped ones, then the person's own. */
    val pulseShapes: List<NPPulseShapeDefinition>
        get() = shipped.namespace.entries.filterIsInstance<NPProtocolEntry.PulseShape>().map { it.shape } + userPulseShapes

    /** Why a shape was not saved or deleted. */
    sealed interface ShapeResult {
        data object Saved : ShapeResult
        data object Deleted : ShapeResult
        data object Locked : ShapeResult
        data object NotFound : ShapeResult
        /** An imported shape that is unsigned, badly signed or cannot be rendered. */
        data object Refused : ShapeResult
        /** A shipped shape, or one the person already has, carries the name. */
        data object NameTaken : ShapeResult
        /** A user protocol names the shape, so deleting it would leave that protocol without one. */
        data class InUse(val protocols: List<String>) : ShapeResult
    }

    /** Save a shape under the person's own scripts. The core refuses a shape it cannot write (a bad figure) when the library is stored. */
    fun addUserPulseShape(shape: NPPulseShapeDefinition): ShapeResult {
        if (!loaded) return ShapeResult.Locked
        val name = shape.name.trim()
        if (name.isEmpty() || shipped.namespace.entries.any { it is NPProtocolEntry.PulseShape && it.shape.name == name } ||
            _userProtocols.any { it is NPProtocolEntry.PulseShape && it.shape.name == name }
        ) return ShapeResult.NameTaken
        _userProtocols.add(NPProtocolEntry.PulseShape(shape.copy(name = name)))
        saveToStore()
        publishZoneNamespace()
        // A protocol is checked against the shapes there are (`REQ-NPPS-43` (e)), so what was checked before this one is checked again.
        validationCache.clear()
        return ShapeResult.Saved
    }

    /** What editing a shape did (`REQ-NPPS-38` (l)). */
    sealed interface ShapeEditResult {
        /** A new shape was made and saved; the original is as it was. It is unsigned: its creator signs it when it is shared. */
        data class Cloned(val shape: NPPulseShapeDefinition) : ShapeEditResult
        /** The edit changes no figure, or the figures cannot be rendered; [message] is the core's. */
        data class Refused(val message: String) : ShapeEditResult
        data object NotFound : ShapeEditResult
        data object Locked : ShapeEditResult
    }

    /**
     * Edit a shape by cloning it: [edited] carries the new figures and labels. The original stays as it was and the clone gets a
     * name no other shape has ([newName], or the original's with " (edited)"), no creator key and no signature. An edit that changes
     * no figure is refused. Protocols that pinned the original keep their shape, since the clone is a different one.
     */
    fun editPulseShape(name: String, edited: NPPulseShapeDefinition, newName: String? = null): ShapeEditResult {
        if (!loaded) return ShapeEditResult.Locked
        if (pulseShapes.none { it.name == name }) return ShapeEditResult.NotFound
        val answer = try {
            NppsCore.library(buildJsonObject {
                put("op", "shapeEditClone"); put("name", name); put("shape", edited.toNppsCoreJson()); put("shapes", shapeRows())
                newName?.let { put("newName", it) }
            })
        } catch (e: IllegalArgumentException) {
            return ShapeEditResult.Refused(e.message.orEmpty())
        }
        val cloned = edited.copy(
            name = answer["shape"]!!.jsonObject["name"]!!.jsonPrimitive.content,
            id = null, creatorKey = null, signature = null,
        )
        _userProtocols.add(NPProtocolEntry.PulseShape(cloned))
        saveToStore()
        publishZoneNamespace()
        validationCache.clear()
        return ShapeEditResult.Cloned(cloned)
    }

    /** The person's creator key and the keys they trust (`REQ-NPPS-39`), kept in the person's own store with the person's shapes. */
    val shapeTrust: NPShapeTrust by lazy { NPShapeTrust(kv) }

    /**
     * A shape as a file for someone else (`REQ-NPPS-41`): an `.npps` pulse shape block, signed. A shape this person made is signed
     * now with their own key; one imported keeps its creator's signature, so a forwarded shape still says who made it. No id goes:
     * the signature covers only the figures, so the copy cannot be matched to this library. Null when no such shape is the person's.
     */
    fun shareShapeScript(name: String): String? {
        val shape = userPulseShapes.firstOrNull { it.name == name } ?: return null
        val signed = if (shape.signature != null && shape.creatorKey != null) shape else shapeTrust.sign(shape)
        return NppsCore.serialize(listOf(NPProtocolEntry.PulseShape(signed.copy(id = null)).toNppsCoreItem()))
    }

    /** One shape in a file being imported, with what the core says of it. Nothing is saved until [acceptShapeImport]. */
    data class ShapeImportOffer(val shape: NPPulseShapeDefinition, val check: NPShapeTrust.ImportCheck, val nameTaken: Boolean)

    /** What the pulse shapes in [text] would do if imported. Other blocks in the file are ignored; an unreadable file is an [NPPSError]. */
    fun previewShapeImport(text: String): List<ShapeImportOffer> =
        NPPSParser.parse(text).filterIsInstance<NPProtocolEntry.PulseShape>().map { e ->
            val name = e.shape.name.trim()
            ShapeImportOffer(
                e.shape, shapeTrust.importCheck(e.shape),
                nameTaken = pulseShapes.any { it.name == name },
            )
        }

    /**
     * Save an offered shape the person chose to accept. It is checked again here: an unsigned shape, one whose signature does not
     * check, one that cannot be rendered and one whose name is taken are refused, and the shape keeps its creator's key and
     * signature. Trust is shown, never a condition: an unverified shape is accepted when the person accepts it (`REQ-NPPS-37` (c)).
     */
    fun acceptShapeImport(shape: NPPulseShapeDefinition): ShapeResult {
        if (!loaded) return ShapeResult.Locked
        if (!shapeTrust.importCheck(shape).accepted) return ShapeResult.Refused
        return addUserPulseShape(shape.copy(id = null))
    }

    /** Names of the user protocols that name [shape]. */
    fun protocolsUsingShape(shape: String): List<String> =
        _userProtocols.filterIsInstance<NPProtocolEntry.Single>()
            .filter { p -> p.protocol.modalities.any { (it.params as? NPModalityParams.AudioEntrainment)?.params?.shape == shape } }
            .map { it.protocol.name }

    private fun inactiveShapes(): Set<String> = runCatching {
        Json.parseToJsonElement(kv.getString(INACTIVE_SHAPES_KEY) ?: return emptySet()).jsonArray.map { it.jsonPrimitive.content }.toSet()
    }.getOrDefault(emptySet())

    /** Whether the person has left [name] active: a shape is active until it is inactivated, and an inactive one can be re-enabled. */
    fun isShapeActive(name: String): Boolean = name !in inactiveShapes()

    /** Inactivate or re-enable a shape. Inactive, a shape cannot be named by a protocol newly defined; one that already names it keeps working. */
    fun setShapeActive(name: String, active: Boolean): ShapeResult {
        if (!loaded) return ShapeResult.Locked
        if (pulseShapes.none { it.name == name }) return ShapeResult.NotFound
        val next = if (active) inactiveShapes() - name else inactiveShapes() + name
        guarded { kv.putString(INACTIVE_SHAPES_KEY, buildJsonArray { next.sorted().forEach { add(JsonPrimitive(it)) } }.toString()) }
        return ShapeResult.Saved
    }

    /** Whether the owner offers [name] on the connected helmet. */
    fun isShapeOffered(name: String): Boolean = name !in ownerWithdrawnShapes()

    private fun shapeRows(): JsonArray = buildJsonArray {
        val inactive = inactiveShapes()
        for (s in pulseShapes) {
            val hash = runCatching { NPPulseShapes.hash(s) }.getOrNull() ?: continue
            add(buildJsonObject { put("name", s.name); put("hash", hash); put("active", s.name !in inactive) })
        }
    }

    private fun protocolRows(): JsonArray = buildJsonArray {
        for (p in allProtocols.filterIsInstance<NPProtocolEntry.Single>()) {
            val audio = p.protocol.modalities.firstNotNullOfOrNull { (it.params as? NPModalityParams.AudioEntrainment)?.params }
            add(buildJsonObject {
                put("id", p.protocol.id.toString())
                put("draft", !isFixed(p))
                put("used", isFixed(p))
                audio?.shape?.let { put("shape", it) }
                audio?.shapeHash?.let { put("shapeHash", it) }
            })
        }
    }

    private fun withdrawnArray(): JsonArray = buildJsonArray { ownerWithdrawnShapes().forEach { add(JsonPrimitive(it)) } }

    /** Why a shape may not be named by a protocol being defined now (`missing`, `inactive`, `not_offered`), or null when it may (`REQ-NPPS-38` (n), (i)). */
    fun shapePickRefusal(name: String): String? {
        val a = NppsCore.library(buildJsonObject {
            put("op", "shapePickCheck"); put("name", name); put("shapes", shapeRows()); put("ownerWithdrawn", withdrawnArray())
        })
        return if (a["allowed"]?.jsonPrimitive?.booleanOrNull == true) null else a["reason"]?.jsonPrimitive?.content ?: "missing"
    }

    /** The shapes a new protocol may name now: they exist, are active, and are offered on the connected helmet. */
    val pickableShapes: List<NPPulseShapeDefinition>
        get() = pulseShapes.filter { shapePickRefusal(it.name) == null }

    /** A draft protocol and why its shape no longer fits: `shape_missing`, `shape_inactive`, `shape_not_offered` or `shape_edited` (`REQ-NPPS-38` (o)). */
    data class ShapeDraftError(val protocolId: String, val shape: String, val error: String) {
        enum class Kind { MISSING, INACTIVE, NOT_OFFERED, EDITED }

        /** The reason as a value a screen can choose its message by. */
        val kind: Kind
            get() = when (error) {
                "shape_missing" -> Kind.MISSING
                "shape_inactive" -> Kind.INACTIVE
                "shape_not_offered" -> Kind.NOT_OFFERED
                else -> Kind.EDITED
            }
    }

    fun shapeDraftErrors(): List<ShapeDraftError> =
        (NppsCore.library(buildJsonObject {
            put("op", "shapeDraftErrors"); put("shapes", shapeRows()); put("protocols", protocolRows()); put("ownerWithdrawn", withdrawnArray())
        })["errors"] as JsonArray).map {
            val o = it.jsonObject
            ShapeDraftError(o["protocolId"]!!.jsonPrimitive.content, o["shape"]!!.jsonPrimitive.content, o["error"]!!.jsonPrimitive.content)
        }

    /** Delete a shape the person has, unless a used protocol names it: the core's rule, and the answer then is to inactivate it instead (`REQ-NPPS-38` (m)). */
    fun deleteUserPulseShape(name: String): ShapeResult {
        if (!loaded) return ShapeResult.Locked
        val entry = _userProtocols.firstOrNull { it is NPProtocolEntry.PulseShape && it.shape.name == name } ?: return ShapeResult.NotFound
        val check = NppsCore.library(buildJsonObject {
            put("op", "shapeDeleteCheck"); put("name", name); put("shapes", shapeRows()); put("protocols", protocolRows())
        })
        if (check["allowed"]?.jsonPrimitive?.booleanOrNull != true) return ShapeResult.InUse(protocolsUsingShape(name))
        _userProtocols.remove(entry)
        saveToStore()
        publishZoneNamespace()
        validationCache.clear()
        return ShapeResult.Deleted
    }

    /** Names of the user protocols that target [zone] by name. */
    fun protocolsUsingZone(zone: String): List<String> =
        _userProtocols.filterIsInstance<NPProtocolEntry.Single>()
            .filter { zone in it.protocol.namedZoneRefs() }
            .map { it.protocol.name }

    /** Delete a zone the user defined, unless a user protocol still names it. A shipped zone is not the user's to delete. */
    fun deleteUserZone(name: String): ZoneDeleteResult {
        if (!loaded) return ZoneDeleteResult.Locked
        val entry = _userProtocols.firstOrNull { it is NPProtocolEntry.Zone && it.zone.name == name } ?: return ZoneDeleteResult.NotFound
        val users = protocolsUsingZone(name)
        if (users.isNotEmpty()) return ZoneDeleteResult.InUse(users)
        _userProtocols.remove(entry)
        saveToStore()
        publishZoneNamespace()
        return ZoneDeleteResult.Deleted
    }

    /** Delete a user protocol. A used family is archived, never deleted (SWR-FM-05), nor is one the helmet may turn out to hold (SWR-UP-02). */
    fun delete(id: UUID): DeleteResult {
        if (!loaded) return DeleteResult.Locked
        if (bundledProtocols.any { it.id == id }) return DeleteResult.ReadOnly
        if (_userProtocols.none { it.id == id }) return DeleteResult.NotFound
        val check = NPLibraryRules.deleteCheck(familySummaries(withVersions = false), id.toString())
        if (check["allowed"]?.jsonPrimitive?.boolean != true) return DeleteResult.RefusedFamilyUsed
        _userProtocols.removeAll { it.id == id }
        cloneSources.remove(id.toString())
        saveToStore()
        saveFamilyState()
        publishZoneNamespace()
        return DeleteResult.Deleted
    }

    // MARK: Families (SWR-FM-03…07, SWR-PL-02)

    /** Whether [entry]'s family has been used. The use of any variant marks the family (SWR-FM-03). */
    fun isUsed(entry: NPProtocolEntry): Boolean = entry.familyKey() in usedFamilies

    /** Whether [entry]'s family is kept as it is: it has been used, or was sent and the outcome is not known yet (SWR-UP-02). */
    private fun isFixed(entry: NPProtocolEntry): Boolean = isUsed(entry) || entry.familyKey() in pendingFamilies

    /**
     * Clone the whole family [id] belongs to: a new family from the moment it is made, a copy of every variant, none of
     * them used, fully editable, the source family recorded for provenance only (SWR-FM-03). Each copy's name is the
     * source's with " (copy)" added, made unique, because a protocol is referred to by name.
     */
    fun cloneFamily(id: UUID): List<NPProtocolEntry> {
        if (!loaded) return emptyList()
        val entry = allProtocols.firstOrNull { it.id == id && it.isRunnable } ?: return emptyList()
        val key = entry.familyKey()
        val members = allProtocols.filter { it.isRunnable && it.familyKey() == key }
        val newFamily = UUID.randomUUID().toString()
        val newIds = members.map { UUID.randomUUID() }
        // The core checks the count, that the family is new and that every id is new, before anything is made.
        NPLibraryRules.cloneFamily(familySummaries(withVersions = false), id.toString(), newFamily, newIds.map { it.toString() })
        val taken = allProtocols.map { it.name }.toMutableSet()
        val copies = members.zip(newIds).map { (m, newId) ->
            val name = uniqueCopyName(m.name, taken)
            taken.add(name)
            when (m) {
                is NPProtocolEntry.Single -> NPProtocolEntry.Single(
                    m.protocol.copy(id = newId, name = name, isPredefined = false, isReadOnly = false, familyId = newFamily))
                is NPProtocolEntry.Composite -> NPProtocolEntry.Composite(
                    m.composite.copy(id = newId, name = name, isPredefined = false, isReadOnly = false, familyId = newFamily))
                else -> m
            }
        }
        for ((m, copy) in members.zip(copies)) {
            _userProtocols.add(copy)
            cloneSources[copy.id.toString()] = m.id.toString()
        }
        saveToStore()
        saveFamilyState()
        publishZoneNamespace()
        return copies
    }

    /**
     * The edit that a used family refused, kept: clone the whole family, then save [edited] over its own copy. The copy's
     * id, family and read-only state are the clone's; the content is the person's edit, and the name is theirs when
     * they changed it, else the clone's " (copy)" name. Returns the saved copy, or null when [edited] is not in the library.
     */
    fun saveAsClone(edited: NPProtocolEntry): NPProtocolEntry? {
        if (!loaded) return null
        val original = allProtocols.firstOrNull { it.id == edited.id && it.isRunnable } ?: return saveAsNewFamily(edited)
        val copies = cloneFamily(edited.id)
        val copy = copies.firstOrNull { cloneSources[it.id.toString()] == edited.id.toString() } ?: return null
        val renamed = edited.name != original.name
        val merged: NPProtocolEntry = when {
            edited is NPProtocolEntry.Single && copy is NPProtocolEntry.Single -> NPProtocolEntry.Single(
                edited.protocol.copy(
                    id = copy.protocol.id,
                    name = if (renamed) edited.protocol.name else copy.protocol.name,
                    isPredefined = false, isReadOnly = false, familyId = copy.protocol.familyId,
                ),
            )
            edited is NPProtocolEntry.Composite && copy is NPProtocolEntry.Composite -> NPProtocolEntry.Composite(
                edited.composite.copy(
                    id = copy.composite.id,
                    name = if (renamed) edited.composite.name else copy.composite.name,
                    isPredefined = false, isReadOnly = false, familyId = copy.composite.familyId,
                ),
            )
            else -> return null
        }
        save(merged) // the copy is a new, unused family, so this saves in place
        return merged
    }

    /**
     * The entry the editor opens on when a person goes back to edit from an acknowledgement request (SWR-SS-04).
     * An unused, editable protocol is edited in place (SWR-PL-03): the entry itself. A used family, one whose upload the
     * helmet has not answered for (SWR-UP-02), or a read-only one (a predefined protocol), is edited as a clone of the whole
     * family (SWR-FM-03), and the clone's copy of [entry] is returned. Null when [entry] is not in the library or cannot be
     * cloned. Nothing is marked used or cleared.
     */
    fun entryToEdit(entry: NPProtocolEntry): NPProtocolEntry? {
        if (canEdit(entry) && !isFixed(entry)) return entry
        val copies = cloneFamily(entry.id)
        return copies.firstOrNull { cloneSources[it.id.toString()] == entry.id.toString() }
    }

    /** An edit that is not in the library yet and joined a used family's line: kept as a new family of its own, never as a variant of the used one. */
    private fun saveAsNewFamily(edited: NPProtocolEntry): NPProtocolEntry? {
        val taken = allProtocols.map { it.name }.toSet()
        val name = if (edited.name in taken) uniqueCopyName(edited.name, taken) else edited.name
        val newFamily = UUID.randomUUID().toString()
        val merged: NPProtocolEntry = when (edited) {
            is NPProtocolEntry.Single -> NPProtocolEntry.Single(
                edited.protocol.copy(id = UUID.randomUUID(), name = name, isPredefined = false, isReadOnly = false, familyId = newFamily))
            is NPProtocolEntry.Composite -> NPProtocolEntry.Composite(
                edited.composite.copy(id = UUID.randomUUID(), name = name, isPredefined = false, isReadOnly = false, familyId = newFamily))
            else -> return null
        }
        save(merged)
        return merged
    }

    private fun uniqueCopyName(base: String, taken: Set<String>): String {
        var candidate = "$base (copy)"
        var n = 2
        while (candidate in taken) candidate = "$base (copy $n)".also { n += 1 }
        return candidate
    }

    /** The variants of [entry]'s family that fit a helmet of [helmetVersion], latest first; empty means the person decides whether to create one (SWR-HV-04). */
    fun variantsFor(entry: NPProtocolEntry, helmetVersion: Int): List<NPProtocolEntry> {
        val ids = NPLibraryRules.variantFor(familySummaries(withVersions = true), entry.familyKey(), helmetVersion)["variants"]!!
            .jsonArray.map { it.jsonPrimitive.content }
        return ids.mapNotNull { id -> allProtocols.firstOrNull { it.id.toString() == id } }
    }

    // MARK: Archive and the offered list (SWR-WO-01, SWR-FM-05)

    /** Archive the family of [entry] from the person's own list: it drops out of the offered list and every variant is kept. */
    fun archiveFamily(entry: NPProtocolEntry) {
        archiveKey(entry.familyKey())
    }

    fun unarchiveFamily(entry: NPProtocolEntry) {
        unarchiveKey(entry.familyKey())
    }

    /** Whether the person has archived [entry]'s family from their own list. Says nothing about the owner's choice ([isOffered]). */
    fun isArchived(entry: NPProtocolEntry): Boolean = entry.familyKey() in archivedFamilies

    /**
     * Whether the warranty owner offers [entry]'s family on the connected helmet (`SWR-WO-01`). The owner's choice, asked of the
     * owner's store, and independent of the person's archive: neither side's choice changes the other's (`OI-PRIV-60`).
     */
    fun isOffered(entry: NPProtocolEntry): Boolean = entry.familyKey() !in ownerWithdrawn()

    /** The protocols the person is offered: those whose family the owner offers on the connected helmet and the person has not archived. */
    val offeredProtocols: List<NPProtocolEntry>
        get() {
            val offered = NPLibraryRules.offered(familySummaries(withVersions = false), archivedFamilies + ownerWithdrawn()).toSet()
            return allProtocols.filter { !it.isRunnable || it.id.toString() in offered }
        }

    // MARK: Upload (SWR-PL-06, SWR-HV-04, SWR-UP-02)

    /** The protocols [entry]'s layers name, from the library; null when a layer names one that is not there. */
    fun compositeMembers(entry: NPProtocolEntry.Composite): List<NPProtocolDefinition>? =
        entry.composite.layers.map { layer ->
            (allProtocols.firstOrNull { it is NPProtocolEntry.Single && it.protocol.name == layer.protocolName } as? NPProtocolEntry.Single)?.protocol
                ?: return null
        }.distinctBy { it.name }

    /** [entry]'s identity as the core defines it, or null for a kind that has none or whose protocol (or a composite's member) cannot be hashed. */
    fun contentHash(entry: NPProtocolEntry): String? {
        if (entry !is NPProtocolEntry.Composite) return NPLibraryRules.contentHash(entry)
        // A composite is identified by the plan its layers compile to (SWR-PL-01, OI-NPPS-COMP-01).
        val members = compositeMembers(entry) ?: return null
        return NPLibraryRules.compositeContentHash(entry, members)
    }

    /**
     * What an upload of [entry] to a helmet of [helmetHardwareVersion] meets before any byte is sent. The hardware
     * refusal comes first, then the unmodified clone; an allowed upload is then sent and its result passed to
     * [recordUploadResult].
     */
    fun uploadGate(entry: NPProtocolEntry, helmetHardwareVersion: Int): UploadGate {
        // An entry with no content hash cannot be identified, so it is not a stored protocol (SWR-PL-01).
        val hash = contentHash(entry) ?: return UploadGate.NotInLibrary
        val libraryHashes = allProtocols.mapNotNull { contentHash(it) }
        val sourceId = cloneSources[entry.id.toString()]
        val source = sourceId?.let { sid -> allProtocols.firstOrNull { it.id.toString() == sid } }
        val answer = NPLibraryRules.uploadGate(
            helmetHardwareVersion,
            NPLibraryRules.supportedVersions(entry),
            hash,
            source?.let { contentHash(it) },
            libraryHashes,
        )
        return when (NPLibraryRules.string(answer, "reason")) {
            "not_in_library" -> UploadGate.NotInLibrary
            "hardware_mismatch" -> {
                val diff = answer["layoutDiffs"]!!.jsonArray.firstOrNull()?.jsonObject?.get("diff") as? JsonObject
                UploadGate.HardwareMismatch(
                    helmetVersion = helmetHardwareVersion,
                    protocolVersions = answer["protocolVersions"]!!.jsonArray.map { it.jsonPrimitive.content.toInt() },
                    sharedSockets = diff?.get("both")?.jsonArray?.size,
                    onlyProtocolSockets = diff?.get("onlyA")?.jsonArray?.size,
                    onlyHelmetSockets = diff?.get("onlyB")?.jsonArray?.size,
                )
            }
            "unmodified_clone" -> UploadGate.UnmodifiedClone(source!!.id)
            else -> UploadGate.Allow
        }
    }

    /**
     * Record how an upload that was sent ended. Confirmed and unknown mark [entry]'s family used; a confirmed failure, a
     * refusal before sending and a helmet refusal for hardware version, unmodified clone or tier do not (SWR-UP-02).
     * [helmetStatus] is the hub's `UPLOAD_CHECK` verdict, `"accepted"` or `"refused"`, or null when it never answered. It is
     * `"refused"` with no [helmetHash] when the link refused a write of the upload, which the helmet then does not hold.
     * A failure ends one [uploadStarting]; any other outcome ends all of the family's, because it is then used. A refusal before sending ends
     * none, because nothing was begun.
     */
    fun recordUploadResult(
        entry: NPProtocolEntry,
        sentHash: String,
        helmetStatus: String?,
        helmetHash: String?,
        helmetRefusal: String? = null,
        refusedBeforeSend: Boolean = false,
    ): UploadOutcome = recordUploadResult(entry.familyKey(), sentHash, helmetStatus, helmetHash, helmetRefusal, refusedBeforeSend)

    /** The same for a [family] ([familyKey]), so a caller that waits for the helmet need not hold the protocol while it does. */
    fun recordUploadResult(
        family: String,
        sentHash: String,
        helmetStatus: String?,
        helmetHash: String?,
        helmetRefusal: String? = null,
        refusedBeforeSend: Boolean = false,
    ): UploadOutcome {
        val answer = NPLibraryRules.uploadResult(sentHash, helmetStatus, helmetHash, helmetRefusal, refusedBeforeSend)
        if (answer["markUsed"]?.jsonPrimitive?.boolean == true) usedKey(family) else if (!refusedBeforeSend) uploadFailed(family)
        val rule = NPLibraryRules.string(answer, "outcome")
        return UploadOutcome.values().first { it.rule == rule }
    }

    /**
     * An upload of [family] is about to begin. Until its outcome is known ([recordUploadResult], [uploadFailed]) the family is kept as it is: not
     * edited in place and not deleted, as a used one is not. That is recorded here, before the first byte goes out, so an app that ends before
     * the outcome is known marks the family used at its next launch (SWR-UP-02; `OI-UI-KMP-14`, the principal, 2026-12-26).
     *
     * Throws if it cannot be recorded, and nothing may then be sent.
     */
    fun uploadStarting(family: String) {
        check(writable()) { "An upload cannot be recorded while the presence lock is closed." }
        if (family in usedFamilies) return // the mark is there already, and stays
        if (pendingFamilies.add(family)) {
            try {
                storePendingUploads()
            } catch (e: Exception) {
                pendingFamilies.remove(family)
                // A store can keep what it could not write and write it later: the desktop's one file does. So it is given the records again.
                savePendingUploads()
                throw e
            }
        }
        awaited[family] = (awaited[family] ?: 0) + 1
    }

    /**
     * An upload of [family] failed: not all of it went out, or the helmet refused it or holds other bytes. Unless another upload of the family
     * is still waited for, the family is free again.
     */
    fun uploadFailed(family: String) {
        val others = (awaited[family] ?: return) - 1
        if (others > 0) {
            awaited[family] = others
        } else {
            awaited.remove(family)
            failedKey(family)
        }
    }

    /** The used flag is one bit per family and is never cleared (SWR-WO-02). */
    private fun markUsed(entry: NPProtocolEntry) {
        usedKey(entry.familyKey())
    }

    // MARK: Script export / import

    /**
     * The script for [entry] as an editor shows it: the entry as it is stored, with its own id, so saving the edited text
     * replaces the entry. It carries no used flag (SWR-WO-07 (f), the principal, 2026-11-18): the text is on screen and can
     * be copied, and whether a family is used is the library's to know ([isUsed]), not the text's. The flag is written only
     * by [exportAllScript], the person's own backup.
     */
    fun exportScript(entry: NPProtocolEntry): String = NppsCore.serialize(listOf(entry.toNppsCoreItem()))

    private fun flaggedItem(entry: NPProtocolEntry): JsonObject {
        val item = entry.toNppsCoreItem()
        // One still waited for is written as used: the file will not learn the outcome, and unknown is used (SWR-UP-02).
        return if (entry is NPProtocolEntry.Single && isFixed(entry)) {
            val protocol = JsonObject(item["protocol"]!!.jsonObject + ("isUsed" to JsonPrimitive(true)))
            JsonObject(item + ("protocol" to protocol))
        } else if (entry is NPProtocolEntry.Composite && isFixed(entry)) {
            val composite = JsonObject(item["composite"]!!.jsonObject + ("isUsed" to JsonPrimitive(true)))
            JsonObject(item + ("composite" to composite))
        } else item
    }

    /**
     * [entry] as a file for someone else (SWR-WO-07): no used flag, and a new id and family id, so the copy says nothing
     * about what this person ran and cannot be matched to this library. What is stripped is the shared core's rule.
     */
    fun shareScript(entry: NPProtocolEntry): String = NppsCore.serializeShare(listOf(flaggedItem(entry)), randomBytes(32))

    /** Everything the user made, as [shareScript] writes it; null when there is nothing of theirs to share. */
    fun shareAllScript(): String? =
        if (_userProtocols.isEmpty()) null else NppsCore.serializeShare(_userProtocols.map(::flaggedItem), randomBytes(32))

    /** What [openScript] did with a file: how many entries went in, how many the library's rules refused, or that it was unreadable. */
    data class OpenResult(val opened: Int, val refused: Int, val unreadable: Boolean, val locked: Boolean = false)

    /**
     * Everything the user made (protocols, composites and zones) as one `.npps` text, for a person to keep in a file; null when
     * there is nothing of theirs to save. Each protocol carries its used flag (SWR-WO-03), so opening the file elsewhere keeps a
     * used family used.
     */
    fun exportAllScript(): String? =
        if (_userProtocols.isEmpty()) null else NppsCore.serialize(_userProtocols.map(::flaggedItem))

    /**
     * Open a file made by [exportAllScript] (or any `.npps` file): every protocol, composite and zone in it goes through the
     * library's own rules, one at a time (SWR-PL-02/03, SWR-FM-03/06), so a read-only protocol, a used family, a variant that
     * exists and a zone name that is taken are refused and counted, never overwritten. A file that does not parse changes nothing.
     * Limits and conditions in the file are not library items and are counted as refused. A used flag in the file makes that family
     * used here; an import never clears one (SWR-WO-03).
     */
    fun openScript(text: String): OpenResult {
        if (!loaded) return OpenResult(0, 0, unreadable = false, locked = true)
        val raw: JsonObject
        val entries: List<NPProtocolEntry>
        try {
            raw = NppsCore.parse(text)
            entries = NPPSParser.parse(text)
        } catch (e: IllegalArgumentException) {
            return OpenResult(0, 0, unreadable = true)
        } catch (e: NPPSError) {
            return OpenResult(0, 0, unreadable = true)
        }
        // The runnable entries come first, in the file's order, so the flags line up with them.
        val rawRunnable = raw["entries"]?.jsonArray ?: JsonArray(emptyList())
        val flags = rawRunnable.map { e ->
            val o = e.jsonObject
            (o["protocol"] ?: o["composite"])?.jsonObject?.get("isUsed")?.jsonPrimitive?.boolean == true
        }
        val runnable = entries.take(rawRunnable.size)
        val usedHashes = allProtocols.filter { isUsed(it) }.mapNotNull { contentHash(it) }
        val merged = NPLibraryRules.mergeImport(
            usedHashes, runnable.mapIndexed { i, e -> Triple(e.id.toString(), contentHash(e), flags[i]) },
        )

        var opened = 0
        var refused = 0
        for (entry in entries) {
            val saved = when (entry) {
                is NPProtocolEntry.Single, is NPProtocolEntry.Composite -> {
                    val result = save(entry)
                    // A family refused only because its upload is still waited for (SWR-UP-02) takes the file's mark all the same.
                    val here = result == SaveResult.Saved || result is SaveResult.RefusedFamilyUsed
                    if (here && merged[entry.id.toString()] == true) markUsed(entry)
                    result == SaveResult.Saved
                }
                is NPProtocolEntry.Zone -> addUserZone(entry.zone.name, entry.zone.sockets) == ZoneSaveResult.Saved
                is NPProtocolEntry.Limits, is NPProtocolEntry.Condition, is NPProtocolEntry.PulseShape -> false
            }
            if (saved) opened++ else refused++
        }
        return OpenResult(opened, refused, unreadable = false)
    }

    /**
     * Read the first entry of [text]. An entry that arrives flagged used makes its family used, and one that arrives unflagged
     * but whose content is already used here stays used; an import never clears the flag (SWR-WO-03).
     */
    fun importScript(text: String): NPProtocolEntry {
        if (!loaded) throw IllegalStateException("A script cannot be imported while the presence lock is closed.")
        val entries = NPPSParser.parse(text)
        val entry = entries.firstOrNull() ?: throw NPPSError("No protocol found in script", 0)
        val raw = NppsCore.parse(text)["entries"]?.jsonArray?.firstOrNull()?.jsonObject
        val body = raw?.get("protocol") ?: raw?.get("composite")
        val flagged = body?.jsonObject?.get("isUsed")?.jsonPrimitive?.boolean == true
        val usedHashes = allProtocols.filter { isUsed(it) }.mapNotNull { contentHash(it) }
        val merged = NPLibraryRules.mergeImport(usedHashes, listOf(Triple(entry.id.toString(), contentHash(entry), flagged)))
        if (merged[entry.id.toString()] == true) markUsed(entry)
        return entry
    }

    // MARK: Lookup

    private fun findSingle(name: String): NPProtocolDefinition? =
        allProtocols.firstNotNullOfOrNull { e ->
            (e as? NPProtocolEntry.Single)?.protocol?.takeIf { it.name == name }
        }

    // MARK: Persistence (NPPS text via KeyValueStore)

    private fun loadFromStore() {
        val text = kv.getString(USER_PROTOCOLS_KEY) ?: return
        if (text.isBlank()) return
        val parsed = runCatching { NPPSParser.parse(text) }.getOrDefault(emptyList())
        _userProtocols.clear()
        _userProtocols.addAll(parsed)
    }

    /**
     * Fold the user's own entries into the namespace zones resolve against.
     *
     * A user may define a `zone` block in their own script (NP-NPPS-REF-001 §8
     * *User-defined zones*), and it has to resolve exactly as a shipped zone
     * does. It reaches [NPZoneRegistry] the same way a shipped one does: parsed
     * out of NPPS text, never authored anywhere else.
     *
     * A user zone colliding with a shipped name is a duplicate definition, so
     * §1.6 applies unchanged — the name binds to neither and the collision is an
     * error. That is deliberate: silently letting either one win would make
     * which sockets get dosed depend on load order.
     */
    private fun publishZoneNamespace() {
        // `bundledProtocols` is deliberately runnable entries only, so the zone
        // and condition blocks are not in it. Take the bundled namespace's full
        // entry list instead — the definitions are exactly what is needed here.
        val build = buildNamespace(shipped.namespace.entries + _userProtocols)
        NPZoneRegistry.use(build.namespace)
        zoneNamespaceErrors = build.errors
    }


    /**
     * The summaries the core decides over: every protocol and composite, the used families and those whose upload is still waited for, which the
     * rules keep as they keep a used one (SWR-UP-02), and (when asked) the versions each fits.
     */
    private fun familySummaries(withVersions: Boolean): JsonArray =
        NPLibraryRules.summaries(allProtocols, usedFamilies + pendingFamilies, withVersions)

    private fun loadFamilies(key: String, into: MutableSet<String>) {
        into.clear()
        kv.getString(key)?.let { text ->
            runCatching { Json.parseToJsonElement(text).jsonArray }.getOrNull()?.forEach { record ->
                // A stored record with any field but the family id is not one this library wrote: it is dropped, not trusted.
                if (NPLibraryRules.isValidUsedRecord(record)) into.add(record.jsonObject["familyId"]!!.jsonPrimitive.content)
            }
        }
    }

    private fun familyRecords(families: Set<String>): String =
        buildJsonArray { families.forEach { add(NPLibraryRules.usedRecord(it)) } }.toString()

    private fun loadFamilyState() {
        loadFamilies(USED_FAMILIES_KEY, usedFamilies)
        loadFamilies(PENDING_UPLOADS_KEY, pendingFamilies)
        archivedFamilies.clear()
        kv.getString(ARCHIVED_FAMILIES_KEY)?.let { text ->
            runCatching { Json.parseToJsonElement(text).jsonArray }.getOrNull()?.forEach { archivedFamilies.add(it.jsonPrimitive.content) }
        }
        cloneSources.clear()
        kv.getString(CLONE_SOURCES_KEY)?.let { text ->
            runCatching { Json.parseToJsonElement(text).jsonObject }.getOrNull()?.forEach { (k, v) -> cloneSources[k] = v.jsonPrimitive.content }
        }
    }

    private fun saveFamilyState(): Boolean = guarded {
        kv.putString(USED_FAMILIES_KEY, familyRecords(usedFamilies))
        kv.putString(ARCHIVED_FAMILIES_KEY, buildJsonArray { archivedFamilies.forEach { add(JsonPrimitive(it)) } }.toString())
        kv.putString(CLONE_SOURCES_KEY, JsonObject(cloneSources.mapValues { JsonPrimitive(it.value) }).toString())
    }

    /**
     * Store the records after a change. If that fails, the store keeps those it had: at worst a family whose upload failed is marked used at the
     * next launch or unlock.
     */
    private fun savePendingUploads() {
        try {
            guarded { storePendingUploads() }
        } catch (ignored: Exception) {
            // How the upload ended is known and is still told to the person.
        }
    }

    private fun storePendingUploads() {
        if (pendingFamilies.isEmpty()) kv.remove(PENDING_UPLOADS_KEY) else kv.putString(PENDING_UPLOADS_KEY, familyRecords(pendingFamilies))
    }

    /**
     * Run a write only on a library that was read and a lock that is open; under a lock whose key went away, the rest is not written. True if
     * all of it was.
     */
    private fun guarded(block: () -> Unit): Boolean {
        if (!writable()) return false
        try {
            block()
        } catch (e: SecretKeyUnavailableException) {
            if (lock == null) throw e
            return false
        }
        return true
    }

    private fun saveToStore() = guarded {
        val serializer = NPPSSerializer()
        // The core refuses a model it cannot write (a PBM block that names no zone) rather than write a file its own
        // parser rejects. One such draft must not take the rest of the library with it: it stays in memory for this
        // session and is left out of the stored text, where before it would have made the whole store unreadable on
        // the next launch.
        val text = _userProtocols.mapNotNull { entry ->
            try {
                serializer.serialize(entry)
            } catch (e: IllegalArgumentException) {
                null
            }
        }.joinToString("\n\n")
        kv.putString(USER_PROTOCOLS_KEY, text)
    }
}
