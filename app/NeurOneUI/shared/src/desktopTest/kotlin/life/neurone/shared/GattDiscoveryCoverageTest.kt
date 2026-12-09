package life.neurone.shared

import kotlinx.coroutines.ExperimentalCoroutinesApi
import kotlinx.coroutines.test.TestScope
import kotlinx.coroutines.test.runTest
import life.neurone.core.ble.CalibrationOpcode
import life.neurone.core.ble.OtaOpcode
import life.neurone.core.common.UUID
import life.neurone.core.protocol.GattUuidStrings
import life.neurone.shared.ble.AdapterState
import life.neurone.shared.ble.BleCentral
import life.neurone.shared.ble.BleCentralListener
import life.neurone.shared.ble.NeurOneGattManager
import java.io.File
import kotlin.test.Test
import kotlin.test.assertNotNull
import kotlin.test.assertTrue

/**
 * Every characteristic the shared GATT client uses is named in its discovery request (`REQ-SW03-44`).
 *
 * CoreBluetooth (iOS) and Web Bluetooth (the browser) resolve only the characteristics the app names when it discovers; the
 * Android and desktop centrals resolve everything the hub publishes. A characteristic used but not named therefore works
 * on Android and the desktop and does nothing, silently, on iOS and the web: the iOS and web centrals drop a read, a write
 * or a subscription for a characteristic they never resolved. Before this test, pause, resume and panic (`SESSION_PAUSE`)
 * were among them.
 *
 * Two checks, because each misses what the other sees:
 *  - the source check names every `GattUuidStrings.*_ID` the shared client's code mentions, so a characteristic used only
 *    on a path the second check does not drive is still caught;
 *  - the behaviour check drives the manager against a central that publishes everything, and records every characteristic
 *    it actually reads, writes or subscribes to.
 */
@OptIn(ExperimentalCoroutinesApi::class)
class GattDiscoveryCoverageTest {
    private val discovery: Set<UUID> = NeurOneGattManager.DISCOVERY_IDS.toSet()

    /** Name of each UUID string constant, for messages. */
    private val names: Map<UUID, String> = GattUuidStrings::class.java.declaredFields
        .filter { it.type == String::class.java && it.name.endsWith("_ID") }
        .associate { f -> f.isAccessible = true; UUID.fromString(f.get(null) as String) to f.name }

    private fun repoRoot(): File {
        var d: File? = File(System.getProperty("user.dir")).absoluteFile
        while (d != null && !File(d, "locales/en.json").exists()) d = d.parentFile
        return assertNotNull(d, "the repository root (the directory holding locales/en.json) was not found above ${System.getProperty("user.dir")}")
    }

    /** The UUID constants the shared client code names, by file. A file that implements [BleCentral.discoverCharacteristics] is a central, not the client. */
    private fun referencedByClient(): Map<String, Set<String>> {
        val src = File(repoRoot(), "app/NeurOneUI/shared/src/commonMain")
        val ref = Regex("""GattUuidStrings\.([A-Z0-9_]+_ID)\b""")
        val central = Regex("""override\s+fun\s+discoverCharacteristics\b""")
        return src.walkTopDown()
            .filter { it.isFile && it.extension == "kt" }
            .map { it to it.readText() }
            .filterNot { (_, text) -> central.containsMatchIn(text) }
            .associate { (f, text) -> f.name to ref.findAll(text).map { it.groupValues[1] }.toSet() - "SERVICE_ID" }
            .filterValues { it.isNotEmpty() }
    }

    // @verifies REQ-SW03-44
    @Test fun every_characteristic_the_client_code_names_is_in_the_discovery_list() {
        val referenced = referencedByClient()
        // Positive control: the scan finds the manager and the uses it is known to make, so an empty scan cannot pass.
        val manager = assertNotNull(referenced["NeurOneGattManager.kt"], "the scan did not find NeurOneGattManager.kt; it found ${referenced.keys}")
        assertTrue(manager.containsAll(setOf("SESSION_PAUSE_ID", "STEALTH_ID", "DEVICE_SERIAL_ID", "PROTOCOL_UPLOAD_ID")), "the scan missed known uses: $manager")

        val discoveredNames = discovery.mapNotNull(names::get).toSet()
        val missing = referenced.flatMap { (file, ids) -> (ids - discoveredNames).map { "$it ($file)" } }
        assertTrue(missing.isEmpty(), "used by the shared GATT client but not in NeurOneGattManager.DISCOVERY_IDS, so never resolved on iOS or the web: $missing")
    }

    private class RecordingCentral : BleCentral {
        override var adapterState: AdapterState = AdapterState.ON
        val touched = mutableSetOf<UUID>()
        override fun setListener(listener: BleCentralListener) {}
        override fun startScan(serviceUuid: UUID) {}
        override fun stopScan() {}
        override fun connect(deviceId: String) {}
        override fun disconnect() {}
        override fun discoverCharacteristics(serviceUuid: UUID, uuids: List<UUID>) {}
        override fun enableNotifications(uuid: UUID) { touched += uuid }
        override fun read(uuid: UUID) { touched += uuid }
        override fun write(uuid: UUID, value: ByteArray) { touched += uuid }
    }

    // @verifies REQ-SW03-44
    @Test fun every_characteristic_the_manager_reads_writes_or_subscribes_to_is_in_the_discovery_list() = runTest {
        val central = RecordingCentral()
        val manager = NeurOneGattManager(central, TestScope(testScheduler))
        manager.onConnected("hub")
        // The hub publishes everything the app knows of, so no use is skipped for a characteristic it did not find.
        manager.onCharacteristicsDiscovered(names.keys - UUID.fromString(GattUuidStrings.SERVICE_ID))
        // The encrypted-only read succeeds, which opens the writes held behind it.
        manager.onCharacteristicRead(UUID.fromString(GattUuidStrings.DEVICE_SERIAL_ID), ByteArray(32) { 1 })

        manager.requestUploadCheck()
        manager.requestPauseLimit(); manager.writePauseLimit(60)
        manager.requestPpxConfig(); manager.writePpxConfig(stopOnOccipitalOnly = true, manualOverride = false)
        manager.requestPpxSensitivity(); manager.writePpxSensitivity(0)
        manager.requestCardiacSensitivity(); manager.writeCardiacSensitivity(0)
        manager.requestStealth(); manager.desiredStealth = true
        manager.activeUserTag = 7L
        manager.requestEncryptedRead()
        manager.writeProtocolChunk(byteArrayOf(0))
        manager.requestSessionStop(); manager.requestSessionPause(); manager.requestSessionPanic(); manager.requestSessionResume()
        manager.requestEdfDownload(1L)
        manager.sendOtaCommand(OtaOpcode.ABORT, ByteArray(0))
        manager.sendCalibration(CalibrationOpcode.IMPEDANCE_CHECK)
        manager.sendCervicalReenableConfirm()
        manager.requestConsumableReset(0)

        // Positive control: the drive reached the writes a missing discovery entry used to drop on iOS.
        for (id in listOf(GattUuidStrings.SESSION_PAUSE_ID, GattUuidStrings.STEALTH_ID, GattUuidStrings.PAUSE_LIMIT_ID)) {
            assertTrue(UUID.fromString(id) in central.touched, "the drive did not reach ${names[UUID.fromString(id)]}")
        }
        val missing = (central.touched - discovery).map { names[it] ?: it.toString() }
        assertTrue(missing.isEmpty(), "read, written or subscribed to but not in NeurOneGattManager.DISCOVERY_IDS: $missing")
    }
}
