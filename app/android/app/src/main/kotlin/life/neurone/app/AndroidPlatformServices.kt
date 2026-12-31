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
import life.neurone.shared.PlatformServices
import life.neurone.shared.ble.BleCentral
import life.neurone.shared.migration.FileTransfer

/** The Android half of the cross-platform seam (app/NeurOneUI/shared PlatformServices). */
class AndroidPlatformServices(
    override val keyValueStore: KeyValueStore,
    override val bleCentral: BleCentral,
    override val protocolSigner: ProtocolSigner,
    override val analyticsBackend: AnalyticsBackend = NoOpAnalyticsBackend(),
    override val secretKeyStore: SecretKeyStore? = null,
    /** The warranty owner's own key (`REQ-SHDR-10` (e), `OI-PRIV-63`), apart from [secretKeyStore]. */
    override val ownerKeyStore: SecretKeyStore? = null,
    /** The app's own files for the clear to overwrite (SWR-MG-06); see [NeurOneApplication]'s `ownFiles`. */
    override val migrationFiles: FileStore? = null,
    /** The network leg of analytics and the erasure request (REQ-SW03-19, REQ-SW03-20). */
    override val httpTransport: life.neurone.core.net.HttpTransport? = null,
    /** The analytics host and project token this build was made with; null or unusable means analytics is off. */
    override val analyticsConfig: life.neurone.core.analytics.AnalyticsConfig? = null,
    /** The system browser and the way back from it for a cloud sign-in (SWR-MG-19); see [AndroidBrowser]. */
    override val authorizationLauncher: life.neurone.core.cloudauth.AuthorizationLauncher? = null,
    override val redirectPlatform: life.neurone.core.cloudauth.RedirectPlatform? = life.neurone.core.cloudauth.RedirectPlatform.ANDROID,
    /** Where the hub leaves the SHDR record: a file in the app's private folder (REQ-SHDR-01). */
    override val shdrStaging: life.neurone.core.analytics.ShdrStaging? = null,
    /** The folder a backup is kept in, once the person has chosen one (SWR-MG-10); see [AndroidFolderPlaces]. */
    override val folderPlaces: AndroidFolderPlaces? = null,
    /** The system job that wakes the app for the automatic backup (SWR-MG-03); see [AndroidBackgroundBackupScheduler]. */
    override val backgroundBackup: life.neurone.shared.migration.BackgroundBackupScheduler? = null,
    /** Where the hub's EDF+ recordings are kept (Download); see [AndroidUhdrFolder]. */
    override val uhdrFolder: life.neurone.shared.session.UhdrFolder? = null,
    /** The consumable reminders as notifications; see [AndroidReminderNotifier]. */
    override val reminderNotifier: life.neurone.shared.ReminderNotifier? = null,
    /** The key behind the presence gate; null until migration of installs that already hold sealed UHDR exists (`REQ-PRES-07`). */
    override val gatedKeyStore: life.neurone.core.common.GatedSecretKeyStore? = null,
    /** Whether an activity is on screen, for the presence lock's background timeout; see [AndroidAppForeground]. */
    override val appInForeground: kotlinx.coroutines.flow.StateFlow<Boolean> = kotlinx.coroutines.flow.MutableStateFlow(true),
    /** `FLAG_SECURE` on the app's windows while a screen asks (`REQ-SW03-36` (c)); see [AndroidScreenCaptureBlocker]. */
    override val screenCaptureBlocker: life.neurone.shared.ScreenCaptureBlocker? = null,
    /** `FLAG_KEEP_SCREEN_ON` on the app's windows while a direct move, a clear or an erase needs it (SWR-MG-06, SWR-MG-10, SWR-MG-17); see [AndroidScreenKeeper]. */
    override val screenKeeper: life.neurone.shared.ScreenKeeper? = null,
    override val qrScanner: life.neurone.shared.QrScanner? = null,
    /**
     * Starts the app afresh in place after the person's erase (SWR-MG-17 (d)) or the clear that follows a move (SWR-MG-06); see
     * [NeurOneApplication]'s `restartable`. Having it is what offers the erase on this phone.
     */
    override val restartAfterErase: ((life.neurone.shared.migration.Wiped) -> Unit)? = null,
    /** The firmware the app release carries, read from its assets (`REQ-SW03-74`); see [AndroidAssetFiles]. */
    override val firmwareSource: life.neurone.core.ota.FirmwareUpdateProviding? = null,
) : PlatformServices {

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
