package life.neurone.app

import android.view.WindowManager
import life.neurone.shared.ScreenCaptureBlocker

/**
 * Keeps the app's windows out of screenshots, screen recording and the recents thumbnail while the shared app asks (`REQ-SW03-36` (c)):
 * `FLAG_SECURE` on every window ([AndroidWindowFlag]). The shared screens ask through [life.neurone.shared.KeepOffScreenCapture].
 */
class AndroidScreenCaptureBlocker : AndroidWindowFlag(WindowManager.LayoutParams.FLAG_SECURE), ScreenCaptureBlocker {
    override fun setBlocked(blocked: Boolean) = set(blocked)
}
