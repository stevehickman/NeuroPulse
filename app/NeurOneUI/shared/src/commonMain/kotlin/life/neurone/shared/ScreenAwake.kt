package life.neurone.shared

import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.staticCompositionLocalOf

// Keeping the screen on while two phones move a person's data and nobody touches either (SWR-MG-10). A phone that locks itself takes the
// app out of the foreground, and the link to the other phone goes with it. The screens say when, here; the switch is the host's.

/**
 * The host's switch for keeping the screen from going dark by itself. It does not keep the person from turning it off, nor the app in the
 * foreground. A host with no such switch supplies none, and the screens still draw.
 */
fun interface ScreenKeeper {
    fun setKeptOn(on: Boolean)
}

/** Keeps the screen on, through the host's switch, while some screen asks ([HeldSwitch]). */
class ScreenAwakeGuard(keeper: ScreenKeeper?) : HeldSwitch({ keeper?.setKeptOn(it) })

/** The guard of the app on show. The default guard has no host switch, for a screen drawn outside the app (a test, a preview). */
val LocalScreenAwakeGuard = staticCompositionLocalOf { ScreenAwakeGuard(null) }

/** Keep the phone's screen on for as long as the caller is on show. */
@Composable
fun KeepScreenOn() {
    val guard = LocalScreenAwakeGuard.current
    DisposableEffect(guard) {
        val release = guard.hold()
        onDispose { release() }
    }
}
