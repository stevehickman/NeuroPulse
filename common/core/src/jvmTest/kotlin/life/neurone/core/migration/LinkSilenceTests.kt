package life.neurone.core.migration

import kotlinx.coroutines.ExperimentalCoroutinesApi
import kotlinx.coroutines.awaitCancellation
import kotlinx.coroutines.channels.Channel
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.first
import kotlinx.coroutines.launch
import kotlinx.coroutines.test.TestScope
import kotlinx.coroutines.test.currentTime
import kotlinx.coroutines.test.runTest
import kotlinx.coroutines.withTimeoutOrNull
import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.JsonPrimitive
import kotlinx.serialization.json.boolean
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.data.BundleKeyDerivation
import life.neurone.core.data.BundleSecret
import life.neurone.core.data.BundleSecretResult
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertIs
import kotlin.test.assertNotEquals
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue
import kotlin.time.Duration
import kotlin.time.Duration.Companion.hours
import kotlin.time.Duration.Companion.minutes
import kotlin.time.Duration.Companion.seconds

/**
 * A direct move ends by itself when one of its phones has gone silent (`SWR-MG-10`). A phone that is switched off, or that leaves the Wi-Fi,
 * does not hang up: the other one just hears nothing more. All of it runs on the test's clock, so nothing here waits.
 */
@OptIn(ExperimentalCoroutinesApi::class)
class LinkSilenceTests {
    /** One end of a link inside this process. */
    private class End(private val out: Channel<ByteArray>, private val inbox: Channel<ByteArray>) : Link {
        override suspend fun send(bytes: ByteArray) = out.send(bytes)
        override suspend fun receive(): ByteArray? = inbox.receiveCatching().getOrNull()
        override suspend fun close() { out.close() }
    }

    /** Where the old phone holds its backup, as the app does: in memory. */
    private class Held : ObjectStore {
        private val objects = mutableMapOf<String, ByteArray>()
        override suspend fun get(name: String): ByteArray? = objects[name]
        override suspend fun put(name: String, bytes: ByteArray) { objects[name] = bytes }
        override suspend fun createIfAbsent(name: String, bytes: ByteArray): Boolean = objects.put(name, objects[name] ?: bytes) == null
        override suspend fun delete(name: String) { objects.remove(name) }
        override suspend fun list(prefix: String): List<String> = objects.keys.filter { it.startsWith(prefix) }
        override suspend fun freeSpace(): Long? = null
    }

    /** Two phones in reach of each other. [oldEnd] and [newEnd] are what a test makes of each phone's end of the link. */
    private class InReach(private val oldEnd: (Link) -> Link = { it }, private val newEnd: (Link) -> Link = { it }) : LinkTransport {
        private val arrivals = Channel<Link>(Channel.UNLIMITED)
        override suspend fun accept(): Link = oldEnd(arrivals.receive())
        override suspend fun connect(): Link {
            val there = Channel<ByteArray>(Channel.UNLIMITED)
            val back = Channel<ByteArray>(Channel.UNLIMITED)
            arrivals.send(End(back, there))
            return newEnd(End(there, back))
        }
    }

    /** A phone that says [messages] things and is then heard no more, not even hanging up. */
    private class SilentAfter(private val inner: Link, private val messages: Int) : Link by inner {
        private var said = 0
        override suspend fun send(bytes: ByteArray) { if (said++ < messages) inner.send(bytes) }
        override suspend fun close() {}
    }

    /** A phone that hears nothing either: what it is sent does not arrive, and the sender waits for room to send more. */
    private class Deaf(private val inner: Link) : Link by inner {
        override suspend fun send(bytes: ByteArray) = awaitCancellation()
    }

    /** A link that carries one piece at a time and takes [each] for it. */
    private class Slow(private val inner: Link, private val each: Duration) : Link by inner {
        var pieces = 0
        override suspend fun send(bytes: ByteArray) {
            delay(each)
            pieces++
            inner.send(bytes)
        }
    }

    private val passphrase = "a long enough passphrase"
    private fun secret(): BundleSecret = (BundleKeyDerivation.passphraseSecret(passphrase) as BundleSecretResult.Ok).secret

    private suspend fun backedUp(store: ObjectStore, history: String = "Ann's history"): ObjectStore {
        val params = buildJsonObject {
            put("route", LINK_ROUTE.toJson())
            put("hostItems", JsonArray(emptyList()))
            put("kind", "migrate")
            put("method", "passphrase")
        }
        val old = InMemoryKeyValueStore().apply { putString(HISTORY, history) }
        assertTrue(MigrationFlow.run("backup", params, StandardMigrationHost(), secret(), old, store).ok)
        return store
    }

    private val JsonObject.ok get() = this["ok"]!!.jsonPrimitive.boolean
    private val JsonObject.reason get() = this["reason"]!!.jsonPrimitive.content
    private val JsonObject.confirmed get() = this["confirmed"]!!.jsonPrimitive.boolean

    private suspend fun LinkSendSession.code(): String = (step.first { it is LinkSendState.Waiting } as LinkSendState.Waiting).offer.code

    /** [done]'s answer, and how long it took by the test's clock; fails if it is not there within a day. */
    private suspend fun <T : Any> TestScope.timed(what: String, done: suspend () -> T): Pair<T, Duration> {
        val began = currentTime
        val answer = assertNotNull(withTimeoutOrNull(24.hours) { done() }, "$what never ended")
        return answer to (currentTime - began).let { Duration.parse("${it}ms") }
    }

    private fun TestScope.serving(store: ObjectStore, transport: LinkTransport): LinkSendSession =
        LinkSendSession(store, transport, clock = { currentTime / 1000 }).also { session -> backgroundScope.launch { session.run() } }

    private fun TestScope.receiving(transport: LinkTransport, keys: KeyValueStore = InMemoryKeyValueStore()) =
        LinkReceiveSession(transport, keys, clock = { currentTime / 1000 })

    // ── The new phone waits only for what the old one answers by itself ─────────────────────────────────────────────────

    // What the old phone says, in order: its half of the pairing, that the pairing is done, the bundle, that no claim is there, that the
    // claim is taken, the claim. Then the restore writes what it was sent, and tells the old phone so.
    // @verifies SWR-MG-10
    @Test
    fun aNewPhoneWhoseOldPhoneGoesSilentBeforeTheEndOfTheMoveSaysThatTheLinkWasLost() = runTest {
        for (heard in 0..5) {
            val transport = InReach(oldEnd = { SilentAfter(it, heard) })
            val sending = serving(backedUp(Held()), transport)
            val keys = InMemoryKeyValueStore()
            val (done, took) = timed("a move whose old phone said $heard things") { receiving(transport, keys).run(sending.code()) { secret() } }
            assertEquals("link_failed", done.reason, "after $heard answers")
            assertNull(keys.getString(HISTORY), "nothing was restored")
            assertTrue(took <= 1.minutes, "after $heard answers it took $took")
        }
    }

    // @verifies SWR-MG-08
    // @verifies SWR-MG-10
    @Test
    fun aNewPhoneWhoseOldPhoneGoesSilentAtTheLastMessageHasEverythingAndDoesNotSayItIsConfirmed() = runTest {
        for (heard in 6..7) {
            val transport = InReach(oldEnd = { SilentAfter(it, heard) })
            val sending = serving(backedUp(Held()), transport)
            val keys = InMemoryKeyValueStore()
            val (done, took) = timed("a move whose old phone said $heard things") { receiving(transport, keys).run(sending.code()) { secret() } }
            assertTrue(done.ok, "$done")
            assertEquals(false, done.confirmed, "after $heard answers")
            assertEquals("Ann's history", keys.getString(HISTORY))
            assertTrue(took <= 1.minutes, "it is not waited for once for each try: $took")
        }
    }

    // @verifies SWR-MG-10
    @Test
    fun aNewPhoneEndsTheMoveAlsoWhenTheOldOneTakesInNothingOrCannotBeConnectedTo() = runTest {
        val deaf = InReach(newEnd = { Deaf(it) })
        assertEquals("link_failed", timed("a move to a phone that takes in nothing") { receiving(deaf).run("1234 5678") { null } }.first.reason)

        val noAnswer = object : LinkTransport {
            override suspend fun accept(): Link? = null
            override suspend fun connect(): Link = awaitCancellation()
        }
        val (done, took) = timed("a connection that is not answered") { receiving(noAnswer).run("1234 5678") { null } }
        assertEquals("link_failed", done.reason)
        assertTrue(took <= 1.minutes, "$took")

        val refused = object : LinkTransport by noAnswer {
            override suspend fun connect(): Link = error("connection refused")
        }
        assertEquals("link_failed", receiving(refused).run("1234 5678") { null }.reason)
    }

    // A backup of any size goes in one message, so what counts is that something arrives, not that all of it has.
    // @verifies SWR-MG-10
    @Test
    fun aSlowLinkThatGetsOnIsNotTakenForASilentOne() = runTest {
        val links = mutableListOf<Slow>()
        val transport = InReach(oldEnd = { Slow(it, 20.seconds).also(links::add) }, newEnd = { Slow(it, 20.seconds) })
        val sending = serving(backedUp(Held(), history = "h".repeat(200_000)), transport)
        val keys = InMemoryKeyValueStore()
        val (done, took) = timed("a move over a slow link") { receiving(transport, keys).run(sending.code()) { secret() } }
        assertTrue(done.ok && done.confirmed, "$done")
        assertEquals(200_000, keys.getString(HISTORY)!!.length)
        assertTrue(links.single().pieces > 10, "the bundle went in pieces")
        assertTrue(took > 2.minutes, "the link was slow: $took")
        assertIs<LinkSendState.Sent>(timed("the old phone") { sending.step.first { it is LinkSendState.Sent } }.first)
    }

    // ── The old phone waits for a person ────────────────────────────────────────────────────────────────────────────────

    // @verifies SWR-MG-10
    @Test
    fun anOldPhoneWaitsForMinutesWhileThePersonTypesTheSecretAndNoLongerHoldsTheCodeOut() = runTest {
        val transport = InReach()
        val sending = serving(backedUp(Held()), transport)
        val (done, _) = timed("the move") {
            receiving(transport).run(sending.code()) {
                delay(20.minutes)
                assertIs<LinkSendState.Paired>(sending.step.value, "the code is used, so it is not shown any more")
                secret()
            }
        }
        assertTrue(done.ok && done.confirmed, "$done")
        assertIs<LinkSendState.Sent>(sending.step.first { it !is LinkSendState.Paired })
    }

    // Whoever is on the Wi-Fi can connect to a phone that waits, and say nothing.
    // @verifies SWR-MG-10
    @Test
    fun anOldPhoneThatIsConnectedToAndToldNothingGoesOnWaitingUnderTheSameCode() = runTest {
        val transport = InReach()
        val sending = serving(backedUp(Held()), transport)
        val code = sending.code()
        transport.connect()
        delay(1.minutes)
        val waiting = assertIs<LinkSendState.Waiting>(sending.step.value)
        assertEquals(code, waiting.offer.code)
        assertEquals(3, waiting.offer.triesLeft, "nothing was tried")

        val (done, _) = timed("a move with a phone that does speak") { receiving(transport).run(code) { secret() } }
        assertTrue(done.ok && done.confirmed, "$done")
    }

    // The new phone's messages, in order: its half of the pairing, its proof of the code, what the bundle is, whether it is claimed, the
    // claim, whose the claim is, that it has everything, and whether that arrived.
    // @verifies SWR-MG-10
    @Test
    fun anOldPhoneWhoseNewPhoneGoesSilentBeforeItTakesTheBundleSaysSoAndMakesNoNewCodeByItself() = runTest {
        for (heard in 3..4) {
            val transport = InReach(newEnd = { SilentAfter(it, heard) })
            val sending = serving(backedUp(Held()), transport)
            backgroundScope.launch { receiving(transport).run(sending.code()) { secret() } }
            val (end, took) = timed("an old phone that was told $heard things") {
                sending.step.first { it is LinkSendState.Paired }
                sending.step.first { it !is LinkSendState.Paired }
            }
            assertEquals("link_failed", assertIs<LinkSendState.Spent>(end, "after $heard messages").reason)
            assertTrue(took <= 1.hours, "after $heard messages it took $took")
        }
    }

    // @verifies SWR-MG-08
    // @verifies SWR-MG-10
    @Test
    fun anOldPhoneThatWasNeverToldThatTheNewOneHasEverythingDoesNotSaySo() = runTest {
        for (heard in 5..6) {
            val store = Held()
            // An earlier move's confirmation stays where it was written, and says nothing about this one.
            store.put(MigrationFlow.objectNames()["confirmation"]!!.jsonPrimitive.content, """{"bundleHash":"an earlier one","tag":"00"}""".encodeToByteArray())
            val transport = InReach(newEnd = { SilentAfter(it, heard) })
            val sending = serving(backedUp(store), transport)
            backgroundScope.launch { receiving(transport).run(sending.code()) { secret() } }
            val (end, took) = timed("an old phone that was told $heard things") {
                sending.step.first { it is LinkSendState.Paired }
                sending.step.first { it !is LinkSendState.Paired }
            }
            assertIs<LinkSendState.Unconfirmed>(end, "after $heard messages")
            assertTrue(took <= 1.hours, "after $heard messages it took $took")
        }
    }

    // @verifies SWR-MG-08
    // @verifies SWR-MG-10
    @Test
    fun anOldPhoneThatWasToldThatTheNewOneHasEverythingSaysSoSoonAlsoWhenItHearsNothingMore() = runTest {
        for (heard in 7..8) {
            val transport = InReach(newEnd = { SilentAfter(it, heard) })
            val sending = serving(backedUp(Held()), transport)
            backgroundScope.launch { receiving(transport).run(sending.code()) { secret() } }
            val (end, took) = timed("an old phone that was told $heard things") {
                sending.step.first { it is LinkSendState.Paired }
                sending.step.first { it !is LinkSendState.Paired }
            }
            assertIs<LinkSendState.Sent>(end, "after $heard messages")
            assertTrue(took <= 1.minutes, "after $heard messages it took $took")
        }
    }

    // The person asks for a new code when the phone that had the last one is no longer there, which may have taken the backup by then.
    // @verifies SWR-MG-08
    // @verifies SWR-MG-10
    @Test
    fun aBackupThatAPhoneHasClaimedIsNotOfferedUnderANewCode() = runTest {
        for (heard in 6..8) {
            val transport = InReach(newEnd = { SilentAfter(it, heard) })
            val store = backedUp(Held())
            val sending = serving(store, transport)
            backgroundScope.launch { receiving(transport).run(sending.code()) { secret() } }
            delay(1.seconds)
            val next = LinkSendSession(store, InReach(), clock = { currentTime / 1000 }).run()
            assertEquals(if (heard < 7) LinkSendState.Unconfirmed else LinkSendState.Sent, next, "after $heard messages")
        }
    }

    // A new phone that hangs up ended the move itself, and has told its person why, who starts again.
    // @verifies SWR-MG-10
    @Test
    fun anOldPhoneWhoseNewPhoneHangsUpAfterThePairingMakesAFreshCodeAsBefore() = runTest {
        val transport = InReach()
        val sending = serving(backedUp(Held()), transport)
        val first = sending.code()
        assertEquals("cancelled", receiving(transport).run(first) { null }.reason)
        val next = assertIs<LinkSendState.Waiting>(sending.step.first { it is LinkSendState.Waiting && it.offer.code != first })
        assertNotEquals(first, next.offer.code)
        assertEquals(3, next.offer.triesLeft)
    }

    // The code's life is counted in whole seconds of a clock that can be set back, and a host's wait can end before it.
    // @verifies SWR-MG-10
    @Test
    fun anOldPhoneThatStoppedWaitingSaysThatTheCodeIsNoLongerGoodAndNeverSeemsToWaitOn() = runTest {
        val stopped = object : LinkTransport {
            override suspend fun accept(): Link? = null
            override suspend fun connect(): Link? = null
        }
        assertEquals("code_expired", assertIs<LinkSendState.Spent>(LinkSendSession(Held(), stopped).run()).reason)
    }

    private companion object {
        const val HISTORY = "np.session.history"
    }
}
