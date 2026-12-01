package life.neurone.shared

import kotlinx.cinterop.ExperimentalForeignApi
import platform.Foundation.NSFileManager
import platform.Foundation.NSTemporaryDirectory
import platform.Foundation.NSUUID
import platform.Foundation.NSUserDefaults
import kotlin.test.AfterTest
import kotlin.test.Test
import kotlin.test.assertFalse
import kotlin.test.assertTrue

// What the iOS container probe of SWR-MG-36 counts as the app's state. A defaults suite and temporary folders stand in for the app's
// own domain and folders. The Keychain delete is not tested here: a Kotlin test binary on the simulator has no app host and no
// Keychain entitlement. Runs on the iOS simulator only (:shared:iosSimulatorArm64Test, the kotlin-ios-ci workflow); nothing here runs
// on Linux.
@OptIn(ExperimentalForeignApi::class)
class IosInstallContainerTest {
    private val suite = "life.neurone.test.${NSUUID().UUIDString}"
    private val defaults = NSUserDefaults(suiteName = suite)
    private val root = NSTemporaryDirectory() + NSUUID().UUIDString
    private val documents = "$root/Documents"
    private val support = "$root/Support"
    private val container = IosInstallContainer(defaults, suite, listOf(documents, support))

    @AfterTest
    fun cleanUp() {
        defaults.removePersistentDomainForName(suite)
        NSFileManager.defaultManager.removeItemAtPath(root, null)
    }

    // @verifies SWR-MG-36#a
    @Test
    fun anEmptyContainerHoldsNoState() {
        assertFalse(container.holdsAppState())
        NSFileManager.defaultManager.createDirectoryAtPath(documents, true, null, null)
        assertFalse(container.holdsAppState(), "an empty folder is not state")
    }

    // @verifies SWR-MG-36#a
    @Test
    fun theMarkerIsNotStateAndIsKept() {
        assertFalse(container.hasMarker())
        container.writeMarker()
        assertTrue(container.hasMarker())
        assertFalse(container.holdsAppState())
    }

    // @verifies SWR-MG-36#b
    @Test
    fun aStoredValueOrAFileIsState() {
        defaults.setObject("x", forKey = "np.any.key")
        assertTrue(container.holdsAppState())
        defaults.removeObjectForKey("np.any.key")
        assertFalse(container.holdsAppState())
        NSFileManager.defaultManager.createDirectoryAtPath(support, true, null, null)
        NSFileManager.defaultManager.createFileAtPath("$support/f", null, null)
        assertTrue(container.holdsAppState())
    }
}
