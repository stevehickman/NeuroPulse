package life.neurone.shared

import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import life.neurone.shared.eeg.EegKitLink
import java.io.DataInputStream
import java.io.DataOutputStream

/**
 * The pretend EEG kit of the tests (`common/npps-channel/examples/pretend_kit.rs`, which lists the commands): the kit's end of the
 * real channel in a process of its own, and a clock the test moves. **No person and no amplifier is behind it**, so [simulated] is
 * true unless a test is about the label itself. Messages wait in [waiting] until [deliver], as they do on a radio.
 */
class PretendEegKit(override var simulated: Boolean = true) : EegKitLink, AutoCloseable {
    private val process = ProcessBuilder(System.getProperty("life.neurone.pretendKit")).redirectError(ProcessBuilder.Redirect.INHERIT).start()
    private val out = DataOutputStream(process.outputStream.buffered())
    private val input = DataInputStream(process.inputStream.buffered())
    private var message: (ByteArray) -> Unit = {}
    private var linked: (Boolean) -> Unit = {}

    override val present = MutableStateFlow(true)
    override var writeLength = 244
    var now = 10_000L

    /** What the kit refused, in its own words. */
    val refused = mutableListOf<String>()

    /** What the app sent, and what the kit sent that has not been delivered. */
    val sent = mutableListOf<ByteArray>()
    val waiting = ArrayDeque<ByteArray>()

    init {
        command('r', ByteArray(32) { it.toByte() })
    }

    override fun listen(message: (ByteArray) -> Unit, linked: (Boolean) -> Unit) {
        this.message = message
        this.linked = linked
    }

    override fun send(message: ByteArray) {
        sent += message
        command('m', message)
    }

    fun command(letter: Char, body: ByteArray = ByteArray(0)) {
        out.writeByte(letter.code)
        out.writeShort(body.size)
        out.write(body)
        out.flush()
        while (true) {
            val answer = input.readByte().toInt().toChar()
            val bytes = ByteArray(input.readUnsignedShort()).also(input::readFully)
            when (answer) {
                'm' -> waiting += bytes
                'x' -> refused += bytes.decodeToString()
                else -> return
            }
        }
    }

    /** Hand over what is waiting, and what that brings. */
    fun deliver() {
        while (waiting.isNotEmpty()) message(waiting.removeFirst())
    }

    fun inject(bytes: ByteArray) = message(bytes)

    fun pressPairing() = command('w')

    /** [seconds] of signal, a tenth at a time, the clock moving with it. */
    fun signal(seconds: Double, source: Int = ELECTRODES) = repeat((seconds * 10).toInt()) {
        now += 100
        command('s', byteArrayOf(source.toByte(), 0, 50))
        deliver()
    }

    /** [samples] the kit measured and the radio lost. */
    fun lose(samples: Int) {
        now += samples * 2
        command('l', byteArrayOf((samples shr 8).toByte(), samples.toByte()))
    }

    fun takeOff(channel: Int) = command('o', byteArrayOf(channel.toByte()))

    fun resistance(channel: Int, kohm: Int) = command('c', byteArrayOf(channel.toByte(), (kohm shr 8).toByte(), kohm.toByte()))

    fun link(up: Boolean) {
        waiting.clear()
        present.value = up
        linked(up)
    }

    override fun close() {
        process.destroy()
    }

    companion object {
        const val CODE = "3141 5926"
        const val ELECTRODES = 1
        const val TEST_SIGNAL = 2
        const val CONTACT_CHECK = 3
    }
}
