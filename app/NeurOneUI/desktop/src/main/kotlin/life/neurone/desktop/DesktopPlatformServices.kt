package life.neurone.desktop

import life.neurone.core.migration.LinkTransport
import life.neurone.shared.migration.LanLinkTransport
import androidx.compose.runtime.Composable
import life.neurone.core.analytics.AnalyticsBackend
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.SecretKeyStore
import life.neurone.core.migration.FileStore
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.core.session.ProtocolSigner
import life.neurone.shared.NoOpAnalyticsBackend
import life.neurone.shared.HostPlatformServices
import life.neurone.shared.PictureQrScanner
import life.neurone.shared.ble.BleCentral
import java.io.File
import java.util.Properties
import kotlin.reflect.KProperty

/**
 * The macOS / Windows / Linux half of the cross-platform seam.
 *
 * Bluetooth is btleplug through JNI ([DesktopBleCentral]); where its native library is absent the hub link is
 * [life.neurone.shared.ble.UnavailableBleCentral] and everything that does not need the hub still works.
 */
class DesktopPlatformServices(
    override val keyValueStore: KeyValueStore = FileKeyValueStore(
        desktopDataDirectory.resolve(KEY_VALUE_FILE),
        DataFileProtection.forThisSystem(),
    ),
    override val bleCentral: BleCentral = createDesktopBleCentral(keyValueStore),
    override val protocolSigner: ProtocolSigner = Ed25519ProtocolSigner(),
    override val analyticsBackend: AnalyticsBackend = NoOpAnalyticsBackend(),
    override val httpTransport: life.neurone.core.net.HttpTransport? = JdkHttpTransport(),
    override val analyticsConfig: life.neurone.core.analytics.AnalyticsConfig? = desktopAnalyticsConfig(),
    override val authorizationLauncher: life.neurone.core.cloudauth.AuthorizationLauncher? = DesktopBrowser.launcher(),
    override val redirectPlatform: life.neurone.core.cloudauth.RedirectPlatform? = life.neurone.core.cloudauth.RedirectPlatform.DESKTOP,
) : HostPlatformServices {

    // What this host has not, and why (HostPlatformServices).
    /** The hub is a real one. */
    override val simulatedHub: Boolean = false
    /** How firmware reaches a computer is not settled (`OI-OTA-01`); the update screen says that updates are unavailable. */
    override val firmwareSource: life.neurone.core.ota.FirmwareUpdateProviding? = null
    /** The person chooses the folder ([folderPlaces]). */
    override val migrationPlace: life.neurone.shared.MigrationPlace? = null
    /** The app makes the backup itself, from the tray, and [loginItem] starts it. */
    override val backgroundBackup: life.neurone.shared.migration.BackgroundBackupScheduler? = null
    /** State is kept on disk; the erase is [endRunAfterErase]'s. */
    override val holdsStateInMemoryOnly: Boolean = false
    override val eraseLocalData: (() -> Unit)? = null
    /** The app ends instead ([endRunAfterErase]). */
    override val restartAfterErase: ((life.neurone.shared.migration.Wiped) -> Unit)? = null
    /** Removing the app leaves its data folder. */
    override val removalRunsNoCode: Boolean = false
    /** A computer has no such switch that this host can reach, and no on-screen keyboard to clear. */
    override val screenCaptureBlocker: life.neurone.shared.ScreenCaptureBlocker? = null
    /** A computer's display going dark does not take the app out of the foreground, as a phone's does. Nothing here keeps it from sleeping. */
    override val screenKeeper: life.neurone.shared.ScreenKeeper? = null
    override val movesFocusedFieldAboveKeyboard: Boolean = false

    /** The JDK client with the relay's SPKI pins, `https` only (REQ-SHDR-04). */
    override fun fleetTransport(relayHost: String, pins: List<String>): life.neurone.core.net.HttpTransport =
        pinnedFleetTransport(pins)

    /** Where the hub's SHDR record waits, one file per helmet, beside the app's data (REQ-SHDR-01, REQ-SHDR-08 (f)). */
    override val shdrStaging: life.neurone.core.analytics.ShdrStaging =
        life.neurone.core.analytics.FileShdrStaging(desktopDataDirectory)

    /** The system credential store, if it proves it can keep and remove a secret; otherwise none (SWR-MG-06), until it does. */
    override val secretKeyStore: SecretKeyStore? by UntilFound { DesktopSecretKeyStore.create() }

    /** The warranty owner's own key (`REQ-SHDR-10` (e), `OI-PRIV-63`): another credential-store entry, which a user's clear leaves. */
    override val ownerKeyStore: SecretKeyStore? by UntilFound { DesktopSecretKeyStore.create(service = DesktopSecretKeyStore.OWNER_SERVICE) }

    /**
     * The presence gate by a passphrase, on every desktop system until the native presence call exists (`NP-APP-PRESENCE-001` §6,
     * increment 6, `OI-PRES-03`): macOS and Windows keep it until a native presence call is wanted, Linux has none to bind to. Its record is
     * kept outside the sealed tiers because it is read before anyone is present, and sealed under the system credential store's key, so a
     * copied data folder alone cannot be guessed at offline (`REQ-PRES-10`). Dark: null until [OFFER_PRESENCE_GATE] is set, after the
     * installed app's device runs. The window's focus is its foreground signal ([setWindowFocused]), so the lock also asks after the background timeout.
     */
    override val gatedKeyStore: life.neurone.core.common.GatedSecretKeyStore? =
        if (OFFER_PRESENCE_GATE) life.neurone.core.common.PassphraseGatedSecretKeyStore(keyValueStore, { secretKeyStore }) else null

    /** The computer's camera, for reading a colleague's key code (`REQ-NPPS-44`); opened only while the scan view is on screen. */
    override val qrScanner: life.neurone.shared.QrScanner? = PictureQrScanner { DesktopCamera() }

    private val foreground = kotlinx.coroutines.flow.MutableStateFlow(true)

    /** Whether the app's window is the one the person is working in, for the presence lock's background timeout (`REQ-PRES-03`). */
    override val appInForeground: kotlinx.coroutines.flow.StateFlow<Boolean> get() = foreground

    /**
     * Called by the window with its focus: the app is "in the background" when its window is hidden in the tray, minimised or not the
     * focused window. The passphrase prompt is inside the window, so asking for it never counts as leaving.
     */
    fun setWindowFocused(focused: Boolean) {
        foreground.value = focused
    }

    /**
     * Where a backup goes: the folder the person chose, or `backups` beside the app's data, from which they copy it to a USB drive or
     * the new computer. The operating system arbitrates the claim (a hard link), so a folder promises an exclusive create (SWR-MG-07).
     * Made on first use, not at start-up.
     */
    override val folderPlaces: DesktopFolderPlaces = DesktopFolderPlaces(desktopDataDirectory)

    /** The consumable reminders as tray balloons, generic by design; the host attaches the tray once it is composed. */
    override val reminderNotifier: DesktopReminderNotifier = DesktopReminderNotifier()

    /** Starting at sign-in, for an installed copy; null in a development run, which has no launcher to start. */
    override val loginItem: life.neurone.shared.LoginItem? by lazy { DesktopLoginItem.forThisSystem() }

    /** Download: the hub's EDF+ recordings, in the data folder so the clear overwrites them with the rest. */
    override val uhdrFolder: life.neurone.shared.session.UhdrFolder by lazy { DesktopUhdrFolder(desktopDataDirectory.resolve("UHDR")) }

    /**
     * SWR-MG-06: every file in the app's data folder (the key-value store's file and its temporary copy, and anything else the app
     * wrote there) except the chosen backup folder when it is inside it, which the clear runs against. Read each time, because the
     * choice can change.
     */
    override val migrationFiles: FileStore
        get() = desktopOwnFiles(desktopDataDirectory, folderPlaces.defaultFolder)

    /** The chosen folder comes from the app, which reads it from the sealed store; this host's raw store holds it as ciphertext. */
    override fun migrationFilesExcluding(backupFolder: String?): FileStore =
        desktopOwnFiles(desktopDataDirectory, backupFolder?.takeIf { it.isNotBlank() } ?: folderPlaces.defaultFolder)

    /** After "erase this device" the run holds the old state in memory, so the app ends and is started again (SWR-MG-17). */
    override val endRunAfterErase: (() -> Unit) = { kotlin.system.exitProcess(0) }

    /** A direct move to another phone on the same Wi-Fi: sockets written once for every host that has them (SWR-MG-10). */
    override val linkTransport: LinkTransport = LanLinkTransport()

    /** The system's save and open dialogs, for the person's protocols as a file and for a backup they carry. */
    private val fileTransfer = DesktopFileTransfer()

    @androidx.compose.runtime.Composable
    override fun rememberFileTransfer(): life.neurone.shared.migration.FileTransfer = fileTransfer

    @Composable
    override fun rememberBleConnectAction(): () -> Unit = { bleCentral.refresh() }
}

/** As `lazy`, but a null is not kept: what was not there is looked for again each time it is asked for, until it is found. */
internal class UntilFound<T : Any>(private val find: () -> T?) {
    private var found: T? = null

    @Synchronized operator fun getValue(owner: Any?, property: KProperty<*>): T? = found ?: find().also { found = it }
}

/**
 * The per-user application-data directory of the operating system the app is running on. Windows uses the per-machine `LOCALAPPDATA`,
 * not the roaming `APPDATA`: the data key is held in a per-machine credential store, so a data file that roamed would reach a machine
 * with no key (OI-DESKTOP-01, item 2).
 */
fun appDataDirectory(
    os: String = System.getProperty("os.name").lowercase(),
    home: String = System.getProperty("user.home"),
    env: (String) -> String? = System::getenv,
): File = when {
    "mac" in os -> File(home, "Library/Application Support/NeurOne")
    "win" in os -> File(env("LOCALAPPDATA") ?: "$home/AppData/Local", "NeurOne")
    else -> File(env("XDG_DATA_HOME") ?: "$home/.local/share", "NeurOne")
}

/** Where earlier releases kept the data on Windows (roaming), which [moveLegacyDataDirectory] moves out of; null on the other systems. */
fun legacyAppDataDirectory(
    os: String = System.getProperty("os.name").lowercase(),
    home: String = System.getProperty("user.home"),
    env: (String) -> String? = System::getenv,
): File? = if ("win" in os) File(env("APPDATA") ?: "$home/AppData/Roaming", "NeurOne") else null

/**
 * Moves what an earlier release left in [legacy] to [current], once. It acts only when [current] has no key-value file of its own, so
 * state already made here is never overwritten, and it leaves [legacy] untouched if the move fails (the next start tries again). A
 * rename is tried first, so the data never exists in two places; a copy-then-delete is the fallback across volumes.
 */
fun moveLegacyDataDirectory(legacy: File?, current: File) {
    if (legacy == null || !legacy.isDirectory || legacy.canonicalFile == current.canonicalFile) return
    if (current.resolve(KEY_VALUE_FILE).exists()) return
    runCatching {
        current.parentFile?.mkdirs()
        if (current.exists() && current.list().isNullOrEmpty()) current.delete()
        if (!current.exists() && legacy.renameTo(current)) return
        legacy.copyRecursively(current, overwrite = false)
        legacy.deleteRecursively()
    }
}

internal const val KEY_VALUE_FILE = "np-app.properties"

/** What a key-value file that cannot be read is put aside as. */
internal const val UNREADABLE_FILE_PREFIX = "unreadable-"

/** The data folder for this run, with anything an earlier release left elsewhere moved into it first. */
val desktopDataDirectory: File by lazy { appDataDirectory().also { moveLegacyDataDirectory(legacyAppDataDirectory(), it) } }

/**
 * [KeyValueStore] in one properties file, written whole to a temporary file and renamed over the
 * real one so a crash mid-write leaves the previous contents, not half of them. Every put persists
 * at once: this store holds consent decisions, and a decision the user made must survive the
 * process being killed a moment later.
 */
class FileKeyValueStore(
    private val file: File,
    private val protection: DataFileProtection = DataFileProtection.NONE,
) : KeyValueStore {
    private val properties = Properties()

    init {
        if (file.exists()) {
            // A file an earlier release wrote is brought under the protection now, not at the next save.
            protection.prepare(file)
            try {
                file.inputStream().use { properties.load(it) }
            } catch (ignored: IllegalArgumentException) {
                // Not as this store writes it: the app was ended as a clear or an erase overwrote this file, the last one it takes (SWR-MG-08), or
                // the disk is failing. Left where it is, it would keep the app from ever starting again. The next clear or erase takes it, under a
                // name that comes before this file's.
                properties.clear()
                java.nio.file.Files.move(
                    file.toPath(), File(file.parentFile, UNREADABLE_FILE_PREFIX + file.name).toPath(), java.nio.file.StandardCopyOption.REPLACE_EXISTING,
                )
            }
        }
    }

    @Synchronized private fun persist() {
        file.parentFile?.let { it.mkdirs(); protection.prepare(it) }
        val temporary = File(file.parentFile, file.name + ".tmp")
        // The temporary file is made owner-only and excluded from backups before anything is written to it, and the rename carries
        // both to the real file, so the real file is never in the open (SWR-MG-18).
        protection.prepare(temporary)
        temporary.outputStream().use { properties.store(it, null) }
        java.nio.file.Files.move(
            temporary.toPath(), file.toPath(),
            java.nio.file.StandardCopyOption.REPLACE_EXISTING, java.nio.file.StandardCopyOption.ATOMIC_MOVE,
        )
    }

    @Synchronized override fun getString(key: String): String? = properties.getProperty(key)
    @Synchronized override fun putString(key: String, value: String) {
        properties.setProperty(key, value); persist()
    }
    @Synchronized override fun getInt(key: String, default: Int): Int = properties.getProperty(key)?.toIntOrNull() ?: default
    @Synchronized override fun putInt(key: String, value: Int) = putString(key, value.toString())
    @Synchronized override fun getBoolean(key: String, default: Boolean): Boolean =
        properties.getProperty(key)?.toBooleanStrictOrNull() ?: default
    @Synchronized override fun putBoolean(key: String, value: Boolean) = putString(key, value.toString())
    @Synchronized override fun remove(key: String) {
        properties.remove(key); persist()
    }

    /** Written again, in case an earlier write failed and only the memory has it, and then forced to the disk with its new name. */
    @Synchronized override fun sync() {
        persist()
        java.nio.channels.FileChannel.open(file.toPath(), java.nio.file.StandardOpenOption.WRITE).use { it.force(true) }
    }
}

/** The folder `backups` inside the data folder, which is where a backup goes until another is chosen. */
internal const val BACKUP_FOLDER = "backups"

/**
 * Whether the desktop app offers the presence gate (`NP-APP-PRESENCE-001`). False until the passphrase gate has run in the installed app
 * on each desktop system and passed (the presence-gate boxes of the device runs, `OI-UI-KMP-06`,
 * `docs/external-facing/oi-ui-kmp-06-device-run-macos.md` and `-windows.md`): what the gate needs from the shared code is built
 * (`REQ-PRES-07`; `OI-PRIV-19` and `OI-PRIV-62` closed). Set true in its own change once those boxes pass.
 */
private const val OFFER_PRESENCE_GATE = false
