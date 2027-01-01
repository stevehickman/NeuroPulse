package life.neurone.core.profile

import kotlinx.datetime.LocalDate
import life.neurone.core.analytics.AnalyticsBackend
import life.neurone.core.analytics.PostHogAnalyticsBackend
import life.neurone.core.analytics.ResearchAnalyticsGate
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.consent.ConsentStore
import life.neurone.core.consent.TreatmentConsentStore
import life.neurone.core.models.ResearchCategory
import life.neurone.core.models.ResearchConsentState
import life.neurone.core.protocol.NPLimitsStore
import life.neurone.core.protocol.NPProtocolLibrary
import life.neurone.core.protocol.PersistedKeys
import life.neurone.core.session.CompletedSessionSummary
import life.neurone.core.session.SessionHistoryStore
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * The upgrade that introduces profiles (`NP-SW-001` `REQ-SW03-47` (f); the user, 2026-12-09, `OI-PRIV-59` Q3 A): nothing recorded who
 * gave the consents or ran the sessions, so every withdrawal goes to every profile, no grant goes to any, and the history goes to the
 * only profile or is kept apart until assigned or deleted.
 */
class ProfileUpgradeTests {
    private val ann = "6f1d3c2a-0b7e-4d52-9a18-2c4e5f607a81"
    private val bo = "0c9e8d7f-1a2b-4c3d-8e5f-6a7b8c9d0e1f"
    private val keys = EncryptedKeyValueStore.perPersonKeys()

    private object Silent : AnalyticsBackend {
        override fun configure() = Unit
        override fun reset() = Unit
        override fun track(event: String, properties: Map<String, String>) = Unit
    }

    private fun gate() = ResearchAnalyticsGate(InMemoryKeyValueStore(), Silent)

    /** An install from before profiles that held [profiles] (the limits profiles existed before their state was kept per person). */
    private fun installWith(vararg profiles: String) = InMemoryKeyValueStore().apply {
        putString(NPLimitsStore.PROFILES_KEY, profiles.joinToString(",", "[", "]") { """{"id":"$it","name":"$it"}""" })
    }

    private fun personOf(base: KeyValueStore, id: String) = ProfileScopedKeyValueStore(base, keys) { Whose.Profile(id) }

    private fun summary() = CompletedSessionSummary(
        protocolName = "Alpha", completedAt = LocalDate(2026, 11, 2), durationSeconds = 600,
        averageCoherenceScore = null, rmssdMilliseconds = null, impedancePassCount = 8,
    )

    /** The one shared consent record of an install from before profiles: L2 sleep and L3 given, and then L3 withdrawn. */
    private fun sharedRecordWithAWithdrawal(base: KeyValueStore): String {
        val shared = ConsentStore(base, gate())
        shared.updateResearchConsent(
            ResearchConsentState(blanketConsentGranted = true).let { it.copy(categoryConsents = it.categoryConsents + (ResearchCategory.SLEEP to true)) },
        )
        shared.withdrawBlanketResearchConsent()
        return shared.researchConsent.blanketConsentWithdrawnAt!!
    }

    // @verifies REQ-SW03-47#f
    @Test
    fun everyWithdrawalReachesEveryProfileAndNoGrantReachesAny() {
        val base = installWith(ann, bo)
        val withdrawnAt = sharedRecordWithAWithdrawal(base)
        assertTrue(ProfileUpgrade(base, keys).run())
        for (id in listOf(ann, bo)) {
            val consent = ConsentStore(personOf(base, id), gate())
            assertEquals(withdrawnAt, consent.researchConsent.blanketConsentWithdrawnAt, "$id: a withdrawal never turns into never asked")
            assertFalse(consent.researchConsent.blanketConsentGranted)
            assertTrue(consent.researchConsent.categoryConsents[ResearchCategory.SLEEP] != true, "$id: a grant from before profiles is no one's")
        }
        assertNotNull(ProfileScopedKeyValueStore(base, keys) { Whose.Nobody }.keptApart(ConsentStore.RESEARCH_KEY), "the shared record is kept apart")
        assertFalse(ProfileUpgrade(base, keys).run(), "a second run changes nothing")
    }

    // @verifies REQ-SW03-47#f
    @Test
    fun theTreatmentConsentReleaseAndAgeDeclarationAreAttributedToNoProfile() {
        val base = installWith(ann)
        TreatmentConsentStore(base, today = { "2026-11-02" }).record(all = true, modalities = emptySet())
        // A host that keeps a flag as its own type, as an unsealed run did.
        base.putBoolean(PersistedKeys.AGE_CONFIRMED_KEY, true)
        base.putBoolean(NPProtocolLibrary.BIPA_ACCEPTED_KEY, true)
        ProfileUpgrade(base, keys).run()
        val person = personOf(base, ann)
        assertFalse(TreatmentConsentStore(person).hasDecided, "the only profile is asked afresh for treatment consent")
        assertFalse(person.getBoolean(PersistedKeys.AGE_CONFIRMED_KEY), "and for the age declaration")
        assertFalse(person.getBoolean(NPProtocolLibrary.BIPA_ACCEPTED_KEY), "and for the release")
        assertEquals("true", person.keptApart(PersistedKeys.AGE_CONFIRMED_KEY), "kept apart, shown to no profile")
    }

    // @verifies REQ-SW03-47#f
    @Test
    fun theHistoryGoesToTheOnlyProfile() {
        val base = installWith(ann)
        SessionHistoryStore(base).record(summary())
        ProfileUpgrade(base, keys).run()
        assertEquals(1, SessionHistoryStore(personOf(base, ann)).records.size)
        assertNull(personOf(base, ann).keptApart(PersistedKeys.SESSION_HISTORY_KEY))
    }

    // @verifies REQ-SW03-47#f
    @Test
    fun withMoreThanOneProfileTheHistoryIsKeptApartUntilThePersonWhoUnlocksAssignsIt() {
        val base = installWith(ann, bo)
        SessionHistoryStore(base).record(summary())
        ProfileUpgrade(base, keys).run()
        var whose: Whose = Whose.Profile(bo)
        val view = ProfileScopedKeyValueStore(base, keys) { whose }
        val history = SessionHistoryStore(view, hasPerson = { whose is Whose.Profile })
        assertTrue(history.records.isEmpty(), "shown to no profile")
        assertTrue(history.hasKeptApart())
        assertEquals(1, history.keptApartCount())
        whose = Whose.Profile(ann)
        history.personChanged()
        assertTrue(history.records.isEmpty())
        assertTrue(history.adoptKeptApart())
        assertEquals(1, history.records.size, "assigned to the profile that is open")
        assertFalse(history.hasKeptApart())
        whose = Whose.Profile(bo)
        history.personChanged()
        assertTrue(history.records.isEmpty(), "and to no one else")
    }

    // @verifies REQ-SW03-47#f
    @Test
    fun theHistoryKeptApartCanBeDeletedAndEveryProfilesOwnStays() {
        val base = installWith(ann, bo)
        SessionHistoryStore(base).record(summary())
        ProfileUpgrade(base, keys).run()
        val view = personOf(base, ann)
        val history = SessionHistoryStore(view)
        history.record(summary())
        assertTrue(history.deleteKeptApart())
        assertFalse(history.hasKeptApart())
        assertEquals(1, SessionHistoryStore(personOf(base, ann)).records.size, "Ann's own session stays")
    }

    // @verifies REQ-SW03-47#f
    @Test
    fun theAnalyticsIdFromBeforeProfilesIsQueuedForErasureAndKeptByNoOne() {
        val base = installWith(ann, bo)
        base.putString(PostHogAnalyticsBackend.ID_KEY, "id-before-profiles")
        val erased = mutableListOf<String>()
        ProfileUpgrade(base, keys) { erased += it }.run()
        assertEquals(listOf("id-before-profiles"), erased)
        assertNull(base.getString(PostHogAnalyticsBackend.ID_KEY))
        assertNull(personOf(base, ann).getString(PostHogAnalyticsBackend.ID_KEY))
    }

    // @verifies REQ-SW03-47#f
    @Test
    fun aProfileMadeAfterTheUpgradeIsGivenTheWithdrawalsBeforeItsFirstDecisionAndOnlyThen() {
        val base = InMemoryKeyValueStore()
        val withdrawnAt = sharedRecordWithAWithdrawal(base)
        val upgrade = ProfileUpgrade(base, keys)
        upgrade.run()
        val first = NPLimitsStore.openFirstProfile(base)!!
        assertTrue(upgrade.giveWithdrawals())
        val mine = ConsentStore(personOf(base, first), gate())
        assertEquals(withdrawnAt, mine.researchConsent.blanketConsentWithdrawnAt, "said stop stays said stop on the install's first profile")
        // The person decides afresh, after: a later grant is never switched off by the withdrawals from before profiles.
        mine.updateResearchConsent(mine.researchConsent.copy(blanketConsentGranted = true))
        assertFalse(upgrade.giveWithdrawals(), "given once")
        assertFalse(upgrade.run())
        assertTrue(ConsentStore(personOf(base, first), gate()).researchConsent.blanketConsentGranted)
    }
}
