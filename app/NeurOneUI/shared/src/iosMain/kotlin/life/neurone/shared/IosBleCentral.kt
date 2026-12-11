package life.neurone.shared

import kotlinx.cinterop.ExperimentalForeignApi
import kotlinx.cinterop.ObjCSignatureOverride
import life.neurone.core.common.UUID
import life.neurone.core.protocol.BleTransfer
import life.neurone.shared.ble.AdapterState
import life.neurone.shared.ble.BleCentral
import life.neurone.shared.ble.BleCentralListener
import life.neurone.shared.ble.onReadResult
import life.neurone.shared.ble.onWriteResult
import platform.CoreBluetooth.CBCentralManager
import platform.CoreBluetooth.CBCentralManagerDelegateProtocol
import platform.CoreBluetooth.CBCharacteristic
import platform.CoreBluetooth.CBCharacteristicWriteWithResponse
import platform.CoreBluetooth.CBManagerStatePoweredOff
import platform.CoreBluetooth.CBManagerStatePoweredOn
import platform.CoreBluetooth.CBManagerStateUnauthorized
import platform.CoreBluetooth.CBPeripheral
import platform.CoreBluetooth.CBPeripheralDelegateProtocol
import platform.CoreBluetooth.CBService
import platform.CoreBluetooth.CBUUID
import platform.Foundation.NSData
import platform.Foundation.NSError
import platform.Foundation.NSNumber
import platform.darwin.NSObject

/**
 * The Apple [BleCentral], over CoreBluetooth: a `CBCentralManager` and the one hub peripheral, driven by the same
 * state machine (`NeurOneGattManager`) every other platform uses. This class only translates: scan, connect,
 * discover, notify, read and write go down, and the delegate callbacks come back as [BleCentralListener] calls.
 *
 * Callbacks arrive on the main queue (the manager is created with none), the same thread Compose runs on, so the
 * manager's state flows need no hop. Written without a macOS host to compile it on (`OI-UI-KMP-06`).
 */
@OptIn(ExperimentalForeignApi::class)
class IosBleCentral : BleCentral {

    // The delegate callbacks live in [HubDelegate]: Kotlin/Native does not allow one class to have both a Kotlin interface
    // ([BleCentral]) and Objective-C supertypes. The manager holds its delegate weakly, so this keeps the strong reference.
    internal var listener: BleCentralListener? = null
    internal var peripheral: CBPeripheral? = null
    internal var wantedCharacteristics: List<CBUUID> = emptyList()
    internal val characteristics = mutableMapOf<String, CBCharacteristic>()
    private val delegate = HubDelegate(this)
    private val manager: CBCentralManager = CBCentralManager(delegate = delegate, queue = null)

    override val adapterState: AdapterState
        get() = when (manager.state) {
            CBManagerStatePoweredOn -> AdapterState.ON
            CBManagerStatePoweredOff -> AdapterState.OFF
            CBManagerStateUnauthorized -> AdapterState.UNAUTHORIZED
            else -> AdapterState.UNKNOWN
        }

    override fun setListener(listener: BleCentralListener) {
        this.listener = listener
    }

    override fun refresh() {
        listener?.onAdapterStateChanged(adapterState)
    }

    // ── Down: BleCentral ─────────────────────────────────────────────────

    override fun startScan(serviceUuid: UUID) {
        manager.scanForPeripheralsWithServices(listOf(CBUUID.UUIDWithString(serviceUuid.toString())), options = null)
    }

    override fun stopScan() {
        manager.stopScan()
    }

    override fun connect(deviceId: String) {
        peripheral?.let { manager.connectPeripheral(it, options = null) }
    }

    override fun disconnect() {
        peripheral?.let { manager.cancelPeripheralConnection(it) }
    }

    override fun discoverCharacteristics(serviceUuid: UUID, uuids: List<UUID>) {
        wantedCharacteristics = uuids.map { CBUUID.UUIDWithString(it.toString()) }
        peripheral?.discoverServices(listOf(CBUUID.UUIDWithString(serviceUuid.toString())))
    }

    override fun enableNotifications(uuid: UUID) {
        val p = peripheral ?: return
        characteristics[uuid.toString()]?.let { p.setNotifyValue(true, forCharacteristic = it) }
    }

    override fun read(uuid: UUID) {
        val p = peripheral ?: return
        characteristics[uuid.toString()]?.let { p.readValueForCharacteristic(it) }
    }

    // What CoreBluetooth says a write with response carries now (the negotiated MTU less 3); 20 before a peripheral is connected (OI-SIMFW-63).
    override val writeLength: Int
        get() = peripheral?.maximumWriteValueLengthForType(CBCharacteristicWriteWithResponse)?.toInt() ?: BleTransfer.ATT_DEFAULT_WRITE_LENGTH

    override fun write(uuid: UUID, value: ByteArray) {
        val p = peripheral ?: return
        characteristics[uuid.toString()]?.let {
            p.writeValue(value.toNSData(), forCharacteristic = it, type = CBCharacteristicWriteWithResponse)
        }
    }
}

/** The CoreBluetooth callbacks, translated into [BleCentralListener] calls on [owner]. */
@OptIn(ExperimentalForeignApi::class)
private class HubDelegate(private val owner: IosBleCentral) : NSObject(), CBCentralManagerDelegateProtocol, CBPeripheralDelegateProtocol {

    // ── Up: CBCentralManagerDelegate ─────────────────────────────────────

    override fun centralManagerDidUpdateState(central: CBCentralManager) {
        owner.listener?.onAdapterStateChanged(owner.adapterState)
    }

    override fun centralManager(
        central: CBCentralManager,
        didDiscoverPeripheral: CBPeripheral,
        advertisementData: Map<Any?, *>,
        RSSI: NSNumber,
    ) {
        owner.peripheral = didDiscoverPeripheral.also { it.delegate = this }
        owner.listener?.onDeviceFound(didDiscoverPeripheral.identifier.UUIDString)
    }

    override fun centralManager(central: CBCentralManager, didConnectPeripheral: CBPeripheral) {
        owner.listener?.onConnected(didConnectPeripheral.identifier.UUIDString)
    }

    @ObjCSignatureOverride
    override fun centralManager(central: CBCentralManager, didDisconnectPeripheral: CBPeripheral, error: NSError?) {
        owner.characteristics.clear()
        owner.listener?.onDisconnected(didDisconnectPeripheral.identifier.UUIDString)
    }

    @ObjCSignatureOverride
    override fun centralManager(central: CBCentralManager, didFailToConnectPeripheral: CBPeripheral, error: NSError?) {
        // A failed connect is a disconnect to the manager: it rescans after its two-second delay.
        owner.listener?.onDisconnected(didFailToConnectPeripheral.identifier.UUIDString)
    }

    // ── Up: CBPeripheralDelegate ─────────────────────────────────────────

    override fun peripheral(peripheral: CBPeripheral, didDiscoverServices: NSError?) {
        peripheral.services?.filterIsInstance<CBService>()?.forEach {
            peripheral.discoverCharacteristics(owner.wantedCharacteristics, forService = it)
        }
    }

    override fun peripheral(peripheral: CBPeripheral, didDiscoverCharacteristicsForService: CBService, error: NSError?) {
        didDiscoverCharacteristicsForService.characteristics?.filterIsInstance<CBCharacteristic>()?.forEach {
            owner.characteristics[it.UUID.UUIDString.lowercase()] = it
        }
        owner.listener?.onCharacteristicsDiscovered(owner.characteristics.keys.map(UUID::fromString).toSet())
    }

    @ObjCSignatureOverride
    override fun peripheral(peripheral: CBPeripheral, didUpdateValueForCharacteristic: CBCharacteristic, error: NSError?) {
        val c = didUpdateValueForCharacteristic
        owner.listener?.onCoreBluetoothValue(c.UUID, c.value, c.isNotifying, error)
    }

    @ObjCSignatureOverride
    override fun peripheral(peripheral: CBPeripheral, didWriteValueForCharacteristic: CBCharacteristic, error: NSError?) {
        owner.listener?.onCoreBluetoothWrite(didWriteValueForCharacteristic.UUID, error)
    }
}

// What the delegate does with CoreBluetooth's answer to a read or a write, apart from the delegate so the iOS tests can run it on
// the platform's own types without a radio (OI-PRIV-17); a CBPeripheral cannot be made in a test. Both go through BleLinkResults,
// where the rule every central shares is written once.

/**
 * The answer to a read, or a notification: CoreBluetooth delivers both through `didUpdateValueForCharacteristic`. An error is a
 * refused read (an encrypted-only characteristic on an unpaired link), reported as a failure and never as a value: `value` still
 * holds the last one, and passing it on would open the upload gate. The error's text is not kept. [notifying] is the
 * characteristic's `isNotifying`. A value on a characteristic the app has not subscribed to can only answer a read, so it is
 * reported as a read, which is what clears the pairing notice once the serial reads (`REQ-SW03-15`); on a subscribed one a read
 * and a notification cannot be told apart, and the value is reported as a change, which the manager treats alike.
 */
internal fun BleCentralListener.onCoreBluetoothValue(uuid: CBUUID, value: NSData?, notifying: Boolean, error: NSError?) {
    val id = UUID.fromString(uuid.UUIDString)
    when {
        error != null -> onReadResult(id, ByteArray(0), succeeded = false)
        value == null -> Unit
        notifying -> onCharacteristicChanged(id, value.toByteArray())
        else -> onReadResult(id, value.toByteArray(), succeeded = true)
    }
}

/** The answer to a write with response, given once: an error is a refused write. Only the characteristic is reported. */
internal fun BleCentralListener.onCoreBluetoothWrite(uuid: CBUUID, error: NSError?) {
    onWriteResult(UUID.fromString(uuid.UUIDString), succeeded = error == null)
}
