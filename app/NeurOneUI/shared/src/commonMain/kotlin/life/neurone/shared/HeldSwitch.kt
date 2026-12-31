package life.neurone.shared

/**
 * A switch of the host's that is on for as long as some screen asks for it. It counts the screens and turns [switch] on with the first and
 * off after the last. Counting, not a flag, because the next screen is composed before the last one is disposed: with a flag, the screen
 * that leaves would turn the switch off under the one that arrives.
 */
open class HeldSwitch(private val switch: (on: Boolean) -> Unit) {
    private var holds = 0

    /** Whether some screen holds the switch on now. */
    val held: Boolean get() = holds > 0

    /** Hold the switch on until the returned action runs. Running it again does nothing. */
    fun hold(): () -> Unit {
        if (holds++ == 0) switch(true)
        var released = false
        return {
            if (!released) {
                released = true
                if (--holds == 0) switch(false)
            }
        }
    }
}
