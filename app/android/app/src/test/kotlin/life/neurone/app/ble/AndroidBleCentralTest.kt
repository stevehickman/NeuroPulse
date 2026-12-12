package life.neurone.app.ble

import android.bluetooth.BluetoothGatt
import java.util.UUID
import life.neurone.core.protocol.GattUuidStrings
import life.neurone.shared.ble.AdapterState
import life.neurone.shared.ble.BleCentralListener
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertNull
import life.neurone.core.common.UUID as CoreUuid

/**
 * What [AndroidBleCentral]'s GATT callback does with the status Android hands it for a read or a write (`OI-PRIV-17`), with the
 * SDK's own status codes. The callback passes the characteristic's UUID and the status to [onGattRead] and [onGattWrite]; that one
 * line, and Android delivering the callback, are not run here: a BluetoothGatt cannot be made in a unit test and no radio is present.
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
}
