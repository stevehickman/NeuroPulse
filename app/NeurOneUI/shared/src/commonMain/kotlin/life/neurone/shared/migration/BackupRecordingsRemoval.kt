package life.neurone.shared.migration

import life.neurone.shared.MigrationPlace
import kotlin.coroutines.cancellation.CancellationException

// Deleting a person's recordings reaches every folder backup the app can open (REQ-SW03-37 (b); OI-PRIV-80 (2), the principal,
// 2026-12-11, option B). The folders the app can open are the ones it knows: the folder the person chose and the host's default or fixed
// folder. A folder the person used before and no longer uses is not one, and the screen says so. For each folder the app records the
// recordings deleted ([DeletedRecordings]) before it tries, so a stop part-way still leaves them listed, and then removes them where it
// can now: at once from a set the automatic backup's kept key opens; at the next backup or restore there from a folder it cannot reach,
// or from a set locked under a code or passphrase this phone does not keep, unless the person removes all of that set's recordings.

/** A folder backup the app can open, by the id its runs know it by ([MigrationPlace.id]). [open] gives its place, or fails when it cannot be reached now. */
class RecordingsFolder(val id: String, val open: () -> MigrationPlace)

/** What deleting reached in one folder backup. The screen says each but [NothingThere]. */
sealed interface FolderRemoval {
    /** The folder, by [RecordingsFolder.id]. */
    val folder: String

    /** The folder's backup holds none of the recordings deleted (it holds no recordings, or never held these). */
    class NothingThere(override val folder: String) : FolderRemoval

    /** The recordings deleted are removed from the backup in [label]. */
    class Removed(override val folder: String, val label: String) : FolderRemoval

    /** The folder cannot be reached now (a drive not plugged in, a revoked grant): they are removed at its next backup or restore. */
    class NotReached(override val folder: String) : FolderRemoval

    /**
     * The backup in [label] is locked under a code or passphrase this phone does not keep, so the app cannot tell which file is which:
     * they are removed at the next backup or restore there with that code or passphrase, or when the person removes all of its recordings.
     */
    class Locked(override val folder: String, val label: String) : FolderRemoval

    /** A folder the app used before and no longer uses: removed only if the person chooses it again and backs up or restores there. */
    class NotInUse(override val folder: String) : FolderRemoval
}

class BackupRecordingsRemoval(
    /** The folder backups the app can open now: read at each use, because the person may change the folder. */
    private val folders: () -> List<RecordingsFolder>,
    /** The automatic backup's kept key while it is on, else null ([ScheduledBackup.keptKey]). */
    private val keptKey: () -> BackupKey?,
    private val waveforms: WaveformBackup,
    private val deleted: DeletedRecordings,
) {
    /** Whether some folder backup may still hold a recording the person deleted. */
    val pending: Boolean get() = deleted.folders().isNotEmpty()

    /**
     * [names] were deleted on this device: record them for every folder backup the app can open, then remove them from each where it can
     * now, and say what happened in each.
     */
    suspend fun removeDeleted(names: Collection<String>): List<FolderRemoval> {
        val known = folders()
        deleted.add(known.map { it.id }, names)
        return if (names.isEmpty()) emptyList() else known.map { reach(it) }
    }

    /** Try again in every folder still listed, and say what happened in each. */
    suspend fun retry(): List<FolderRemoval> {
        val known = folders().associateBy { it.id }
        return deleted.folders().sorted().map { id -> known[id]?.let { reach(it) } ?: FolderRemoval.NotInUse(id) }
    }

    /** Remove every recording of the backup in [folder]: the person's choice where its set is locked ([FolderRemoval.Locked]). */
    suspend fun removeAll(folder: String): FolderRemoval {
        val f = folders().firstOrNull { it.id == folder } ?: return FolderRemoval.NotInUse(folder)
        val place = open(f) ?: return FolderRemoval.NotReached(folder)
        return when (waveforms.removeAll(place)) {
            WaveformRemoval.NoneInBackup -> FolderRemoval.NothingThere(folder)
            is WaveformRemoval.Removed -> FolderRemoval.Removed(folder, place.label)
            WaveformRemoval.Locked, WaveformRemoval.Unreachable -> FolderRemoval.NotReached(folder)
        }
    }

    private suspend fun reach(f: RecordingsFolder): FolderRemoval {
        val place = open(f) ?: return FolderRemoval.NotReached(f.id)
        return when (val r = waveforms.removeDeleted(place, keptKey())) {
            WaveformRemoval.NoneInBackup -> FolderRemoval.NothingThere(f.id)
            is WaveformRemoval.Removed -> if (r.removed > 0) FolderRemoval.Removed(f.id, place.label) else FolderRemoval.NothingThere(f.id)
            WaveformRemoval.Locked -> FolderRemoval.Locked(f.id, place.label)
            WaveformRemoval.Unreachable -> FolderRemoval.NotReached(f.id)
        }
    }

    /** The folder's place, or null when the host cannot open it now. */
    private fun open(f: RecordingsFolder): MigrationPlace? = try {
        f.open()
    } catch (ex: CancellationException) {
        throw ex
    } catch (ex: Exception) {
        null
    }
}
