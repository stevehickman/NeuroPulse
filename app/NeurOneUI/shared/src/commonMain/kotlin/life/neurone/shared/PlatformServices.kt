package life.neurone.shared

import androidx.compose.runtime.Composable
import life.neurone.core.analytics.AnalyticsBackend
import life.neurone.core.common.KeyValueStore
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import life.neurone.core.common.GatedSecretKeyStore
import life.neurone.core.common.SecretKeyStore
import life.neurone.core.migration.FileStore
import life.neurone.core.migration.LinkTransport
import life.neurone.core.migration.ObjectStore
import life.neurone.core.migration.RouteDescriptor
import life.neurone.shared.migration.FileTransfer
import life.neurone.core.session.ProtocolSigner
import life.neurone.shared.ble.BleCentral

/**
 * Everything the shared app needs from the platform it runs on, and nothing else.
 *
 * This interface is the whole seam. A platform host (Android activity, desktop window, browser
 * page, iOS view controller) implements it and hands it to [AppServices]; no shared code reaches
 * past it. Keeping it small is the point: every member is a place where behaviour can differ
 * between platforms, so each one has to earn its place. Add a member only when no common
 * implementation exists, and prefer a type from `:core` over a new one here.
 *
 * The defaults here are for tests. A host implements [HostPlatformServices], which has none, so it says of every member what it supplies or
 * that it has nothing to supply (`REQ-SW03-88`).
 */
interface PlatformServices {

    /**
     * Durable, app-private key-value storage. Excluded from any cloud or device backup. A host with nowhere safe to keep a
     * person's records may hold some keys in memory only (the browser does: `MemoryOnlyKeysKeyValueStore`), so a key can read as
     * absent after a restart and every reader of it must treat absent as an empty start.
     */
    val keyValueStore: KeyValueStore

    /** The Bluetooth LE central that talks to the hub. */
    val bleCentral: BleCentral

    /**
     * True when [bleCentral] is the simulator's, so the hub the app is talking to is a twin on this computer and not a helmet
     * (NP-SIM-FW-001 §27, `REQ-SIMFW-19` (c)). The app says so above every screen; a host with a real central leaves it false.
     */
    val simulatedHub: Boolean get() = false

    /**
     * The signer of a run that cannot keep the installation's protocol-signing key: every run on a host with no [secretKeyStore] (the
     * browser), and a run whose keystore cannot be used. Where the run's storage is sealed, the app signs with the installation's own
     * key instead (`AppServices.protocolSigner`, `NP-FW-HUB-001` §7.3 item 1). Every host passes `Ed25519ProtocolSigner`, a key drawn
     * once per process and never kept; the arithmetic is the Rust core's.
     */
    val protocolSigner: ProtocolSigner

    /**
     * Analytics vendor. Reached only through the consent-gated analytics gates in `:core`; a host
     * with no vendor passes [NoOpAnalyticsBackend].
     */
    val analyticsBackend: AnalyticsBackend

    /**
     * The host's one network call (`HttpTransport`: an HTTPS POST that is answered or is not), used by the common analytics
     * backend and the erasure queue. Null when the host cannot or should not make it (the browser, whose state is memory-only and
     * which cannot pin a certificate); analytics is then whatever [analyticsBackend] says, which is nothing.
     */
    val httpTransport: life.neurone.core.net.HttpTransport? get() = null

    /**
     * What shows a cloud provider's sign-in page and takes the answer (SWR-MG-19): the system's browser and the way back from it, which
     * differ on every host (a custom tab and an intent on Android, a web authentication session on iOS, a loopback listener on a
     * computer, a window on the web). Null where a host has none; there is then no cloud sign-in ([AppServices.cloudAuth] is null).
     */
    val authorizationLauncher: life.neurone.core.cloudauth.AuthorizationLauncher? get() = null

    /**
     * Which kind of host this is as far as a cloud sign-in coming back to it, or null where it has no launcher. With it, a provider whose registered
     * redirect address this host cannot receive reads "not set up" instead of sending the person to an error page (`SWR-MG-25`).
     */
    val redirectPlatform: life.neurone.core.cloudauth.RedirectPlatform? get() = null

    /**
     * The analytics host and project token this build was made with, or null. With a usable config and a [httpTransport], the
     * common PostHog backend replaces [analyticsBackend]; either missing, analytics stays off (`REQ-SW03-20`).
     */
    val analyticsConfig: life.neurone.core.analytics.AnalyticsConfig? get() = null

    /**
     * An [HttpTransport][life.neurone.core.net.HttpTransport] that refuses any connection to [relayHost] whose leaf public key
     * (SPKI SHA-256, `sha256/<base64>`) is not among [pins], for the SHDR fleet upload (`REQ-SHDR-04`, `REQ-SHDR-07`). Null where a
     * host cannot pin (the browser) or has no fleet upload; the uploader is then not built.
     */
    fun fleetTransport(relayHost: String, pins: List<String>): life.neurone.core.net.HttpTransport? = null

    /**
     * The firmware this app release carries (`REQ-SW03-74`; the user's ruling B, 2026-12-10, `OI-OTA-01`): on Android and iOS, which
     * are distributed through app stores, a [life.neurone.core.ota.BundledFirmwareSource] over the app's own bundle, so an update
     * fetches nothing. Null on the desktop and in the browser, whose delivery is not settled; the update screen then says updates are
     * unavailable, never "up to date".
     */
    val firmwareSource: life.neurone.core.ota.FirmwareUpdateProviding? get() = null

    /** Where the hub leaves the SHDR record to upload, or null on a host with no hub USB path. */
    val shdrStaging: life.neurone.core.analytics.ShdrStaging? get() = null

    /**
     * Where this host can put a backup, or null when it has nowhere yet (the backup screen then says so). A member with a
     * default so that a host with no storage for it needs no code; the hosts that have a folder or an account override it.
     */
    val migrationPlace: MigrationPlace? get() = null

    /**
     * The system scheduler the automatic backup asks to wake the app, or null where the host has none (the desktop apps run their own
     * tray, a browser keeps nothing). A member with a default so that a host without one needs no code.
     */
    val backgroundBackup: life.neurone.shared.migration.BackgroundBackupScheduler? get() = null

    /**
     * Where the EDF+ recordings fetched from the hub are kept (Download), or null where the host has no such folder (the browser). The
     * folder is inside what the clear overwrites, and the host protects each file that lands in it.
     */
    val uhdrFolder: life.neurone.shared.session.UhdrFolder? get() = null

    /** Starting the app at sign-in, or null where the host cannot (a phone, the browser, a desktop copy that is not installed). */
    val loginItem: LoginItem? get() = null

    /** The host's local notifications for the consumable reminders, or null where the host shows none. */
    val reminderNotifier: ReminderNotifier? get() = null

    /**
     * Folders a backup may be kept in, chosen by the person, or null when the host has no choice to offer (a fixed
     * [migrationPlace], or the system's own dialogs on a phone). When it is supplied the screens take the place from the chosen
     * folder ([AppServices.backupPlace]) and offer the choice; [migrationPlace] is then not used.
     */
    val folderPlaces: life.neurone.shared.migration.FolderPlaces? get() = null

    /**
     * Where the key that protects the app's UHDR-class data is kept: the platform's own keystore (SWR-MG-06). Null when the
     * host has no keystore it can destroy a key in. The shared app then keeps its data unencrypted and says the device cannot
     * clear itself, because a clear that cannot destroy the key would only claim to protect what it leaves readable. Null can also mean that
     * the keystore cannot be reached now (a computer's), so a launch that finishes a clear or an erase asks again at each try (`SWR-MG-08`).
     */
    val secretKeyStore: SecretKeyStore? get() = null

    /**
     * The warranty owner's own key, kept apart from [secretKeyStore] under another name in the same keystore, or null when the host has
     * none. It seals the owner's records and the hub token ([life.neurone.core.common.EncryptedKeyValueStore.warrantyOwnerKeys]), which
     * belong to no user: a user's clear destroys [secretKeyStore] and leaves this one, so a user's move off the device has no effect on
     * the owner's data; an erase destroys both (`REQ-SHDR-10` (e); the principal, 2026-11-30, `OI-PRIV-63`). A host that supplies
     * [secretKeyStore] supplies this too; with null, the owner's keys are sealed under [secretKeyStore] and a user's clear removes them.
     */
    val ownerKeyStore: SecretKeyStore? get() = null

    /**
     * The key that protects UHDR once the person's presence is established (`NP-APP-PRESENCE-001`), or null where the host has none to
     * offer. **Null until a host's binding and its migration of sealed installs are built** (`REQ-PRES-07`), so no host supplies one
     * yet and the gate does not appear. It is used only while [GatedSecretKeyStore.isEnabled]; [secretKeyStore] still holds the device tier.
     */
    val gatedKeyStore: GatedSecretKeyStore? get() = null

    /**
     * Whether the app is in the foreground, as the host knows it (an activity resumed, a scene active, a window focused). The shared
     * code has no lifecycle library, so the presence lock's background timeout (`REQ-PRES-03`) reads this. A host with no notion of
     * background leaves the default, and the lock then only asks at cold start.
     */
    val appInForeground: StateFlow<Boolean> get() = ALWAYS_FOREGROUND

    /**
     * Whether this host keeps the app's state in memory only, so that it is gone when the page or the app ends (the browser:
     * it has no keystore to seal state in and its storage is readable by any script, REQ-SW03-18 (b)). The person is told once, above
     * every screen, so that the onboarding screens coming back and the settings that did not stay are not a surprise.
     *
     * Every other host keeps state on disk, and is told when a run holds it unsealed (`SWR-MG-13` (c)): a phone too, whose Keystore or
     * Keychain can fail at first launch (`OI-PRIV-61`). There is no way for such a host to stay silent about it.
     */
    val holdsStateInMemoryOnly: Boolean get() = false

    /**
     * How this host reaches another phone on the local network for a direct move (SWR-MG-10), or null when it cannot (the
     * browser has no sockets). The sockets are written once for Android, the desktop apps and iOS (`LanLinkTransport`);
     * everything above them is the core's.
     */
    val linkTransport: LinkTransport? get() = null

    /** The app's own files, for the clear to overwrite and delete (SWR-MG-06), or null when the host holds none. */
    val migrationFiles: FileStore? get() = null

    /**
     * [migrationFiles] with [backupFolder], the folder the person chose for the backup, left out of what the clear overwrites when it is
     * inside the app's own files. The choice is sealed, so the app reads it and passes it here: a host that reads the raw store for it
     * gets ciphertext, which names no folder (`OI-PRIV-19`). A host with no chosen folder to leave out answers [migrationFiles].
     */
    fun migrationFilesExcluding(backupFolder: String?): FileStore? = migrationFiles

    /**
     * The save and open dialogs for a backup that is a file the person carries, or null when the host has none. A host with a
     * [migrationPlace] of its own needs no file; one without (a phone, a browser) supplies this, and the screens then make the
     * backup as a file ([life.neurone.shared.migration.PortableFilePlace]). Composable because Android registers its dialogs
     * with the composition. The same object for the whole run: a dialog may be answered after the screen that opened it was built again,
     * and the backup that waits for the answer is the run's ([AppServices.backingUp]).
     */
    @Composable
    fun rememberFileTransfer(): FileTransfer? = null

    /**
     * Erases everything this host keeps for the app and starts it afresh, or null when the host has no such action to offer.
     * The browser has one: its storage is a page's, readable by any script on it, so the person is given a way to empty it
     * (the privacy review, Finding 2). A phone or a computer has the device-clear after a move (SWR-MG-06) and the erase of
     * SWR-MG-17 ([endRunAfterErase], [restartAfterErase]). The host does its own restart (the browser reloads the page); the shared screen only asks, after
     * the person has said they understand it cannot be undone.
     */
    val eraseLocalData: (() -> Unit)? get() = null

    /**
     * Ends this run of the app, for a host that keeps its state on disk and has a way to stop (the desktop apps). Having it, or
     * [restartAfterErase], is what offers the person "erase the data on this device" (SWR-MG-17): the erase deletes the files and the
     * stored keys, and the run still holds the old state in memory, so the run must end rather than carry on and write it back. With
     * it the person is offered a button that closes the app (SWR-MG-17 (c)), after an erase and after the clear that follows a move
     * (SWR-MG-06). Null for a host that cannot end its run: a phone, which starts afresh in place instead ([restartAfterErase]), and the
     * browser, which has [eraseLocalData]. A phone's data does not go with the app on its own (`OI-PRIV-78`: an iOS Keychain item outlives
     * the app, and removing the app tells no analytics relay and no cloud provider), so a phone is offered the erase too.
     */
    val endRunAfterErase: (() -> Unit)? get() = null

    /**
     * Drops this run's in-memory state and starts the app afresh in place, for a host that keeps its state on disk and cannot end its own
     * run (the phones: an iOS app is not to quit itself, SWR-MG-17 (d)). The host keeps its services in a [RestartableAppServices] and
     * passes its `restart` here; the erase, or the clear that follows a move (SWR-MG-06), calls it as soon as it is done, with what it
     * reported, so the old run never gets the chance to write its state back, and the fresh run tells the person what was done. Used only
     * when [endRunAfterErase] is null.
     */
    val restartAfterErase: ((life.neurone.shared.migration.Wiped) -> Unit)? get() = null

    /**
     * True when removing the app deletes everything it keeps and runs none of its code first: a phone (iOS and Android). Removal then
     * sends no analytics ID to the erasure relay (`REQ-SW03-19` (d)) and revokes no cloud grant (`SWR-MG-30` (d)), so the analytics
     * and cloud-account screens tell the person to turn analytics off, and sign out, before removing it (`REQ-SW03-19` (h),
     * `SWR-MG-30` (g); the principal, 2026-12-01, `OI-PRIV-78` Q3). False on a computer, whose removal leaves the data folder and so
     * the ID and its queue for a reinstall, and which offers its own erase (`SWR-MG-17`), and on the browser, which sends no analytics.
     */
    val removalRunsNoCode: Boolean get() = false

    /**
     * The host's switch for keeping the window out of screenshots, screen recording and the app switcher's thumbnail while a screen
     * that shows the recovery code, a backup, consent choices or the session history is on show (REQ-SW03-36 (b), (c)). Android
     * supplies one (`FLAG_SECURE`). Null for a host with no such switch: the iOS host covers its app-switcher snapshot itself, for
     * every screen (REQ-SW03-36 (d)); a computer and a browser have none.
     */
    val screenCaptureBlocker: ScreenCaptureBlocker? get() = null

    /**
     * The host's switch for keeping the screen from going dark by itself, on while a direct move between two phones needs the link
     * (SWR-MG-10) and while a phone is cleared or erased (SWR-MG-06, SWR-MG-17). The phones supply one. Null for a computer and a browser.
     */
    val screenKeeper: ScreenKeeper? get() = null

    /**
     * Reads the QR code of a colleague's creator key with the camera (`REQ-NPPS-44`). Every host has one. With null the key is typed or
     * pasted.
     */
    val qrScanner: QrScanner? get() = null

    /**
     * True when the host itself moves the focused text field above the on-screen keyboard. The iOS host does (Compose Multiplatform shifts
     * the view, `MainViewController`), so the shared screens leave the keyboard out of what they keep clear of, or the field would move
     * twice. False, the default, where the window only reports the keyboard as an inset and the screens keep clear of it themselves:
     * Android, whose manifest asks for `adjustResize` so the window does not pan, and a computer or a browser, which report no keyboard.
     */
    val movesFocusedFieldAboveKeyboard: Boolean get() = false

    /**
     * An action that asks the operating system for whatever it needs before [bleCentral] may scan
     * (Android's runtime Bluetooth permissions) and then re-reads the adapter state. Composable
     * because Android registers its permission launcher with the composition; a platform with
     * nothing to ask for returns an action that only refreshes the central.
     */
    @Composable
    fun rememberBleConnectAction(): () -> Unit
}

/**
 * A place a backup can go (SWR-MG-10): the six object calls of its [store], and the [route] descriptor that says what the
 * place can promise (an exclusive create, above all), which the core checks before it offers the place for a migration.
 * [label] names the place for the person, such as the folder; it is shown as given and is never a user's data.
 * [carriesRecordings] is whether the recordings in the UHDR folder may go beside the bundle: a cloud service keeps the bundle only,
 * because every object crosses the store's calls whole, in memory, and a recording is not small (SWR-MG-21).
 * [id] names the place for the app from one run to the next: a chosen folder as the folder choice keeps it (`np.backup.folder`), a cloud
 * account by its own id, else the label. The recordings a person deleted that a folder backup still holds are kept against it
 * (`REQ-SW03-37` (b)), and so is the place the warranty owner turned automatic backup on for (`REQ-SHDR-10` (u)).
 * [showsWriteTimes] is whether the folder shows when each file was written, because the host cannot set a file's times there
 * (Android's document-tree folders); the backup screen then says so (`REQ-SW03-29` (f), `OI-BACKUP-02`).
 */
class MigrationPlace(
    val label: String,
    val store: ObjectStore,
    val route: RouteDescriptor,
    val carriesRecordings: Boolean = true,
    val id: String = label,
    val showsWriteTimes: Boolean = false,
)

/** The analytics backend until the production vendor is selected and its DPA executed (NP-PRIV-AUDIT-001 HIGH-1). */
class NoOpAnalyticsBackend : AnalyticsBackend {
    override fun configure() {}
    override fun reset() {}
    override fun track(event: String, properties: Map<String, String>) {}
}

/** What a host with no foreground signal reports. */
internal val ALWAYS_FOREGROUND: StateFlow<Boolean> = MutableStateFlow(true)
