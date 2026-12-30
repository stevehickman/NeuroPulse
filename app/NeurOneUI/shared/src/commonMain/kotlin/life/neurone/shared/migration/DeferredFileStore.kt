package life.neurone.shared.migration

import life.neurone.core.migration.FileStore
import life.neurone.core.migration.StoredFile

/** A [FileStore] that asks [resolve] for the store each time it is used, so a value that can change (the chosen backup folder) is read when it is needed and not when the app started. */
class DeferredFileStore(private val resolve: () -> FileStore) : FileStore {
    /**
     * Whether a call is under way. A clear or an erase does everything between two calls without giving its thread back, so whoever asks on
     * that thread sees true from the first file until the last one is gone.
     */
    var isInUse = false
        private set

    private suspend fun <T> call(work: suspend (FileStore) -> T): T {
        isInUse = true
        return try { work(resolve()) } finally { isInUse = false }
    }

    override suspend fun list(): List<StoredFile> = call { it.list() }
    override suspend fun write(path: String, offset: Long, bytes: ByteArray) = call { it.write(path, offset, bytes) }
    override suspend fun sync(path: String) = call { it.sync(path) }
    override suspend fun delete(path: String) = call { it.delete(path) }
}
