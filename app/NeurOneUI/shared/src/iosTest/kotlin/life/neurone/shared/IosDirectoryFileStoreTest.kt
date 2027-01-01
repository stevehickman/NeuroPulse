package life.neurone.shared

import kotlinx.cinterop.ExperimentalForeignApi
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.cancelAndJoin
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import kotlinx.coroutines.runBlocking
import kotlinx.coroutines.yield
import platform.Foundation.NSData
import platform.Foundation.NSFileManager
import platform.Foundation.NSFilePosixPermissions
import platform.Foundation.NSTemporaryDirectory
import platform.Foundation.NSThread
import platform.Foundation.NSUUID
import platform.Foundation.dataWithContentsOfFile
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFails
import kotlin.test.assertFalse
import kotlin.test.assertTrue

// The app's own files on an iPhone, as the clear and the erase overwrite and delete them (SWR-MG-06). Runs on the iOS simulator only
// (:shared:iosSimulatorArm64Test, the kotlin-ios-ci workflow), in a temporary folder.
@OptIn(ExperimentalForeignApi::class)
class IosDirectoryFileStoreTest {
    private val manager = NSFileManager.defaultManager

    private fun folder() = (NSTemporaryDirectory() + "own-files-" + NSUUID().UUIDString).also {
        manager.createDirectoryAtPath("$it/UHDR", withIntermediateDirectories = true, attributes = null, error = null)
    }

    // The clear runs on the thread that draws the app's screens. Whatever else the app has to do there, the panic control included, waits
    // for as long as the clear holds it.
    // @verifies SWR-MG-06
    @Test
    fun theFileCallsWorkOnTheFileInPlaceAndGiveTheScreensThreadBackMeanwhile() = runBlocking {
        val root = folder()
        manager.createFileAtPath("$root/UHDR/session.edf", contents = ByteArray(10) { 1 }.toNSData(), attributes = null)
        val store = IosDirectoryFileStore(root)

        val screens = NSThread.currentThread
        var turnsOfTheRest = 0
        val restOfTheApp = launch { while (true) { turnsOfTheRest++; yield() } }
        // Work that is done before the caller has let go gives nobody a turn, so a call has a few tries.
        suspend fun givesItBack(call: suspend () -> Unit) = (1..100).any {
            val before = turnsOfTheRest
            call()
            assertEquals(screens, NSThread.currentThread, "what follows the call is there again")
            turnsOfTheRest > before
        }

        assertTrue(givesItBack { assertEquals(listOf("UHDR/session.edf" to 10L), store.list().map { it.path to it.size }) }, "list")
        assertTrue(givesItBack { store.write("UHDR/session.edf", 4, byteArrayOf(7, 7)) }, "write")
        assertTrue(givesItBack { store.sync("UHDR/session.edf") }, "sync")
        assertEquals(listOf<Byte>(1, 1, 1, 1, 7, 7, 1, 1, 1, 1), NSData.dataWithContentsOfFile("$root/UHDR/session.edf")!!.toByteArray().toList())
        assertTrue(givesItBack { store.delete("UHDR/session.edf") }, "delete")
        assertFalse(manager.fileExistsAtPath("$root/UHDR/session.edf"))
        restOfTheApp.cancel()
    }

    // The app goes on beside the overwrite, and takes files of its own away: a temporary one becomes another, a download is given up.
    // @verifies SWR-MG-06
    @Test
    fun aFileThatHasGoneMeanwhileStopsNothingAndIsNotMadeAgain() = runBlocking {
        val root = folder()
        manager.createFileAtPath("$root/UHDR/session.edf", contents = ByteArray(10).toNSData(), attributes = null)
        val store = IosDirectoryFileStore(root)
        val restOfTheApp = launch(Dispatchers.Default) {
            var n = 0
            while (isActive) {
                val folder = "$root/${n++}"
                manager.createDirectoryAtPath(folder, withIntermediateDirectories = false, attributes = null, error = null)
                manager.createFileAtPath("$folder/part.edf", contents = null, attributes = null)
                manager.removeItemAtPath(folder, error = null)
            }
        }
        repeat(1_000) { assertTrue("UHDR/session.edf" in store.list().map { it.path }) }
        restOfTheApp.cancelAndJoin()

        store.write("UHDR/gone.edf", 0, byteArrayOf(1))
        store.sync("UHDR/gone.edf")
        store.delete("UHDR/gone.edf")
        assertEquals(listOf("UHDR/session.edf"), store.list().map { it.path })
    }

    // The clear would say that everything is gone.
    // @verifies SWR-MG-06
    @Test
    fun aFolderThatCannotBeReadIsNotTakenForAnEmptyOne() = runBlocking<Unit> {
        val root = folder()
        manager.createDirectoryAtPath("$root/closed", withIntermediateDirectories = false, attributes = mapOf<Any?, Any?>(NSFilePosixPermissions to 0), error = null)
        assertFails { IosDirectoryFileStore(root).list() }
        assertEquals(emptyList(), IosDirectoryFileStore("$root/none").list().map { it.path }, "a folder that was never made holds nothing")
    }
}
