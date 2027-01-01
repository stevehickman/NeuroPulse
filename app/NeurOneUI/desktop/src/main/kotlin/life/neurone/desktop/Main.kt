package life.neurone.desktop

import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.window.Notification
import androidx.compose.ui.window.Tray
import androidx.compose.ui.window.Window
import androidx.compose.ui.window.application
import androidx.compose.ui.window.isTraySupported
import androidx.compose.ui.window.rememberTrayState
import life.neurone.shared.LoginItemFiles
import life.neurone.shared.RestartableAppServices
import life.neurone.shared.createAppScope
import life.neurone.shared.ui.NeurOneApp
import life.neurone.shared.ui.trayText
import java.awt.Desktop

fun main(args: Array<String>) {
    // CI's install check (OI-UI-KMP-02): load the native libraries, report, exit; no window opens.
    NativeSelfCheck.requested(args)?.let { kotlin.system.exitProcess(NativeSelfCheck.run(it)) }
    app(args)
}

private fun app(args: Array<String>) = application {
    val platform = remember { DesktopPlatformServices() }
    val services = remember { RestartableAppServices(createAppScope(), platform) }
    // Started at sign-in (LoginItemFiles.BACKGROUND_ARGUMENT), the app stays out of sight in the tray; without a tray there would be no
    // way back to the window, so then it opens as usual.
    var windowShown by remember { mutableStateOf(!LoginItemFiles.startsInTray(args.toList(), isTraySupported)) }
    // Nothing closes the app while its files are overwritten, which would leave some of them behind (SWR-MG-06, SWR-MG-17): neither the
    // window, nor the tray, nor the Mac's own Quit, which asks neither. The window says what is going on and how it ended.
    LaunchedEffect(Unit) {
        if (Desktop.isDesktopSupported() && Desktop.getDesktop().isSupported(Desktop.Action.APP_QUIT_HANDLER)) {
            Desktop.getDesktop().setQuitHandler { _, mac -> if (services.isWiping) mac.cancelQuit() else mac.performQuit() }
        }
    }
    // Closing the window ends the app, except while the automatic backup is on: the app then stays in the tray so the backup keeps
    // being made (SWR-MG-03). The tray has the one way back and the one way out.
    Window(
        onCloseRequest = {
            when {
                services.isWiping -> {}
                keepsRunningInTray(isTraySupported, services.current.value?.scheduledBackup?.isOn == true) -> windowShown = false
                else -> exitApplication()
            }
        },
        visible = windowShown,
        title = "NeurOne",
    ) {
        // The presence lock's background timeout follows the window's focus (REQ-PRES-03); hidden in the tray is not focused.
        val focused = androidx.compose.ui.platform.LocalWindowInfo.current.isWindowFocused
        LaunchedEffect(focused, windowShown) { platform.setWindowFocused(focused && windowShown) }
        NeurOneApp(services)
    }
    if (isTraySupported) {
        val text = trayText()
        val trayState = rememberTrayState()
        // The consumable reminders go out as balloons from this tray, generic by design (DesktopReminderNotifier).
        LaunchedEffect(trayState) {
            platform.reminderNotifier.attach { title, message -> trayState.sendNotification(Notification(title, message, Notification.Type.Info)) }
        }
        Tray(
            state = trayState,
            icon = remember { TrayIcon },
            tooltip = text.tooltip,
            onAction = { windowShown = true },
            menu = {
                Item(text.open, onClick = { windowShown = true })
                Item(text.quit, onClick = { if (!services.isWiping) exitApplication() })
            },
        )
    }
}

/** Whether closing the window leaves the app running: only where there is a tray to bring it back from, and only while the backup is on. */
internal fun keepsRunningInTray(trayAvailable: Boolean, backupOn: Boolean): Boolean = trayAvailable && backupOn
