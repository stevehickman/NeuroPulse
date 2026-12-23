package life.neurone.core.consent

import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.contentOrNull
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.common.HeldChanges
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.PresenceLock
import life.neurone.core.common.PresenceState
import life.neurone.core.common.SecretKeyUnavailableException
import life.neurone.core.platform.todayIso
import life.neurone.core.protocol.NPModalityType
import kotlinx.serialization.Serializable
import kotlinx.serialization.json.Json

/**
 * The person's consent to be treated, per modality (`NP-SW-001` §6.3.10, `SWR-TC-01` to `SWR-TC-04`; the principal, 2026-12-03).
 *
 * **One consent for treatment, for every modality.** Until counsel says a separate consent is needed for a modality, there is one
 * consent screen, and Invisible Retinal Light Therapy has no consent of its own (the separate IRLT consent of `NP-FW-EMMC-002` §F.1
 * is retired). On it the person either consents in general, which covers every modality, or chooses modality by modality.
 *
 * **What it is not.** It is not research consent ([ConsentStore], `CLAUDE.md` §6.2), and it is not the EEG biometric-data consent
 * (BIPA, ISC-90), which stays separate because it is about collecting brain data, not about being stimulated.
 *
 * **Bound to the wording.** A consent was given to the wording of [WORDING_VERSION]. When the wording changes the version moves, and
 * a consent recorded under another version admits nothing until the person consents again (`SWR-TC-02` (c)).
 *
 * **UHDR-class.** That a person consented, or declined, to a modality says something about the person, so it is the person's
 * (`CLAUDE.md` §5.1). It is kept under the presence lock like every consent here: while locked nothing is held in memory and every
 * modality reads as not consented; a grant is refused while locked; a withdrawal made while locked is held and applied at the unlock,
 * so it cannot be lost. A consent is never moved to a new device by key (the `consent` list of `migration-keys.json`, ruling of issue
 * #569): after a replacement the person consents again.
 */
class TreatmentConsentStore(
    private val store: KeyValueStore,
    private val lock: PresenceLock? = null,
    /** The day a decision is marked with; injectable so a test can fix it. */
    private val today: () -> String = ::todayIso,
    private val json: Json = Json { ignoreUnknownKeys = true },
    /**
     * The held-change record of a gated host (`REQ-PRES-12` (a)), or null. A withdrawal made while locked is written there, so it
     * survives the process ending before the unlock, and is kept in memory only when it cannot be. Each takes modalities out of the
     * consent, so applying it twice changes nothing.
     */
    private val heldChanges: HeldChanges? = null,
) {
    companion object {
        /** This store's name in the held-change record. */
        const val HELD_STORE = "treatmentConsent"

        /** The person's treatment consent, one JSON value ([TreatmentConsent]). */
        const val KEY = "np.consent.treatment"

        /**
         * The version of the consent wording (`NP-IFU-001` IFU-34 to IFU-49, the `TREATMENT_CONSENT_*` locale keys). Raise it in the
         * change that alters what the screen says about any modality; every consent given to the old wording then asks again.
         * 2: IFU-49, the vibrotactile pad, names its vestibular hazard (`RISK-VIBPAD-01`) in place of "no issues recorded yet".
         */
        const val WORDING_VERSION = 2
    }

    /** What the person decided. [modalities] holds `.npps` tokens; [all] covers every modality, those added later included. */
    @Serializable
    data class TreatmentConsent(
        val all: Boolean = false,
        val modalities: Set<String> = emptySet(),
        val wordingVersion: Int = 0,
        val decidedOn: String = "",
    )

    private var current: TreatmentConsent? = null
    private var loaded = false

    /** Withdrawals made while locked, applied in order on the sealed state at the unlock. */
    private val held = mutableListOf<() -> Unit>()

    private val listeners = mutableListOf<() -> Unit>()

    init {
        if (lock == null || lock.isUnlocked) load()
        lock?.onStateChanged { state ->
            if (state == PresenceState.LOCKED) {
                current = null
                loaded = false
            } else {
                load()
                // What was written to the held-change record first: anything in memory was held after the record filled.
                heldChanges?.takeFor(HELD_STORE)?.forEach { c ->
                    when (c.op) {
                        "withdraw" -> c.args["modality"]?.jsonPrimitive?.contentOrNull
                            ?.let { raw -> NPModalityType.entries.firstOrNull { it.rawValue == raw } }?.let { withdraw(it) }
                        "withdrawAll" -> withdrawAll()
                    }
                }
                val ops = held.toList()
                held.clear()
                ops.forEach { it() }
                if (lock?.isUnlocked == true) heldChanges?.done(HELD_STORE)
            }
            notifyChanged()
        }
    }

    /** False while locked: nothing reads as consented then. */
    val isReadable: Boolean get() = loaded

    /** The recorded decision, or null when none was ever made, while locked, or when it was made under another wording version. */
    val consent: TreatmentConsent?
        get() = current?.takeIf { loaded && it.wordingVersion == WORDING_VERSION }

    /** Whether the person has decided under the current wording (consented to something, or to nothing). */
    val hasDecided: Boolean get() = consent != null

    /** Whether the person consented in general, which covers every modality. */
    val consentedToAll: Boolean get() = consent?.all == true

    fun isConsented(modality: NPModalityType): Boolean {
        val c = consent ?: return false
        return c.all || modality.rawValue in c.modalities
    }

    /** The modalities in [modalities] the person has not consented to, in the order given, each once. */
    fun missing(modalities: Collection<NPModalityType>): List<NPModalityType> =
        modalities.distinct().filterNot { isConsented(it) }

    /**
     * Record the person's decision from the consent screen (`SWR-TC-01`): [all] for consent in general, otherwise [modalities] one by
     * one. It replaces the earlier decision whole. Refused while locked (false), because a grant must not be held for later.
     */
    fun record(all: Boolean, modalities: Set<NPModalityType>): Boolean {
        if (!writable()) return false
        current = TreatmentConsent(
            all = all,
            modalities = if (all) emptySet() else modalities.map { it.rawValue }.sorted().toSet(),
            wordingVersion = WORDING_VERSION,
            decidedOn = today(),
        )
        save()
        notifyChanged()
        return true
    }

    /**
     * Withdraw consent to [modality] (`SWR-TC-01` (d)). A general consent becomes consent to every other modality. While locked it
     * is held and applied at the unlock, so a withdrawal is never lost.
     */
    fun withdraw(modality: NPModalityType) {
        if (!loaded) {
            if (heldChanges?.hold(HELD_STORE, "withdraw", buildJsonObject { put("modality", modality.rawValue) }) != true) held += { withdraw(modality) }
            return
        }
        val c = consent ?: return
        val kept = if (c.all) NPModalityType.entries.map { it.rawValue }.toSet() else c.modalities
        current = c.copy(all = false, modalities = (kept - modality.rawValue).sorted().toSet(), decidedOn = today())
        save()
        notifyChanged()
    }

    /** Withdraw every treatment consent. Held while locked, like [withdraw]. */
    fun withdrawAll() {
        if (!loaded) {
            if (heldChanges?.hold(HELD_STORE, "withdrawAll") != true) held += { withdrawAll() }
            return
        }
        val c = consent ?: return
        current = c.copy(all = false, modalities = emptySet(), decidedOn = today())
        save()
        notifyChanged()
    }

    /** Called after every change, including a lock or an unlock, so a screen can read the state again. Returns its remover. */
    fun onChanged(listener: () -> Unit): () -> Unit {
        listeners += listener
        return { listeners -= listener }
    }

    private fun notifyChanged() = listeners.toList().forEach { it() }

    /**
     * Another profile was opened, or none (`REQ-SW03-47` (a), (b)): the newly open person's own decision is read, so one person's consent
     * never lets another's protocol run, and with no profile open nothing reads as consented. Does nothing while locked.
     */
    fun personChanged() {
        if (lock != null && !lock.isUnlocked) return
        current = null
        load()
        notifyChanged()
    }

    private fun writable(): Boolean = loaded && (lock == null || lock.isUnlocked)

    private fun load() {
        current = store.getString(KEY)?.let { text ->
            // An unreadable value admits nothing; it is not repaired or guessed at.
            runCatching { json.decodeFromString(TreatmentConsent.serializer(), text) }.getOrNull()
        }
        loaded = true
    }

    private fun save() {
        if (lock != null && !lock.isUnlocked) return
        val value = current ?: return
        try {
            store.putString(KEY, json.encodeToString(TreatmentConsent.serializer(), value))
        } catch (e: SecretKeyUnavailableException) {
            if (lock == null) throw e
        }
    }
}
