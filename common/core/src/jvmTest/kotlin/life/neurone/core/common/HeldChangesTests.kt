package life.neurone.core.common

import kotlinx.datetime.LocalDate
import life.neurone.core.analytics.AnalyticsBackend
import life.neurone.core.analytics.ResearchAnalyticsGate
import life.neurone.core.consent.ConsentStore
import life.neurone.core.models.ResearchCategory
import life.neurone.core.models.ResearchConsentState
import life.neurone.core.models.StudyDescriptor
import life.neurone.core.models.StudyDescriptorVerification
import life.neurone.core.models.StudyDescriptorVerifier
import life.neurone.core.models.UHDRElement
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
 * The held-change record (`REQ-PRES-12` (a), (b); `OI-PRIV-62` (5)): a change made while the presence gate is locked survives the end
 * of the process, and the record shows neither whether anything is held nor how much. Each [PresenceInstall.Run] is a cold start over
 * the same host store and keys; a run that is dropped without unlocking is a process the system ended.
 */
class HeldChangesTests {
    private object Quiet : AnalyticsBackend {
        override fun configure() {}
        override fun reset() {}
        override fun track(event: String, properties: Map<String, String>) {}
    }

    private val sealed = setOf(
        ConsentStore.GRANTS_KEY, ConsentStore.RESEARCH_KEY, ConsentStore.EXPANSIONS_KEY, ConsentStore.INVITATIONS_KEY,
        ConsentStore.STUDY_WITHDRAWALS_KEY, ConsentStore.QUARANTINE_KEY, PersistedKeys.PARTICIPATION_KEY,
        PersistedKeys.SESSION_HISTORY_KEY, PersistedKeys.SESSION_HISTORY_RETENTION_KEY, PersistedKeys.SESSION_HISTORY_QUARANTINE_KEY,
        HeldChanges.CURSOR_KEY,
    )

    private val verifier = StudyDescriptorVerifier { StudyDescriptorVerification.Verified("sha256:abc") }

    /** One cold start: its stores, built in the order the app builds them, and the record listening after them. */
    private inner class Start(install: PresenceInstall, wire: Boolean = true) {
        val run = install.Run()
        val held = run.held()
        val consent = ConsentStore(run.kv, ResearchAnalyticsGate(run.kv, Quiet), descriptorVerifier = verifier, lock = run.lock, heldChanges = held.takeIf { wire })
        val history = SessionHistoryStore(run.kv, lock = run.lock, heldChanges = held.takeIf { wire })
        init { held.listen() }
    }

    private fun install() = PresenceInstall(deviceTier = { setOf(HeldChanges.CURSOR_KEY) }) { sealed }

    private fun descriptor() = StudyDescriptor(
        studyId = "study-1",
        studyTitle = "Test Study",
        researchCategories = listOf(ResearchCategory.SLEEP),
        requestedElements = setOf(UHDRElement.SESSION_TIMESTAMPS, UHDRElement.NEUROFEEDBACK_SCORES),
        kAnonymity = 10,
        dateRoundingDays = 7,
        issuedOnDay = java.time.LocalDate.now().toString(),
        expiresOnDay = java.time.LocalDate.now().plusDays(30).toString(),
        signature = "sig",
    )

    /** An install whose first unlock made the record, and whose person joined a study under a sleep-category consent. */
    private fun installInStudy(): PresenceInstall = install().also { install ->
        val s = Start(install)
        s.run.unlock()
        s.consent.updateResearchConsent(
            ResearchConsentState(
                contactConsentGranted = true, contactMethod = "person@example.org",
                categoryConsents = ResearchCategory.entries.associateWith { it == ResearchCategory.SLEEP },
            ),
        )
        s.consent.ingestStudyDescriptor(descriptor())
        s.consent.acceptInvitation("study-1")
        check(s.consent.studyParticipations.single().isActive)
        s.run.lock.lock()
        // The record is made at the first unlock at which the gated key exists. On a device that is the first gated unlock, which seals
        // the earlier values under that key (REQ-PRES-07); this install had none, so its key was made by the writes above.
        Start(install).run.unlock()
        check(install.host.getString(HeldChanges.RECORD_KEY) != null)
    }

    private fun session(name: String) = CompletedSessionSummary(
        protocolName = name, completedAt = LocalDate(2026, 12, 3), durationSeconds = 1200,
        averageCoherenceScore = 6.5f, rmssdMilliseconds = 42, impedancePassCount = 8,
    )

    // The defect: a withdrawal made locked was held in memory only, and the system ending the app before the unlock lost it.
    // @verifies REQ-PRES-12#a
    @Test fun a_withdrawal_made_while_locked_survives_the_process_ending_before_the_unlock() {
        val install = installInStudy()
        Start(install).consent.withdrawFromStudy("study-1") // locked; this process then ends without an unlock

        val next = Start(install)
        next.run.unlock()
        assertFalse(next.consent.studyParticipations.single().isActive, "the withdrawal reached the sealed state")
        assertTrue("study-1" in next.consent.studyWithdrawals)
    }

    // @verifies REQ-PRES-12#a
    @Test fun a_session_that_finished_locked_joins_the_history_after_a_restart() {
        val install = installInStudy()
        Start(install).history.record(session("Evening alpha")) // locked; this process then ends without an unlock

        val next = Start(install)
        next.run.unlock()
        assertEquals(listOf("Evening alpha"), next.history.records.map { it.protocolName })
        assertEquals(1200.0, next.history.records.single().durationSeconds)
    }

    // @verifies REQ-PRES-12#a
    @Test fun a_replay_that_runs_twice_adds_nothing_twice() {
        val install = installInStudy()
        Start(install).history.record(session("Evening alpha"))
        Start(install).consent.withdrawFromStudy("study-1")

        // The first unlock applies the changes, and its process ends after the stores wrote and before the record was emptied: the
        // record's own writes of that unlock are undone.
        val record = install.host.getString(HeldChanges.RECORD_KEY)!!
        val cursor = install.host.getString(HeldChanges.CURSOR_KEY)!!
        val first = Start(install)
        first.run.unlock()
        assertEquals(1, first.history.records.size)
        val marks = first.consent.studyWithdrawals
        install.host.putString(HeldChanges.RECORD_KEY, record)
        install.host.putString(HeldChanges.CURSOR_KEY, cursor)

        val again = Start(install)
        again.run.unlock()
        assertEquals(1, again.history.records.size, "the session is there once")
        assertEquals(marks, again.consent.studyWithdrawals, "the withdrawal is the same withdrawal")
    }

    // @verifies REQ-PRES-12#a
    @Test fun a_history_cleared_while_locked_does_not_get_back_a_session_held_before_the_clear() {
        val install = installInStudy()
        val locked = Start(install)
        locked.history.record(session("Evening alpha"))
        locked.history.clearHistory() // a removal acts locked (REQ-PRES-01 (b))

        val next = Start(install)
        next.run.unlock()
        assertTrue(next.history.records.isEmpty())
    }

    // @verifies REQ-PRES-12#b
    @Test fun the_record_has_one_size_whether_or_not_anything_is_held_and_is_never_sealed_by_the_tiers() {
        val install = installInStudy()
        val made = install.host.getString(HeldChanges.RECORD_KEY)
        assertNotNull(made, "made at the first unlock and present from then on")
        val size = made.length

        Start(install).consent.withdrawFromStudy("study-1")
        assertEquals(size, install.host.getString(HeldChanges.RECORD_KEY)!!.length, "holding a change does not change its size")

        Start(install).run.unlock()
        assertEquals(size, install.host.getString(HeldChanges.RECORD_KEY)!!.length, "emptied, it is still there and the same size")
        assertFalse(made.startsWith(EncryptedKeyValueStore.PREFIX), "it seals itself; the tiers never seal it")
        assertTrue(install.host.getString(HeldChanges.CURSOR_KEY)!!.startsWith(EncryptedKeyValueStore.PREFIX), "the cursor is sealed under the device key")
    }

    // @verifies REQ-PRES-12#a
    @Test fun once_every_slot_is_taken_a_change_is_kept_in_memory_and_still_applied_at_the_unlock() {
        val install = installInStudy()
        val locked = Start(install)
        repeat(locked.held.slots) { assertTrue(locked.held.hold("other", "noop"), "slot $it") }
        assertFalse(locked.held.hold("other", "noop"), "the record is full")

        locked.consent.withdrawFromStudy("study-1") // goes to memory
        locked.run.unlock()
        assertFalse(locked.consent.studyParticipations.single().isActive)
    }

    // @verifies REQ-PRES-12#a
    @Test fun nothing_is_held_while_unlocked_and_nothing_before_the_record_is_made() {
        val install = install()
        val first = Start(install)
        assertFalse(first.held.hold("consent", "withdrawFromStudy"), "no record before the first unlock: memory only, as before")
        assertNull(install.host.getString(HeldChanges.RECORD_KEY))
        first.run.unlock()
        assertFalse(first.held.hold("consent", "withdrawFromStudy"), "unlocked, a store writes the sealed state itself")
    }
}
