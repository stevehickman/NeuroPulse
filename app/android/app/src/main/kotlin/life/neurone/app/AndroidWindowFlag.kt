package life.neurone.app

import android.app.Activity
import android.app.Application
import android.os.Bundle

/**
 * One of the window's flags, on every live activity's window while it is asked for, and on each one created meanwhile, so a rotation (a new
 * activity) keeps it. The flag is set and cleared on the main thread, where the composition's effects run. Which window gets it, and when,
 * is [FlaggedWindows], tested in the JVM unit tests; this class only adapts it to the activity callbacks and the window.
 */
abstract class AndroidWindowFlag(internal val flag: Int) : Application.ActivityLifecycleCallbacks {
    private val windows = FlaggedWindows<Activity> { activity, on -> if (on) activity.window.addFlags(flag) else activity.window.clearFlags(flag) }

    fun register(app: Application) = app.registerActivityLifecycleCallbacks(this)

    protected fun set(on: Boolean) = windows.set(on)

    override fun onActivityCreated(activity: Activity, savedInstanceState: Bundle?) = windows.created(activity)

    override fun onActivityDestroyed(activity: Activity) = windows.destroyed(activity)

    override fun onActivityStarted(activity: Activity) {}
    override fun onActivityResumed(activity: Activity) {}
    override fun onActivityPaused(activity: Activity) {}
    override fun onActivityStopped(activity: Activity) {}
    override fun onActivitySaveInstanceState(activity: Activity, outState: Bundle) {}
}
