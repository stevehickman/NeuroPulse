package life.neurone.app

import android.view.WindowManager
import life.neurone.shared.ScreenKeeper

/**
 * Keeps the screen from going dark by itself while the shared app asks (`SWR-MG-10`): `FLAG_KEEP_SCREEN_ON` on every window
 * ([AndroidWindowFlag]). It needs no permission, and the system ignores it on a window that is not on show. The shared screens ask through
 * [life.neurone.shared.KeepScreenOn].
 */
class AndroidScreenKeeper : AndroidWindowFlag(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON), ScreenKeeper {
    override fun setKeptOn(on: Boolean) = set(on)
}
