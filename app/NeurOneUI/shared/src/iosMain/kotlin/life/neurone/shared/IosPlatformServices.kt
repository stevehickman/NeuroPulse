package life.neurone.shared

import life.neurone.core.migration.LinkTransport
import life.neurone.shared.migration.LanLinkTransport
import androidx.compose.runtime.Composable
import life.neurone.core.analytics.AnalyticsBackend
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.SecretKeyStore
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.core.session.ProtocolSigner
import life.neurone.shared.ble.BleCentral
import life.neurone.core.migration.FileStore
import life.neurone.core.migration.FolderUnionFileStore
import life.neurone.core.migration.KeepingFileStore
import life.neurone.core.migration.ObjectStoreRoute
import platform.Foundation.NSApplicationSupportDirectory
import platform.Foundation.NSDocumentDirectory
import platform.Foundation.NSSearchPathForDirectoriesInDomains
import platform.Foundation.NSUserDefaults
import platform.Foundation.NSUserDomainMask

/**
 * The iOS half of the cross-platform seam.
 *
 * The hub link is CoreBluetooth ([IosBleCentral]). The Swift app's own BLECentralManager remains the production
 * path until this build has run on a device.
 */
class IosPlatformServices(
    override val keyValueStore: KeyValueStore = UserDefaultsKeyValueStore(),
    override val bleCentral: BleCentral = IosBleCentral(),
    override val protocolSigner: ProtocolSigner = Ed25519ProtocolSigner(),
    override val analyticsBackend: AnalyticsBackend = NoOpAnalyticsBackend(),
    override val secretKeyStore: SecretKeyStore? = IosSecretKeyStore(),
    /** The warranty owner's own key (`REQ-SHDR-10` (e), `OI-PRIV-63`): another Keychain item, which a user's clear leaves. */
    override val ownerKeyStore: SecretKeyStore? = IosSecretKeyStore(service = "life.neurone.owner-key", account = "np-owner-key"),
    override val httpTransport: life.neurone.core.net.HttpTransport? = IosHttpTransport(),
    override val analyticsConfig: life.neurone.core.analytics.AnalyticsConfig? = iosAnalyticsConfig(),
    override val authorizationLauncher: life.neurone.core.cloudauth.AuthorizationLauncher? = IosAuthorizationLauncher(),
    override val redirectPlatform: life.neurone.core.cloudauth.RedirectPlatform? = life.neurone.core.cloudauth.RedirectPlatform.IOS,
    /**
     * Starts the app afresh in place after the person's erase, or the clear that follows a move (SWR-MG-06), since an iOS app is not to quit
     * itself (SWR-MG-17 (d)); [IosApp] passes its [RestartableAppServices]' restart. Having it is what offers the erase on this phone. The
     * erase also deletes the data key and, when the gate is offered, the gated key from the Keychain, which removing the app would leave
     * behind (`OI-PRIV-78`).
     */
    override val restartAfterErase: ((life.neurone.shared.migration.Wiped) -> Unit)? = null,
) : HostPlatformServices {

    // What this host has not, and why (HostPlatformServices).
    /** The hub is a real one. */
    override val simulatedHub: Boolean = false
    /** A backup goes to one fixed folder, which the Files app shows ([migrationPlace]), so there is no folder to choose. */
    override val folderPlaces: life.neurone.shared.migration.FolderPlaces? = null
    /** An app that starts itself at sign-in is a computer's; [backgroundBackup] wakes this one. */
    override val loginItem: LoginItem? = null
    /** State is kept on disk and sealed; the erase is [restartAfterErase]'s. */
    override val holdsStateInMemoryOnly: Boolean = false
    override val eraseLocalData: (() -> Unit)? = null
    /** An iOS app is not to quit itself ([restartAfterErase]). */
    override val endRunAfterErase: (() -> Unit)? = null
    /** iOS gives an app no such switch; the host covers its app-switcher snapshot itself (REQ-SW03-36 (d)). */
    override val screenCaptureBlocker: ScreenCaptureBlocker? = null
    /** [migrationFiles] leaves the one backup folder out already. */
    override fun migrationFilesExcluding(backupFolder: String?): FileStore? = migrationFiles

    /** The phone's camera, for reading a colleague's key code (`REQ-NPPS-44` (i)); opened only while the scan view is on screen. */
    override val qrScanner: QrScanner? = IosQrScanner()

    /** The firmware the app release carries, read from the main bundle and never fetched (`REQ-SW03-74`, `OI-OTA-01`). */
    override val firmwareSource: life.neurone.core.ota.FirmwareUpdateProviding = life.neurone.core.ota.BundledFirmwareSource(IosBundleFiles())

    private val foreground = IosAppForeground()

    /** Whether an app scene is in the foreground, for the presence lock's background timeout; see [IosAppForeground]. */
    override val appInForeground: kotlinx.coroutines.flow.StateFlow<Boolean> get() = foreground.inForeground

    /**
     * The key behind the presence gate. Dark: null until installs that already hold sealed UHDR can be moved to it (`REQ-PRES-07`);
     * offering it earlier would let a person turn on a gate that cannot keep their record.
     */
    override val gatedKeyStore: life.neurone.core.common.GatedSecretKeyStore? =
        if (OFFER_PRESENCE_GATE) IosGatedSecretKeyStore() else null

    /** `NSURLSession` with the relay's SPKI pins (REQ-SHDR-04). */
    override fun fleetTransport(relayHost: String, pins: List<String>): life.neurone.core.net.HttpTransport =
        IosHttpTransport(pinnedHost = relayHost, pins = pins.toSet())

    /**
     * The hub's record, one file per helmet in Application Support, which the Files app does not show (REQ-SHDR-01, REQ-SHDR-08 (f);
     * `OI-EDF-01` Q1). What an earlier build left in Documents is moved first ([IosAppFolders]).
     */
    override val shdrStaging: life.neurone.core.analytics.ShdrStaging by lazy {
        IosAppFolders.moveOutOfDocuments()
        IosShdrStaging(IosAppFolders.support())
    }

    /**
     * A folder in the app's Documents directory, which the Files app shows (the host declares file sharing), so the person can
     * copy the backup to a drive or another phone. The file system arbitrates the claim (a hard link), as on the desktop.
     */
    /** A direct move to another phone on the same Wi-Fi: sockets written once for every host that has them (SWR-MG-10). */
    override val linkTransport: LinkTransport = LanLinkTransport()

    /** The idle timer, off while a direct move, a clear or an erase needs the screen (SWR-MG-06, SWR-MG-10, SWR-MG-17). */
    override val screenKeeper: ScreenKeeper = IosScreenKeeper

    /** Removing an iOS app deletes its container and runs none of its code (`REQ-SW03-19` (h), `SWR-MG-30` (g)). */
    override val removalRunsNoCode: Boolean = true

    /** Compose Multiplatform moves the focused field above the keyboard ([MainViewController] asks for it), so the screens do not. */
    override val movesFocusedFieldAboveKeyboard: Boolean = true

    /** iOS wakes the app for the backup through `BGTaskScheduler` ([registerBackgroundBackup] is called by the host at launch). */
    override val backgroundBackup: life.neurone.shared.migration.BackgroundBackupScheduler = IosBackgroundBackupScheduler()

    /**
     * Download: the hub's EDF+ recordings in `Application Support/UHDR`, which the Files app and a computer's file sharing do not show
     * (`REQ-UHDRFP-01`; `OI-EDF-01` Q1), with the protection class the Swift app gave them. The app seals each one at rest through
     * [life.neurone.shared.session.SealedUhdrFolder]. What an earlier build left in Documents is moved first ([IosAppFolders]).
     */
    override val uhdrFolder: life.neurone.shared.session.UhdrFolder by lazy {
        IosAppFolders.moveOutOfDocuments()
        IosUhdrFolder("${IosAppFolders.support()}/${IosAppFolders.UHDR}")
    }

    /** The consumable reminders as local notifications. */
    override val reminderNotifier: ReminderNotifier = IosReminderNotifier()

    override val migrationPlace: MigrationPlace? by lazy {
        val documents = NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, true).first() as String
        MigrationPlace(FOLDER_NAME, IosFolderObjectStore("$documents/$FOLDER_NAME"), ObjectStoreRoute("documents-folder", atomicClaim = true))
    }

    /**
     * SWR-MG-06: the app's own files for the clear to overwrite and delete: its Documents folder, except the backup place the
     * clear is clearing against, and its Application Support folder, which holds the recordings and the SHDR records (`OI-EDF-01`). The key-value store is `NSUserDefaults`, which the system
     * keeps in a property list it owns; the clear removes those keys through the store and cannot overwrite that list in place.
     */
    override val migrationFiles: FileStore by lazy {
        fun folder(directory: platform.Foundation.NSSearchPathDirectory) =
            NSSearchPathForDirectoriesInDomains(directory, NSUserDomainMask, true).first() as String
        FolderUnionFileStore(
            mapOf(
                "documents" to KeepingFileStore(IosDirectoryFileStore(folder(NSDocumentDirectory)), listOf(FOLDER_NAME)),
                "support" to IosDirectoryFileStore(folder(NSApplicationSupportDirectory)),
            ),
        )
    }

    /** The system's document picker, for the person's protocols as a file and for a backup they carry. */
    private val fileTransfer = IosFileTransfer()

    @Composable
    override fun rememberFileTransfer(): life.neurone.shared.migration.FileTransfer = fileTransfer

    @Composable
    override fun rememberBleConnectAction(): () -> Unit = { bleCentral.refresh() }
}

private const val FOLDER_NAME = "NeurOne Backups"

/** [KeyValueStore] over `NSUserDefaults`. An absent key reads as the default, never as zero or false. */
class UserDefaultsKeyValueStore(
    private val defaults: NSUserDefaults = NSUserDefaults.standardUserDefaults,
) : KeyValueStore {
    override fun getString(key: String): String? = defaults.stringForKey(key)
    override fun putString(key: String, value: String) = defaults.setObject(value, forKey = key)
    override fun getInt(key: String, default: Int): Int =
        if (defaults.objectForKey(key) == null) default else defaults.integerForKey(key).toInt()
    override fun putInt(key: String, value: Int) = defaults.setInteger(value.toLong(), forKey = key)
    override fun getBoolean(key: String, default: Boolean): Boolean =
        if (defaults.objectForKey(key) == null) default else defaults.boolForKey(key)
    override fun putBoolean(key: String, value: Boolean) = defaults.setBool(value, forKey = key)
    override fun remove(key: String) = defaults.removeObjectForKey(key)
    override fun sync() = check(defaults.synchronize()) { "the user defaults could not be written" }
}

/**
 * Whether the iOS app offers the presence gate (`NP-APP-PRESENCE-001`). False until the iOS binding has run on an iPhone and passed
 * (`OI-PRES-07`, `docs/human-input/oi-pres-07-ios-device-run.md`): what the gate needs from the shared code is built (`REQ-PRES-07`;
 * `OI-PRIV-19` and `OI-PRIV-62` closed), but the Keychain item and the prompt have never run on a device. Set true in its own change
 * once every box passes.
 */
private const val OFFER_PRESENCE_GATE = false
