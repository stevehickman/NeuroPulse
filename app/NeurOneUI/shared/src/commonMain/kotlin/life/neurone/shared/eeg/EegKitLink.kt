package life.neurone.shared.eeg

import kotlinx.coroutines.flow.StateFlow
import life.neurone.shared.ble.NeurOneGattManager

/**
 * The radio link to an EEG kit: whole messages each way, and nothing about what is in them. It is trusted with nothing (`REQ-SIMFW-40`):
 * every message is the pairing's, the session's or sealed, and the shared core refuses the rest.
 */
interface EegKitLink {
    /** True while a kit is linked, for a screen. [listen] tells the model, which must not miss a link that went and came back. */
    val present: StateFlow<Boolean>

    /** True when what is linked is a program and not a kit: every frame then says so, whatever its messages say (`REQ-SW03-88` (b)). */
    val simulated: Boolean

    /** The longest message the link carries now. */
    val writeLength: Int

    /** Where each message from the kit goes, and each time the kit's link comes or goes; in order, on the app's main thread. */
    fun listen(message: (ByteArray) -> Unit, linked: (Boolean) -> Unit)

    fun send(message: ByteArray)
}

/** The kit over Bluetooth, through the app's one GATT connection. */
class GattEegKitLink(private val gatt: NeurOneGattManager, override val simulated: Boolean) : EegKitLink {
    override val present: StateFlow<Boolean> get() = gatt.eegKitPresent
    override val writeLength: Int get() = gatt.writeLength
    override fun listen(message: (ByteArray) -> Unit, linked: (Boolean) -> Unit) {
        gatt.onEegKitMessage = message
        gatt.onEegKitLinked = linked
    }
    override fun send(message: ByteArray) = gatt.writeEegKit(message)
}
