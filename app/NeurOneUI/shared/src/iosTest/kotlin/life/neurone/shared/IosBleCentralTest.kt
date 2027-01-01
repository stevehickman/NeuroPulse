package life.neurone.shared

import kotlinx.cinterop.ExperimentalForeignApi
import life.neurone.core.common.UUID
import life.neurone.core.protocol.GattUuidStrings
import life.neurone.shared.ble.AdapterState
import life.neurone.shared.ble.BleCentralListener
import platform.CoreBluetooth.CBATTErrorDomain
import platform.CoreBluetooth.CBATTErrorInsufficientAuthentication
import platform.CoreBluetooth.CBATTErrorInsufficientEncryption
import platform.CoreBluetooth.CBATTErrorWriteNotPermitted
import platform.CoreBluetooth.CBErrorConnectionTimeout
import platform.CoreBluetooth.CBErrorDomain
import platform.CoreBluetooth.CBUUID
import platform.Foundation.NSError
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertNull

// What IosBleCentral's delegate does with CoreBluetooth's answer to a read or a write (OI-PRIV-17), run on the iOS simulator with
// the platform's own CBUUID, NSData and NSError. CoreBluetooth hands a refused read or write over as an NSError in CBATTErrorDomain
// (CBErrorDomain for a link-level failure). What is not run is CoreBluetooth calling the delegate: a CBPeripheral cannot be made in
// a test and no radio is present, so the delegate's two one-line callbacks are read, not run. Runs in kotlin-ios-ci only
// (:shared:iosSimulatorArm64Test).
@OptIn(ExperimentalForeignApi::class)
class IosBleCentralTest {
    private class Recorder : BleCentralListener {
        val events = mutableListOf<String>()
        var lastValue: ByteArray? = null
        override fun onAdapterStateChanged(state: AdapterState) { events += "adapter" }
        override fun onDeviceFound(deviceId: String) { events += "found" }
        override fun onConnected(deviceId: String) { events += "connected" }
        override fun onDisconnected(deviceId: String) { events += "disconnected" }
        override fun onCharacteristicsDiscovered(characteristics: Set<UUID>) { events += "discovered" }
        override fun onCharacteristicChanged(uuid: UUID, value: ByteArray) { events += "changed:$uuid"; lastValue = value }
        override fun onCharacteristicRead(uuid: UUID, value: ByteArray) { events += "read:$uuid"; lastValue = value }
        override fun onCharacteristicReadFailed(uuid: UUID) { events += "readFailed:$uuid" }
        override fun onCharacteristicWriteFailed(uuid: UUID) { events += "writeFailed:$uuid" }
    }

    // The hub's own characteristics, as CoreBluetooth names them: UUIDString gives the 128-bit form in capitals.
    private val serial = CBUUID.UUIDWithString(GattUuidStrings.DEVICE_SERIAL_ID)
    private val upload = CBUUID.UUIDWithString(GattUuidStrings.PROTOCOL_UPLOAD_ID)
    private val serialId = UUID.fromString(GattUuidStrings.DEVICE_SERIAL_ID)
    private val uploadId = UUID.fromString(GattUuidStrings.PROTOCOL_UPLOAD_ID)

    private fun attError(code: Long) = NSError(domain = CBATTErrorDomain!!, code = code, userInfo = null)

    // @verifies REQ-SW03-31#a
    @Test
    fun aRefusedReadIsAFailureAndNeverAValue() {
        for (code in listOf(CBATTErrorInsufficientEncryption, CBATTErrorInsufficientAuthentication)) {
            val l = Recorder()
            // CoreBluetooth leaves the last value on the characteristic when a read fails; it must not pass for an answer.
            l.onCoreBluetoothValue(serial, ByteArray(32) { 7 }.toNSData(), notifying = false, error = attError(code))
            assertEquals(listOf("readFailed:$serialId"), l.events, "ATT error $code")
            assertNull(l.lastValue)
        }
        val l = Recorder()
        l.onCoreBluetoothValue(serial, null, notifying = false, error = NSError(domain = CBErrorDomain!!, code = CBErrorConnectionTimeout, userInfo = null))
        assertEquals(listOf("readFailed:$serialId"), l.events, "a link-level failure is a failed read too")
    }

    // @verifies REQ-SW03-31#a
    @Test
    fun aRefusedWriteIsReportedWithTheCharacteristicAndAGoodOneIsSilent() {
        val l = Recorder()
        l.onCoreBluetoothWrite(upload, error = null)
        assertEquals(emptyList(), l.events)
        l.onCoreBluetoothWrite(upload, error = attError(CBATTErrorInsufficientEncryption))
        l.onCoreBluetoothWrite(upload, error = attError(CBATTErrorWriteNotPermitted))
        assertEquals(listOf("writeFailed:$uploadId", "writeFailed:$uploadId"), l.events)
    }

    // A good answer on a characteristic the app has not subscribed to can only answer a read, so it reaches the manager as a read,
    // which clears the pairing notice once the serial reads; a subscribed one's value is a change, as a notification is.
    // @verifies REQ-SW03-15
    @Test
    fun aGoodValueIsAReadUnlessTheCharacteristicIsNotifying() {
        val l = Recorder()
        l.onCoreBluetoothValue(serial, ByteArray(32) { 7 }.toNSData(), notifying = false, error = null)
        assertEquals(listOf("read:$serialId"), l.events)
        assertContentEquals(ByteArray(32) { 7 }, l.lastValue)

        val progress = UUID.fromString(GattUuidStrings.SESSION_PROGRESS_ID)
        l.onCoreBluetoothValue(CBUUID.UUIDWithString(GattUuidStrings.SESSION_PROGRESS_ID), byteArrayOf(1, 2).toNSData(), notifying = true, error = null)
        assertEquals("changed:$progress", l.events.last())
        assertContentEquals(byteArrayOf(1, 2), l.lastValue)

        // No value and no error: nothing to report.
        l.onCoreBluetoothValue(serial, null, notifying = false, error = null)
        assertEquals(2, l.events.size)
    }
}
