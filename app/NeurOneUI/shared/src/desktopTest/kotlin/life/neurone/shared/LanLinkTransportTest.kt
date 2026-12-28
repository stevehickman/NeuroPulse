package life.neurone.shared

import kotlinx.coroutines.CoroutineDispatcher
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Runnable
import kotlinx.coroutines.async
import kotlinx.coroutines.awaitCancellation
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import kotlinx.coroutines.runBlocking
import life.neurone.core.migration.Link
import life.neurone.core.migration.LinkLimits
import life.neurone.core.migration.LinkTransport
import life.neurone.shared.migration.LinkReceiveModel
import life.neurone.shared.migration.LinkReceiveStep
import life.neurone.shared.migration.LanLinkTransport
import kotlinx.coroutines.flow.first
import kotlinx.coroutines.withTimeout
import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.data.BundleKeyDerivation
import life.neurone.core.data.BundleSecretResult
import life.neurone.core.migration.LINK_ROUTE
import life.neurone.core.migration.LinkReceiveSession
import life.neurone.core.migration.LinkSendSession
import life.neurone.core.migration.LinkSendState
import life.neurone.core.migration.MemoryObjectStore
import life.neurone.core.migration.MigrationFlow
import life.neurone.core.migration.StandardMigrationHost
import life.neurone.core.migration.toJson
import java.net.DatagramPacket
import java.net.DatagramSocket
import java.net.InetAddress
import java.net.Socket
import java.util.concurrent.LinkedBlockingQueue
import java.util.concurrent.TimeUnit
import kotlin.coroutines.CoroutineContext
import kotlin.test.assertIs
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue
import kotlin.time.Duration.Companion.seconds

// Real sockets on the loopback address: the broadcast address is the network's to route and a sandbox may not, so the
// looking phone is pointed at 127.0.0.1 and a private discovery port, which exercises everything but the broadcast itself.
class LanLinkTransportTest {
    private val port = 48123

    private suspend fun readAll(link: Link, count: Int): ByteArray {
        var out = ByteArray(0)
        while (out.size < count) out += link.receive() ?: break
        return out
    }

    // @verifies SWR-MG-10
    @Test
    fun twoPhonesFindEachOtherAndCarryBytesBothWaysUntilOneHangsUp() = runBlocking {
        val waiting = LanLinkTransport(listOf("127.0.0.1"), port, lookSeconds = 10)
        val looking = LanLinkTransport(listOf("127.0.0.1"), port, lookSeconds = 10)
        val accepted = async(Dispatchers.Default) { waiting.accept() }
        delay(500)
        val client = assertNotNull(looking.connect(), "the looking phone found the waiting one")
        val server = assertNotNull(accepted.await())
        client.send(byteArrayOf(1, 2, 3))
        assertContentEquals(byteArrayOf(1, 2, 3), readAll(server, 3))
        val big = ByteArray(300_000) { (it * 31).toByte() }
        server.send(big)
        assertContentEquals(big, readAll(client, big.size))
        client.close()
        assertNull(server.receive(), "a hung-up link reads as closed")
        server.close()
    }

    // @verifies SWR-MG-10
    @Test
    fun aPhoneThatFindsNobodyGivesUpWithNoLink() = runBlocking {
        val looking = LanLinkTransport(listOf("127.0.0.1"), port + 1, lookSeconds = 1)
        assertNull(looking.connect())
    }

    /** Runs a phone's work a step at a time, when it is told to. */
    private class ByTheStep : CoroutineDispatcher() {
        private val steps = LinkedBlockingQueue<Runnable>()
        override fun dispatch(context: CoroutineContext, block: Runnable) { steps.put(block) }

        /** The next step, if there is one [within] so many milliseconds. False if there was none. */
        fun step(within: Long = 0): Boolean = steps.poll(within, TimeUnit.MILLISECONDS)?.run() != null
    }

    // The code runs out, or the person goes back, in the moment in which the other phone gets through. That one must not be left to wait on
    // a connection that nobody reads.
    // @verifies SWR-MG-10
    @Test
    fun aPhoneThatConnectsJustAsTheWaitIsEndedIsHungUpOn() {
        val phone = ByTheStep()
        val waiting = CoroutineScope(phone).async { LanLinkTransport(listOf("127.0.0.1"), port + 6).accept() }
        while (phone.step(within = 500)) Unit // Until it waits.

        DatagramSocket().use { probe ->
            probe.soTimeout = 10_000
            val ask = MigrationFlow.linkDiscovery()["probe"]!!.jsonPrimitive.content.encodeToByteArray()
            probe.send(DatagramPacket(ask, ask.size, InetAddress.getLoopbackAddress(), port + 6))
            while (phone.step(within = 500)) Unit
            val answer = DatagramPacket(ByteArray(100), 100).also(probe::receive)
            val answered = String(answer.data, 0, answer.length).substringAfterLast(' ').toInt()
            Socket(InetAddress.getLoopbackAddress(), answered).use { other ->
                assertTrue(phone.step(within = 10_000), "it hears that the other phone is there")
                assertFalse(waiting.isCompleted, "and has not come away with the link yet")
                waiting.cancel()
                while (phone.step(within = 500)) Unit
                assertTrue(waiting.isCancelled)

                other.soTimeout = 10_000
                assertEquals(-1, other.getInputStream().read(), "the connection is closed")
            }
        }
    }

    // @verifies SWR-MG-10
    @Test
    fun theDiscoveryValuesAreTheCores() {
        val d = life.neurone.core.migration.MigrationFlow.linkDiscovery()
        assertEquals("47731", d["port"].toString())
    }

    // @verifies SWR-MG-10
    // @verifies SWR-MG-07
    @Test
    fun aMigrationRunsBetweenTwoSessionsOverRealSockets() = runBlocking<Unit> {
        val old = InMemoryKeyValueStore().apply { putString("np.session.history", "history-x") }
        val store = MemoryObjectStore()
        val host = StandardMigrationHost()
        val params = buildJsonObject {
            put("route", LINK_ROUTE.toJson())
            put("hostItems", JsonArray(emptyList()))
            put("kind", "migrate")
            put("method", "passphrase")
        }
        val secret = (BundleKeyDerivation.passphraseSecret("a long enough passphrase") as BundleSecretResult.Ok).secret
        assertEquals("true", MigrationFlow.run("backup", params, host, secret, old, store)["ok"].toString())

        val sending = LinkSendSession(store, LanLinkTransport(listOf("127.0.0.1"), port + 2, lookSeconds = 10))
        val sent = async(Dispatchers.Default) { sending.run() }
        val code = withTimeout(10_000) { sending.step.first { it is LinkSendState.Waiting } as LinkSendState.Waiting }.display
        delay(500)
        val fresh = InMemoryKeyValueStore()
        val done = LinkReceiveSession(LanLinkTransport(listOf("127.0.0.1"), port + 2, lookSeconds = 10), fresh)
            .run(code) { (BundleKeyDerivation.passphraseSecret("a long enough passphrase") as BundleSecretResult.Ok).secret }
        assertEquals("true", done["ok"].toString(), "$done")
        assertEquals("history-x", fresh.getString("np.session.history"))
        assertIs<LinkSendState.Sent>(withTimeout(10_000) { sent.await() })
    }

    private val limits = LinkLimits(answer = 3.seconds, person = 3.seconds)

    /** A backup of [size] bytes, which this phone serves and cannot open itself. */
    private suspend fun aBackup(size: Int) = MemoryObjectStore().also {
        it.put(MigrationFlow.objectNames()["bundle"]!!.jsonPrimitive.content, ByteArray(size) { i -> (i * 31).toByte() })
    }

    // The phone that answered the call is switched off, or leaves the Wi-Fi. Nothing closes the connection then, so it stays open and empty.
    // @verifies SWR-MG-10
    @Test
    fun aNewPhoneIsNotKeptWaitingByAnOldOneThatNeverSaysAnything() = runBlocking<Unit> {
        val answered = async(Dispatchers.Default) { LanLinkTransport(listOf("127.0.0.1"), port + 4, lookSeconds = 10).accept() }
        delay(500)
        val done = withTimeout(30_000) {
            LinkReceiveSession(LanLinkTransport(listOf("127.0.0.1"), port + 4, lookSeconds = 10), InMemoryKeyValueStore(), limits = limits).run("1234 5678") { null }
        }
        assertEquals("link_failed", done["reason"]!!.jsonPrimitive.content)
        assertNotNull(answered.await(), "there was a connection").close()
    }

    /** The phone that connects through this hears [answers] things and then takes nothing more in, and does not hang up. */
    private class StopsListening(private val there: LinkTransport, private var answers: Int) : LinkTransport by there {
        override suspend fun connect(): Link? = there.connect()?.let { link ->
            object : Link by link {
                override suspend fun receive(): ByteArray? = if (answers-- > 0) link.receive() else awaitCancellation()
                override suspend fun close() {}
            }
        }
    }

    // A backup larger than what the system and the socket take in for a phone that does not read it: the send itself comes to a stop.
    // @verifies SWR-MG-10
    @Test
    fun anOldPhoneIsNotKeptWaitingByANewOneThatStopsTakingTheBackupIn() = runBlocking<Unit> {
        val sending = LinkSendSession(aBackup(size = 24_000_000), LanLinkTransport(listOf("127.0.0.1"), port + 5, lookSeconds = 10), limits = limits)
        val sent = async(Dispatchers.Default) { sending.run() }
        val code = withTimeout(10_000) { sending.step.first { it is LinkSendState.Waiting } as LinkSendState.Waiting }.display
        delay(500)
        // The other half of the pairing, and that it is done.
        val gone = StopsListening(LanLinkTransport(listOf("127.0.0.1"), port + 5, lookSeconds = 10), answers = 2)
        val receiving = launch(Dispatchers.Default) { LinkReceiveSession(gone, InMemoryKeyValueStore()).run(code) { null } }
        val end = withTimeout(30_000) { sent.await() }
        assertEquals("link_failed", assertIs<LinkSendState.Spent>(end).reason)
        receiving.cancel()
    }

    // @verifies SWR-MG-10
    @Test
    fun theNewPhonesModelAsksForTheSecretOnlyOncePairedAndTellsWhatWasRestored() = runBlocking<Unit> {
        val old = InMemoryKeyValueStore().apply { putString("np.session.history", "history-y") }
        val store = MemoryObjectStore()
        val params = buildJsonObject {
            put("route", LINK_ROUTE.toJson())
            put("hostItems", JsonArray(emptyList()))
            put("kind", "migrate")
            put("method", "passphrase")
        }
        val secret = (BundleKeyDerivation.passphraseSecret("a long enough passphrase") as BundleSecretResult.Ok).secret
        MigrationFlow.run("backup", params, StandardMigrationHost(), secret, old, store)

        val sending = LinkSendSession(store, LanLinkTransport(listOf("127.0.0.1"), port + 3, lookSeconds = 10))
        val sent = async(Dispatchers.Default) { sending.run() }
        val code = withTimeout(10_000) { sending.step.first { it is LinkSendState.Waiting } as LinkSendState.Waiting }.display
        delay(500)
        val fresh = InMemoryKeyValueStore()
        val model = LinkReceiveModel(LanLinkTransport(listOf("127.0.0.1"), port + 3, lookSeconds = 10), fresh)
        val running = async(Dispatchers.Default) { model.submitCode(code) }
        val asked = withTimeout(20_000) { model.step.first { it is LinkReceiveStep.EnterSecret } as LinkReceiveStep.EnterSecret }
        assertEquals(life.neurone.core.data.BundleKeyMethod.PASSPHRASE, asked.method)
        model.submitSecret("short")
        val again = withTimeout(10_000) { model.step.first { it is LinkReceiveStep.EnterSecret && it.problem != null } as LinkReceiveStep.EnterSecret }
        assertNotNull(again.problem, "a secret the core refuses as too short is asked for again")
        model.submitSecret("a long enough passphrase")
        running.await()
        val done = assertIs<LinkReceiveStep.Done>(model.step.value)
        assertEquals(true, done.report.confirmed)
        assertEquals("history-y", fresh.getString("np.session.history"))
        assertIs<LinkSendState.Sent>(withTimeout(10_000) { sent.await() })
    }
}
