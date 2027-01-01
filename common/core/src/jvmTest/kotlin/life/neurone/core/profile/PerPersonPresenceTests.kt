package life.neurone.core.profile

import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.datetime.LocalDate
import life.neurone.core.analytics.AnalyticsBackend
import life.neurone.core.analytics.AnalyticsConfig
import life.neurone.core.analytics.AnalyticsErasureQueue
import life.neurone.core.analytics.PostHogAnalyticsBackend
import life.neurone.core.analytics.ResearchAnalyticsGate
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.HeldChanges
import life.neurone.core.common.PresenceInstall
import life.neurone.core.consent.ConsentStore
import life.neurone.core.models.ResearchConsentState
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpResponse
import life.neurone.core.net.HttpTransport
import life.neurone.core.protocol.PersistedKeys
import life.neurone.core.research.ResearchSuggestionStore
import life.neurone.core.session.CompletedSessionSummary
import life.neurone.core.session.SessionHistoryStore
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * Each person's state under the presence gate (`REQ-SW03-47` (a), `REQ-PRES-01` (d), `REQ-PRES-12` (a)). While the gate is locked, whose
 * profile is open is not known, so a change to one person's state, a removal included, cannot be made on their entry: it is held, and made at
 * the unlock on the profile that opens, never on another's. What needs no person (stopping analytics) acts at once.
 */
class PerPersonPresenceTests {
    private val ann = "profile-ann"
    private val bo = "profile-bo"
    private val perPerson = EncryptedKeyValueStore.perPersonKeys()

    /**
     * An install whose held-change record exists. The record is made at the first unlock at which the gated key exists, and the key is
     * made with the first sealed value, so it takes a run that writes one and a second run.
     */
    private fun install() = PresenceInstall({ EncryptedKeyValueStore.deviceTierKeys() }) { EncryptedKeyValueStore.uhdrKeys() }.also { install ->
        install.Run().also { it.held().listen(); it.unlock(); it.kv.putString(PersistedKeys.SNOOZE_KEY, "0,0,0,0"); it.lock.lock() }
        install.Run().also { it.held().listen(); it.unlock(); it.lock.lock() }
        check(install.host.getString(HeldChanges.RECORD_KEY) != null)
    }

    /** A cold start, locked, with its record listening once its stores are built. */
    private fun PresenceInstall.Run.record(): HeldChanges = held()

    /** The app's view: the open profile is [ann] once the person is present, and not known while locked. */
    private fun PresenceInstall.Run.view() = ProfileScopedKeyValueStore(kv, perPerson) { if (lock.isUnlocked) Whose.Profile(ann) else Whose.NotKnown }

    private fun PresenceInstall.Run.pinned(id: String) = ProfileScopedKeyValueStore(kv, perPerson) { Whose.Profile(id) }

    /** The analytics host: answers every capture and every erasure request. */
    private class Relay : HttpTransport {
        val erasures = mutableListOf<String>()
        override suspend fun post(request: HttpRequest): HttpResponse {
            if (!request.url.endsWith("/capture/")) erasures += request.body.decodeToString()
            return HttpResponse(200, emptyMap(), ByteArray(0))
        }
    }

    /** The real backend, counting its teardowns. */
    private class Counting(private val real: AnalyticsBackend) : AnalyticsBackend by real {
        var resets = 0
        override fun reset() { resets++; real.reset() }
    }

    private val config = AnalyticsConfig("analytics.example.org", "phc_testtoken")
    private val scope = CoroutineScope(Dispatchers.Unconfined)

    private fun summary(day: Int) = CompletedSessionSummary(
        protocolName = "Alpha", completedAt = LocalDate(2026, 12, day), durationSeconds = 600,
        averageCoherenceScore = null, rmssdMilliseconds = null, impedancePassCount = 8,
    )

    // A person saying stop while locked: the capture stops at once, and the rest is held and made, after a restart too, on their own state.
    // @verifies REQ-SW03-47#a REQ-PRES-01#d REQ-SW03-19#g
    @Test fun aBlanketWithdrawalMadeWhileLockedStopsAnalyticsAtOnceAndReachesThePersonWhoOpensAndNoOneElse() {
        val install = install()
        install.Run().also { first ->
            first.unlock()
            for (id in listOf(ann, bo)) {
                val person = first.pinned(id)
                ConsentStore(person, ResearchAnalyticsGate(person, Counting(PostHogAnalyticsBackend(person, Relay(), config, scope))))
                    .apply {
                        updateResearchConsent(ResearchConsentState(blanketConsentGranted = true, suggestionPortalOptIn = true))
                        grantResearchAnalytics()
                    }
                person.putString(PostHogAnalyticsBackend.ID_KEY, "$id-analytics")
                person.putString(ResearchSuggestionStore.TOKEN_KEY, "$id-token")
            }
            first.lock.lock()
        }

        // A run that starts locked, as every run with the gate on does: the person withdraws before anyone is present.
        install.Run().also { locked ->
            val view = locked.view()
            val relay = Relay()
            val backend = Counting(PostHogAnalyticsBackend(view, relay, config, scope))
            val queue = AnalyticsErasureQueue(locked.kv, relay) { "https://analytics.example.org" }
            val record = locked.record()
            val consent = ConsentStore(view, ResearchAnalyticsGate(view, backend, queue), lock = locked.lock, heldChanges = record)
            record.listen()

            consent.withdrawBlanketResearchConsent()

            assertEquals(1, backend.resets, "the capture stops at once, before anyone is present")
            assertTrue(queue.pending.isEmpty(), "whose analytics ID it is is not known while locked, so no one's is queued yet")
            // The process ends here, before the unlock: what was held must survive it.
        }

        val next = install.Run()
        val view = next.view()
        val queue = AnalyticsErasureQueue(next.kv, Relay()) { "https://analytics.example.org" }
        val record = next.record()
        val consent = ConsentStore(
            view, ResearchAnalyticsGate(view, PostHogAnalyticsBackend(view, Relay(), config, scope), queue),
            lock = next.lock, heldChanges = record,
        )
        record.listen()
        next.unlock()

        assertFalse(consent.researchConsent.blanketConsentGranted)
        assertNotNull(consent.researchConsent.blanketConsentWithdrawnAt, "\"said stop\" is on record, not \"never asked\"")
        assertFalse(consent.researchAnalyticsGranted)
        assertNotNull(consent.researchAnalyticsWithdrawnAt, "the analytics withdrawal is on record too")
        assertNull(view.getString(ResearchSuggestionStore.TOKEN_KEY), "the person's portal token is gone")
        assertNull(view.getString(PostHogAnalyticsBackend.ID_KEY))
        assertEquals(listOf("$ann-analytics"), queue.pending, "the person's own analytics ID is queued for erasure, and only theirs")

        val other = next.pinned(bo)
        assertEquals("$bo-analytics", other.getString(PostHogAnalyticsBackend.ID_KEY), "another person's analytics ID is untouched")
        assertEquals("$bo-token", other.getString(ResearchSuggestionStore.TOKEN_KEY))
        assertTrue(other.getBoolean(PersistedKeys.RESEARCH_ANALYTICS_KEY), "another person's analytics stays as they chose")
        assertTrue(ConsentStore(other, ResearchAnalyticsGate(other, Counting(PostHogAnalyticsBackend(other, Relay(), config, scope))))
            .researchConsent.blanketConsentGranted, "one person's withdrawal withdraws no one else")
    }

    // A history cleared while locked is the history of the person who opens at the unlock; what finished after the clear is kept.
    // @verifies REQ-SW03-47#a REQ-PRES-12#a
    @Test fun aHistoryClearedWhileLockedIsClearedForThePersonWhoOpensAndKeepsWhatFinishedAfterIt() {
        val install = install()
        install.Run().also { first ->
            first.unlock()
            SessionHistoryStore(first.pinned(ann)).record(summary(1))
            SessionHistoryStore(first.pinned(bo)).record(summary(2))
            first.lock.lock()
        }

        install.Run().also { locked ->
            val record = locked.record()
            val history = SessionHistoryStore(locked.view(), lock = locked.lock, heldChanges = record, hasPerson = { locked.lock.isUnlocked })
            record.listen()
            history.clearHistory()
            history.record(summary(3))
            // The process ends before the unlock.
        }

        val next = install.Run()
        val record = next.record()
        val history = SessionHistoryStore(next.view(), lock = next.lock, heldChanges = record, hasPerson = { next.lock.isUnlocked })
        record.listen()
        next.unlock()

        assertEquals(listOf("2026-12-03"), history.records.map { it.sessionDay }, "cleared, then the session that finished after it")
        assertEquals(
            listOf("2026-12-02"), SessionHistoryStore(next.pinned(bo)).records.map { it.sessionDay },
            "another person's history is untouched",
        )
    }
}
