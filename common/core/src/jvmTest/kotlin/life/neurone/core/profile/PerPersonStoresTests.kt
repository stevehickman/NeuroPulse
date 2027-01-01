package life.neurone.core.profile

import kotlinx.datetime.LocalDate
import life.neurone.core.analytics.AnalyticsBackend
import life.neurone.core.analytics.PostHogAnalyticsBackend
import life.neurone.core.analytics.ResearchAnalyticsGate
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.PresenceInstall
import life.neurone.core.common.ProtectedStorage
import life.neurone.core.common.SecretKeyUnavailableException
import life.neurone.core.consent.ConsentStore
import life.neurone.core.consent.TreatmentConsentStore
import life.neurone.core.protocol.NPModalityType
import life.neurone.core.models.ResearchConsentState
import life.neurone.core.protocol.NPLimitsStore
import life.neurone.core.protocol.NPProtocolLibrary
import life.neurone.core.protocol.PersistedKeys
import life.neurone.core.session.CompletedSessionSummary
import life.neurone.core.session.SessionHistoryStore
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFailsWith
import kotlin.test.assertFalse
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * Each person's state on an install is their own (`NP-SW-001` `REQ-SW03-47` (a); the user, 2026-12-09, `OI-PRIV-59`), and with no
 * profile open nothing of anyone's is read or kept ((b)). Run over the per-person view the app's stores read through, and the real stores.
 */
class PerPersonStoresTests {
    private val ann = "6f1d3c2a-0b7e-4d52-9a18-2c4e5f607a81"
    private val bo = "0c9e8d7f-1a2b-4c3d-8e5f-6a7b8c9d0e1f"
    private val keys = EncryptedKeyValueStore.perPersonKeys()

    /** One install's store, and whose profile is open. */
    private inner class Install(val base: life.neurone.core.common.KeyValueStore = InMemoryKeyValueStore()) {
        var whose: Whose = Whose.Profile(ann)
        val view = ProfileScopedKeyValueStore(base, keys) { whose }
    }

    private object Silent : AnalyticsBackend {
        override fun configure() = Unit
        override fun reset() = Unit
        override fun track(event: String, properties: Map<String, String>) = Unit
    }

    private fun summary() = CompletedSessionSummary(
        protocolName = "Alpha", completedAt = LocalDate(2026, 12, 1), durationSeconds = 600,
        averageCoherenceScore = null, rmssdMilliseconds = null, impedancePassCount = 8,
    )

    // @verifies REQ-SW03-47#a
    @Test
    fun theKeysKeptPerPersonAreTheOnesTheRulingListsAndNoInstallKey() {
        for (key in listOf(
            ConsentStore.RESEARCH_KEY, ConsentStore.STUDY_WITHDRAWALS_KEY, TreatmentConsentStore.KEY, NPProtocolLibrary.BIPA_ACCEPTED_KEY,
            PersistedKeys.AGE_CONFIRMED_KEY, PersistedKeys.SESSION_HISTORY_KEY, PostHogAnalyticsBackend.ID_KEY, PersistedKeys.RESEARCH_ANALYTICS_KEY,
        )) assertTrue(key in keys, "$key is a person's")
        for (key in listOf(NPLimitsStore.PROFILES_KEY, NPLimitsStore.ACTIVE_PROFILE_KEY, "ble.last-hub-id", "np.presence.enabled")) {
            assertFalse(key in keys, "$key is the install's")
        }
    }

    // @verifies REQ-SW03-47#a
    @Test
    fun eachPersonReadsAndWritesTheirOwnValueAndNeverAnothers() {
        val i = Install()
        i.view.putBoolean(PersistedKeys.AGE_CONFIRMED_KEY, true)
        i.view.putString(PostHogAnalyticsBackend.ID_KEY, "id-of-ann")
        i.whose = Whose.Profile(bo)
        assertFalse(i.view.getBoolean(PersistedKeys.AGE_CONFIRMED_KEY), "Ann's declaration is not Bo's")
        assertNull(i.view.getString(PostHogAnalyticsBackend.ID_KEY), "Ann's analytics identity is not Bo's")
        i.view.putString(PostHogAnalyticsBackend.ID_KEY, "id-of-bo")
        i.whose = Whose.Profile(ann)
        assertTrue(i.view.getBoolean(PersistedKeys.AGE_CONFIRMED_KEY))
        assertEquals("id-of-ann", i.view.getString(PostHogAnalyticsBackend.ID_KEY))
        assertEquals(setOf("id-of-ann", "id-of-bo"), i.view.everyValue(PostHogAnalyticsBackend.ID_KEY).toSet(), "an erase reaches every person's ID")
        // An install key passes through, whoever is open or not.
        i.view.putString("ble.last-hub-id", "hub-1")
        i.whose = Whose.Nobody
        assertEquals("hub-1", i.view.getString("ble.last-hub-id"))
    }

    // @verifies REQ-SW03-47#a
    @Test
    fun aPersonsValueIsSealedAtRestUnderItsFixedKey() {
        val host = InMemoryKeyValueStore()
        val sealed = ProtectedStorage.open(host, InMemorySecretKeyStore()) { EncryptedKeyValueStore.uhdrKeys() }.store
        val i = Install(sealed)
        i.view.putString(ConsentStore.RESEARCH_KEY, "a person's research consent")
        assertTrue(host.getString(ConsentStore.RESEARCH_KEY)!!.startsWith(EncryptedKeyValueStore.PREFIX), "sealed like the list it is in")
        assertEquals("a person's research consent", i.view.getString(ConsentStore.RESEARCH_KEY))
    }

    // @verifies REQ-SW03-47#a
    @Test
    fun onePersonsBlanketConsentIsNeverAnothersAndOnePersonsWithdrawalWithdrawsNoOneElse() {
        val i = Install()
        val consent = ConsentStore(i.view, ResearchAnalyticsGate(i.view, Silent))
        consent.updateResearchConsent(ResearchConsentState(blanketConsentGranted = true))
        i.whose = Whose.Profile(bo)
        consent.personChanged()
        assertFalse(consent.researchConsent.blanketConsentGranted, "Ann's blanket consent does not admit Bo's data")
        consent.updateResearchConsent(ResearchConsentState(blanketConsentGranted = true))
        consent.withdrawBlanketResearchConsent()
        assertNotNull(consent.researchConsent.blanketConsentWithdrawnAt)
        i.whose = Whose.Profile(ann)
        consent.personChanged()
        assertTrue(consent.researchConsent.blanketConsentGranted, "Bo's withdrawal does not withdraw Ann")
        assertNull(consent.researchConsent.blanketConsentWithdrawnAt)
    }

    // @verifies REQ-SW03-47#a
    @Test
    fun treatmentConsentAndHistoryAreEachPersonsOwn() {
        val i = Install()
        val treatment = TreatmentConsentStore(i.view, today = { "2026-12-12" })
        val history = SessionHistoryStore(i.view, hasPerson = { i.whose is Whose.Profile })
        treatment.record(all = true, modalities = emptySet())
        history.record(summary())
        i.whose = Whose.Profile(bo)
        treatment.personChanged()
        history.personChanged()
        assertFalse(treatment.hasDecided, "Ann's consent to treatment lets Bo run nothing")
        assertTrue(NPModalityType.entries.none { treatment.isConsented(it) })
        assertTrue(history.records.isEmpty(), "Bo does not see Ann's sessions")
        i.whose = Whose.Profile(ann)
        treatment.personChanged()
        history.personChanged()
        assertTrue(treatment.consentedToAll)
        assertEquals(1, history.records.size)
    }

    // @verifies REQ-SW03-47#b
    @Test
    fun withNoProfileOpenTheGatesAreClosedNoTreatmentConsentHoldsAndNoSessionIsRecordedToAnyone() {
        val i = Install()
        i.view.putBoolean(PersistedKeys.RESEARCH_ANALYTICS_KEY, true)
        val consent = ConsentStore(i.view, ResearchAnalyticsGate(i.view, Silent))
        consent.updateResearchConsent(ResearchConsentState(blanketConsentGranted = true))
        val treatment = TreatmentConsentStore(i.view, today = { "2026-12-12" })
        treatment.record(all = true, modalities = emptySet())
        val history = SessionHistoryStore(i.view, hasPerson = { i.whose is Whose.Profile })
        history.record(summary())

        i.whose = Whose.Nobody
        consent.personChanged()
        treatment.personChanged()
        history.personChanged()
        assertFalse(ResearchAnalyticsGate(i.view, Silent).isOpen, "the analytics gate is closed")
        assertFalse(consent.researchConsent.blanketConsentGranted, "the research gate is closed")
        assertTrue(NPModalityType.entries.none { treatment.isConsented(it) }, "no protocol that needs treatment consent runs")
        history.record(summary())
        assertTrue(history.records.isEmpty(), "a session is recorded to no one")
        i.view.putBoolean(PersistedKeys.AGE_CONFIRMED_KEY, true)

        for (person in listOf(ann, bo)) {
            i.whose = Whose.Profile(person)
            assertFalse(i.view.getBoolean(PersistedKeys.AGE_CONFIRMED_KEY), "nothing written with no one open is kept for $person")
        }
        i.whose = Whose.Profile(ann)
        history.personChanged()
        assertEquals(1, history.records.size, "Ann's own history is as it was")
    }

    // @verifies REQ-SW03-47#a
    // @verifies REQ-PRES-12#a
    @Test
    fun whileTheGateIsLockedNothingIsReadAndAWriteIsRefusedSoTheStoreHoldsIt() {
        val i = Install()
        i.view.putString(ConsentStore.RESEARCH_KEY, "Ann's")
        i.whose = Whose.NotKnown
        assertNull(i.view.getString(ConsentStore.RESEARCH_KEY))
        assertFailsWith<SecretKeyUnavailableException> { i.view.putString(ConsentStore.RESEARCH_KEY, "anyone's") }
        assertFailsWith<SecretKeyUnavailableException> { i.view.forgetProfile(ann) }
        i.whose = Whose.Profile(ann)
        assertEquals("Ann's", i.view.getString(ConsentStore.RESEARCH_KEY))
    }

    // @verifies REQ-SW03-47#a
    @Test
    fun removingAProfileForgetsThatPersonsStateAndNoOneElses() {
        val i = Install()
        i.view.putBoolean(PersistedKeys.AGE_CONFIRMED_KEY, true)
        i.whose = Whose.Profile(bo)
        i.view.putBoolean(PersistedKeys.AGE_CONFIRMED_KEY, true)
        i.view.forgetProfile(bo)
        assertFalse(i.view.getBoolean(PersistedKeys.AGE_CONFIRMED_KEY))
        i.whose = Whose.Profile(ann)
        assertTrue(i.view.getBoolean(PersistedKeys.AGE_CONFIRMED_KEY))
        i.view.forgetProfile(ann)
        assertNull(i.base.getString(PersistedKeys.AGE_CONFIRMED_KEY), "a value no one holds is removed whole")
    }

    // @verifies REQ-SW03-47#a
    @Test
    fun theOpenProfileIsTheStoredActiveOneAndIsNotKnownWhileTheGateIsLocked() {
        val install = PresenceInstall(sealedKeys = { EncryptedKeyValueStore.uhdrKeys() })
        val run = install.Run()
        val open = OpenProfile(run.lock) { OpenProfile.persistedActive(run.kv) }
        assertEquals(Whose.NotKnown, open.whose)
        run.unlock()
        assertEquals(Whose.Nobody, open.whose, "an install that holds no profile has none open")
        run.kv.putString(NPLimitsStore.PROFILES_KEY, """[{"id":"$ann","name":"Ann"},{"id":"$bo","name":"Bo"}]""")
        run.kv.putString(NPLimitsStore.ACTIVE_PROFILE_KEY, bo)
        open.reread()
        assertEquals(Whose.Profile(bo), open.whose)
        val seen = mutableListOf<String?>()
        open.onChanged { seen += it }
        open.select(ann)
        open.select(ann)
        open.select(null)
        assertEquals(listOf(ann, null), seen, "told once per change")
        assertEquals(Whose.Nobody, open.whose)
        run.lock.lock()
        assertEquals(Whose.NotKnown, open.whose)
        assertNull(open.idFlow.value)
        run.unlock()
        assertEquals(Whose.Profile(bo), open.whose, "read again at the unlock, from what is stored")
        run.kv.putString(NPLimitsStore.ACTIVE_PROFILE_KEY, "a profile since removed")
        assertNull(OpenProfile.persistedActive(run.kv), "an id that names no saved profile opens no one")
    }

    // @verifies REQ-SW03-47#b
    // @verifies REQ-ONBOARD-01#a
    @Test
    fun anInstallThatHoldsNoProfileIsGivenOneUnnamedAndOpenedAndAnUnreadableListIsNeverWrittenOver() {
        val host = InMemoryKeyValueStore()
        val id = NPLimitsStore.openFirstProfile(host)
        assertNotNull(id)
        assertEquals(id, OpenProfile.persistedActive(host))
        val first = NPLimitsStore(host).profiles.single()
        assertEquals("", first.name, "no name is asked before the age declaration")
        assertEquals(false, first.activeUserTag?.legacy, "a new profile's tag was never a legacy one")
        assertNull(NPLimitsStore.openFirstProfile(host), "an install that holds a profile is given none")
        val unreadable = InMemoryKeyValueStore().apply { putString(NPLimitsStore.PROFILES_KEY, "{not a list") }
        assertNull(NPLimitsStore.openFirstProfile(unreadable))
        assertEquals("{not a list", unreadable.getString(NPLimitsStore.PROFILES_KEY))
    }
}
