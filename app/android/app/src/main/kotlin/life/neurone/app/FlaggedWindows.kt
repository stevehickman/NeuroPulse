package life.neurone.app

/**
 * The decision half of [AndroidWindowFlag], kept free of Android types so the `:app` JVM unit tests can run it: which windows are live,
 * whether the flag is on, and which window's flag to set or clear when either changes. [W] is the window's owner (an `Activity` on Android,
 * a stand-in in the tests); [setFlag] sets the flag when handed true and clears it when handed false. Main thread only, as the activity
 * callbacks and the composition's effects are.
 */
internal class FlaggedWindows<W>(private val setFlag: (window: W, on: Boolean) -> Unit) {
    private val live = mutableSetOf<W>()

    /** Whether the flag is on now. */
    var on = false
        private set

    /** Turn the flag on or off, on every live window. */
    fun set(on: Boolean) {
        this.on = on
        live.forEach { setFlag(it, on) }
    }

    /** A window was created; it takes the current state, so one created while the flag is on (a rotation's new activity) has it. */
    fun created(window: W) {
        live += window
        setFlag(window, on)
    }

    /** A window was destroyed; it is forgotten and never touched again. */
    fun destroyed(window: W) {
        live -= window
    }
}
