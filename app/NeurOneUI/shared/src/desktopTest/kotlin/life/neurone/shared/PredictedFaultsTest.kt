package life.neurone.shared

import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.assertCountEquals
import androidx.compose.ui.test.onAllNodesWithText
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.ExperimentalCoroutinesApi
import kotlinx.coroutines.test.TestScope
import kotlinx.coroutines.test.runTest
import life.neurone.core.common.UUID
import life.neurone.core.prediction.CataloguedFault
import life.neurone.core.prediction.HelmetPredictionSet
import life.neurone.core.prediction.PredictedFault
import life.neurone.core.prediction.PredictedPart
import life.neurone.core.prediction.PredictionClass
import life.neurone.core.prediction.PredictionReminders
import life.neurone.core.prediction.ShownPrediction
import life.neurone.core.protocol.GattUuidStrings
import life.neurone.shared.ble.AdapterState
import life.neurone.shared.ble.BleCentral
import life.neurone.shared.ble.BleCentralListener
import life.neurone.shared.ble.NeurOneGattManager
import life.neurone.shared.resources.Res
import life.neurone.shared.resources.consumable_audio_name
import life.neurone.shared.resources.consumable_low
import life.neurone.shared.ui.PredictedFaultsList
import life.neurone.shared.ui.PredictionReminderList
import java.util.zip.CRC32
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNull
import kotlin.test.assertTrue

/** The helmet's predicted faults through the GATT manager, and the words they are shown in (`NP-SW-001` §6.3.11). */
@OptIn(ExperimentalCoroutinesApi::class, ExperimentalTestApi::class)
class PredictedFaultsTest {
    private class Central : BleCentral {
        val done = mutableListOf<Pair<UUID, ByteArray?>>()   // a write with its value, a read with none, in order
        var discovered: List<UUID> = emptyList()
        override val adapterState = AdapterState.ON
        override fun setListener(listener: BleCentralListener) {}
        override fun startScan(serviceUuid: UUID) {}
        override fun stopScan() {}
        override fun connect(deviceId: String) {}
        override fun disconnect() {}
        override fun discoverCharacteristics(serviceUuid: UUID, uuids: List<UUID>) { discovered = uuids }
        override fun enableNotifications(uuid: UUID) {}
        override fun read(uuid: UUID) { done += uuid to null }
        override fun write(uuid: UUID, value: ByteArray) { done += uuid to value }
        fun of(uuid: UUID) = done.filter { it.first == uuid }.map { it.second }
    }

    private val faults = UUID.fromString(GattUuidStrings.PREDICTED_FAULTS_ID)
    private val serial = UUID.fromString(GattUuidStrings.DEVICE_SERIAL_ID)

    /** The set a helmet serves that holds one list of three worn sockets: 7 + 90 bytes, so two pages. */
    private val served: ByteArray = "NPHF".encodeToByteArray() + byteArrayOf(1, 1, 0) + "NPPF".encodeToByteArray() + byteArrayOf(1, 3) +
        (1..3).fold(ByteArray(0)) { all, socket ->
            all + byteArrayOf(2, 0, socket.toByte(), 6) + "SOCKET".encodeToByteArray() + 12 + "contact_wear".encodeToByteArray() + 4 + "p1-0".encodeToByteArray()
        }

    private fun page(set: ByteArray, page: Int): ByteArray {
        val crc = CRC32().apply { update(set) }.value
        return byteArrayOf(crc.toByte(), (crc shr 8).toByte(), (crc shr 16).toByte(), (crc shr 24).toByte(), set.size.toByte(), (set.size shr 8).toByte(), page.toByte(), 0) +
            set.copyOfRange(page * 76, minOf(set.size, (page + 1) * 76))
    }

    // @verifies SWR-PF-02#b REQ-FWHUB-150#d
    @Test fun the_set_is_read_in_pages_after_the_link_shows_it_is_encrypted_and_goes_with_the_link() = runTest {
        val central = Central()
        val manager = NeurOneGattManager(central, TestScope(testScheduler))
        manager.onConnected(HUB)
        assertTrue(faults in central.discovered)
        manager.onCharacteristicsDiscovered(setOf(faults, serial))
        assertTrue(central.of(faults).isEmpty(), "no page is chosen, which is a write, before the encrypted-only read succeeds")

        manager.onCharacteristicRead(serial, ByteArray(32) { 7 })
        assertContentEquals(byteArrayOf(0, 0), central.of(faults)[0])
        assertNull(central.of(faults)[1], "the write, then the read")
        manager.onCharacteristicRead(faults, page(served, 0))
        assertNull(manager.helmetPredictions.value, "half a set is not shown")
        assertContentEquals(byteArrayOf(1, 0), central.of(faults)[2])
        manager.onCharacteristicRead(faults, page(served, 1))
        assertEquals(listOf(1, 2, 3), manager.helmetPredictions.value?.faults?.map { it.socket })
        assertEquals(4, central.of(faults).size, "and nothing more is asked")

        manager.onDisconnected(HUB)
        assertNull(manager.helmetPredictions.value)
    }

    // @verifies SWR-PF-01#b SWR-PF-02#b
    @Test fun a_set_the_app_cannot_read_leaves_nothing_shown() = runTest {
        val central = Central()
        val manager = NeurOneGattManager(central, TestScope(testScheduler))
        manager.onConnected(HUB)
        manager.onCharacteristicsDiscovered(setOf(faults, serial))
        manager.onCharacteristicRead(serial, ByteArray(32) { 7 })
        manager.onCharacteristicRead(faults, page("NPHF".encodeToByteArray() + byteArrayOf(9, 1), 0))
        assertNull(manager.helmetPredictions.value)
    }

    // @verifies SWR-PF-02#a
    @Test fun no_list_is_written_to_a_helmet_that_can_take_none_yet() = runTest {
        val central = Central()
        val manager = NeurOneGattManager(central, TestScope(testScheduler))
        manager.onConnected(HUB)
        manager.onCharacteristicsDiscovered(setOf(faults, serial))
        manager.onCharacteristicRead(serial, ByteArray(32) { 7 })
        val before = central.done.size
        assertFalse(manager.replacePredictedFaults(HUB, ByteArray(6)))
        assertEquals(before, central.done.size, "nothing goes over the link: the hub takes a list only in its admin pairing's session")
    }

    // ── The words ────────────────────────────────────────────────────────────────────────────────────────────────────

    /** Names that already have words, standing for a catalogue's. */
    private val names = mapOf("PART" to Res.string.consumable_audio_name, "FAULT" to Res.string.consumable_low)
    private val part = "Audio cup foam"
    private val fault = "Low"
    private val row = CataloguedFault("X", "y", PredictionClass.PERFORMANCE_CRITICAL, "PART", "FAULT", listOf("resistance"))

    private fun shown(f: PredictedFault, measured: List<String> = listOf("21 mΩ"), canSnooze: Boolean = true) = ShownPrediction(f, row, measured, canSnooze)

    // @verifies SWR-PF-03#d SWR-PF-04#a,d SWR-PF-06#a
    @Test fun the_reminder_names_the_part_the_fault_and_the_helmets_own_value_and_can_be_put_off() = runComposeUiTest {
        val put = mutableListOf<ShownPrediction>()
        val socket = shown(PredictedFault(PredictedPart.SOCKET, "X", "y", socket = 5))
        val last = shown(PredictedFault(PredictedPart.PORT, "X", "y", slot = 9), canSnooze = false)
        setContent { PredictionReminderList(listOf(socket, last), onSnooze = { put += it }, names = names) }
        onAllNodesWithText("A part of this helmet may need attention").assertCountEquals(2)
        onNodeWithText("From this helmet's reports, NeurOne predicts this fault: $part (socket 5), $fault.").assertExists()
        onNodeWithText("From this helmet's reports, NeurOne predicts this fault: $part (accessory port 9), $fault.").assertExists()
        onAllNodesWithText("Measured on this helmet: 21 mΩ").assertCountEquals(2)
        onNodeWithText("Snooze").performClick()   // one only: the other is at its limit
        assertEquals(listOf(socket), put)
    }

    // @verifies SWR-PF-04#b SWR-PF-05#c SWR-PF-06#a
    @Test fun the_owners_page_names_the_module_to_look_for_and_tells_none_yet_from_none() = runComposeUiTest {
        val unfitted = shown(PredictedFault(PredictedPart.MODULE, "X", "y", unfittedUid = "28010203040506ff"), measured = emptyList())
        val view = androidx.compose.runtime.mutableStateOf<PredictionReminders.OwnerView>(PredictionReminders.OwnerView.Unknown)
        setContent { androidx.compose.foundation.layout.Column { PredictedFaultsList(view.value, names) } }
        onNodeWithText("Predicted faults").assertDoesNotExist()
        view.value = PredictionReminders.OwnerView.NoneYet
        onNodeWithText("No fault predictions received yet.").assertExists()
        view.value = PredictionReminders.OwnerView.None
        onNodeWithText("NeurOne predicts no faults for this helmet.").assertExists()
        view.value = PredictionReminders.OwnerView.Faults(listOf(unfitted))
        onNodeWithText("This is for a module that is not fitted now. Look for module 28010203040506FF among your unfitted modules.").assertExists()
        onNodeWithText("If you think the warranty covers this fault, you can make a warranty claim.").assertExists()
        onNodeWithText("NeurOne predicts no faults for this helmet.").assertDoesNotExist()
    }

    // @verifies SWR-PF-05#b,c
    @Test fun a_received_empty_set_is_not_a_reminder() {
        val r = PredictionReminders(life.neurone.core.common.InMemoryKeyValueStore())
        r.connected(HUB, HelmetPredictionSet(received = true, emptyList()))
        assertEquals(emptyList(), r.forWearer())
        assertEquals(PredictionReminders.OwnerView.None, r.forOwner())
    }

    private companion object {
        const val HUB = "AA:BB:CC:00:00:01"
    }
}
