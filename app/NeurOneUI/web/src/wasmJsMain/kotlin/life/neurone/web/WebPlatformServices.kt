package life.neurone.web

import androidx.compose.runtime.Composable
import kotlinx.browser.localStorage
import kotlinx.browser.window
import life.neurone.core.analytics.AnalyticsBackend
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.MemoryOnlyKeysKeyValueStore
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.core.session.ProtocolSigner
import life.neurone.shared.NoOpAnalyticsBackend
import life.neurone.shared.HostPlatformServices
import life.neurone.shared.PictureQrScanner
import life.neurone.shared.QrScanner
import life.neurone.shared.ble.BleCentral
import life.neurone.shared.migration.FileTransfer

/**
 * The browser half of the cross-platform seam.
 *
 * The hub link is Web Bluetooth ([WebBleCentral]). The app keeps its state in memory only (below), so a reload is a fresh start,
 * as it would be after any other lost storage.
 *
 * `localStorage` is readable in the clear by every script on the page and every extension, the browser has no keystore to seal
 * a key in (SWR-MG-06), and no backup rule governs it. So nothing the app stores is written to it: the keys of
 * [MemoryOnlyKeysKeyValueStore.browserKeys], which are every key the core lists, are held in memory for the life of the page
 * (REQ-SW03-18 (b)), and the person can erase whatever an earlier build left there ([eraseLocalData], REQ-SW03-18 (c)).
 */
class WebPlatformServices(
    private val storage: LocalStorageKeyValueStore = LocalStorageKeyValueStore(),
    override val keyValueStore: KeyValueStore = MemoryOnlyKeysKeyValueStore(storage, MemoryOnlyKeysKeyValueStore.browserKeys()),
    override val bleCentral: BleCentral = WebBleCentral(),
    override val protocolSigner: ProtocolSigner = Ed25519ProtocolSigner(),
    override val analyticsBackend: AnalyticsBackend = NoOpAnalyticsBackend(),
    // The sign-in window. The browser has no HttpTransport, so AppServices builds no CloudAuth from it yet (NP-SW-CLOUDSTORE-001 4c.6).
    override val authorizationLauncher: life.neurone.core.cloudauth.AuthorizationLauncher? = WebAuthorizationLauncher(),
    /** True when [bleCentral] is the simulator's, so the app says the hub is a twin and not a helmet (`REQ-SIMFW-19` (c)). */
    override val simulatedHub: Boolean = false,
) : HostPlatformServices {

    // What a browser has not, and why (HostPlatformServices).
    /**
     * No certificate can be pinned and nothing is kept, so no analytics, no fleet upload and no helmet record waiting for one
     * (`REQ-SW03-25` (e), `REQ-SHDR-04`). With no transport there is no cloud account either, whatever address a sign-in would return to.
     */
    override val httpTransport: life.neurone.core.net.HttpTransport? = null
    override val analyticsConfig: life.neurone.core.analytics.AnalyticsConfig? = null
    override fun fleetTransport(relayHost: String, pins: List<String>): life.neurone.core.net.HttpTransport? = null
    override val shdrStaging: life.neurone.core.analytics.ShdrStaging? = null
    override val redirectPlatform: life.neurone.core.cloudauth.RedirectPlatform? = null
    /** How firmware reaches a browser is not settled (`OI-OTA-01`); the update screen says that updates are unavailable. */
    override val firmwareSource: life.neurone.core.ota.FirmwareUpdateProviding? = null
    /** Nothing is kept at rest (`REQ-SW03-18` (b), `OI-PRES-08`): no keystore, no presence gate, no recordings, no files to overwrite. */
    override val secretKeyStore: life.neurone.core.common.SecretKeyStore? = null
    override val ownerKeyStore: life.neurone.core.common.SecretKeyStore? = null
    override val gatedKeyStore: life.neurone.core.common.GatedSecretKeyStore? = null
    override val uhdrFolder: life.neurone.shared.session.UhdrFolder? = null
    override val migrationFiles: life.neurone.core.migration.FileStore? = null
    override fun migrationFilesExcluding(backupFolder: String?): life.neurone.core.migration.FileStore? = null
    /** Read by the presence gate alone, which is not offered here. */
    override val appInForeground: kotlinx.coroutines.flow.StateFlow<Boolean> = kotlinx.coroutines.flow.MutableStateFlow(true)
    /** A backup is a file ([rememberFileTransfer]): a page has no folder of its own, and none is made while it is closed. */
    override val migrationPlace: life.neurone.shared.MigrationPlace? = null
    override val folderPlaces: life.neurone.shared.migration.FolderPlaces? = null
    override val backgroundBackup: life.neurone.shared.migration.BackgroundBackupScheduler? = null
    /** A page does not run when it is closed, and its count of a consumable's use goes with it. The Consumables screen lists the reminders. */
    override val reminderNotifier: life.neurone.shared.ReminderNotifier? = null
    override val loginItem: life.neurone.shared.LoginItem? = null
    /** A page has no sockets, so no direct move. */
    override val linkTransport: life.neurone.core.migration.LinkTransport? = null
    /** The erase is [eraseLocalData]'s, and closing the page removes everything. */
    override val endRunAfterErase: (() -> Unit)? = null
    override val restartAfterErase: ((life.neurone.shared.migration.Wiped) -> Unit)? = null
    override val removalRunsNoCode: Boolean = false
    /** A page has no such switch, and reports no on-screen keyboard. */
    override val screenCaptureBlocker: life.neurone.shared.ScreenCaptureBlocker? = null
    /** There is no direct move here ([linkTransport]) and there are no files to overwrite ([migrationFiles]), and nothing else needs the screen on. */
    override val screenKeeper: life.neurone.shared.ScreenKeeper? = null
    override val movesFocusedFieldAboveKeyboard: Boolean = false

    /** The browser's camera, for reading a colleague's key code (`REQ-NPPS-44` (j)); opened only while the scan view is on screen. */
    override val qrScanner: QrScanner = PictureQrScanner { WebCamera() }

    /** Nothing the app keeps is written to `localStorage`, so the person is told it is gone when the page is (REQ-SW03-18 (b)). */
    override val holdsStateInMemoryOnly: Boolean = true

    /** A backup is a file the person downloads and later chooses: a browser has no folder to keep one in. */
    @Composable
    override fun rememberFileTransfer(): FileTransfer? = fileTransfer

    private val fileTransfer = WebFileTransfer()

    // Empties what this page keeps and reloads, which also drops what is held in memory (the session history, the consent state).
    override val eraseLocalData: (() -> Unit) = {
        storage.eraseAll()
        window.location.reload()
    }

    // The chooser must open inside the click, so the action is the central's own, not a generic refresh.
    @Composable
    override fun rememberBleConnectAction(): () -> Unit = { (bleCentral as? WebBleCentral)?.requestDevice() }
}

class LocalStorageKeyValueStore(private val prefix: String = "np-app:") : KeyValueStore {
    override fun getString(key: String): String? = localStorage.getItem(prefix + key)
    override fun putString(key: String, value: String) = localStorage.setItem(prefix + key, value)
    override fun getInt(key: String, default: Int): Int = getString(key)?.toIntOrNull() ?: default
    override fun putInt(key: String, value: Int) = putString(key, value.toString())
    override fun getBoolean(key: String, default: Boolean): Boolean = getString(key)?.toBooleanStrictOrNull() ?: default
    override fun putBoolean(key: String, value: Boolean) = putString(key, value.toString())
    override fun remove(key: String) = localStorage.removeItem(prefix + key)

    /** An item is stored, or the call has thrown, by the time it returns. */
    override fun sync() {}

    /** Removes every item this app wrote (those under [prefix]), and leaves any other page's items alone. */
    fun eraseAll() {
        val mine = (0 until localStorage.length).mapNotNull { localStorage.key(it) }.filter { it.startsWith(prefix) }
        mine.forEach { localStorage.removeItem(it) }
    }
}
