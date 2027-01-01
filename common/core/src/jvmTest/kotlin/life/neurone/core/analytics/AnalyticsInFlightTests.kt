package life.neurone.core.analytics

import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.CompletableDeferred
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.NonCancellable
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.launch
import kotlinx.coroutines.runBlocking
import kotlinx.coroutines.withContext
import kotlinx.serialization.json.Json
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.PresenceInstall
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpResponse
import life.neurone.core.net.HttpTransport
import life.neurone.core.protocol.PersistedKeys
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotEquals

/**
 * What a withdrawal does to the events still on their way to the vendor (`REQ-SW03-19` (i), `OI-ANALYTICS-01` (6)), and to the
 * launch count behind `engagement_tier` (`REQ-SW03-25` (f), `OI-PRIV-05` (g)).
 *
 * The scope is unconfined, so a coroutine runs in the test's own thread until it suspends: the order in [Relay.log] is the
 * order things happened in, with no timing involved.
 */
class AnalyticsInFlightTests {

    private val config = AnalyticsConfig("analytics.example.org", "phc_testtoken")

    /**
     * The analytics host: the capture endpoint and the erasure relay. A capture waits for [release]. One that [stops] ends when
     * it is cancelled, as a transport does that can abort a request; one that does not stands for a request already written,
     * which runs to its answer whatever is cancelled.
     */
    private class Relay(private val stops: Boolean) : HttpTransport {
        val log = mutableListOf<String>()
        val captureIds = mutableListOf<String>()
        val release = CompletableDeferred<Unit>()

        override suspend fun post(request: HttpRequest): HttpResponse? {
            if (!request.url.endsWith("/capture/")) {
                log += "erase asked"
                return HttpResponse(200, emptyMap(), ByteArray(0))
            }
            captureIds += Json.parseToJsonElement(request.body.decodeToString()).jsonObject["distinct_id"]!!.jsonPrimitive.content
            log += "capture sent"
            if (stops) {
                try {
                    release.await()
                } catch (e: CancellationException) {
                    log += "capture cancelled"
                    throw e
                }
            } else {
                withContext(NonCancellable) {
                    release.await()
                    log += "capture answered"
                }
            }
            return HttpResponse(200, emptyMap(), ByteArray(0))
        }
    }

    private class Install(relay: Relay) {
        val scope = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined)
        val store = InMemoryKeyValueStore().also { it.putBoolean(PersistedKeys.RESEARCH_ANALYTICS_KEY, true) }
        val queue = AnalyticsErasureQueue(store, relay) { "https://analytics.example.org" }
        val backend = PostHogAnalyticsBackend(store, relay, AnalyticsConfig("analytics.example.org", "phc_testtoken"), scope)
        val gate = ResearchAnalyticsGate(store, backend, queue, scope).also { it.configure() }

        /** An event the gate has already passed, on its way out. The backend is called directly: the allowlist is `REQ-SW03-07`'s. */
        fun sendOne() = backend.track("app_opened", emptyMap())
    }

    // @verifies REQ-SW03-19#i
    @Test fun aCaptureInFlightAtAWithdrawalIsCancelledAndTheRelayIsAskedOnlyAfterItEnded() {
        val relay = Relay(stops = true)
        val install = Install(relay)
        install.sendOne()
        assertEquals(listOf("capture sent"), relay.log, "the capture is waiting on the network")

        install.gate.reset()

        assertEquals(listOf("capture sent", "capture cancelled", "erase asked"), relay.log)
        assertEquals(emptyList(), install.queue.pending, "the relay answered 200 for the ID, after the capture had ended")
    }

    // A request already written cannot be taken back, so cancelling is not enough: the relay waits until it has its answer.
    // @verifies REQ-SW03-19#i
    @Test fun aCaptureThatCannotBeStoppedHoldsTheRelayUntilItHasEnded() {
        val relay = Relay(stops = false)
        val install = Install(relay)
        install.sendOne()
        val id = relay.captureIds.single()

        install.gate.reset()

        assertEquals(listOf("capture sent"), relay.log, "the relay is not asked while the capture is still in flight")
        assertEquals(listOf(id), install.queue.pending, "but the ID is already queued, so a capture that hangs cannot lose it")

        relay.release.complete(Unit)

        assertEquals(listOf("capture sent", "capture answered", "erase asked"), relay.log)
        assertEquals(emptyList(), install.queue.pending)
    }

    // @verifies REQ-SW03-19#i
    @Test fun anEraseAsksTheRelayOnlyAfterTheCapturesInFlightHaveEnded() = runBlocking {
        val relay = Relay(stops = false)
        val install = Install(relay)
        install.sendOne()
        val notTaken = CompletableDeferred<Int>()
        install.scope.launch { notTaken.complete(install.gate.resetForErase()) }

        assertEquals(listOf("capture sent"), relay.log)
        assertFalse(notTaken.isCompleted, "the erase waits for the capture before it asks the relay")

        relay.release.complete(Unit)

        assertEquals(0, notTaken.await(), "the relay took the ID")
        assertEquals(listOf("capture sent", "capture answered", "erase asked"), relay.log)
    }

    // Cancelling the captures must not stop the backend for good: a person who consents again is sending under it.
    // @verifies REQ-SW03-19#i
    @Test fun aCaptureAfterALaterConsentIsSentUnderANewId() {
        val relay = Relay(stops = true)
        val install = Install(relay)
        install.sendOne()
        install.gate.reset()

        install.gate.configure()
        install.sendOne()

        assertEquals(listOf("capture sent", "capture cancelled", "erase asked", "capture sent"), relay.log)
        assertEquals(2, relay.captureIds.size)
        assertNotEquals(relay.captureIds[0], relay.captureIds[1], "the later events are not joined to the withdrawn ID")
    }

    // OI-PRIV-05 (g): kept, the count would give the next ID the tier the old one had earned.
    // @verifies REQ-SW03-25#f
    @Test fun aWithdrawalClearsTheLaunchCountWithTheId() {
        val relay = Relay(stops = true)
        val install = Install(relay)
        repeat(60) { EngagementTier.incrementLaunchCount(install.store) }
        install.sendOne()
        assertEquals(EngagementTier.ESTABLISHED, EngagementTier.current(install.store))

        install.gate.reset()

        assertEquals(0, install.store.getInt(EngagementTier.LAUNCH_COUNT_KEY))
        assertEquals(EngagementTier.NEW, EngagementTier.current(install.store), "a person who consents again starts as new")
    }

    // The clear does not depend on whether the vendor held anything: a count is cleared when no event was ever sent.
    // @verifies REQ-SW03-25#f
    @Test fun theLaunchCountIsClearedWhenNoEventWasEverSentAndByAnEraseToo() = runBlocking {
        for (erase in listOf(false, true)) {
            val install = Install(Relay(stops = true))
            repeat(60) { EngagementTier.incrementLaunchCount(install.store) }
            if (erase) install.gate.resetForErase() else install.gate.reset()
            assertEquals(0, install.store.getInt(EngagementTier.LAUNCH_COUNT_KEY), if (erase) "erase" else "withdrawal")
        }
    }

    // The count is sealed (`REQ-PRES-01` (d)). A withdrawal while the presence gate is locked removes it at once (a removal acts
    // at once, `REQ-PRES-01` (b)); the launch counted at the unlock then starts from zero, not from the sealed count.
    // @verifies REQ-SW03-25#f
    @Test fun aWithdrawalWhileLockedClearsTheSealedCountAndTheLaunchIsCountedFromZero() {
        val install = PresenceInstall { setOf(EngagementTier.LAUNCH_COUNT_KEY) }
        install.Run().also { first ->
            first.unlock()
            first.kv.putInt(EngagementTier.LAUNCH_COUNT_KEY, 60)
            first.lock.lock()
        }
        val run = install.Run()
        EngagementTier.incrementLaunchCount(run.kv, run.lock) // at launch: locked, so counted at the unlock

        ResearchAnalyticsGate(run.kv, PostHogAnalyticsBackend(run.kv, Relay(stops = true), config, CoroutineScope(Dispatchers.Unconfined))).reset()
        run.unlock()

        assertEquals(1, run.kv.getInt(EngagementTier.LAUNCH_COUNT_KEY), "this launch, and none of the 60 counted before the withdrawal")
    }
}
