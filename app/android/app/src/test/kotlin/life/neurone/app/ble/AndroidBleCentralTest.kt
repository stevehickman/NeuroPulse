package life.neurone.app.ble

import android.bluetooth.BluetoothGatt
import java.util.UUID
import life.neurone.core.protocol.GattUuidStrings
import life.neurone.shared.ble.AdapterState
import life.neurone.shared.ble.BleCentralListener
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNull
import kotlin.test.assertSame
import kotlin.test.assertTrue
import life.neurone.core.common.UUID as CoreUuid

/**
 * What [AndroidBleCentral]'s GATT callback does with the status Android hands it for a read or a write (`OI-PRIV-17`), with the
 * SDK's own status codes, and which handle's callbacks it acts on ([HeldGatt], `REQ-SW03-86`), with stand-in handles. The callback
 * passes the characteristic's UUID and the status to [onGattRead] and [onGattWrite], each callback first asks [HeldGatt.admit], and
 * connecting and disconnecting go through [HeldGatt.replace] and [HeldGatt.drop]; those lines, and Android delivering the callback,
 * are not run here: a BluetoothGatt cannot be made in a unit test and no radio is present.
 */
class AndroidBleCentralTest {
    private class Recorder : BleCentralListener {
        val events = mutableListOf<String>()
        var lastValue: ByteArray? = null
        override fun onAdapterStateChanged(state: AdapterState) { events += "adapter" }
        override fun onDeviceFound(deviceId: String) { events += "found" }
        override fun onConnected(deviceId: String) { events += "connected" }
        override fun onDisconnected(deviceId: String) { events += "disconnected" }
        override fun onCharacteristicsDiscovered(characteristics: Set<CoreUuid>) { events += "discovered" }
        override fun onCharacteristicChanged(uuid: CoreUuid, value: ByteArray) { events += "changed:$uuid"; lastValue = value }
        override fun onCharacteristicRead(uuid: CoreUuid, value: ByteArray) { events += "read:$uuid"; lastValue = value }
        override fun onCharacteristicReadFailed(uuid: CoreUuid) { events += "readFailed:$uuid" }
        override fun onCharacteristicWriteFailed(uuid: CoreUuid) { events += "writeFailed:$uuid" }
    }

    private val serial: UUID = UUID.fromString(GattUuidStrings.DEVICE_SERIAL_ID)
    private val upload: UUID = UUID.fromString(GattUuidStrings.PROTOCOL_UPLOAD_ID)
    private val serialId = CoreUuid.fromString(GattUuidStrings.DEVICE_SERIAL_ID)
    private val uploadId = CoreUuid.fromString(GattUuidStrings.PROTOCOL_UPLOAD_ID)

    // What a hub refuses on an unbonded link, a refusal the system makes itself, and the stack's own failures. 133 (GATT_ERROR) is
    // the Android stack's most common failure and has no public constant.
    private val refusals = listOf(
        BluetoothGatt.GATT_INSUFFICIENT_ENCRYPTION,
        BluetoothGatt.GATT_INSUFFICIENT_AUTHENTICATION,
        BluetoothGatt.GATT_READ_NOT_PERMITTED,
        BluetoothGatt.GATT_WRITE_NOT_PERMITTED,
        BluetoothGatt.GATT_FAILURE,
        133,
    )

    // @verifies REQ-SW03-31#a
    @Test fun aRefusedReadStatusIsAFailureAndNeverAValue() {
        for (status in refusals) {
            val l = Recorder()
            // Before API 33 the value that comes with a failed read is the characteristic's last one; it must not pass for an answer.
            l.onGattRead(serial, ByteArray(32) { 7 }, status)
            assertEquals(listOf("readFailed:$serialId"), l.events, "GATT status $status")
            assertNull(l.lastValue)
        }
        val l = Recorder()
        l.onGattRead(serial, ByteArray(32) { 7 }, BluetoothGatt.GATT_SUCCESS)
        assertEquals(listOf("read:$serialId"), l.events)
        assertContentEquals(ByteArray(32) { 7 }, l.lastValue)
    }

    // @verifies REQ-SW03-31#a
    @Test fun aRefusedWriteStatusIsReportedWithTheCharacteristicAndAGoodOneIsSilent() {
        val l = Recorder()
        l.onGattWrite(upload, BluetoothGatt.GATT_SUCCESS)
        assertEquals(emptyList(), l.events)
        for (status in refusals) l.onGattWrite(upload, status)
        assertEquals(List(refusals.size) { "writeFailed:$uploadId" }, l.events)
    }

    // A stand-in for a BluetoothGatt. Two handles to one hub are equal here, as a comparison by the hub's address would make them,
    // and are still two handles: only the handle a callback names, not its hub, tells a late callback from the link in use.
    private data class Handle(val hubAddress: String)

    private val hub = "C0:FF:EE:00:00:01"

    private fun assertReleased(expected: List<Handle>, released: List<Handle>) {
        assertEquals(expected.size, released.size, "handles released")
        expected.zip(released).forEach { (e, r) -> assertSame(e, r) }
    }

    // @verifies REQ-SW03-86#a
    @Test fun connectingReleasesTheHandleHeldBeforeTheNextIsOpened() {
        val first = Handle(hub)
        val second = Handle(hub)
        val events = mutableListOf<String>()
        val gatt = HeldGatt<Handle> { events += if (it === first) "release first" else "release second" }

        gatt.replace { events += "open first"; first }
        gatt.replace { events += "open second"; second }
        assertEquals(listOf("open first", "release first", "open second"), events)
        assertSame(second, gatt.handle)

        // A connection that could not be opened (connectGatt gives none) has still released the handle before it, and holds none.
        gatt.replace { events += "open none"; null }
        assertEquals(listOf("open first", "release first", "open second", "release second", "open none"), events)
        assertNull(gatt.handle)
    }

    // @verifies REQ-SW03-86#b
    @Test fun aCallbackFromAnEarlierLinkIsNotActedOnAndItsHandleIsReleased() {
        val released = mutableListOf<Handle>()
        val gatt = HeldGatt<Handle> { released += it }
        val earlier = Handle(hub)
        val inUse = Handle(hub) // the same hub, connected again
        gatt.replace { earlier }
        gatt.replace { inUse }
        released.clear()

        // The earlier link's disconnection, its connection, and anything else it reports (an MTU answer, a discovery, a read, a write,
        // a notification): none is acted on, and each releases the earlier handle again, which does nothing to a closed client.
        assertFalse(gatt.admit(earlier, linkDown = true))
        assertFalse(gatt.admit(earlier, linkDown = false))
        assertFalse(gatt.admit(earlier))
        assertReleased(listOf(earlier, earlier, earlier), released)

        // The link in use is not released, is still held, and its own callbacks are acted on.
        assertSame(inUse, gatt.handle)
        assertTrue(gatt.admit(inUse))
        assertReleased(listOf(earlier, earlier, earlier), released)

        // Once the app disconnects, no handle is held, and a late callback from the one it held is not acted on either.
        gatt.drop()
        assertNull(gatt.handle)
        assertFalse(gatt.admit(inUse))
        assertReleased(listOf(earlier, earlier, earlier, inUse, inUse), released)
    }

    // @verifies REQ-SW03-86#c
    @Test fun theHandleHeldIsReleasedWhenItReportsItsLinkDownAndNothingItReportsLaterIsActedOn() {
        val released = mutableListOf<Handle>()
        val gatt = HeldGatt<Handle> { released += it }
        val link = Handle(hub)
        gatt.replace { link }

        // While the link is up its callbacks are acted on, and release nothing.
        assertTrue(gatt.admit(link, linkDown = false))
        assertTrue(gatt.admit(link))
        assertReleased(emptyList(), released)

        // Its disconnection is acted on (the manager is told), and the handle is released and no longer held ...
        assertTrue(gatt.admit(link, linkDown = true))
        assertReleased(listOf(link), released)
        assertNull(gatt.handle)

        // ... so a read or a discovery it reports late is not acted on, and the next connection has nothing more to release.
        assertFalse(gatt.admit(link))
        val next = Handle(hub)
        gatt.replace { next }
        assertReleased(listOf(link, link), released)
        assertSame(next, gatt.handle)
    }
}
