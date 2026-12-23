package life.neurone.core.profile

import kotlinx.serialization.json.JsonElement
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.JsonPrimitive
import life.neurone.core.analytics.AnalyticsBackend
import life.neurone.core.analytics.PostHogAnalyticsBackend
import life.neurone.core.analytics.ResearchAnalyticsGate
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.consent.ConsentStore
import life.neurone.core.protocol.PersistedKeys

/**
 * The upgrade that introduces profiles (`NP-SW-001` `REQ-SW03-47` (f); the user, 2026-12-09, `OI-PRIV-59` Q3 A). Before it, each
 * per-person key held one value for the whole install; after it, a map by profile id ([ProfileScopedKeyValueStore]). Each value from
 * before is no one's, so:
 *  - **every withdrawal in the shared consent record is applied to every profile**, because a withdrawal must never turn into "never
 *    asked" (`CLAUDE.md` §6.0): the core's withdrawal record of it ([ConsentStore.exportWithdrawals], the same record a migration
 *    carries, `SWR-MG-04`) is applied to each profile's own consent, and the mark of research analytics turned off goes to each as well.
 *    A profile made after the upgrade receives them too, before its first consent decision ([giveWithdrawals]): on an install that held
 *    no profile when it upgraded, the person who withdrew has only a profile made since;
 *  - **the grants, the treatment consent, the biometric release and the age declaration are attributed to no profile**, so each profile
 *    is asked afresh: they are kept apart, shown to no profile and applied to no one, as is every other value from before profiles
 *    (the rest of the consent record, the onboarding answers, the portal token and suggestions);
 *  - **the history goes to the profile if the install has exactly one**, and is otherwise kept apart, shown to no profile, until the
 *    person who unlocks the install assigns it or deletes it (`SessionHistoryStore.adoptKeptApart`, `SessionHistoryStore.deleteKeptApart`);
 *  - **the analytics ID is erased, not kept**: the events sent under it were sent under a grant that is now no one's, and an ID kept apart
 *    could never be asked about again, so it goes to [onAnalyticsIdOfNoOne] (the erasure queue, `REQ-SW03-19`) and is removed.
 *
 * It runs whenever the per-person values can be read (at launch with no gate, at each unlock with one, and after a restore that may
 * have brought values from before profiles), before the per-person stores read them, and changes nothing once every value is in the
 * per-person form and every profile has had the withdrawals. A run cut short is safe to run again: a value already converted is not
 * touched, the withdrawals are read from the shared record wherever it now is, and a profile that has them holds a consent record and
 * is not given them again.
 */
class ProfileUpgrade(
    /** The install's store, unscoped: the one [ProfileScopedKeyValueStore] reads through. */
    private val base: KeyValueStore,
    private val perPerson: Set<String>,
    /** Where the shared analytics ID goes to be erased from the vendor (`REQ-SW03-19`). */
    private val onAnalyticsIdOfNoOne: (String) -> Unit = {},
) {
    private val view = ProfileScopedKeyValueStore(base, perPerson) { Whose.Nobody }

    /**
     * Convert every value from before profiles, then give the shared withdrawals to every profile that has not had them. True when
     * anything changed. Call only while the values can be read (no gate, or unlocked): a value read as absent while locked is not
     * "no value".
     */
    fun run(): Boolean {
        val converted = convert()
        val given = giveWithdrawals()
        return converted || given
    }

    /**
     * Give the shared consent record's withdrawals, and its mark of research analytics turned off, to each profile that has made no
     * consent decision yet: one that holds no research consent record of its own. Applying them writes that record, so a profile is
     * given them once, before anything it decides; a profile's later grant is never switched off by them. Call before the open
     * person's consent store reads, as at an unlock and when another profile is opened. True when any profile was given them.
     */
    fun giveWithdrawals(): Boolean {
        val shared = shared(CONSENT_RECORD_KEYS)
        val withdrawals = shared.exportWithdrawals()
        val analyticsWithdrawn = sharedText(ConsentStore.RESEARCH_ANALYTICS_WITHDRAWN_KEY)
        if (!withdrawsAnything(withdrawals) && analyticsWithdrawn == null) return false
        val decided = view.profilesHolding(ConsentStore.RESEARCH_KEY)
        val undecided = OpenProfile.profileIds(base).filter { it !in decided }
        for (id in undecided) {
            val person = view.pinnedTo(id)
            // A profile with no record holds no grant, so no withdrawal can switch one off: nothing here reaches analytics or the portal.
            ConsentStore(person, ResearchAnalyticsGate(InMemoryKeyValueStore(), NoAnalytics)).applyWithdrawals(withdrawals)
            if (analyticsWithdrawn != null && person.getString(ConsentStore.RESEARCH_ANALYTICS_WITHDRAWN_KEY) == null) {
                person.putString(ConsentStore.RESEARCH_ANALYTICS_WITHDRAWN_KEY, analyticsWithdrawn)
            }
        }
        return undecided.isNotEmpty()
    }

    /** Put every value from before profiles in the per-person form, as the class says. True when any was. */
    private fun convert(): Boolean {
        val before = perPerson.mapNotNull { key -> valueFromBeforeProfiles(key)?.let { key to it } }.toMap()
        if (before.isEmpty()) return false
        val profiles = OpenProfile.profileIds(base)
        for ((key, value) in before) {
            when (key) {
                PostHogAnalyticsBackend.ID_KEY -> {
                    (value as? JsonPrimitive)?.content?.takeIf { it.isNotEmpty() }?.let(onAnalyticsIdOfNoOne)
                    base.remove(key)
                }
                in HISTORY_KEYS ->
                    base.putString(key, PerPersonValue.encode(if (profiles.size == 1) Slots(mapOf(profiles.single() to value), null) else Slots(emptyMap(), value)))
                else -> base.putString(key, PerPersonValue.encode(Slots(emptyMap(), value)))
            }
        }
        return true
    }

    /**
     * [key]'s value from before profiles, or null when it holds none or is already in the per-person form. A host store that keeps a
     * flag or a count as its own type (an unsealed run) answers no text for it, so a set flag and a non-zero count are read as such.
     */
    private fun valueFromBeforeProfiles(key: String): JsonElement? {
        rawText(key)?.let { return if (PerPersonValue.parse(it) != null) null else JsonPrimitive(it) }
        if (runCatching { base.getBoolean(key, false) }.getOrDefault(false)) return JsonPrimitive(true)
        return runCatching { base.getInt(key, 0) }.getOrDefault(0).takeIf { it != 0 }?.let { JsonPrimitive(it) }
    }

    /** The shared consent record, wherever it is now: as it was, or kept apart. Read on a copy, so nothing is written. */
    private fun shared(keys: Set<String>): ConsentStore {
        val copy = InMemoryKeyValueStore()
        keys.forEach { key -> sharedText(key)?.let { copy.putString(key, it) } }
        return ConsentStore(copy, ResearchAnalyticsGate(InMemoryKeyValueStore(), NoAnalytics))
    }

    private fun sharedText(key: String): String? {
        val raw = rawText(key) ?: return null
        val slots = PerPersonValue.parse(raw) ?: return raw
        return (slots.apart as? JsonPrimitive)?.content
    }

    /** Whether a withdrawal record ([ConsentStore.exportWithdrawals]) withdraws anything: a time, or an entry in a list by id. */
    private fun withdrawsAnything(record: JsonObject): Boolean =
        record.values.any { it is JsonPrimitive && it.isString || it is JsonObject && it.isNotEmpty() }

    private fun rawText(key: String): String? = try { base.getString(key) } catch (e: ClassCastException) { null }

    /** The scratch stores' analytics: the upgrade sends nothing and has no ID to forget. */
    private object NoAnalytics : AnalyticsBackend {
        override fun configure() = Unit
        override fun reset() = Unit
        override fun track(event: String, properties: Map<String, String>) = Unit
    }

    companion object {
        /** The history and what goes with it (`REQ-SW03-33`, `REQ-SW03-35`): to the only profile, or kept apart. */
        val HISTORY_KEYS: Set<String> = setOf(
            PersistedKeys.SESSION_HISTORY_KEY, PersistedKeys.SESSION_HISTORY_RETENTION_KEY, PersistedKeys.SESSION_HISTORY_QUARANTINE_KEY,
        )

        /** The records the withdrawals are read from: the research consent, the study withdrawals and the participations. */
        val CONSENT_RECORD_KEYS: Set<String> = setOf(
            ConsentStore.RESEARCH_KEY, ConsentStore.STUDY_WITHDRAWALS_KEY, PersistedKeys.PARTICIPATION_KEY,
            ConsentStore.RESEARCH_ANALYTICS_WITHDRAWN_KEY,
        )
    }
}
