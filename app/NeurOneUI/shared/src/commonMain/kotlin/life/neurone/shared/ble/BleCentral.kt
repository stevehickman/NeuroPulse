package life.neurone.shared.ble

import life.neurone.core.common.UUID
import life.neurone.core.protocol.BleTransfer

// BLE central abstraction — port of BLECentral.swift from the retired SwiftUI app. Decouples
// NeurOneGattManager from every platform Bluetooth API (android.bluetooth, CoreBluetooth, Web Bluetooth) so connection logic is
// unit-testable without hardware (parity with the BLECentralManager of the retired SwiftUI app
// protocol + MockBLECentral pattern).

enum class AdapterState { UNKNOWN, OFF, UNAUTHORIZED, ON }

enum class ConnectionState { DISCONNECTED, SCANNING, CONNECTING, CONNECTED }

/**
 * What a central reports. **Every call comes on the app's main thread** (the thread of the app scope's dispatcher), one at a time,
 * in the order the platform reported the events (`REQ-SW03-85`). The listener is `NeurOneGattManager`, which, like every store it
 * writes, is used from that thread only and holds no lock: a call from another thread would run its read-modify-writes alongside a
 * screen's. A central whose platform reports elsewhere moves the call there: Android asks for its GATT callbacks on the main
 * looper, and the desktop's event thread posts each event to the main thread. CoreBluetooth (a manager made with no queue) and
 * the browser report on it already.
 */
interface BleCentralListener {
    fun onAdapterStateChanged(state: AdapterState)
    fun onDeviceFound(deviceId: String)
    fun onConnected(deviceId: String)
    fun onDisconnected(deviceId: String)
    fun onCharacteristicsDiscovered(characteristics: Set<UUID>)
    fun onCharacteristicChanged(uuid: UUID, value: ByteArray)
    fun onCharacteristicRead(uuid: UUID, value: ByteArray)

    /**
     * A read the link refused. On an encrypted characteristic (`NP_GATT_PROP_ENC`) of an unpaired link this is the
     * pairing signal; a central that cannot tell a failed read from a slow one never calls it.
     */
    fun onCharacteristicReadFailed(uuid: UUID) {}

    /**
     * A write the link refused, or one the central could not send. On an encrypted characteristic of an unpaired link this
     * is the hub's refusal (ATT 0x0F); a central that cannot tell a refused write from one still in flight never calls it
     * (`OI-PRIV-16`).
     */
    fun onCharacteristicWriteFailed(uuid: UUID) {}
}

interface BleCentral {
    val adapterState: AdapterState
    fun setListener(listener: BleCentralListener)
    fun startScan(serviceUuid: UUID)
    fun stopScan()
    fun connect(deviceId: String)
    fun disconnect()
    fun discoverCharacteristics(serviceUuid: UUID, uuids: List<UUID>)
    fun enableNotifications(uuid: UUID)
    fun read(uuid: UUID)
    fun write(uuid: UUID, value: ByteArray)

    /**
     * The longest write the link carries now: the negotiated ATT_MTU less 3 bytes (a write request's payload). A central that has
     * negotiated none, or cannot tell, answers the default ATT_MTU's 20, which the upload works at (OI-SIMFW-63). The caller cuts
     * the protocol upload at this size, to at most 512 (the hub characteristic's ceiling).
     */
    val writeLength: Int get() = BleTransfer.ATT_DEFAULT_WRITE_LENGTH

    /**
     * Re-read the adapter state after the user changed something outside the app (granted a
     * runtime permission, turned Bluetooth on). A central with nothing to re-read ignores it.
     */
    fun refresh() {}

    /** True when this central keeps a remembered hub that [forgetHub] would clear. */
    val canForgetHub: Boolean get() = false

    /** Clears the remembered hub, so the next one found is taken at once. A central that remembers none ignores it. */
    fun forgetHub() {}

    /**
     * The store the remembered hub's id is kept in: the app's protected store, which seals it at rest (`ble.last-hub-id` is a
     * per-install key, `SWR-MG-16`). Called once, before anything else is done with the central, by the app once it has opened that
     * store. A central that remembers no hub ignores it; one that was given a store of its own replaces it, since reading the
     * host's raw store would see the sealed value as it is on disk.
     */
    fun useIdentityStore(store: life.neurone.core.common.KeyValueStore) {}
}
