package life.neurone.shared

import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.staticCompositionLocalOf

// Keeping a screen out of screenshots, screen recording and the app switcher (REQ-SW03-36 (b), (c); NP-PRIV-ANALYSIS-006 F-12).
// The screens are written once, here; whether the window can be kept out of capture is the host's. A screen that shows the recovery
// code, a backup, consent choices or the session history calls KeepOffScreenCapture, and the host's window is kept out of capture
// for as long as any such screen is on show.

/**
 * The host's switch for keeping the app's window out of screenshots, screen recording and the app switcher's thumbnail. Android sets
 * `FLAG_SECURE`. A host with no such switch supplies none, and the screens still draw.
 */
fun interface ScreenCaptureBlocker {
    fun setBlocked(blocked: Boolean)
}

/** Keeps the window out of capture, through the host's switch, while some screen asks ([HeldSwitch]). */
class ScreenCaptureGuard(blocker: ScreenCaptureBlocker?) : HeldSwitch({ blocker?.setBlocked(it) }) {
    /** Whether some screen is holding the window out of capture now. */
    val blocked: Boolean get() = held
}

/** The guard of the app on show. The default guard has no host switch, for a screen drawn outside the app (a test, a preview). */
val LocalScreenCaptureGuard = staticCompositionLocalOf { ScreenCaptureGuard(null) }

/** Keep the window out of screenshots, screen recording and the app switcher for as long as the calling screen is on show. */
@Composable
fun KeepOffScreenCapture() {
    val guard = LocalScreenCaptureGuard.current
    DisposableEffect(guard) {
        val release = guard.hold()
        onDispose { release() }
    }
}
