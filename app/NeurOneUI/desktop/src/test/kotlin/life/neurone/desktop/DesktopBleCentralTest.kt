package life.neurone.desktop

import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.UUID
import life.neurone.shared.ble.AdapterState
import life.neurone.shared.ble.BleCentralListener
import java.util.concurrent.Executor
import java.util.concurrent.LinkedBlockingQueue
import java.util.concurrent.TimeUnit
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals

class DesktopBleCentralTest {

    /** A radio that records commands and plays back the events a test queues. */
    private class FakeLink : BtleLink {
        val events = LinkedBlockingQueue<ByteArray>()
        val commands = mutableListOf<String>()
        @Volatile var closed = false
        override fun poll(timeoutMs: Int): ByteArray? = events.poll(timeoutMs.toLong(), TimeUnit.MILLISECONDS)
        override fun refresh() { commands += "refresh" }
        override fun startScan(service: String) { commands += "scan $service" }
        override fun stopScan() { commands += "stopScan" }
        override fun connect(device: String) { commands += "connect $device" }
        override fun disconnect() { commands += "disconnect" }
        override fun discover(service: String, wanted: List<String>) { commands += "discover $service ${wanted.joinToString(",")}" }
        override fun enableNotifications(characteristic: String) { commands += "notify $characteristic" }
        override fun read(characteristic: String) { commands += "read $characteristic" }
        override fun write(characteristic: String, value: ByteArray) { commands += "write $characteristic ${value.toList()}" }
        override fun close() { closed = true }
    }

    private class Recorder : BleCentralListener {
        val log = LinkedBlockingQueue<String>()
        /** The thread each call came on, in the order of [log]. */
        val threads = LinkedBlockingQueue<Thread>()
        var lastChanged: ByteArray? = null
        private fun note(event: String) { threads += Thread.currentThread(); log += event }
        override fun onAdapterStateChanged(state: AdapterState) = note("adapter $state")
        override fun onDeviceFound(deviceId: String) = note("found $deviceId")
        override fun onConnected(deviceId: String) = note("connected $deviceId")
        override fun onDisconnected(deviceId: String) = note("disconnected $deviceId")
        override fun onCharacteristicsDiscovered(characteristics: Set<UUID>) = note("discovered ${characteristics.map(UUID::toString).sorted()}")
        override fun onCharacteristicChanged(uuid: UUID, value: ByteArray) { lastChanged = value; note("changed $uuid") }
        override fun onCharacteristicRead(uuid: UUID, value: ByteArray) = note("read $uuid ${value.toList()}")
        override fun onCharacteristicReadFailed(uuid: UUID) = note("readFailed $uuid")
        override fun onCharacteristicWriteFailed(uuid: UUID) = note("writeFailed $uuid")
    }

    /** Runs what it is given at once, on the thread that gives it: the event thread, for the tests of what an event becomes. */
    private object Inline : Executor {
        override fun execute(command: Runnable) = command.run()
    }

    /**
     * The app's main thread, held by the test: what the central posts waits here until the test runs it, on the test's own thread.
     * While the test does not run it, the main thread is busy (a screen's write, say), and no event may be handled meanwhile.
     */
    private class MainQueue : Executor {
        val tasks = LinkedBlockingQueue<Runnable>()
        override fun execute(command: Runnable) { tasks += command }

        /** Waits until [n] tasks are posted, running none of them; fails if they are not posted within 2 s. */
        fun awaitPosted(n: Int) {
            val deadline = System.nanoTime() + TimeUnit.SECONDS.toNanos(2)
            while (tasks.size < n) {
                check(System.nanoTime() < deadline) { "${tasks.size} of $n events posted to the main thread within 2 s" }
                Thread.sleep(5)
            }
        }

        /** Waits until [n] tasks are posted, then runs them here in the order posted. */
        fun runPosted(n: Int) {
            awaitPosted(n)
            repeat(n) { tasks.remove().run() }
        }
    }

    private val a = UUID.fromString("00000001-0000-1000-8000-00805f9b34fb")
    private val b = UUID.fromString("0000abcd-1234-5678-9abc-def012345678")

    private fun bytes(uuid: UUID) = uuid.toBytes()

    private fun Recorder.next(): String = log.poll(2, TimeUnit.SECONDS) ?: error("no event within 2 s")

    // @verifies REQ-SW03-15
    @Test fun commands_reach_the_radio_in_the_wire_form_the_library_parses() {
        val link = FakeLink()
        val central = DesktopBleCentral(link, Inline)
        central.startScan(a)
        central.connect("dev-1")
        central.discoverCharacteristics(a, listOf(a, b))
        central.enableNotifications(b)
        central.read(a)
        central.write(b, byteArrayOf(1, 2, 3))
        central.stopScan()
        central.disconnect()
        assertEquals(
            listOf(
                "refresh", "scan $a", "connect dev-1", "discover $a $a,$b", "notify $b", "read $a", "write $b [1, 2, 3]",
                "stopScan", "disconnect",
            ),
            link.commands,
        )
        central.close()
        assertEquals(true, link.closed)
    }

    // @verifies REQ-SW03-15
    @Test fun events_from_the_library_become_listener_calls() {
        val link = FakeLink()
        val central = DesktopBleCentral(link, Inline)
        val rec = Recorder()
        central.setListener(rec)
        assertEquals("adapter UNKNOWN", rec.next())

        link.events += byteArrayOf(1, 3)
        assertEquals("adapter ON", rec.next())
        assertEquals(AdapterState.ON, central.adapterState)

        link.events += byteArrayOf(2) + "dev-1".encodeToByteArray()
        assertEquals("found dev-1", rec.next())
        link.events += byteArrayOf(3) + "dev-1".encodeToByteArray()
        assertEquals("connected dev-1", rec.next())
        link.events += byteArrayOf(5) + bytes(a) + bytes(b)
        assertEquals("discovered ${listOf(a, b).map(UUID::toString).sorted()}", rec.next())
        link.events += byteArrayOf(6) + bytes(b) + byteArrayOf(9, 8)
        assertEquals("changed $b", rec.next())
        assertContentEquals(byteArrayOf(9, 8), rec.lastChanged)
        link.events += byteArrayOf(7) + bytes(a) + byteArrayOf(5)
        assertEquals("read $a [5]", rec.next())
        link.events += byteArrayOf(4) + "dev-1".encodeToByteArray()
        assertEquals("disconnected dev-1", rec.next())
        central.close()
    }

    // @verifies REQ-SW03-31#a
    @Test fun a_refused_write_from_the_library_becomes_the_listeners_write_failed_call() {
        val link = FakeLink()
        val central = DesktopBleCentral(link, Inline)
        val rec = Recorder()
        central.setListener(rec)
        rec.next()
        link.events += byteArrayOf(8) + bytes(a)
        assertEquals("readFailed $a", rec.next())
        link.events += byteArrayOf(9) + bytes(b) // Event::CharacteristicWriteFailed, common/btle-jni/src/central.rs
        assertEquals("writeFailed $b", rec.next())
        central.close()
    }

    // @verifies REQ-SW03-15
    @Test fun a_malformed_event_does_not_end_the_event_thread() {
        val link = FakeLink()
        val central = DesktopBleCentral(link, Inline)
        val rec = Recorder()
        central.setListener(rec)
        rec.next()
        link.events += byteArrayOf(6, 1, 2) // a characteristic event too short to hold a uuid
        link.events += byteArrayOf(2) + "after".encodeToByteArray()
        assertEquals("found after", rec.next())
        central.close()
    }

    // @verifies REQ-SW03-15
    @Test fun an_adapter_code_outside_the_enum_reads_as_unknown() {
        val link = FakeLink()
        val central = DesktopBleCentral(link, Inline)
        val rec = Recorder()
        central.setListener(rec)
        rec.next()
        link.events += byteArrayOf(1, 9)
        assertEquals("adapter UNKNOWN", rec.next())
        central.close()
    }

    // @verifies REQ-SW03-15
    @Test fun a_refused_read_reaches_the_listener() {
        val link = FakeLink()
        val central = DesktopBleCentral(link, Inline)
        val rec = Recorder()
        central.setListener(rec)
        rec.next()
        link.events += byteArrayOf(8) + bytes(a)
        assertEquals("readFailed $a", rec.next())
        central.close()
    }

    // @verifies REQ-SW03-15
    @Test fun the_last_hub_is_remembered_and_preferred() {
        val store = InMemoryKeyValueStore()
        var clock = 0L
        val link = FakeLink()
        val central = DesktopBleCentral(link, Inline, store, preferenceWindowMs = 1_000, now = { clock })
        val rec = Recorder()
        central.setListener(rec)
        rec.next()

        // Nothing remembered: the first device goes straight through, and connecting remembers it.
        link.events += byteArrayOf(2) + "hub-1".encodeToByteArray()
        assertEquals("found hub-1", rec.next())
        link.events += byteArrayOf(3) + "hub-1".encodeToByteArray()
        assertEquals("connected hub-1", rec.next())
        assertEquals("hub-1", store.getString("ble.last-hub-id"))

        // Another device is held back, and the remembered one overrides it when it shows up.
        link.events += byteArrayOf(2) + "hub-2".encodeToByteArray()
        link.events += byteArrayOf(2) + "hub-1".encodeToByteArray()
        assertEquals("found hub-1", rec.next())

        // With the remembered hub absent, the other is released after the window, so a new hub is never refused.
        central.startScan(a)
        link.events += byteArrayOf(2) + "hub-2".encodeToByteArray()
        assertEquals(null, rec.log.poll(600, TimeUnit.MILLISECONDS))
        clock = 1_001
        assertEquals("found hub-2", rec.next())

        central.forgetHub()
        assertEquals(null, store.getString("ble.last-hub-id"))
        central.close()
    }

    // The hub's id is a sealed key (SWR-MG-16): the app gives the central its protected store, and the central keeps the id there and
    // not in the host's raw store it was built with, where it would be read back as ciphertext.
    // @verifies SWR-MG-16#b
    @Test fun the_hub_is_remembered_in_the_store_the_app_gives_the_central() {
        val raw = InMemoryKeyValueStore()
        val protectedStore = InMemoryKeyValueStore()
        val link = FakeLink()
        val central = DesktopBleCentral(link, Inline, raw)
        central.useIdentityStore(protectedStore)
        val rec = Recorder()
        central.setListener(rec)
        rec.next()

        link.events += byteArrayOf(3) + "hub-1".encodeToByteArray()
        assertEquals("connected hub-1", rec.next())
        assertEquals("hub-1", protectedStore.getString("ble.last-hub-id"))
        assertEquals(null, raw.getString("ble.last-hub-id"), "nothing is written to the host's raw store")
        central.close()
    }

    // The listener, and the stores it writes, are used from the main thread only (REQ-SW03-85): the event thread posts each event and
    // handles none, so while the main thread is busy with a screen's write no event can run alongside it. The events here are the
    // kinds that reach the stores through the manager (a read is how the hub's serial arrives, which starts the active user's tag
    // migration, REQ-FAULTMSG-01 (c)); the listener is a recorder, so the stores themselves are not part of this test.
    // @verifies REQ-SW03-85#a
    @Test fun every_event_is_handled_on_the_main_thread_in_order_and_none_while_it_is_busy() {
        val link = FakeLink()
        val main = MainQueue()
        val central = DesktopBleCentral(link, main)
        val rec = Recorder()
        central.setListener(rec)
        assertEquals("adapter UNKNOWN", rec.next()) // given at once, on the thread that set the listener
        rec.threads.clear()

        link.events += byteArrayOf(1, 3)
        link.events += byteArrayOf(3) + "hub-1".encodeToByteArray()
        link.events += byteArrayOf(5) + bytes(a) + bytes(b)
        link.events += byteArrayOf(7) + bytes(a) + byteArrayOf(5)
        link.events += byteArrayOf(4) + "hub-1".encodeToByteArray()
        // The event thread has taken all five and posted them; the main thread has not run them, so the listener has heard none.
        main.awaitPosted(5)
        assertEquals(emptyList(), rec.log.toList(), "no event is handled before the main thread runs it")

        main.runPosted(5)
        assertEquals(
            listOf("adapter ON", "connected hub-1", "discovered ${listOf(a, b).map(UUID::toString).sorted()}", "read $a [5]", "disconnected hub-1"),
            rec.log.toList(),
        )
        assertEquals(List(5) { Thread.currentThread() }, rec.threads.toList(), "every call on the main thread")
        assertEquals(AdapterState.ON, central.adapterState)
        central.close()
    }

    // A device held for the remembered hub's window is released by the main thread too: the remembered id and the held device are
    // the central's own state, and they are written where the events are handled (REQ-SW03-85).
    // @verifies REQ-SW03-85#a
    @Test fun a_held_device_is_released_on_the_main_thread() {
        val store = InMemoryKeyValueStore()
        store.putString("ble.last-hub-id", "hub-1")
        var clock = 0L
        val link = FakeLink()
        val main = MainQueue()
        val central = DesktopBleCentral(link, main, store, preferenceWindowMs = 1_000, now = { clock })
        val rec = Recorder()
        central.setListener(rec)
        rec.next()
        rec.threads.clear()

        link.events += byteArrayOf(2) + "hub-2".encodeToByteArray()
        main.runPosted(1) // held: another hub is remembered
        assertEquals(emptyList(), rec.log.toList())
        clock = 1_001
        main.runPosted(1) // the next poll finds the window passed
        assertEquals("found hub-2", rec.next())
        assertEquals(listOf(Thread.currentThread()), rec.threads.toList())
        central.close()
    }
}
