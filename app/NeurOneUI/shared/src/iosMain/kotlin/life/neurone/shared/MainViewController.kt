package life.neurone.shared

import androidx.compose.ui.uikit.OnFocusBehavior
import androidx.compose.ui.window.ComposeUIViewController
import life.neurone.shared.ui.NeurOneApp
import platform.UIKit.UIViewController

/** The one entry point the Swift host calls: the whole app, as a view controller. */
fun MainViewController(): UIViewController {
    // The holder, not one run: the person's erase replaces the run in place, and the screens follow it (SWR-MG-17 (d)).
    val restartable = IosApp.restartable
    // Compose moves the focused field above the keyboard. It is the default, written out because the shared screens rely on it and keep
    // clear of the keyboard only where the host does not (IosPlatformServices.movesFocusedFieldAboveKeyboard).
    return ComposeUIViewController(configure = { onFocusBehavior = OnFocusBehavior.FocusableAboveKeyboard }) { NeurOneApp(restartable) }
}
