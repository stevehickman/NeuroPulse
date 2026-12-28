package life.neurone.shared.session

import life.neurone.shared.migration.BackupRecordingsRemoval
import life.neurone.shared.migration.FolderRemoval
import life.neurone.shared.migration.WaveformBackup
import kotlin.coroutines.cancellation.CancellationException

// Deleting the EEG recordings this device holds, when the person asks (REQ-SW03-37 (b); NP-PRIV-ANALYSIS-006 F-16). The biometric
// release says a recording stays on the device until the person deletes it; withdrawing the release deletes nothing. Deleting reaches
// the app's UHDR folder and every folder backup the app can open (OI-PRIV-80 (2), the principal, 2026-12-11, option B), so no restore
// puts a deleted recording back; the headset's copies stay until a hub delete is reachable (OI-PRIV-80 (3)), and the screen says so.

/** The recordings in the folder: the files the app names after a hub session (`session_<id>.edf`), and nothing else. */
suspend fun UhdrFolder.recordingNames(): List<String> = store.list("session_").filter(WaveformBackup::isRecordingName)

/** What every file of a recording the app made from the EEG kit begins with (`REQ-SW03-91`). No backup takes one. */
const val EEG_KIT_RECORDING_PREFIX = "eegkit_"

/** Every file a "delete the recordings on this device" reaches: the helmet's recordings, and the parts of the EEG kit's. */
suspend fun UhdrFolder.allRecordingFiles(): List<String> = recordingNames() + store.list(EEG_KIT_RECORDING_PREFIX)

/**
 * Delete every recording in the folder, the EEG kit's included, and return how many are still there afterwards: 0 when all went, or -1 when the folder could
 * not be listed, so nothing is known to be gone. A file the folder will not delete is counted, never reported as gone. Other files in
 * the folder are left alone.
 */
suspend fun UhdrFolder.deleteRecordings(): Int = try {
    for (name in allRecordingFiles()) {
        try {
            store.delete(name)
        } catch (ex: CancellationException) {
            throw ex
        } catch (_: Exception) {
            // Counted below: what is still listed was not deleted.
        }
    }
    allRecordingFiles().size
} catch (ex: CancellationException) {
    throw ex
} catch (_: Exception) {
    -1
}

/** What deleting the recordings did: how many are still on this device ([left], as [deleteRecordings] counts) and what it reached in each folder backup. */
class RecordingsDeleted(val left: Int, val backups: List<FolderRemoval>)

/**
 * Delete every recording in the folder ([deleteRecordings]), then remove the ones that went from every folder backup the app can open
 * ([backups]; null where the host keeps none). A recording still in the folder afterwards is not removed from a backup: the person still
 * holds it, and the next backup would seal it again. When the folder cannot be listed afterwards, every recording listed before is taken
 * as gone, so no backup keeps one the person asked to delete; one that is still here after all is sealed again by the next backup.
 */
suspend fun UhdrFolder.deleteRecordings(backups: BackupRecordingsRemoval?): RecordingsDeleted {
    val listed = try {
        recordingNames()
    } catch (ex: CancellationException) {
        throw ex
    } catch (_: Exception) {
        emptyList()
    }
    val left = deleteRecordings()
    val stillHere: Set<String> = if (left > 0) {
        try {
            recordingNames().toSet()
        } catch (ex: CancellationException) {
            throw ex
        } catch (_: Exception) {
            emptySet()
        }
    } else {
        emptySet()
    }
    val gone = listed.filter { it !in stillHere }
    return RecordingsDeleted(left, backups?.removeDeleted(gone).orEmpty())
}
