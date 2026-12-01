package life.neurone.shared

import kotlinx.cinterop.ExperimentalForeignApi
import kotlinx.cinterop.ptr
import platform.CoreFoundation.CFDictionaryCreateMutable
import platform.CoreFoundation.CFDictionarySetValue
import platform.CoreFoundation.CFRelease
import platform.CoreFoundation.kCFTypeDictionaryKeyCallBacks
import platform.CoreFoundation.kCFTypeDictionaryValueCallBacks
import platform.Foundation.CFBridgingRetain
import platform.Foundation.NSApplicationSupportDirectory
import platform.Foundation.NSBundle
import platform.Foundation.NSDocumentDirectory
import platform.Foundation.NSFileManager
import platform.Foundation.NSLog
import platform.Foundation.NSSearchPathDirectory
import platform.Foundation.NSSearchPathForDirectoriesInDomains
import platform.Foundation.NSUserDefaults
import platform.Foundation.NSUserDomainMask
import platform.Security.SecItemDelete
import platform.Security.errSecItemNotFound
import platform.Security.errSecSuccess
import platform.Security.kSecAttrAccount
import platform.Security.kSecAttrService
import platform.Security.kSecClass
import platform.Security.kSecClassGenericPassword

/** The marker [checkReinstall] keeps in `NSUserDefaults`, which goes with the app. Sorted as `perInstall` (SWR-MG-01); only its presence counts, so a store that seals it or a clear that forgets it does no harm (the next launch checks again, and deletes only beside an empty container). */
internal const val INSTALL_MARKER = "np.install.checked"

/**
 * The iOS app container for [checkReinstall]. A stored value is any key in the app's own `NSUserDefaults` domain (not the global or
 * registration domains) other than the marker; a file is any entry in `Documents/` or `Library/Application Support/`, the two folders
 * the app writes (`IosPlatformServices.migrationFiles`). Whatever a framework writes there counts as state too, which errs towards
 * keeping a key, never towards deleting one.
 */
class IosInstallContainer(
    private val defaults: NSUserDefaults = NSUserDefaults.standardUserDefaults,
    private val domain: String? = NSBundle.mainBundle.bundleIdentifier,
    private val folders: List<String> = listOf(NSDocumentDirectory, NSApplicationSupportDirectory).map(::userFolder),
) : InstallContainer {
    override fun hasMarker(): Boolean = defaults.objectForKey(INSTALL_MARKER) != null

    override fun writeMarker() {
        defaults.setBool(true, forKey = INSTALL_MARKER)
        // Kept before anything else is written, so a crash later in this launch does not run the check again over the new state.
        defaults.synchronize()
    }

    @OptIn(ExperimentalForeignApi::class)
    override fun holdsAppState(): Boolean {
        // No bundle identifier (not expected in an app) means the domain cannot be read: unsure, so state.
        val name = domain ?: return true
        val stored = defaults.persistentDomainForName(name)?.keys?.any { it != INSTALL_MARKER } ?: false
        if (stored) return true
        val files = NSFileManager.defaultManager
        return folders.any { folder ->
            if (!files.fileExistsAtPath(folder)) false
            // A folder that exists and cannot be listed is unsure, so state.
            else files.contentsOfDirectoryAtPath(folder, null)?.isNotEmpty() ?: true
        }
    }
}

private fun userFolder(directory: NSSearchPathDirectory): String =
    NSSearchPathForDirectoriesInDomains(directory, NSUserDomainMask, true).first() as String

/**
 * One generic-password item, deleted by service and account. `SecItemDelete` reads nothing and asks for no presence, even on the gated
 * item's `.userPresence` access control (as `IosGatedSecretKeyStore.destroy`).
 */
@OptIn(ExperimentalForeignApi::class)
class IosKeychainItem(private val service: String, private val account: String) : LeftoverKeychainItem {
    override val name: String get() = service

    override fun delete(): KeychainDelete {
        val q = CFDictionaryCreateMutable(null, 0, kCFTypeDictionaryKeyCallBacks.ptr, kCFTypeDictionaryValueCallBacks.ptr)!!
        CFDictionarySetValue(q, kSecClass, kSecClassGenericPassword)
        CFDictionarySetValue(q, kSecAttrService, CFBridgingRetain(service))
        CFDictionarySetValue(q, kSecAttrAccount, CFBridgingRetain(account))
        val status = SecItemDelete(q)
        CFRelease(q)
        return when (status) {
            errSecSuccess -> KeychainDelete.DELETED
            errSecItemNotFound -> KeychainDelete.NOT_FOUND
            else -> KeychainDelete.FAILED.also { log("NeurOne: a leftover Keychain item ($service) was not deleted (status $status)") }
        }
    }
}

/**
 * Both Keychain items the shared iOS host keeps: the data key ([IosSecretKeyStore]) and the presence gate's key ([IosGatedSecretKeyStore]),
 * the second even while the gate is not offered, since a test build may have made it.
 */
fun iosKeychainItems(): List<LeftoverKeychainItem> = listOf(
    IosKeychainItem(IosSecretKeyStore.SERVICE, IosSecretKeyStore.ACCOUNT),
    IosKeychainItem(IosGatedSecretKeyStore.SERVICE, IosGatedSecretKeyStore.ACCOUNT),
)

/**
 * One line to the system log. No variadic argument: Kotlin/Native passes a Kotlin `String` to a C variadic function as a C string, so
 * `NSLog("%@", text)` reads it as an object and crashes. The text is the format, with any `%` escaped.
 */
private fun log(text: String) = NSLog(text.replace("%", "%%"))

/** The launch check of `SWR-MG-17` (d) on this phone. [IosApp] runs it before it builds the services. */
fun purgeLeftoverKeychainItems(): ReinstallCheck =
    checkReinstall(IosInstallContainer(), iosKeychainItems()).also { result ->
        when (result) {
            is ReinstallCheck.Purged -> log("NeurOne: first launch after a reinstall; deleted the leftover Keychain items ${result.deleted.joinToString()}")
            is ReinstallCheck.Incomplete -> log("NeurOne: first launch after a reinstall; could not delete ${result.failed.joinToString()}, tried again at the next launch")
            else -> Unit
        }
    }
