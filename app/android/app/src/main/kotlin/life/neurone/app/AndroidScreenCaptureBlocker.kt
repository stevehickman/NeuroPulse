package life.neurone.app

import android.app.Activity
import android.app.Application
import android.os.Bundle
import android.view.WindowManager
import life.neurone.shared.ScreenCaptureBlocker

/**
 * Keeps the app's windows out of screenshots, screen recording and the recents thumbnail while the shared app asks (`REQ-SW03-36` (c)):
 * `FLAG_SECURE` on every live activity's window, and on each one created while it is asked, so a rotation (a new activity) keeps it.
 * The shared screens ask through [life.neurone.shared.KeepOffScreenCapture]; the flag is set and cleared on the main thread, where the
 * composition's effects run. Which window gets the flag, and when, is [SecureWindows], tested in the JVM unit tests
 * (`SecureWindowsTest`); this class only adapts it to the activity callbacks and the window flag.
 */
class AndroidScreenCaptureBlocker : Application.ActivityLifecycleCallbacks, ScreenCaptureBlocker {
    private val windows = SecureWindows<Activity> { activity, secure ->
        if (secure) {
            activity.window.addFlags(WindowManager.LayoutParams.FLAG_SECURE)
        } else {
            activity.window.clearFlags(WindowManager.LayoutParams.FLAG_SECURE)
        }
    }

    fun register(app: Application) = app.registerActivityLifecycleCallbacks(this)

    override fun setBlocked(blocked: Boolean) = windows.setBlocked(blocked)

    override fun onActivityCreated(activity: Activity, savedInstanceState: Bundle?) = windows.created(activity)

    override fun onActivityDestroyed(activity: Activity) = windows.destroyed(activity)

    override fun onActivityStarted(activity: Activity) {}
    override fun onActivityResumed(activity: Activity) {}
    override fun onActivityPaused(activity: Activity) {}
    override fun onActivityStopped(activity: Activity) {}
    override fun onActivitySaveInstanceState(activity: Activity, outState: Bundle) {}
}
