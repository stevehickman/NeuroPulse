package life.neurone.shared

import kotlinx.cinterop.ExperimentalForeignApi
import platform.Foundation.NSApplicationSupportDirectory
import platform.Foundation.NSDocumentDirectory
import platform.Foundation.NSFileManager
import platform.Foundation.NSSearchPathForDirectoriesInDomains
import platform.Foundation.NSUserDomainMask

/**
 * Where the iOS app keeps its files (`REQ-UHDRFP-01`; `OI-EDF-01` Q1, the principal, 2026-12-11). The host declares file sharing, and iOS
 * shows the whole of Documents in the Files app and in a trusted computer's file sharing; it cannot share one folder and hide the rest. So
 * Documents holds only what the person takes out: the sealed backup folder (`NeurOne Backups`) and nothing else the app writes. The
 * recordings (`UHDR/`) and the hub's SHDR records (`shdr_staging-<key>.bin`) are kept in Application Support, which neither shows. A
 * recording the person exports goes where they choose, through the document picker.
 *
 * An earlier build kept the recordings and the SHDR records in Documents. [moveOutOfDocuments] moves whatever it left there, and runs
 * before either folder is first used on every launch, so a move that failed part-way is finished at the next one.
 */
@OptIn(ExperimentalForeignApi::class)
internal object IosAppFolders {
    /** The recordings' folder, in Application Support and in Documents before. */
    const val UHDR = "UHDR"

    private const val SHDR_PREFIX = "shdr_staging"
    private const val SHDR_SUFFIX = ".bin"

    fun documents(): String = NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, true).first() as String

    /** Application Support, made if it is not there yet: iOS does not make it for an app. */
    fun support(): String {
        val path = NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, true).first() as String
        NSFileManager.defaultManager.createDirectoryAtPath(path, withIntermediateDirectories = true, attributes = null, error = null)
        return path
    }

    /** Move what an earlier build left in Documents into Application Support ([moveOut]). */
    fun moveOutOfDocuments(): Int = moveOut(documents(), support())

    /**
     * Move every recording in [documents]`/UHDR` into [support]`/UHDR`, and every SHDR record in [documents] into [support], then remove the
     * emptied `UHDR` folder from [documents]. A file already in [support] under the same name is the newer build's and is kept; the copy in
     * [documents] is deleted. The one unbound `shdr_staging.bin` an earlier version wrote names no helmet and is deleted unread, as
     * [IosShdrStaging] deletes it. Returns how many of those files are still in [documents] afterwards.
     */
    fun moveOut(documents: String, support: String, files: NSFileManager = NSFileManager.defaultManager): Int {
        var left = 0
        val oldUhdr = "$documents/$UHDR"
        val newUhdr = "$support/$UHDR"
        val recordings = names(oldUhdr, files)
        if (recordings.isNotEmpty()) files.createDirectoryAtPath(newUhdr, withIntermediateDirectories = true, attributes = null, error = null)
        for (name in recordings) if (!move("$oldUhdr/$name", "$newUhdr/$name", files)) left++
        if (files.fileExistsAtPath(oldUhdr) && names(oldUhdr, files).isEmpty()) files.removeItemAtPath(oldUhdr, error = null)
        for (name in names(documents, files).filter { it.startsWith(SHDR_PREFIX) && it.endsWith(SHDR_SUFFIX) }) {
            val from = "$documents/$name"
            val done = if (name == SHDR_PREFIX + SHDR_SUFFIX) files.removeItemAtPath(from, error = null) else move(from, "$support/$name", files)
            if (!done) left++
        }
        return left
    }

    private fun names(folder: String, files: NSFileManager): List<String> =
        (files.contentsOfDirectoryAtPath(folder, error = null) ?: emptyList<Any?>()).mapNotNull { it as? String }

    private fun move(from: String, to: String, files: NSFileManager): Boolean =
        if (files.fileExistsAtPath(to)) files.removeItemAtPath(from, error = null) else files.moveItemAtPath(from, toPath = to, error = null)
}
