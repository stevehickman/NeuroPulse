package life.neurone.shared

import androidx.compose.runtime.Composable
import kotlinx.coroutines.flow.StateFlow
import life.neurone.core.analytics.AnalyticsConfig
import life.neurone.core.analytics.ShdrStaging
import life.neurone.core.cloudauth.AuthorizationLauncher
import life.neurone.core.cloudauth.RedirectPlatform
import life.neurone.core.common.GatedSecretKeyStore
import life.neurone.core.common.SecretKeyStore
import life.neurone.core.migration.FileStore
import life.neurone.core.migration.LinkTransport
import life.neurone.core.net.HttpTransport
import life.neurone.core.ota.FirmwareUpdateProviding
import life.neurone.shared.migration.BackgroundBackupScheduler
import life.neurone.shared.migration.FileTransfer
import life.neurone.shared.migration.FolderPlaces
import life.neurone.shared.migration.Wiped
import life.neurone.shared.session.UhdrFolder

/**
 * [PlatformServices] with no defaults: what the app's four hosts (Android, iOS, the desktop, the browser) implement (`REQ-SW03-88`).
 *
 * A default in [PlatformServices] lets a test supply only what it needs. In a host it would let a feature be missing on one platform with
 * nothing said: the browser lost the key scanner that way when the React app was retired. Here every member is abstract again, so a host
 * that says nothing about one does not compile. **A host that has no such thing writes so (`null`, or the plain value), with the reason
 * beside it**, and `app/NeurOneUI/README.md` lists the difference.
 *
 * A member added to [PlatformServices] with a default is added here too; `HostPlatformServicesTest` fails until it is.
 */
interface HostPlatformServices : PlatformServices {
    override val simulatedHub: Boolean
    override val httpTransport: HttpTransport?
    override val authorizationLauncher: AuthorizationLauncher?
    override val redirectPlatform: RedirectPlatform?
    override val analyticsConfig: AnalyticsConfig?
    override fun fleetTransport(relayHost: String, pins: List<String>): HttpTransport?
    override val firmwareSource: FirmwareUpdateProviding?
    override val shdrStaging: ShdrStaging?
    override val migrationPlace: MigrationPlace?
    override val backgroundBackup: BackgroundBackupScheduler?
    override val uhdrFolder: UhdrFolder?
    override val loginItem: LoginItem?
    override val reminderNotifier: ReminderNotifier?
    override val folderPlaces: FolderPlaces?
    override val secretKeyStore: SecretKeyStore?
    override val ownerKeyStore: SecretKeyStore?
    override val gatedKeyStore: GatedSecretKeyStore?
    override val appInForeground: StateFlow<Boolean>
    override val holdsStateInMemoryOnly: Boolean
    override val linkTransport: LinkTransport?
    override val migrationFiles: FileStore?
    override fun migrationFilesExcluding(backupFolder: String?): FileStore?
    @Composable
    override fun rememberFileTransfer(): FileTransfer?
    override val eraseLocalData: (() -> Unit)?
    override val endRunAfterErase: (() -> Unit)?
    override val restartAfterErase: ((Wiped) -> Unit)?
    override val removalRunsNoCode: Boolean
    override val screenCaptureBlocker: ScreenCaptureBlocker?
    override val screenKeeper: ScreenKeeper?
    override val qrScanner: QrScanner?
    override val movesFocusedFieldAboveKeyboard: Boolean
}
