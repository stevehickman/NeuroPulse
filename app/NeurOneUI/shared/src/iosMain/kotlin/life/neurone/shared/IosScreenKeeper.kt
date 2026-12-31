package life.neurone.shared

import platform.UIKit.UIApplication

/**
 * Keeps the screen from going dark by itself while the shared app asks (`SWR-MG-10`): the app's idle timer. The shared screens ask through
 * [KeepScreenOn], on the main thread, where the composition's effects run.
 */
internal object IosScreenKeeper : ScreenKeeper {
    override fun setKeptOn(on: Boolean) {
        UIApplication.sharedApplication.idleTimerDisabled = on
    }
}
