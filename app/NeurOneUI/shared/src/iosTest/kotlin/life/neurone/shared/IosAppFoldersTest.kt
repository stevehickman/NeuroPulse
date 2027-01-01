package life.neurone.shared

import kotlinx.cinterop.BetaInteropApi
import kotlinx.cinterop.ExperimentalForeignApi
import platform.Foundation.NSFileManager
import platform.Foundation.NSString
import platform.Foundation.NSTemporaryDirectory
import platform.Foundation.NSUTF8StringEncoding
import platform.Foundation.NSUUID
import platform.Foundation.create
import platform.Foundation.stringWithContentsOfFile
import platform.Foundation.writeToFile
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse

// Where the iOS app keeps its files (REQ-UHDRFP-01 (d); OI-EDF-01 Q1, the principal, 2026-12-11): the recordings and the SHDR records in
// Application Support, which the Files app does not show, and what an earlier build left in Documents moved there. Runs on the iOS
// simulator only (:shared:iosSimulatorArm64Test, the kotlin-ios-ci workflow), in two temporary folders standing in for the two.
@OptIn(ExperimentalForeignApi::class, BetaInteropApi::class)
class IosAppFoldersTest {

    private val files = NSFileManager.defaultManager

    private fun folder(): String =
        (NSTemporaryDirectory() + "app-folders-" + NSUUID().UUIDString).also { files.createDirectoryAtPath(it, withIntermediateDirectories = true, attributes = null, error = null) }

    private fun write(path: String, text: String) {
        NSString.create(string = text).writeToFile(path, atomically = true, encoding = NSUTF8StringEncoding, error = null)
    }

    private fun read(path: String): String? = NSString.stringWithContentsOfFile(path, encoding = NSUTF8StringEncoding, error = null)

    // @verifies REQ-UHDRFP-01#d
    @Test
    fun whatAnEarlierBuildLeftInDocumentsIsMovedWhereTheFilesAppDoesNotShowIt() {
        val documents = folder()
        val support = folder()
        files.createDirectoryAtPath("$documents/UHDR", withIntermediateDirectories = true, attributes = null, error = null)
        write("$documents/UHDR/session_1.edf", "one")
        write("$documents/UHDR/session_2.edf", "old two")
        files.createDirectoryAtPath("$support/UHDR", withIntermediateDirectories = true, attributes = null, error = null)
        write("$support/UHDR/session_2.edf", "new two")
        write("$documents/shdr_staging-abc.bin", "record")
        write("$documents/shdr_staging.bin", "unbound")
        files.createDirectoryAtPath("$documents/NeurOne Backups", withIntermediateDirectories = true, attributes = null, error = null)
        write("$documents/NeurOne Backups/wf-index.npa", "backup")

        assertEquals(0, IosAppFolders.moveOut(documents, support))
        assertEquals("one", read("$support/UHDR/session_1.edf"))
        assertEquals("new two", read("$support/UHDR/session_2.edf"), "a file the new folder already holds is kept")
        assertEquals("record", read("$support/shdr_staging-abc.bin"))
        assertFalse(files.fileExistsAtPath("$documents/UHDR"), "no recording is left in Documents")
        assertFalse(files.fileExistsAtPath("$documents/shdr_staging-abc.bin"))
        assertFalse(files.fileExistsAtPath("$documents/shdr_staging.bin"))
        assertFalse(files.fileExistsAtPath("$support/shdr_staging.bin"), "the unbound record names no helmet and is deleted unread")
        assertEquals("backup", read("$documents/NeurOne Backups/wf-index.npa"), "the backup folder stays where the person can copy it")
        assertEquals(0, IosAppFolders.moveOut(documents, support), "the next launch finds nothing to move")
    }
}
