package life.neurone.app

/**
 * The decision half of [AndroidScreenCaptureBlocker] (`REQ-SW03-36` (c)), kept free of Android types so the `:app` JVM unit tests can
 * run it: which windows are live, whether capture is blocked, and which window's secure flag to set or clear when either changes.
 * [W] is the window's owner (an `Activity` on Android, a stand-in in the tests); [setSecure] sets the flag when handed true and
 * clears it when handed false. Main thread only, as the activity callbacks and the composition's effects are.
 */
internal class SecureWindows<W>(private val setSecure: (window: W, secure: Boolean) -> Unit) {
    private val live = mutableSetOf<W>()

    /** Whether capture is blocked now. */
    var blocked = false
        private set

    /** Block or release capture, and set or clear the flag on every live window to match. */
    fun setBlocked(blocked: Boolean) {
        this.blocked = blocked
        live.forEach { setSecure(it, blocked) }
    }

    /** A window was created; it takes the current state, so one created while blocked (a rotation's new activity) is secure. */
    fun created(window: W) {
        live += window
        setSecure(window, blocked)
    }

    /** A window was destroyed; it is forgotten and never touched again. */
    fun destroyed(window: W) {
        live -= window
    }
}
