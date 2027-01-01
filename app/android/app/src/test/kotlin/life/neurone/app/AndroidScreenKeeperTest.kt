package life.neurone.app

import android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON
import android.view.WindowManager.LayoutParams.FLAG_SECURE
import kotlin.test.Test
import kotlin.test.assertEquals

/**
 * Which flag keeps the screen on during a direct move, on which windows and when (`SWR-MG-10`). An `Int` of flags takes the place of an
 * activity's window, so the test runs on the JVM with no Android framework. That a real window then stays lit is not shown here.
 */
class AndroidScreenKeeperTest {
    private class Window(var flags: Int = FLAG_SECURE)

    private val flag = AndroidScreenKeeper().flag
    private val windows = FlaggedWindows<Window> { w, on -> w.flags = if (on) w.flags or flag else w.flags and flag.inv() }

    // @verifies SWR-MG-10
    @Test fun theScreenIsKeptOnAlsoInTheWindowOfAPhoneThatWasTurnedAndGoesDarkAgainAfterwards() {
        val before = Window()
        windows.created(before)
        assertEquals(FLAG_SECURE, before.flags, "a window is left to go dark until the app asks")

        windows.set(true)
        assertEquals(FLAG_SECURE or FLAG_KEEP_SCREEN_ON, before.flags, "and is kept on beside being kept out of screenshots")

        windows.destroyed(before)
        val turned = Window()
        windows.created(turned)
        assertEquals(FLAG_SECURE or FLAG_KEEP_SCREEN_ON, turned.flags)

        windows.set(false)
        assertEquals(FLAG_SECURE, turned.flags, "the move is over, and the window is still kept out of screenshots")
    }
}
