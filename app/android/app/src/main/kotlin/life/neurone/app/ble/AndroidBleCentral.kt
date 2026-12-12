package life.neurone.app.ble

import android.Manifest
import android.annotation.SuppressLint
import android.bluetooth.BluetoothAdapter
import android.bluetooth.BluetoothDevice
import android.bluetooth.BluetoothGatt
import android.bluetooth.BluetoothGattCharacteristic
import android.bluetooth.BluetoothGattDescriptor
import android.bluetooth.BluetoothManager
import android.bluetooth.BluetoothProfile
import android.bluetooth.le.ScanCallback
import android.bluetooth.le.ScanFilter
import android.bluetooth.le.ScanResult
import android.bluetooth.le.ScanSettings
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.content.pm.PackageManager
import android.os.Build
import android.os.Handler
import android.os.Looper
import android.os.ParcelUuid
import androidx.core.content.ContextCompat
import java.util.UUID
import life.neurone.core.protocol.BleTransfer
import life.neurone.shared.ble.BleCentral
import life.neurone.shared.ble.BleCentralListener
import life.neurone.shared.ble.AdapterState
import life.neurone.shared.ble.onReadResult
import life.neurone.shared.ble.onWriteResult
import life.neurone.core.common.UUID as CoreUuid

// Real Android implementation of BleCentral (parity with the BLECentralManager of the retired SwiftUI app over
// CoreBluetooth). Drives BluetoothLeScanner + BluetoothGatt; NeurOneGattManager (the
// listener) owns the scan→connect→discover→notify state machine. Permission-aware:
// `adapterState` reports UNAUTHORIZED until BLUETOOTH_SCAN/CONNECT are granted, so the
// manager never scans before the user grants runtime permission. Cannot be unit-tested
// here (needs a device/adapter); MockBleCentral covers the manager's logic in :core-style
// app tests. OI-AND-BLE-01.
@SuppressLint("MissingPermission") // guarded by hasBlePermissions() before every BLE call
class AndroidBleCentral(private val context: Context) : BleCentral {

    private companion object {
        // Client Characteristic Configuration Descriptor (enables notifications).
        val CCCD_UUID: UUID = UUID.fromString("00002902-0000-1000-8000-00805F9B34FB")

        // The largest ATT_MTU Android asks for: 517 is the ceiling of the specification (Core v5.3 Vol 3 Part F §3.2.8); the hub takes
        // writes of 1 to 512 bytes and the app cuts at the MTU less 3, to at most 512.
        const val MAX_ATT_MTU = 517

        // The ATT_MTU of a link before any exchange: 23, the LE default (Core v5.3 Vol 3 Part F §3.2.8).
        const val DEFAULT_ATT_MTU = 23
    }

    private val bluetoothManager: BluetoothManager? =
        context.getSystemService(Context.BLUETOOTH_SERVICE) as? BluetoothManager
    private val adapter: BluetoothAdapter? = bluetoothManager?.adapter

    private var listener: BleCentralListener? = null
    private var scanning = false
    private var serviceUuid: UUID? = null

    // Every callback this class takes runs here: the GATT callbacks by the handler given to connectGatt, the scan results (the
    // scanner's own handler is the main looper) and the adapter broadcast (a receiver registered with no handler). So the listener,
    // the fields below and the commands the app sends all run on the main thread (REQ-SW03-85).
    private val mainHandler = Handler(Looper.getMainLooper())

    // The handle of the link in use. Every handle this class opens reports to gattCallback, so the handle a callback names is all that
    // tells a late callback from an earlier link apart: a callback from any other handle is not acted on (REQ-SW03-86). A handle let
    // go is disconnected and then closed. Main thread only.
    private val gatt = HeldGatt<BluetoothGatt> { g ->
        if (hasBlePermissions()) {
            g.disconnect()
            g.close()
        }
    }

    // The ATT_MTU of the link: DEFAULT_ATT_MTU until onMtuChanged says otherwise (OI-SIMFW-63). Main thread only.
    private var attMtu: Int = DEFAULT_ATT_MTU

    // Characteristics resolved after service discovery, keyed by UUID. Main thread only.
    private val characteristics: MutableMap<UUID, BluetoothGattCharacteristic> = mutableMapOf()

    // Re-notify the manager when Bluetooth is turned on/off at the OS level.
    private val adapterStateReceiver = object : BroadcastReceiver() {
        override fun onReceive(ctx: Context?, intent: Intent?) {
            if (intent?.action == BluetoothAdapter.ACTION_STATE_CHANGED) {
                listener?.onAdapterStateChanged(adapterState)
            }
        }
    }

    // MARK: BleCentral

    // A write request carries the MTU less 3 bytes; 20 at the default MTU, which the upload works at.
    override val writeLength: Int get() = (attMtu - BleTransfer.ATT_WRITE_OVERHEAD).coerceAtLeast(1)

    override val adapterState: AdapterState
        get() = when {
            adapter == null -> AdapterState.UNKNOWN
            !hasBlePermissions() -> AdapterState.UNAUTHORIZED
            !adapter.isEnabled -> AdapterState.OFF
            else -> AdapterState.ON
        }

    override fun setListener(listener: BleCentralListener) {
        this.listener = listener
        context.registerReceiver(
            adapterStateReceiver,
            IntentFilter(BluetoothAdapter.ACTION_STATE_CHANGED),
        )
    }

    /** Re-emit the current adapter state to the listener (call after a permission grant). */
    override fun refresh() {
        listener?.onAdapterStateChanged(adapterState)
    }

    override fun startScan(serviceUuid: CoreUuid) {
        val serviceUuid = serviceUuid.toJava()
        if (!hasBlePermissions() || scanning) return
        val scanner = adapter?.bluetoothLeScanner ?: return
        this.serviceUuid = serviceUuid
        val filter = ScanFilter.Builder().setServiceUuid(ParcelUuid(serviceUuid)).build()
        val settings = ScanSettings.Builder()
            .setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY)
            .build()
        scanning = true
        scanner.startScan(listOf(filter), settings, scanCallback)
    }

    override fun stopScan() {
        if (!scanning) return
        scanning = false
        if (hasBlePermissions()) adapter?.bluetoothLeScanner?.stopScan(scanCallback)
    }

    override fun connect(deviceId: String) {
        if (!hasBlePermissions()) return
        val device: BluetoothDevice = adapter?.getRemoteDevice(deviceId) ?: return
        // The handle held, and what this class knows of its link, go before the next is opened (REQ-SW03-86 (a)): left open, it
        // would keep its link and report into this one.
        forgetLink()
        gatt.replace {
            // The callbacks run on the main looper, in the order the stack reports them (REQ-SW03-85), and this runs there too, so the
            // new handle is held before any callback for it runs. Without a handler they run "on an un-specified background thread"
            // (BluetoothDevice.connectGatt), and the manager and the stores it writes are used from one thread only. PHY_LE_1M_MASK
            // is what the shorter overload passes, so only the thread changes.
            device.connectGatt(
                context, false, gattCallback, BluetoothDevice.TRANSPORT_LE, BluetoothDevice.PHY_LE_1M_MASK, mainHandler,
            )
        }
    }

    override fun disconnect() {
        gatt.drop()
        forgetLink()
    }

    override fun discoverCharacteristics(serviceUuid: CoreUuid, uuids: List<CoreUuid>) {
        this.serviceUuid = serviceUuid.toJava()
        if (hasBlePermissions()) gatt.handle?.discoverServices()
    }

    override fun enableNotifications(uuid: CoreUuid) {
        val char = characteristics[uuid.toJava()] ?: return
        val g = gatt.handle ?: return
        if (!hasBlePermissions()) return
        g.setCharacteristicNotification(char, true)
        val cccd = char.getDescriptor(CCCD_UUID) ?: return
        writeDescriptor(g, cccd, BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE)
    }

    override fun read(uuid: CoreUuid) {
        val char = characteristics[uuid.toJava()] ?: return
        if (hasBlePermissions()) gatt.handle?.readCharacteristic(char)
    }

    override fun write(uuid: CoreUuid, value: ByteArray) {
        val char = characteristics[uuid.toJava()] ?: return
        val g = gatt.handle ?: return
        if (!hasBlePermissions()) return
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            g.writeCharacteristic(char, value, BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT)
        } else {
            @Suppress("DEPRECATION")
            run {
                char.writeType = BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT
                char.value = value
                g.writeCharacteristic(char)
            }
        }
    }

    // MARK: Helpers

    private fun hasBlePermissions(): Boolean {
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.S) return true // pre-Android 12: normal perms
        return granted(Manifest.permission.BLUETOOTH_SCAN) && granted(Manifest.permission.BLUETOOTH_CONNECT)
    }

    private fun granted(permission: String): Boolean =
        ContextCompat.checkSelfPermission(context, permission) == PackageManager.PERMISSION_GRANTED

    // What this class knows of a link goes with its handle: the characteristics discovered on it and the ATT_MTU it negotiated.
    private fun forgetLink() {
        characteristics.clear()
        attMtu = DEFAULT_ATT_MTU
    }

    private fun writeDescriptor(g: BluetoothGatt, descriptor: BluetoothGattDescriptor, value: ByteArray) {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            g.writeDescriptor(descriptor, value)
        } else {
            @Suppress("DEPRECATION")
            run {
                descriptor.value = value
                g.writeDescriptor(descriptor)
            }
        }
    }

    // MARK: Callbacks

    private val scanCallback = object : ScanCallback() {
        override fun onScanResult(callbackType: Int, result: ScanResult) {
            listener?.onDeviceFound(result.device.address)
        }
    }

    // Every callback first asks whether it comes from the handle held (REQ-SW03-86): one from any other handle changes nothing here
    // and reaches nothing in the manager, and that handle is let go.
    private val gattCallback = object : android.bluetooth.BluetoothGattCallback() {
        override fun onConnectionStateChange(g: BluetoothGatt, status: Int, newState: Int) {
            // The handle held reporting its link down is acted on this once and let go, so nothing it reports later is
            // (REQ-SW03-86 (c)).
            if (!gatt.admit(g, linkDown = newState == BluetoothProfile.STATE_DISCONNECTED)) return
            when (newState) {
                BluetoothProfile.STATE_CONNECTED -> {
                    // Ask for the largest ATT_MTU first and tell the manager the hub is connected once the answer arrives, so its first
                    // GATT operations (discovery) do not collide with the MTU exchange. A refused request is not waited for.
                    attMtu = DEFAULT_ATT_MTU
                    if (!g.requestMtu(MAX_ATT_MTU)) listener?.onConnected(g.device.address)
                }
                BluetoothProfile.STATE_DISCONNECTED -> {
                    forgetLink()
                    listener?.onDisconnected(g.device.address)
                }
            }
        }

        override fun onMtuChanged(g: BluetoothGatt, mtu: Int, status: Int) {
            if (!gatt.admit(g)) return
            if (status == BluetoothGatt.GATT_SUCCESS) attMtu = mtu
            listener?.onConnected(g.device.address)
        }

        override fun onServicesDiscovered(g: BluetoothGatt, status: Int) {
            if (!gatt.admit(g)) return
            characteristics.clear()
            val service = serviceUuid?.let { g.getService(it) }
            service?.characteristics?.forEach { characteristics[it.uuid] = it }
            listener?.onCharacteristicsDiscovered(characteristics.keys.map { it.toCore() }.toSet())
        }

        // API 33+ delivers the value directly.
        override fun onCharacteristicChanged(
            g: BluetoothGatt,
            characteristic: BluetoothGattCharacteristic,
            value: ByteArray,
        ) {
            if (!gatt.admit(g)) return
            listener?.onCharacteristicChanged(characteristic.uuid.toCore(), value)
        }

        // Pre-33 delivers via characteristic.value.
        @Deprecated("Deprecated in API 33")
        @Suppress("DEPRECATION")
        override fun onCharacteristicChanged(g: BluetoothGatt, characteristic: BluetoothGattCharacteristic) {
            if (!gatt.admit(g)) return
            if (Build.VERSION.SDK_INT < Build.VERSION_CODES.TIRAMISU) {
                characteristic.value?.let { listener?.onCharacteristicChanged(characteristic.uuid.toCore(), it) }
            }
        }

        override fun onCharacteristicRead(
            g: BluetoothGatt,
            characteristic: BluetoothGattCharacteristic,
            value: ByteArray,
            status: Int,
        ) {
            if (!gatt.admit(g)) return
            // A refused read (an encrypted characteristic on a link the system has not bonded) is the pairing signal (OI-PRIV-16).
            listener?.onGattRead(characteristic.uuid, value, status)
        }

        // A write the hub refused, or that did not land: the manager is told, and nothing is written again here (OI-PRIV-16).
        override fun onCharacteristicWrite(g: BluetoothGatt, characteristic: BluetoothGattCharacteristic, status: Int) {
            if (!gatt.admit(g)) return
            listener?.onGattWrite(characteristic.uuid, status)
        }

        @Deprecated("Deprecated in API 33")
        @Suppress("DEPRECATION")
        override fun onCharacteristicRead(g: BluetoothGatt, characteristic: BluetoothGattCharacteristic, status: Int) {
            if (!gatt.admit(g)) return
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) return
            listener?.onGattRead(characteristic.uuid, characteristic.value ?: ByteArray(0), status)
        }
    }
}

/**
 * The one connection handle the Android central acts on, and what becomes of every other (`REQ-SW03-86`). Every handle the central
 * opens reports to the same callback object, so a late callback from an earlier link reaches the same code as one from the link in
 * use, and the handle a callback names is all that tells them apart. Kept apart from android.bluetooth so the unit tests can run it
 * with stand-in handles: a BluetoothGatt cannot be made in a test. Main thread only, like the central (`REQ-SW03-85`): [replace]
 * runs there and the callbacks are posted there, so a handle is held before any callback for it can run.
 *
 * [release] lets a handle go; the central disconnects it, then closes it. A handle may be released more than once: closing a closed
 * BluetoothGatt, or disconnecting one, does nothing, since both return at once when the client is no longer registered.
 */
internal class HeldGatt<G : Any>(private val release: (G) -> Unit) {
    /** The handle of the link in use, or null with none. */
    var handle: G? = null
        private set

    /** (a) Releases the handle held, if any, and only then opens the next with [open] and holds it: none, if [open] gives none. */
    fun replace(open: () -> G?) {
        drop()
        handle = open()
    }

    /** Releases the handle held, if any, and holds none. */
    fun drop() {
        val held = handle ?: return
        handle = null
        release(held)
    }

    /**
     * Whether a callback from [from] is acted on. (b) Only one from the handle held is: any other handle is released, and nothing it
     * reports is acted on. (c) The handle held reporting its link down ([linkDown]) is acted on that once and released, so nothing it
     * reports later is.
     */
    fun admit(from: G, linkDown: Boolean = false): Boolean {
        if (from !== handle) {
            release(from)
            return false
        }
        if (linkDown) drop()
        return true
    }
}

// What the GATT callback does with the status of a read or a write, apart from the callback so the unit tests can run it with the
// SDK's own status codes (OI-PRIV-17); a BluetoothGatt cannot be made in a test. Only GATT_SUCCESS is an answer: every other status,
// the encryption and authentication refusals included, is a failure. Both go through BleLinkResults, where the rule every central
// shares is written once, and only the characteristic is passed on.

/** The status of a read: a failed one is reported as a failure and never as a value, whatever value came with it. */
internal fun BleCentralListener.onGattRead(uuid: UUID, value: ByteArray, status: Int) {
    onReadResult(uuid.toCore(), value, succeeded = status == BluetoothGatt.GATT_SUCCESS)
}

/** The status of a write with response: a refused write, or one that did not land, is reported; nothing is written again here. */
internal fun BleCentralListener.onGattWrite(uuid: UUID, status: Int) {
    onWriteResult(uuid.toCore(), succeeded = status == BluetoothGatt.GATT_SUCCESS)
}

private fun CoreUuid.toJava(): UUID = UUID(mostSignificantBits, leastSignificantBits)

private fun UUID.toCore(): CoreUuid = CoreUuid(mostSignificantBits, leastSignificantBits)
