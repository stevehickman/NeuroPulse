package life.neurone.app

import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertTrue

/**
 * Which windows [AndroidScreenCaptureBlocker] sets `FLAG_SECURE` on, and when (`REQ-SW03-36` (c); NP-PRIV-ANALYSIS-006 F-12). The
 * decision is [SecureWindows]; a recording stand-in takes the place of an activity's window, so the test runs on the JVM with no
 * Android framework. That the flag call reaches a real window, and that the window is then kept out of capture, is not shown here.
 */
class SecureWindowsTest {
    /** A window's flag as the last call left it; a window never touched is absent. */
    private class Window(val name: String) {
        var secure: Boolean? = null
        var calls = 0
    }

    private fun windows() = SecureWindows<Window> { w, secure ->
        w.secure = secure
        w.calls++
    }

    // @verifies REQ-SW03-36#c
    @Test fun liveWindowsAreSecuredWhenBlockedAndClearedWhenReleased() {
        val tracker = windows()
        val a = Window("a")
        val b = Window("b")
        tracker.created(a)
        tracker.created(b)
        assertEquals(false, a.secure, "a window created while capture is allowed is left clear")
        assertEquals(false, b.secure)

        tracker.setBlocked(true)
        assertTrue(tracker.blocked)
        assertEquals(true, a.secure, "every live window takes the flag when capture is blocked")
        assertEquals(true, b.secure)

        tracker.setBlocked(false)
        assertFalse(tracker.blocked)
        assertEquals(false, a.secure, "every live window loses the flag when capture is released")
        assertEquals(false, b.secure)
    }

    // @verifies REQ-SW03-36#c
    @Test fun aWindowCreatedWhileBlockedIsSecuredAsOnARotation() {
        val tracker = windows()
        val before = Window("before rotation")
        tracker.created(before)
        tracker.setBlocked(true)

        // A rotation destroys the activity and creates a new one while the screen still holds the guard.
        tracker.destroyed(before)
        val after = Window("after rotation")
        tracker.created(after)
        assertEquals(true, after.secure, "the new activity's window is secure from creation, before any further request")

        tracker.setBlocked(false)
        assertEquals(false, after.secure, "and is cleared with the others when capture is released")
    }

    // @verifies REQ-SW03-36#c
    @Test fun aDestroyedWindowIsForgotten() {
        val tracker = windows()
        val gone = Window("gone")
        val kept = Window("kept")
        tracker.created(gone)
        tracker.created(kept)
        tracker.destroyed(gone)
        val callsAtDestroy = gone.calls

        tracker.setBlocked(true)
        tracker.setBlocked(false)
        assertEquals(callsAtDestroy, gone.calls, "a destroyed window is never touched again")
        assertEquals(false, gone.secure)
        assertEquals(false, kept.secure)
        assertEquals(3, kept.calls, "created, blocked, released")
    }
}
