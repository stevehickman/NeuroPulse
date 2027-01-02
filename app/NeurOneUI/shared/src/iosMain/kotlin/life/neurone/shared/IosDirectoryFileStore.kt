package life.neurone.shared

import kotlinx.cinterop.CPointer
import kotlinx.cinterop.ExperimentalForeignApi
import kotlinx.cinterop.addressOf
import kotlinx.cinterop.convert
import kotlinx.cinterop.usePinned
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import life.neurone.core.migration.FileStore
import life.neurone.core.migration.StoredFile
import platform.Foundation.NSFileManager
import platform.Foundation.NSFileSize
import platform.Foundation.NSFileType
import platform.Foundation.NSFileTypeDirectory
import platform.Foundation.NSFileTypeRegular
import platform.Foundation.NSFileTypeSymbolicLink
import platform.Foundation.NSNumber
import platform.posix.ENOENT
import platform.posix.FILE
import platform.posix.SEEK_SET
import platform.posix.errno
import platform.posix.fclose
import platform.posix.fflush
import platform.posix.fileno
import platform.posix.fopen
import platform.posix.fseek
import platform.posix.fsync
import platform.posix.fwrite

/**
 * A [FileStore] over one folder tree on this device (SWR-MG-06), the iOS counterpart of the JVM's `DirectoryFileStore` and written
 * to the same contract: [list] reports every regular file under the folder with its path relative to it (forward slashes), no
 * path may leave the folder, [write] overwrites in place and [sync] forces the file to storage. The in-place overwrite is
 * POSIX (`fopen` in update mode, `fwrite`, `fsync`), because the clear must change the bytes of the file that is there, not
 * replace it with another. All of it is done off the caller's thread, which is the main one (SWR-MG-06). Wrapped by
 * `KeepingFileStore` and `FolderUnionFileStore` (common code) for the host's folders.
 */
@OptIn(ExperimentalForeignApi::class)
class IosDirectoryFileStore(root: String) : FileStore {
    private val base = root.trimEnd('/')
    private val manager = NSFileManager.defaultManager

    private fun resolve(path: String): String {
        val segments = path.split('/')
        require(path.isNotEmpty() && segments.none { it.isEmpty() || it == "." || it == ".." }) { "unsafe path '$path'" }
        // No segment on the way may be a symbolic link: `fopen` follows one, and the clear's overwrite would then land in a file
        // outside the folder (OI-PRIV-10 point 3). The attributes are those of the item itself, never of what a link points at.
        var at = base
        for (segment in segments) {
            at = "$at/$segment"
            require(manager.attributesOfItemAtPath(at, error = null)?.get(NSFileType) != NSFileTypeSymbolicLink) { "path goes through a link: '$path'" }
        }
        return "$base/$path"
    }

    override suspend fun list(): List<StoredFile> = withContext(Dispatchers.Default) { filesIn(base).sortedBy { it.path } }

    /** The files in [folder] and the folders below it. One that has gone holds none; one that cannot be read is an error. */
    private fun filesIn(folder: String): List<StoredFile> {
        val names = manager.contentsOfDirectoryAtPath(folder, error = null)
        check(names != null || !manager.fileExistsAtPath(folder)) { "could not read $folder" }
        return names.orEmpty().flatMap { name ->
            val item = "$folder/$name"
            val attributes = manager.attributesOfItemAtPath(item, error = null).orEmpty()
            when (attributes[NSFileType]) {
                NSFileTypeRegular -> listOf(StoredFile(item.removePrefix("$base/"), (attributes[NSFileSize] as? NSNumber)?.longLongValue ?: 0L))
                NSFileTypeDirectory -> filesIn(item)
                else -> emptyList()
            }
        }
    }

    /** Does [work] on the file as it is, or nothing when it has gone. */
    private suspend fun update(path: String, work: (CPointer<FILE>) -> Unit): Unit = withContext(Dispatchers.Default) {
        val file = fopen(resolve(path), "r+b")
        if (file == null) {
            check(errno == ENOENT) { "could not open $path for update" }
            return@withContext
        }
        try { work(file) } finally { fclose(file) }
    }

    override suspend fun write(path: String, offset: Long, bytes: ByteArray) = update(path) { file ->
        check(fseek(file, offset.convert(), SEEK_SET) == 0) { "could not seek in $path" }
        if (bytes.isNotEmpty()) {
            val written = bytes.usePinned { fwrite(it.addressOf(0), 1.convert(), bytes.size.convert(), file) }
            check(written.toLong() == bytes.size.toLong()) { "short write to $path" }
        }
        check(fflush(file) == 0) { "could not flush $path" }
    }

    override suspend fun sync(path: String) = update(path) { file -> check(fsync(fileno(file)) == 0) { "could not sync $path" } }

    override suspend fun delete(path: String) {
        withContext(Dispatchers.Default) { manager.removeItemAtPath(resolve(path), error = null) }
    }
}
