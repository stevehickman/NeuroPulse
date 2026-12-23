package life.neurone.core.consent

import life.neurone.core.analytics.AnalyticsBackend
import life.neurone.core.analytics.ResearchAnalyticsGate
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.PresenceInstall
import life.neurone.core.models.ClinicianConsentGrant
import life.neurone.core.models.ClinicianUseCaseTier
import life.neurone.core.models.HRVData
import life.neurone.core.models.HubSessionState
import life.neurone.core.models.PacerPhase
import life.neurone.core.models.RampPhase
import life.neurone.core.models.SessionProgress
import life.neurone.core.models.SessionState
import life.neurone.core.models.SessionStatus
import life.neurone.core.models.UHDRElement
import java.time.LocalDate
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * The in-room clinician live view (`docs/reference/consent-engine.md` §6.5, `REQ-CONSENT-29`): what a grant lets the view show
 * of a live update, that it shows nothing once the grant ends, and the person's record of each view.
 */
class ClinicianLiveViewTests {

    private object NoAnalytics : AnalyticsBackend {
        override fun configure() {}
        override fun reset() {}
        override fun track(event: String, properties: Map<String, String>) {}
    }

    private val today = LocalDate.now().toString()

    private fun store(kv: KeyValueStore = InMemoryKeyValueStore()) = ConsentStore(kv, ResearchAnalyticsGate(kv, NoAnalytics))

    private fun allUseCasesOf(tier: ClinicianUseCaseTier): List<String> =
        ConsentEngine.useCasesAvailableFor(tier).map { it.id }.sorted()

    /** A grant as the form makes it, in force from yesterday for 30 days, with "include my earlier sessions" answered [prior]. */
    private fun grant(
        tier: ClinicianUseCaseTier,
        id: String = "grant-1",
        useCaseIds: List<String> = allUseCasesOf(tier),
        prior: Boolean = true,
    ): ClinicianConsentGrant {
        val from = LocalDate.now().minusDays(1).toString()
        return ClinicianConsentGrant(
            id = id,
            clinicianName = "Dr. Test",
            clinicianOrganization = "Test Clinic",
            tier = tier,
            grantedAtDay = from,
            expiresAtDay = LocalDate.now().plusDays(30).toString(),
            accessScopes = listOf(ConsentEngine.initialAccessScope(useCaseIds.toSet(), tier, from, includesPriorData = prior)),
            useCaseIds = useCaseIds,
        )
    }

    private val session = SessionState(
        epoch = 1234,
        protocolId = 7,
        status = SessionStatus.RUNNING,
        hrv = HRVData(coherenceScore = 4.5f, rmssdMilliseconds = 42),
        pacerPhase = PacerPhase.EXHALE,
        pacerElapsedPercent = 60,
        impedancePassFlags = 0xFF,
        consumableSessionCounts = listOf(0, 0, 0, 0),
    )

    private val progress = SessionProgress(
        state = HubSessionState.entries.first(),
        activePart = 0,
        activeModalityMask = 1,
        elapsedMs = 60_000,
        remainingMs = 540_000,
        totalMs = 600_000,
        rampPhase = RampPhase.entries.first(),
        rampPercent = 100,
        rampRemainingMs = 0,
    )

    /** Each value of [frame] is shown exactly when [grant] reaches its element today, and is then the value the link gave. */
    private fun assertShowsOnlyGranted(frame: ClinicianLiveView.Frame, grant: ClinicianConsentGrant) {
        val elements = grant.elementsVisibleForDataRecordedOn(today, today)
        fun check(value: ClinicianLiveView.LiveValue, shown: Any?, actual: Any?) =
            assertEquals(if (value.element in elements) actual else null, shown, "$value under ${grant.tier}")
        check(ClinicianLiveView.LiveValue.SESSION_STATUS, frame.status, session.status)
        check(ClinicianLiveView.LiveValue.PROTOCOL, frame.protocolId, session.protocolId)
        check(ClinicianLiveView.LiveValue.ELAPSED, frame.elapsedMs, progress.elapsedMs)
        check(ClinicianLiveView.LiveValue.ELAPSED, frame.remainingMs, progress.remainingMs)
        check(ClinicianLiveView.LiveValue.HRV_COHERENCE, frame.hrvCoherence, session.hrv?.coherenceScore)
        check(ClinicianLiveView.LiveValue.HRV_RMSSD, frame.hrvRmssdMs, session.hrv?.rmssdMilliseconds)
        check(ClinicianLiveView.LiveValue.PACER, frame.pacerPhase, session.pacerPhase)
        check(ClinicianLiveView.LiveValue.PACER, frame.pacerElapsedPercent, session.pacerElapsedPercent)
        check(ClinicianLiveView.LiveValue.ELECTRODE_CONTACT, frame.electrodeContactFlags, session.impedancePassFlags)
    }

    // @verifies REQ-CONSENT-29#b
    @Test
    fun theViewShowsOnlyTheValuesWhoseElementTheGrantReaches_atEveryTier() {
        for (tier in ClinicianUseCaseTier.entries) {
            val g = grant(tier)
            val frame = ClinicianLiveView.frame(session, progress, g, today)
            if (ClinicianLiveView.visibleValues(g, today).isEmpty()) {
                assertNull(frame, "$tier reaches no live value, so the view shows nothing")
            } else {
                assertShowsOnlyGranted(assertNotNull(frame), g)
            }
        }
        // The lowest tier never sees HRV or electrode contact, which only higher tiers' elements carry.
        val monitor = assertNotNull(ClinicianLiveView.frame(session, progress, grant(ClinicianUseCaseTier.MONITOR), today))
        assertNull(monitor.hrvCoherence)
        assertNull(monitor.hrvRmssdMs)
        assertNull(monitor.pacerPhase)
        assertNull(monitor.electrodeContactFlags)
    }

    // A value with no exact element sits under the most restrictive one it could belong to (§6.5 table; OI-PRIV-95).
    // @verifies REQ-CONSENT-29#b
    @Test
    fun valuesWithNoExactElementSitUnderTheMostRestrictiveCandidate() {
        assertEquals(UHDRElement.HRV_TIME_SERIES, ClinicianLiveView.LiveValue.PACER.element)
        assertEquals(UHDRElement.EEG_WAVEFORMS, ClinicianLiveView.LiveValue.ELECTRODE_CONTACT.element)
        assertTrue(
            UHDRElement.HRV_TIME_SERIES.minimumTier.ordinal >= UHDRElement.PROTOCOL_PARAMETERS.minimumTier.ordinal,
            "the pacer is not placed under a lower tier than the protocol it might be said to belong to",
        )
    }

    // A grant that reaches only earlier sessions (no scope from today) shows nothing live: live data is recorded today.
    // @verifies REQ-CONSENT-29#b
    @Test
    fun aGrantWhoseScopeStartsLaterShowsNothingLive() {
        val g = grant(ClinicianUseCaseTier.FULL_CLINICAL).let {
            it.copy(accessScopes = it.accessScopes!!.map { s -> s.copy(effectiveFromDay = LocalDate.now().plusDays(1).toString(), includesPriorData = false) })
        }
        assertNull(ClinicianLiveView.frame(session, progress, g, today))
        assertNull(ClinicianLiveView.frame(session, progress, null, today), "no grant, no view")
    }

    // @verifies REQ-CONSENT-29#c
    @Test
    fun revokingOrLapsingTheGrantBlanksTheViewFromTheNextUpdate() {
        val consent = store()
        assertTrue(consent.grantClinicianAccess(grant(ClinicianUseCaseTier.FULL_CLINICAL)))
        fun live() = ClinicianLiveView.frame(session, progress, consent.clinicianGrants.firstOrNull { it.id == "grant-1" }, today)
        assertNotNull(live(), "the view shows values while the grant is in force")

        consent.revokeClinicianAccess("grant-1")
        assertNull(live(), "the next update after a revocation shows nothing")

        val lapsed = grant(ClinicianUseCaseTier.FULL_CLINICAL).copy(expiresAtDay = LocalDate.now().minusDays(1).toString())
        assertNull(ClinicianLiveView.frame(session, progress, lapsed, today), "a lapsed grant shows nothing")
    }

    // The lock closing (the person no longer present) leaves the store holding no grant, so the view shows nothing.
    // @verifies REQ-CONSENT-29#c
    @Test
    fun theLockClosingBlanksTheView() {
        val install = PresenceInstall { setOf(ConsentStore.GRANTS_KEY, ConsentStore.CLINICIAN_VIEWS_KEY) }
        val run = install.Run()
        run.unlock()
        val consent = ConsentStore(run.kv, ResearchAnalyticsGate(run.kv, NoAnalytics), lock = run.lock)
        assertTrue(consent.grantClinicianAccess(grant(ClinicianUseCaseTier.FULL_CLINICAL)))
        fun live() = ClinicianLiveView.frame(session, progress, consent.clinicianGrants.firstOrNull { it.id == "grant-1" }, today)
        assertNotNull(live())

        run.lock.lock()
        assertNull(live())
    }

    // @verifies REQ-CONSENT-29#d
    @Test
    fun eachViewIsRecordedWithItsGrantElementsStartAndEnd_andTheRecordIsKept() {
        val kv = InMemoryKeyValueStore()
        val consent = store(kv)
        val g = grant(ClinicianUseCaseTier.FULL_CLINICAL)
        assertTrue(consent.grantClinicianAccess(g))

        val id = assertNotNull(consent.startClinicianView("grant-1", today, now = "2026-12-07T10:00:00Z"))
        val open = consent.clinicianViews.single()
        assertEquals("grant-1", open.grantId)
        assertEquals(ClinicianLiveView.visibleValues(g, today).map { it.element }.toSet(), open.elements)
        assertEquals("2026-12-07T10:00:00Z", open.startedAt)
        assertNull(open.endedAt)

        consent.endClinicianView(id, "2026-12-07T10:20:00Z")
        consent.endClinicianView(id, "2026-12-07T11:00:00Z")
        assertEquals("2026-12-07T10:20:00Z", consent.clinicianViews.single().endedAt, "the first end stands")

        // The record outlives the grant, and a later start of the app reads it back.
        consent.revokeClinicianAccess("grant-1")
        assertEquals(consent.clinicianViews, store(kv).clinicianViews)
        assertEquals(1, store(kv).clinicianViews.size)
    }

    // @verifies REQ-CONSENT-29#d
    @Test
    fun noViewOpensOrIsRecordedUnderAGrantThatShowsNothing() {
        val consent = store()
        assertNull(consent.startClinicianView("no-such-grant"))
        assertTrue(consent.grantClinicianAccess(grant(ClinicianUseCaseTier.FULL_CLINICAL)))
        consent.revokeClinicianAccess("grant-1")
        assertNull(consent.startClinicianView("grant-1"))
        assertTrue(consent.clinicianViews.isEmpty())
    }

    // A view the lock ended is recorded as ending when it did: the end is held with its time and written at the unlock.
    // @verifies REQ-CONSENT-29#d
    @Test
    fun aViewEndedWhileLockedIsRecordedAtTheUnlockWithTheTimeItEnded() {
        val install = PresenceInstall { setOf(ConsentStore.GRANTS_KEY, ConsentStore.CLINICIAN_VIEWS_KEY) }
        val run = install.Run()
        run.unlock()
        val consent = ConsentStore(run.kv, ResearchAnalyticsGate(run.kv, NoAnalytics), lock = run.lock)
        assertTrue(consent.grantClinicianAccess(grant(ClinicianUseCaseTier.FULL_CLINICAL)))
        val id = assertNotNull(consent.startClinicianView("grant-1", today, now = "2026-12-07T10:00:00Z"))

        run.lock.lock()
        assertNull(consent.startClinicianView("grant-1"), "no view opens while the person is not present")
        consent.endClinicianView(id, "2026-12-07T10:05:00Z")
        assertTrue(consent.clinicianViews.isEmpty(), "nothing is shown while locked")

        run.unlock()
        assertEquals("2026-12-07T10:05:00Z", consent.clinicianViews.single().endedAt)
    }
}
