package life.neurone.core.protocol

import life.neurone.core.common.HeldChange
import life.neurone.core.common.HeldChanges
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.PresenceLock
import life.neurone.core.common.PresenceState
import life.neurone.core.common.SecretKeyUnavailableException
import life.neurone.core.npps.NppsCore
import life.neurone.core.npps.toNppsCoreLimitsJson
import life.neurone.core.npps.toNppsCoreItem
import life.neurone.core.platform.secureRandomBytes
import kotlinx.serialization.Serializable
import kotlinx.serialization.builtins.ListSerializer
import kotlinx.serialization.builtins.MapSerializer
import kotlinx.serialization.builtins.serializer
import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.JsonPrimitive
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.contentOrNull
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.common.UUID

// Ported from NPLimitsStore + NPLimitsSet.resolve (NPLimitsStore.swift, NPDosageLimits.swift) of the
// retired SwiftUI app, OI-UI-KMP-05. Manages dosage limit tiers — global / per-helmet / per-individual —
// and resolves them field-by-field (individual > helmet > global) into the effective NPLimitsSet
// the validator enforces, and the tier each value came from, which the validator names in an issue. The resolution
// is the shared NPPS core's; see resolveLimits below.

// What the store keeps about a person, and nothing else (NP-SW-001 REQ-SW03-32; the per-field rulings are in
// docs/reference/data-architecture-detail.md §5.1). `id` is random and names the individual tier. `name` is how the person
// choosing a profile recognises it. `notes` is a short label that tells two profiles apart; it is not a record about the
// person, nothing reads it but the profile list, and it holds at most ProfileLimits.PROFILE_NOTES_MAX_CHARS UTF-16 code
// units. There is no date of birth: no limit or protocol rule ever read one (OI-PRIV-11). `activeUserTag` is what the
// device is told the person is called (REQ-FAULTMSG-01); the store assigns it, a screen never sets it. `stealth` is the person's
// choice to keep the helmet's status indicators dark while they are the active profile (SWR-IND-01, OI-PRIV-37); it is
// UHDR-class, kept here with the profile and in the person's own backup and migration, and never written to SHDR or analytics.
// A profile without it (every one made before it existed) reads as false, and false is not written.
@Serializable
data class NPIndividualProfile(
    val id: String = UUID.randomUUID().toString(),
    val name: String,
    val notes: String = "",
    val activeUserTag: ProfileTagState? = null,
    val stealth: Boolean = false,
)

/**
 * How a profile is named to a helmet (`REQ-FAULTMSG-01`, `OI-PRIV-29` (NP-PRIV-ANALYSIS-004)). UHDR-class: it travels with the
 * profile, in the profiles value, so the same person on a new phone is the same person to every helmet, and a helmet that
 * holds a cardiac cutoff for them still holds it.
 *
 * - [secret]: 32 random bytes as 64 lowercase hex digits, the key of the per-(profile, helmet) tag. Never shown, never sent.
 * - [legacy]: the profile existed before the per-helmet tag, so a helmet may know it by its old tag (the profile id's first
 *   four bytes) and may hold a cutoff under it. A profile made since has none and is never named by the old tag.
 * - [migrated]: the per-helmet tags this profile has moved to. A helmet whose tag is here is never told the old tag again,
 *   because a cutoff may now be held under the new one.
 */
@Serializable
data class ProfileTagState(
    val secret: String,
    val legacy: Boolean,
    val migrated: List<Long> = emptyList(),
) {
    /** A state as read back: a secret that is not 32 bytes of hex, or a tag outside the wire's range, is not one. */
    val isWellFormed: Boolean
        get() = secret.length == 64 && secret.all { it in '0'..'9' || it in 'a'..'f' } &&
            migrated.all { it in 1L..0xFFFF_FFFEL }
}

/**
 * Field-by-field resolution of the three tiers into one effective NPLimitsSet: individual ?? helmet ?? global.
 * A modality block is null (unlimited) only when all three tiers omit it.
 *
 * The rule is the shared NPPS core's (common/npps-core/src/resolve.rs, OI-NPPS-CORE-01), the same one the web app
 * calls; this maps the models to its shape and back.
 */
fun resolveLimits(global: NPLimitsSet?, helmet: NPLimitsSet?, individual: NPLimitsSet?): NPLimitsSet =
    resolveLimitsWithSources(global, helmet, individual).first

/**
 * As [resolveLimits], with the tier each value came from (`{"besTacs":{"maxFrequencyHz":"helmet"}}`), which the validator
 * attributes each configured limit by.
 */
fun resolveLimitsWithSources(global: NPLimitsSet?, helmet: NPLimitsSet?, individual: NPLimitsSet?): Pair<NPLimitsSet, JsonObject> {
    val out = NppsCore.resolveLimits(global?.toNppsCoreLimitsJson(), helmet?.toNppsCoreLimitsJson(), individual?.toNppsCoreLimitsJson())
    val limits = out["limits"] as JsonObject
    val resolved = NPPSParser.limitsOf(JsonObject(limits + ("name" to JsonPrimitive("Resolved"))))
    return resolved.copy(level = NPLimitsSet.LimitLevel.GLOBAL) to (out["sources"] as JsonObject)
}

class NPLimitsStore(
    private val kv: KeyValueStore,
    private val randomBytes: (Int) -> ByteArray = ::secureRandomBytes,
    /**
     * The presence lock when the host gates UHDR (`NP-APP-PRESENCE-001`), or null when it does not. With a lock this store holds no
     * limits and no profile while locked and reads them again at each unlock (`REQ-PRES-01` (d), `OI-PRIV-19`). Used from one
     * thread, as every store here is.
     */
    private val lock: PresenceLock? = null,
    /**
     * The held-change record of a gated host (`REQ-PRES-12` (a)), or null. A change made while locked is written there by name with
     * its arguments, and kept in memory only when it cannot be. Each sets or removes one tier, one profile or the active profile, so
     * applying the same list twice leaves what applying it once did. One exception: a profile deleted and saved again under the
     * same id while locked is made anew by each application, with a new tag (`REQ-FAULTMSG-01`).
     */
    private val heldChanges: HeldChanges? = null,
) {

    companion object {
        /** This store's name in the held-change record. */
        const val HELD_STORE = "limits"

        const val GLOBAL_KEY = "np.limits.global"
        const val PROFILES_KEY = "np.limits.profiles"
        const val ACTIVE_PROFILE_KEY = "np.limits.active-profile"
        const val HELMETS_KEY = "np.limits.helmets"
        const val INDIVIDUALS_KEY = "np.limits.individuals"
        private val tierSerializer = MapSerializer(String.serializer(), String.serializer())
        private val profilesSerializer = ListSerializer(NPIndividualProfile.serializer())
        private val json = Json { ignoreUnknownKeys = true }

        /**
         * Give an install that holds no profile its first one, unnamed, and choose it (`NP-SW-001` `REQ-SW03-47`): each person's state is
         * kept with their profile, so one must be open before anything of a person's is asked or kept, and it has no name because nothing
         * is asked before the age declaration (`REQ-ONBOARD-01` (a)); its person names it afterwards. Written to [store] directly, so it can
         * be made at an unlock before this store and the per-person stores read. Returns its id; null, changing nothing, when the install
         * holds a profile, or holds a list that cannot be read (an unreadable list is never written over).
         */
        fun openFirstProfile(store: KeyValueStore, randomBytes: (Int) -> ByteArray = ::secureRandomBytes): String? {
            val stored = store.getString(PROFILES_KEY)
            if (stored != null) {
                val held = runCatching { json.decodeFromString(profilesSerializer, stored) }.getOrNull() ?: return null
                if (held.isNotEmpty()) return null
            }
            val secret = randomBytes(32).joinToString("") { ((it.toInt() and 0xFF) + 0x100).toString(16).substring(1) }
            val profile = NPIndividualProfile(name = "", activeUserTag = ProfileTagState(secret = secret, legacy = false))
            store.putString(PROFILES_KEY, json.encodeToString(profilesSerializer, listOf(profile)))
            store.putString(ACTIVE_PROFILE_KEY, profile.id)
            return profile.id
        }
    }

    var globalLimits: NPLimitsSet? = null
        private set

    // Every tier is persisted. A tier a person configured and the app then forgot would make a cap
    // silently stop applying, so a restart must not drop one. The active profile names the person on
    // the device (per-user cardiac scope, NP-SW-FAULTMSG-001); losing it would make every relaunch
    // "nobody named".
    var helmetLimits: Map<String, NPLimitsSet> = emptyMap()
        private set
    var individualLimits: Map<String, NPLimitsSet> = emptyMap()
        private set
    var profiles: List<NPIndividualProfile> = emptyList()
        private set
    var activeHelmetSerial: String? = null
    var activeProfileId: String? = null
        set(value) {
            if (field == value) return
            field = value
            if (announce) onActiveProfileChanged?.invoke(value)
        }

    /** False while the lock closing clears [activeProfileId]: the hub is not told "nobody" because the person's data went out of view. */
    private var announce = true

    /**
     * Observes the active individual profile — the composition root forwards it to the hub as
     * the device's active user (per-user cardiac scope, NP-SW-FAULTMSG-001). The retired SwiftUI app observed
     * NPLimitsStore.activeProfileId the same way.
     */
    var onActiveProfileChanged: ((String?) -> Unit)? = null

    /**
     * Observes the saved profiles: called after a profile is saved or deleted and after the profiles are read again (an unlock, a
     * restore). The composition root uses it to send the active profile's stealth choice to the hub (SWR-IND-01).
     */
    var onProfilesChanged: (() -> Unit)? = null

    /**
     * Whether the limits and profiles above are what the store holds. False while locked: a locked read answers "absent", which is not
     * "no limits", and a tier built on it would replace the sealed one when it was written, or remove it (`OI-PRIV-19`). While
     * false the limits read as unconfigured; callers that must not run unlimited check this first.
     */
    val isReadable: Boolean get() = loaded

    private var loaded = false

    /**
     * Changes made while locked, oldest first. Each is an operation on one tier or profile ("set the global limits to X", "delete this
     * profile"), so at the unlock it runs on what was read and neither replaces nor drops what was sealed (the principal's ruling on
     * `OI-PRIV-19`, 2026-11-21).
     */
    private val held = mutableListOf<() -> Unit>()

    init {
        if (lock == null || lock.isUnlocked) {
            load()
            loaded = true
        }
        lock?.onStateChanged { state -> if (state == PresenceState.LOCKED) forget() else reload() }
    }

    private fun load() {
        loadGlobal()
        loadProfiles()
        loadTiers()
    }

    /**
     * Hold the change [name] with [args] for the next unlock if the store cannot be read now: in the held-change record when it takes
     * it, else as [op] in memory. True if it was held, and the caller then does nothing more.
     */
    private fun deferred(name: String, args: Map<String, String?>, op: () -> Unit): Boolean {
        if (loaded) return false
        val json = buildJsonObject { args.forEach { (k, v) -> put(k, v) } }
        if (heldChanges?.hold(HELD_STORE, name, json) != true) held += op
        return true
    }

    /** Apply a change read back from the held-change record, by the name [deferred] wrote it under. One that does not read is dropped. */
    private fun replay(change: HeldChange) {
        fun str(key: String) = change.args[key]?.jsonPrimitive?.contentOrNull
        fun limits() = str("limits")?.let { runCatching { importLimitsFromNPPS(it) }.getOrNull() }
        runCatching {
            when (change.op) {
                "saveGlobalLimits" -> limits()?.let { saveGlobalLimits(it) }
                "clearGlobalLimits" -> clearGlobalLimits()
                "saveHelmetLimits" -> limits()?.let { l -> str("serial")?.let { saveHelmetLimits(l, it) } }
                "clearHelmetLimits" -> str("serial")?.let { clearHelmetLimits(it) }
                "saveIndividualLimits" -> limits()?.let { l -> str("profileId")?.let { saveIndividualLimits(l, it) } }
                "clearIndividualLimits" -> str("profileId")?.let { clearIndividualLimits(it) }
                "saveProfile" -> str("profile")?.let { saveProfile(json.decodeFromString(NPIndividualProfile.serializer(), it)) }
                "deleteProfile" -> str("id")?.let { deleteProfile(it) }
                "setActiveProfile" -> setActiveProfile(str("id"))
                else -> Unit
            }
        }
    }

    /**
     * Read the stored limits and profiles again, for after a restore wrote them under this store (`OI-PRIV-19`): the store reads once,
     * so without this the restored limits would not apply and the next save would write over them. Does nothing while locked.
     */
    fun reloadFromStorage() {
        if (!loaded) return
        globalLimits = null
        helmetLimits = emptyMap()
        individualLimits = emptyMap()
        profiles = emptyList()
        announce = false
        activeProfileId = null
        announce = true
        load()
        onProfilesChanged?.invoke()
    }

    /** The lock closed: no limit and no profile stays decrypted in this store. */
    private fun forget() {
        globalLimits = null
        helmetLimits = emptyMap()
        individualLimits = emptyMap()
        profiles = emptyList()
        announce = false
        activeProfileId = null
        announce = true
        loaded = false
    }

    /** The lock opened: read the sealed limits and profiles, then run what was held on them, in order. */
    private fun reload() {
        load()
        loaded = true
        // What was written to the held-change record first: anything in memory was held after the record filled, so it came later.
        heldChanges?.takeFor(HELD_STORE)?.forEach(::replay)
        val operations = held.toList()
        held.clear()
        operations.forEach { it() }
        // Each change wrote what it changed; only now are its slots emptied.
        if (writable()) heldChanges?.done(HELD_STORE)
        onProfilesChanged?.invoke()
    }

    private fun writable(): Boolean = lock == null || lock.isUnlocked

    /** Run a write; under a lock whose key went away mid-write, the whole values already written stand and the rest are not written. */
    private fun write(block: () -> Unit): Boolean {
        if (!writable()) return false
        try {
            block()
            return true
        } catch (e: SecretKeyUnavailableException) {
            if (lock == null) throw e
            return false
        }
    }

    /** individual > helmet > global effective limits for the current active context. */
    val resolvedLimits: NPLimitsSet
        get() = resolve().first

    private fun resolve(): Pair<NPLimitsSet, JsonObject> = resolveLimitsWithSources(
        global = globalLimits,
        helmet = activeHelmetSerial?.let { helmetLimits[it] },
        individual = activeProfileId?.let { individualLimits[it] },
    )

    /** A validator for the resolved limits, checking for a helmet of [hardwareVersion] (the connected helmet's, SWR-HV-08). */
    fun makeValidator(hardwareVersion: Int = NPProtocolValidator.DEFAULT_HARDWARE_VERSION): NPProtocolValidator {
        val (limits, sources) = resolve()
        return NPProtocolValidator(limits, sources, hardwareVersion)
    }

    // MARK: Mutations

    fun saveGlobalLimits(limits: NPLimitsSet) {
        if (deferred("saveGlobalLimits", mapOf("limits" to exportLimitsAsNPPS(limits))) { saveGlobalLimits(limits) }) return
        globalLimits = limits.copy(level = NPLimitsSet.LimitLevel.GLOBAL)
        persistGlobal()
    }

    fun clearGlobalLimits() {
        if (deferred("clearGlobalLimits", emptyMap()) { clearGlobalLimits() }) return
        globalLimits = null
        kv.remove(GLOBAL_KEY)
    }

    fun saveHelmetLimits(limits: NPLimitsSet, serial: String) {
        if (deferred("saveHelmetLimits", mapOf("limits" to exportLimitsAsNPPS(limits), "serial" to serial)) { saveHelmetLimits(limits, serial) }) return
        helmetLimits = helmetLimits + (serial to limits.copy(level = NPLimitsSet.LimitLevel.HELMET, helmetId = serial))
        persistTiers()
    }

    fun clearHelmetLimits(serial: String) {
        if (deferred("clearHelmetLimits", mapOf("serial" to serial)) { clearHelmetLimits(serial) }) return
        helmetLimits = helmetLimits - serial
        persistTiers()
    }

    fun saveIndividualLimits(limits: NPLimitsSet, profileId: String) {
        if (deferred("saveIndividualLimits", mapOf("limits" to exportLimitsAsNPPS(limits), "profileId" to profileId)) { saveIndividualLimits(limits, profileId) }) return
        individualLimits = individualLimits + (profileId to limits.copy(level = NPLimitsSet.LimitLevel.INDIVIDUAL))
        persistTiers()
    }

    fun clearIndividualLimits(profileId: String) {
        if (deferred("clearIndividualLimits", mapOf("profileId" to profileId)) { clearIndividualLimits(profileId) }) return
        individualLimits = individualLimits - profileId
        persistTiers()
    }

    /** Keep [profile]. A note over the bound is refused (false) and nothing changes (REQ-SW03-32). */
    fun saveProfile(profile: NPIndividualProfile): Boolean {
        if (profile.notes.length > ProfileLimits.PROFILE_NOTES_MAX_CHARS) return false
        if (deferred("saveProfile", mapOf("profile" to json.encodeToString(NPIndividualProfile.serializer(), profile))) { saveProfile(profile) }) return true
        // The tag state is the store's: an edit keeps the profile's, and a new profile gets one that was never legacy
        // (it has no old tag anywhere), whatever the caller passed.
        val existing = profiles.firstOrNull { it.id == profile.id }
        profiles = if (existing != null) {
            profiles.map { if (it.id == profile.id) profile.copy(activeUserTag = existing.activeUserTag) else it }
        } else {
            profiles + profile.copy(activeUserTag = newTagState(legacy = false))
        }
        persistProfiles()
        onProfilesChanged?.invoke()
        return true
    }

    fun deleteProfile(id: String) {
        if (deferred("deleteProfile", mapOf("id" to id)) { deleteProfile(id) }) return
        profiles = profiles.filterNot { it.id == id }
        individualLimits = individualLimits - id
        if (activeProfileId == id) activeProfileId = null
        persistProfiles()
        persistTiers()
        onProfilesChanged?.invoke()
    }

    /**
     * Choose who is using the device (parity with NPLimitsStore.setActiveProfile of the retired SwiftUI app). null =
     * nobody named: the device then keeps assuming whoever it last knew. An id that is not a
     * saved profile is ignored.
     */
    fun setActiveProfile(id: String?) {
        if (deferred("setActiveProfile", mapOf("id" to id)) { setActiveProfile(id) }) return
        if (id != null && profiles.none { it.id == id }) return
        activeProfileId = id
        persistProfiles()
    }

    val activeProfile: NPIndividualProfile?
        get() = profiles.firstOrNull { it.id == activeProfileId }

    /**
     * Record that [profileId] has moved to [tag] on one helmet (`REQ-FAULTMSG-01` (c)). Persisted before the caller names the
     * tag, so a restart never brings the old tag back for that helmet. False if the profile is gone or the store is locked;
     * the caller then keeps naming the old tag.
     */
    fun recordTagMigration(profileId: String, tag: Long): Boolean {
        if (!loaded) return false
        val profile = profiles.firstOrNull { it.id == profileId } ?: return false
        val state = profile.activeUserTag ?: return false
        if (tag in state.migrated) return true
        val before = profiles
        profiles = profiles.map { if (it.id == profileId) it.copy(activeUserTag = state.copy(migrated = state.migrated + tag)) else it }
        if (persistProfiles()) return true
        profiles = before   // not written: the old tag stays, for this helmet, until it is
        return false
    }

    private fun newTagState(legacy: Boolean): ProfileTagState =
        ProfileTagState(secret = randomBytes(32).joinToString("") { ((it.toInt() and 0xFF) + 0x100).toString(16).substring(1) }, legacy = legacy)

    // MARK: NPPS import / export

    /** [limits] in full, with the helmet serial or individual id it belongs to: the form the store keeps. */
    fun exportLimitsAsNPPS(limits: NPLimitsSet): String = NPPSSerializer().serializeLimits(limits)

    /**
     * [limits] as a file for someone else (SWR-WO-07): the level is kept and the helmet serial and individual id are not
     * written, so the file names no helmet and no person. The recipient attaches it to the tier they open it in. It is also
     * the script the tier editor shows (SWR-WO-07 (f)): saving a script back into a tier attaches it to that tier again.
     */
    fun shareLimitsAsNPPS(limits: NPLimitsSet): String =
        NppsCore.serializeShare(listOf(NPProtocolEntry.Limits(limits).toNppsCoreItem()), randomBytes(32))

    fun importLimitsFromNPPS(text: String): NPLimitsSet {
        val entries = NPPSParser.parse(text)
        return entries.filterIsInstance<NPProtocolEntry.Limits>().firstOrNull()?.limits
            ?: throw NPPSError("No limits block found in script", 0)
    }

    // MARK: Persistence (global tier, NPPS text)

    private fun loadGlobal() {
        val text = kv.getString(GLOBAL_KEY) ?: return
        globalLimits = runCatching { importLimitsFromNPPS(text) }.getOrNull()
    }

    // What is stored is reduced to what a profile has (REQ-SW03-32): a field it does not have (the date of birth an earlier
    // build of another app kept) is not read, a note over the bound is cut to it, and the stored value is written back in
    // that form, so the dropped field does not stay on the device or travel in a migration bundle.
    private fun loadProfiles() {
        val stored = kv.getString(PROFILES_KEY)
        profiles = stored
            ?.let { runCatching { json.decodeFromString(profilesSerializer, it) }.getOrNull() }
            ?.map { it.copy(notes = it.notes.take(ProfileLimits.PROFILE_NOTES_MAX_CHARS)) }
            // A profile stored before the per-helmet tag (REQ-FAULTMSG-01) gets its secret now, marked legacy: a helmet may
            // still know it by the old tag. Written back below, so it is made once.
            ?.map { if (it.activeUserTag == null) it.copy(activeUserTag = newTagState(legacy = true)) else it }
            ?: emptyList()
        if (stored != null && profiles.isNotEmpty()) {
            val current = json.encodeToString(profilesSerializer, profiles)
            if (current != stored) write { kv.putString(PROFILES_KEY, current) }
        }
        // Restore only an id that still names a saved profile.
        activeProfileId = kv.getString(ACTIVE_PROFILE_KEY)?.takeIf { id -> profiles.any { it.id == id } }
    }

    private fun persistProfiles() = write {
        kv.putString(PROFILES_KEY, json.encodeToString(profilesSerializer, profiles))
        activeProfileId?.let { kv.putString(ACTIVE_PROFILE_KEY, it) } ?: kv.remove(ACTIVE_PROFILE_KEY)
    }

    private fun persistGlobal() = write {
        globalLimits?.let { kv.putString(GLOBAL_KEY, exportLimitsAsNPPS(it)) } ?: kv.remove(GLOBAL_KEY)
    }

    // Helmet and individual tiers: one JSON map each, id -> NPPS limits text (the global tier's format).
    // The level and the id are stamped again on load, so a stored block cannot name another tier.
    private fun loadTiers() {
        helmetLimits = readTier(HELMETS_KEY).mapValues { (serial, l) ->
            l.copy(level = NPLimitsSet.LimitLevel.HELMET, helmetId = serial)
        }
        individualLimits = readTier(INDIVIDUALS_KEY)
            .filterKeys { id -> profiles.any { it.id == id } }
            .mapValues { (_, l) -> l.copy(level = NPLimitsSet.LimitLevel.INDIVIDUAL) }
    }

    private fun readTier(key: String): Map<String, NPLimitsSet> {
        val texts = kv.getString(key)
            ?.let { runCatching { json.decodeFromString(tierSerializer, it) }.getOrNull() }
            ?: return emptyMap()
        return texts.mapNotNull { (id, text) -> runCatching { importLimitsFromNPPS(text) }.getOrNull()?.let { id to it } }.toMap()
    }

    private fun persistTiers() = write {
        writeTier(HELMETS_KEY, helmetLimits)
        writeTier(INDIVIDUALS_KEY, individualLimits)
    }

    private fun writeTier(key: String, tier: Map<String, NPLimitsSet>) {
        if (tier.isEmpty()) { kv.remove(key); return }
        kv.putString(key, json.encodeToString(tierSerializer, tier.mapValues { exportLimitsAsNPPS(it.value) }))
    }
}
