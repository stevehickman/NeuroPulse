package life.neurone.app

import life.neurone.core.migration.LinkTransport
import life.neurone.shared.migration.LanLinkTransport
import android.Manifest
import android.os.Build
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.runtime.Composable
import androidx.compose.ui.platform.LocalContext
import life.neurone.core.analytics.AnalyticsBackend
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.SecretKeyStore
import life.neurone.core.migration.FileStore
import life.neurone.core.session.ProtocolSigner
import life.neurone.shared.NoOpAnalyticsBackend
import life.neurone.shared.HostPlatformServices
import life.neurone.shared.ble.BleCentral
import life.neurone.shared.migration.FileTransfer

/** The Android half of the cross-platform seam (app/NeurOneUI/shared PlatformServices). */
class AndroidPlatformServices(
    override val keyValueStore: KeyValueStore,
    override val bleCentral: BleCentral,
    override val protocolSigner: ProtocolSigner,
    override val analyticsBackend: AnalyticsBackend = NoOpAnalyticsBackend(),
    override val secretKeyStore: SecretKeyStore?,
    /** The warranty owner's own key (`REQ-SHDR-10` (e), `OI-PRIV-63`), apart from [secretKeyStore]. */
    override val ownerKeyStore: SecretKeyStore?,
    /** The app's own files for the clear to overwrite (SWR-MG-06); see [NeurOneApplication]'s `ownFiles`. */
    override val migrationFiles: FileStore?,
    /** The network leg of analytics and the erasure request (REQ-SW03-19, REQ-SW03-20). */
    override val httpTransport: life.neurone.core.net.HttpTransport?,
    /** The analytics host and project token this build was made with; null or unusable means analytics is off. */
    override val analyticsConfig: life.neurone.core.analytics.AnalyticsConfig?,
    /** The system browser and the way back from it for a cloud sign-in (SWR-MG-19); see [AndroidBrowser]. */
    override val authorizationLauncher: life.neurone.core.cloudauth.AuthorizationLauncher?,
    override val redirectPlatform: life.neurone.core.cloudauth.RedirectPlatform? = life.neurone.core.cloudauth.RedirectPlatform.ANDROID,
    /** Where the hub leaves the SHDR record: a file in the app's private folder (REQ-SHDR-01). */
    override val shdrStaging: life.neurone.core.analytics.ShdrStaging?,
    /** The folder a backup is kept in, once the person has chosen one (SWR-MG-10); see [AndroidFolderPlaces]. */
    override val folderPlaces: AndroidFolderPlaces?,
    /** The system job that wakes the app for the automatic backup (SWR-MG-03); see [AndroidBackgroundBackupScheduler]. */
    override val backgroundBackup: life.neurone.shared.migration.BackgroundBackupScheduler?,
    /** Where the hub's EDF+ recordings are kept (Download); see [AndroidUhdrFolder]. */
    override val uhdrFolder: life.neurone.shared.session.UhdrFolder?,
    /** The consumable reminders as notifications; see [AndroidReminderNotifier]. */
    override val reminderNotifier: life.neurone.shared.ReminderNotifier?,
    /** The key behind the presence gate; null until migration of installs that already hold sealed UHDR exists (`REQ-PRES-07`). */
    override val gatedKeyStore: life.neurone.core.common.GatedSecretKeyStore?,
    /** Whether an activity is on screen, for the presence lock's background timeout; see [AndroidAppForeground]. */
    override val appInForeground: kotlinx.coroutines.flow.StateFlow<Boolean>,
    /** `FLAG_SECURE` on the app's windows while a screen asks (`REQ-SW03-36` (c)); see [AndroidScreenCaptureBlocker]. */
    override val screenCaptureBlocker: life.neurone.shared.ScreenCaptureBlocker?,
    /** `FLAG_KEEP_SCREEN_ON` on the app's windows while a direct move, a clear or an erase needs it (SWR-MG-06, SWR-MG-10, SWR-MG-17); see [AndroidScreenKeeper]. */
    override val screenKeeper: life.neurone.shared.ScreenKeeper?,
    override val qrScanner: life.neurone.shared.QrScanner?,
    /**
     * Starts the app afresh in place after the person's erase (SWR-MG-17 (d)) or the clear that follows a move (SWR-MG-06); see
     * [NeurOneApplication]'s `restartable`. Having it is what offers the erase on this phone.
     */
    override val restartAfterErase: ((life.neurone.shared.migration.Wiped) -> Unit)?,
    /** The firmware the app release carries, read from its assets (`REQ-SW03-74`); see [AndroidAssetFiles]. */
    override val firmwareSource: life.neurone.core.ota.FirmwareUpdateProviding?,
) : HostPlatformServices {

    // What this host has not, and why (HostPlatformServices).
    /** The hub is a real one. */
    override val simulatedHub: Boolean = false
    /** The person chooses the folder ([folderPlaces]). */
    override val migrationPlace: life.neurone.shared.MigrationPlace? = null
    /** An app that starts itself at sign-in is a computer's; [backgroundBackup] wakes this one. */
    override val loginItem: life.neurone.shared.LoginItem? = null
    /** State is kept on disk and sealed; the erase is [restartAfterErase]'s. */
    override val holdsStateInMemoryOnly: Boolean = false
    override val eraseLocalData: (() -> Unit)? = null
    /** An Android app does not end its own process ([restartAfterErase]). */
    override val endRunAfterErase: (() -> Unit)? = null
    /** The manifest asks for `adjustResize`, and the screens keep clear of the keyboard themselves. */
    override val movesFocusedFieldAboveKeyboard: Boolean = false
    /** The chosen folder is a document tree, outside the app's own files, so there is none to leave out. */
    override fun migrationFilesExcluding(backupFolder: String?): FileStore? = migrationFiles

    /** OkHttp with the relay's SPKI pins (REQ-SHDR-04). */
    override fun fleetTransport(relayHost: String, pins: List<String>): life.neurone.core.net.HttpTransport =
        OkHttpTransport(OkHttpTransport.pinnedClient(relayHost, pins))

    /** A direct move to another phone on the same Wi-Fi: sockets written once for every host that has them (SWR-MG-10). */
    override val linkTransport: LinkTransport = LanLinkTransport()

    /** Removing an Android app deletes its data and runs none of its code (`REQ-SW03-19` (h), `SWR-MG-30` (g)). */
    override val removalRunsNoCode: Boolean = true

    private var files: AndroidFileTransfer? = null

    /**
     * A backup is a file the person saves and later opens, through the system's own dialogs (SAF). One for the whole run: a phone that is
     * turned while a dialog is open gives its answer to the activity that was built since.
     */
    @Composable
    override fun rememberFileTransfer(): FileTransfer {
        val context = LocalContext.current
        val transfer = files ?: AndroidFileTransfer(context.applicationContext).also { files = it }
        val save = rememberLauncherForActivityResult(ActivityResultContracts.CreateDocument("application/octet-stream")) {
            transfer.onPicked(it)
        }
        val open = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocument()) { transfer.onPicked(it) }
        transfer.launchSave = { name -> save.launch(name) }
        transfer.launchOpen = { open.launch(arrayOf("*/*")) }
        // The folder dialog is registered here too: the backup and restore screens that offer the folder call this first.
        val tree = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocumentTree()) { folderPlaces?.onPicked(it) }
        folderPlaces?.launchTree = { tree.launch(null) }
        return transfer
    }

    @Composable
    override fun rememberBleConnectAction(): () -> Unit {
        // Android 12+ asks for BLUETOOTH_SCAN/CONNECT at runtime; on grant, kick off scanning.
        val launcher = rememberLauncherForActivityResult(ActivityResultContracts.RequestMultiplePermissions()) { grants ->
            if (grants.values.all { it }) bleCentral.refresh()
        }
        return {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
                launcher.launch(arrayOf(Manifest.permission.BLUETOOTH_SCAN, Manifest.permission.BLUETOOTH_CONNECT))
            } else {
                bleCentral.refresh()
            }
        }
    }
}
