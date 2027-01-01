package life.neurone.core.profile

import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.runBlocking
import life.neurone.core.analytics.AnalyticsBackend
import life.neurone.core.analytics.AnalyticsConfig
import life.neurone.core.analytics.AnalyticsErasureQueue
import life.neurone.core.analytics.PostHogAnalyticsBackend
import life.neurone.core.analytics.ResearchAnalyticsGate
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.HeldChanges
import life.neurone.core.common.PresenceInstall
import life.neurone.core.consent.ConsentStore
import life.neurone.core.consent.HeldWithdrawalAlerts
import life.neurone.core.models.ResearchConsentState
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpResponse
import life.neurone.core.net.HttpTransport
import life.neurone.core.protocol.PersistedKeys
import life.neurone.core.research.ResearchSuggestionStore
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * A withdrawal made while the presence gate is locked, on an install that holds several people (`REQ-SW03-47` (g); the user, 2026-12-13).
 * Whose it was cannot be known until someone is present, so the one who unlocks is asked; another person's waits in that person's own state
 * until their profile is opened; its erasure window counts from the request (`REQ-SW03-19` (g)); and the reminder posted when it was held
 * goes only when it is made.
 */
class HeldWithdrawalAttributionTests {
    private val ann = "profile-ann"
    private val bo = "profile-bo"
    private val perPerson = EncryptedKeyValueStore.perPersonKeys()
    private val config = AnalyticsConfig("analytics.example.org", "phc_testtoken")
    private val scope = CoroutineScope(Dispatchers.Unconfined)
    private val url = "https://analytics.example.org"

    /** The profile the app has open once someone is present. */
    private var open = ann

    /** An install whose held-change record exists: it takes a run that writes a sealed value, then a second run. */
    private fun install() = PresenceInstall({ EncryptedKeyValueStore.deviceTierKeys() }) { EncryptedKeyValueStore.uhdrKeys() }.also { install ->
        install.Run().also { it.held().listen(); it.unlock(); it.kv.putString(PersistedKeys.SNOOZE_KEY, "0,0,0,0"); it.lock.lock() }
        install.Run().also { it.held().listen(); it.unlock(); it.lock.lock() }
        check(install.host.getString(HeldChanges.RECORD_KEY) != null)
    }

    private fun PresenceInstall.Run.view() =
        ProfileScopedKeyValueStore(kv, perPerson) { if (lock.isUnlocked) Whose.Profile(open) else Whose.NotKnown }

    private fun PresenceInstall.Run.pinned(id: String) = ProfileScopedKeyValueStore(kv, perPerson) { Whose.Profile(id) }

    /** The analytics host: takes every capture and every erasure request. */
    private class Relay : HttpTransport {
        override suspend fun post(request: HttpRequest) = HttpResponse(200, emptyMap(), ByteArray(0))
    }

    /** The real backend, counting the times it is started. */
    private class Counting(private val real: AnalyticsBackend) : AnalyticsBackend by real {
        var starts = 0
        override fun configure() { starts++; real.configure() }
    }

    /** The host's notifications, as the core asks for them. */
    private class Alerts : HeldWithdrawalAlerts {
        val posted = mutableListOf<Pair<String, Int>>()
        val withdrawn = mutableListOf<String>()
        override fun schedule(id: String, afterDays: Int) { posted += id to afterDays }
        override fun cancel(id: String) { withdrawn += id }
    }

    /** One run's stores, built as the app builds them, on [day]; [people] are the profiles the install holds. */
    private inner class App(run: PresenceInstall.Run, alerts: Alerts, day: String, people: List<String> = listOf(ann, bo)) {
        val view = run.view()
        val backend = Counting(PostHogAnalyticsBackend(view, Relay(), config, scope))
        val queue = AnalyticsErasureQueue(run.kv, Relay(), today = { day }, sealedOpen = { run.lock.isUnlocked }) { url }
        val gate = ResearchAnalyticsGate(view, backend, queue)
        private val record = run.held()
        val consent = ConsentStore(
            view, gate, today = { day }, lock = run.lock, heldChanges = record,
            openProfileId = { open.takeIf { run.lock.isUnlocked } }, profileIds = { people }, stateOf = { run.pinned(it) }, alerts = alerts,
        )

        init { record.listen() }
    }

    /** Ann and Bo have each consented to research and to research analytics, and each has sent events under their own ID. */
    private fun PresenceInstall.consenting() = Run().also { first ->
        first.unlock()
        for (id in listOf(ann, bo)) {
            val person = first.pinned(id)
            ConsentStore(person, ResearchAnalyticsGate(person, PostHogAnalyticsBackend(person, Relay(), config, scope))).apply {
                updateResearchConsent(ResearchConsentState(blanketConsentGranted = true, suggestionPortalOptIn = true))
                grantResearchAnalytics()
            }
            person.putString(PostHogAnalyticsBackend.ID_KEY, "$id-analytics")
            person.putString(ResearchSuggestionStore.TOKEN_KEY, "$id-token")
        }
        first.lock.lock()
    }

    /** A run that starts locked, as every run with the gate on does: someone withdraws before anyone is present, then the app ends. */
    private fun PresenceInstall.withdrawWhileLocked(alerts: Alerts, day: String, people: List<String> = listOf(ann, bo)) {
        App(Run(), alerts, day, people).consent.withdrawBlanketResearchConsent()
    }

    /** Whether [id] still consents and still has the analytics ID they had: read while someone is present. */
    private fun PresenceInstall.Run.untouched(id: String): Boolean {
        val person = pinned(id)
        val consent = ConsentStore(person, ResearchAnalyticsGate(person, PostHogAnalyticsBackend(person, Relay(), config, scope)))
        return consent.researchConsent.blanketConsentGranted && consent.researchAnalyticsGranted &&
            person.getString(PostHogAnalyticsBackend.ID_KEY) == "$id-analytics" && person.getString(ResearchSuggestionStore.TOKEN_KEY) == "$id-token"
    }

    // The one who unlocks is asked whose it was; nothing is made, and analytics starts for no one, until they answer.
    // @verifies REQ-SW03-47#g REQ-SW03-19#g
    @Test fun aWithdrawalMadeWhileLockedWaitsForTheOneWhoUnlocksToSayWhoseItWasAndIsThenMadeForThem() {
        val install = install().apply { consenting() }
        val alerts = Alerts()
        install.withdrawWhileLocked(alerts, "2026-12-01")
        assertEquals(1, alerts.posted.size, "one reminder is posted when the withdrawal is held")
        assertEquals(HeldWithdrawalAlerts.AFTER_DAYS, alerts.posted.single().second)
        assertEquals(23, HeldWithdrawalAlerts.AFTER_DAYS, "a week before the 30 days end")

        val next = install.Run()
        val app = App(next, alerts, "2026-12-05")
        next.unlock()

        assertTrue(app.consent.askWhoseWithdrawals.value, "the one who unlocks is asked whose it was")
        assertTrue(app.consent.researchConsent.blanketConsentGranted, "nothing is made before they answer")
        app.gate.configure()
        assertEquals(0, app.backend.starts, "research analytics starts for no one while a withdrawal waits")
        assertTrue(app.queue.pending.isEmpty())
        assertTrue(alerts.withdrawn.isEmpty())

        app.consent.attributeHeldWithdrawals(ann)

        assertFalse(app.consent.askWhoseWithdrawals.value)
        assertFalse(app.consent.researchConsent.blanketConsentGranted)
        assertNotNull(app.consent.researchConsent.blanketConsentWithdrawnAt, "\"said stop\" is on record, not \"never asked\"")
        assertFalse(app.consent.researchAnalyticsGranted)
        assertNull(app.view.getString(ResearchSuggestionStore.TOKEN_KEY), "the person's portal token is gone")
        assertEquals(listOf("$ann-analytics"), app.queue.pending, "the person's own analytics ID is queued, and only theirs")
        assertEquals("2026-12-01", app.queue.requestedOn("$ann-analytics"), "its erasure window counts from the request, not the unlock")
        assertEquals(alerts.posted.map { it.first }, alerts.withdrawn, "the reminder goes when the withdrawal is made")
        assertEquals(0, app.backend.starts, "the person who withdrew is not started again")
        assertTrue(next.untouched(bo), "another person's consent, ID and token are untouched")
    }

    // Named as another person's, it waits in that person's own state, keeps its reminder, and is made when their profile opens.
    // @verifies REQ-SW03-47#g REQ-SW03-19#g
    @Test fun aWithdrawalSaidToBeAnothersWaitsInTheirOwnStateKeepsItsReminderAndIsMadeWhenTheirProfileOpens() {
        val install = install().apply { consenting() }
        val alerts = Alerts()
        install.withdrawWhileLocked(alerts, "2026-12-01")

        val next = install.Run()
        val app = App(next, alerts, "2026-12-05")
        next.unlock()
        app.consent.attributeHeldWithdrawals(bo)

        assertFalse(app.consent.askWhoseWithdrawals.value)
        assertTrue(app.consent.researchConsent.blanketConsentGranted, "the open person's consent stands")
        assertTrue(app.queue.pending.isEmpty(), "no one's ID is queued yet")
        assertTrue(alerts.withdrawn.isEmpty(), "the reminder stays until the withdrawal is made")
        assertNotNull(next.pinned(bo).getString(ConsentStore.HELD_WITHDRAWALS_KEY), "it waits in Bo's own state")
        assertNull(next.pinned(ann).getString(ConsentStore.HELD_WITHDRAWALS_KEY))
        assertEquals(1, app.backend.starts, "research analytics starts again for the open person, who still consents")

        open = bo
        app.consent.personChanged()

        assertFalse(app.consent.researchConsent.blanketConsentGranted, "made for Bo when their profile is opened")
        assertNotNull(app.consent.researchConsent.blanketConsentWithdrawnAt)
        assertFalse(app.consent.researchAnalyticsGranted)
        assertEquals(listOf("$bo-analytics"), app.queue.pending, "Bo's own analytics ID is queued")
        assertEquals("2026-12-01", app.queue.requestedOn("$bo-analytics"), "its window still counts from the request")
        assertEquals(alerts.posted.map { it.first }, alerts.withdrawn, "the reminder goes when the withdrawal is made")
        assertNull(next.pinned(bo).getString(ConsentStore.HELD_WITHDRAWALS_KEY), "made once, then gone")
        assertTrue(next.untouched(ann), "Ann's consent, ID and token are untouched")
    }

    // "Not sure" leaves it waiting, with analytics stopped for everyone and the reminder posted, and the next unlock asks again.
    // @verifies REQ-SW03-47#g
    @Test fun notSureLeavesTheWithdrawalWaitingWithAnalyticsStoppedForEveryoneAndTheNextUnlockAsksAgain() {
        val install = install().apply { consenting() }
        val alerts = Alerts()
        install.withdrawWhileLocked(alerts, "2026-12-01")

        val next = install.Run()
        val app = App(next, alerts, "2026-12-05")
        next.unlock()
        app.consent.askLaterAboutHeldWithdrawals()

        assertFalse(app.consent.askWhoseWithdrawals.value)
        app.gate.configure()
        assertEquals(0, app.backend.starts, "analytics stays stopped for everyone")
        assertTrue(app.consent.researchConsent.blanketConsentGranted, "nothing is made")
        assertTrue(alerts.withdrawn.isEmpty(), "the reminder stays")

        next.lock.lock()
        next.unlock()
        assertTrue(app.consent.askWhoseWithdrawals.value, "the next unlock asks again")
        app.consent.attributeHeldWithdrawals(ann)
        assertFalse(app.consent.researchConsent.blanketConsentGranted)
        assertEquals(listOf("$ann-analytics"), app.queue.pending)
        assertEquals("2026-12-01", app.queue.requestedOn("$ann-analytics"))
        assertEquals(alerts.posted.map { it.first }, alerts.withdrawn)
        assertTrue(next.untouched(bo))
    }

    // Another profile opened while the question is asked leaves it asked; answered then for the person now open, it is made for them.
    // @verifies REQ-SW03-47#g
    @Test fun openingAnotherProfileWhileTheQuestionIsAskedLeavesItAskedAndAnAnswerForThatPersonMakesItForThem() {
        val install = install().apply { consenting() }
        val alerts = Alerts()
        install.withdrawWhileLocked(alerts, "2026-12-01")

        val next = install.Run()
        val app = App(next, alerts, "2026-12-05")
        next.unlock()
        open = bo
        app.consent.personChanged()

        assertTrue(app.consent.askWhoseWithdrawals.value, "the question stays until it is answered")
        assertTrue(app.consent.researchConsent.blanketConsentGranted, "nothing is made for Bo before the answer")
        app.consent.attributeHeldWithdrawals(bo)
        assertFalse(app.consent.researchConsent.blanketConsentGranted, "made for Bo, who is open")
        assertEquals(listOf("$bo-analytics"), app.queue.pending)
        assertEquals(alerts.posted.map { it.first }, alerts.withdrawn)
        assertTrue(next.untouched(ann))
    }

    // On an install of one person no one is asked: the withdrawal is made at the unlock, keeps its day, and its reminder goes.
    // @verifies REQ-SW03-19#g
    @Test fun onAnInstallOfOnePersonAWithdrawalHeldWhileLockedIsMadeAtTheUnlockWithTheDayItWasAskedFor() {
        val install = install().apply { consenting() }
        val alerts = Alerts()
        install.withdrawWhileLocked(alerts, "2026-12-01", people = listOf(ann))

        val next = install.Run()
        val app = App(next, alerts, "2026-12-05", people = listOf(ann))
        next.unlock()

        assertFalse(app.consent.askWhoseWithdrawals.value, "no one is asked")
        assertFalse(app.consent.researchConsent.blanketConsentGranted)
        assertEquals(listOf("$ann-analytics"), app.queue.pending)
        assertEquals("2026-12-01", app.queue.requestedOn("$ann-analytics"), "its erasure window counts from the request")
        assertEquals(alerts.posted.map { it.first }, alerts.withdrawn, "the reminder goes when the withdrawal is made")
    }

    // The day an erasure was asked for is sealed, apart from the list a locked app reads, and never written while locked, where a write
    // would replace the sealed days at the unlock (`REQ-PRES-01` (d)).
    // @verifies REQ-SW03-19#g
    @Test fun theErasureQueueKeepsEachRequestDaySealedAndWritesNoneWhileLocked() {
        val install = install()
        val run = install.Run()
        val queue = AnalyticsErasureQueue(run.kv, Relay(), today = { "2026-12-09" }, sealedOpen = { run.lock.isUnlocked }) { url }
        val first = "erase-test-id-0001"
        val second = "erase-test-id-0002"
        val third = "erase-test-id-0003"

        queue.enqueue(first, "2026-12-01")
        assertEquals(listOf(first), queue.pending, "an ID is queued while locked, as an erase then needs")
        assertNull(queue.requestedOn(first))

        run.unlock()
        assertNull(queue.requestedOn(first), "a day not written while locked is not made up at the unlock")
        queue.enqueue(second, "2026-12-03")
        queue.enqueue(second, "2026-12-05")
        assertEquals("2026-12-03", queue.requestedOn(second), "an earlier request day stands")
        queue.enqueue(third)
        assertEquals("2026-12-09", queue.requestedOn(third), "with no day given, the request is today")
        assertEquals(listOf(first, second, third), queue.pending)
        assertFalse(install.host.getString(AnalyticsErasureQueue.DAYS_KEY).orEmpty().contains("2026-12-03"), "the days are sealed")

        runBlocking { queue.drain() }
        assertTrue(queue.pending.isEmpty())
        assertNull(run.kv.getString(AnalyticsErasureQueue.DAYS_KEY), "an ID the relay took takes its day with it")
    }
}
