package life.neurone.shared.migration

import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.data.ArchiveOpened
import life.neurone.core.data.ArchiveProblem
import life.neurone.core.data.BundleKey
import life.neurone.core.data.BundleKeyDerivation
import life.neurone.core.data.BundleKeyMethod
import life.neurone.core.data.BundleSecret
import life.neurone.core.data.RandomSource
import life.neurone.core.data.RecordingArchive
import life.neurone.core.data.SystemRandomSource
import life.neurone.shared.MigrationPlace
import life.neurone.shared.session.UhdrFolder
import kotlin.coroutines.cancellation.CancellationException

// The recordings in a health-data backup (SWR-MG-03; OI-BACKUP-01). A recording is raw EEG and HRV waveform (UHDR, CLAUDE.md §5.1) kept
// in the app's UHDR folder, and the backup bundle holds small records as one object, which does not suit it. So each recording is
// sealed into its own file in the same backup folder (the Rust core's chunked archive, `RecordingArchive`), under the key of the same
// code or passphrase, and one sealed index file says which file holds which recording and how the key was made, which is all a restore
// needs. A recording never changes, so each is sealed once and the next backup writes only the new ones.
//
// Each file is sealed as a named object and opened as the object the reader expects (SWR-MG-29 (a), OI-PRIV-09): a recording as its
// own name in the app (which the sealed index holds, so the name is never in the clear), the index under a fixed name. The backup
// folder can hand back any file under any name; a file sealed as one recording does not open as another, so a swap is an unreadable
// recording and not a wrong one. No set sealed before this should exist (the format's version did not rise, the
// principal, 2026-11-19); one that did would not open, and the next backup would start a new set and remove its files.
//
// What the backup folder shows: files named by random ids, no recording's name, no time (the Swift app's rule, UHDRBackupFormat); and
// the number of files and their sizes, which say roughly how many sessions and how long (OI-BACKUP-01 item 1, a decision still open).
//
// A recording the person deletes on this device goes from the set too (REQ-SW03-37 (b); OI-PRIV-80 (2), the principal, 2026-12-11:
// a deletion reaches every folder backup the app can open). The index drops its entry and its file goes with the other orphans: at
// once where the app keeps the set's key ([removeDeleted]), otherwise at the next backup or restore that opens the set, from the sealed
// list of what was deleted ([DeletedRecordings]). Until then no restore puts one back. A set the app cannot open can still be emptied
// whole, at the person's choice ([removeAll]), because removing every file needs no key.

/** How a backup of the recordings ended. */
sealed interface WaveformBackupResult {
    /** There are no recordings and never were a backup of any. Nothing is written. */
    data object NothingToBackUp : WaveformBackupResult

    /**
     * [written] recordings were sealed this time; [total] are in the backup now; [removed] are recordings the person deleted on this
     * device, removed from the backup by this run (`REQ-SW03-37` (b)).
     */
    class Done(val written: Int, val total: Int, val removed: Int = 0) : WaveformBackupResult

    /** The backup folder or the recordings could not be written or read; what was sealed before the stop is kept. */
    data object Failed : WaveformBackupResult
}

/** How a restore of the recordings ended. */
sealed interface WaveformRestoreResult {
    /** The backup has no recordings. */
    data object NoneInBackup : WaveformRestoreResult

    /**
     * [restored] were put back, [alreadyHere] were left alone because the app already holds that recording, [unreadable] could not be
     * restored, and [withheld] were not put back because the person deleted them on this device (`REQ-SW03-37` (b)).
     */
    class Done(val restored: Int, val alreadyHere: Int, val unreadable: Int, val withheld: Int = 0) : WaveformRestoreResult

    /** The code or passphrase does not open the recordings' index. */
    data object WrongSecret : WaveformRestoreResult

    data object Failed : WaveformRestoreResult
}

/** How removing the recordings the person deleted from the backup in one place ended (`REQ-SW03-37` (b)). */
sealed interface WaveformRemoval {
    /** The place holds no set of recordings, so none of the deleted ones. */
    data object NoneInBackup : WaveformRemoval

    /** The set holds none of them now: [removed] went this time (none when it held none of them, or after [WaveformBackup.removeAll], every file). */
    class Removed(val removed: Int) : WaveformRemoval

    /** The set is locked under a code or passphrase this phone does not keep, so the app cannot tell which file is which. Nothing was removed. */
    data object Locked : WaveformRemoval

    /** The place could not be read or written now (a drive that is not plugged in, a folder grant the person revoked). Nothing is known to be removed. */
    data object Unreachable : WaveformRemoval
}

class WaveformBackup(
    private val folder: UhdrFolder,
    private val random: RandomSource = SystemRandomSource,
    /** The recordings the person deleted that a backup may still hold; null where nothing records them (a test of the set alone). */
    private val deleted: DeletedRecordings? = null,
) {
    private class Opened(val kdf: JsonObject, val key: BundleKey, val entries: MutableMap<String, String>)

    /**
     * Seal every recording the backup does not have yet into [place], under [secret]. A backup made under a different code or passphrase
     * from the last starts a new set, because the old files cannot be opened with the new secret; the old ones are removed. The secret is
     * the caller's to destroy.
     */
    suspend fun backUp(place: MigrationPlace, method: BundleKeyMethod, secret: BundleSecret): WaveformBackupResult =
        backUp(place, SecretBackupKey(method, secret))

    /**
     * As above, under [key]: the person's secret, or the key the automatic backup keeps sealed (`OI-PRIV-65` (2)). A kept key opens
     * only a set made under its own salt, so a set made under another starts again under that salt.
     */
    suspend fun backUp(place: MigrationPlace, key: BackupKey): WaveformBackupResult = try {
        val sources = folder.store.list(SOURCE_PREFIX).filter { it.endsWith(SOURCE_SUFFIX) }
        // A recording this device holds again is not deleted any more; every other one the person deleted is kept out of the set.
        deleted?.heldAgain(sources)
        val gone = deleted?.names().orEmpty()
        val earlier = openIndex(place, key)
        if (earlier == null && sources.isEmpty()) {
            // Nothing to seal, and no set this key opens. A place that holds no set holds none of the deleted recordings either.
            if (gone.isNotEmpty() && place.store.list(ARCHIVE_PREFIX).isEmpty()) deleted?.done(place.id)
            WaveformBackupResult.NothingToBackUp
        } else {
            val set = earlier ?: newSet(key) ?: return WaveformBackupResult.Failed
            try {
                // The index drops the deleted recordings before anything else is written, so no later failure leaves one named in it.
                val removed = set.entries.keys.filter { it in gone }
                if (removed.isNotEmpty()) {
                    removed.forEach { set.entries.remove(it) }
                    writeIndex(place, set)
                }
                val held = place.store.list(ARCHIVE_PREFIX).toSet()
                var written = 0
                for (name in sources) {
                    if (set.entries[name]?.let { it in held } == true) continue
                    val data = folder.store.get(name) ?: continue
                    val archiveName = ARCHIVE_PREFIX + hex(random.nextBytes(ID_BYTES)) + ARCHIVE_SUFFIX
                    place.store.put(archiveName, RecordingArchive.seal(data, set.key, recordingId(name), random))
                    set.entries[name] = archiveName
                    writeIndex(place, set)
                    written++
                }
                if (earlier == null && written == 0) writeIndex(place, set)
                // Their files go with the other orphans. The set now holds none of them: an old set this key could not open was replaced.
                removeOrphans(place, set)
                deleted?.done(place.id)
                WaveformBackupResult.Done(written, set.entries.size, removed.size)
            } finally {
                set.key.destroy()
            }
        }
    } catch (ex: CancellationException) {
        throw ex
    } catch (ex: Exception) {
        WaveformBackupResult.Failed
    }

    /**
     * Put the recordings of the backup in [place] back in the app's UHDR folder, under [secret]. A recording the app already holds is left
     * alone. A recording the person deleted on this device is never put back: the secret opens the set, so it is removed from it now, and
     * if the place will not take the change it is still left out (`REQ-SW03-37` (b)).
     */
    suspend fun restore(place: MigrationPlace, secret: BundleSecret): WaveformRestoreResult = try {
        val bytes = place.store.get(INDEX_NAME)
        if (bytes == null) {
            if (deleted != null && place.id in deleted.folders() && place.store.list(ARCHIVE_PREFIX).isEmpty()) deleted.done(place.id)
            WaveformRestoreResult.NoneInBackup
        } else {
            val kdf = RecordingArchive.readKdf(bytes)
            if (kdf == null) {
                WaveformRestoreResult.Failed
            } else {
                val key = BundleKeyDerivation.deriveKey(secret, kdf)
                try {
                    when (val opened = RecordingArchive.open(bytes, key, INDEX_ID)) {
                        is ArchiveOpened.Refused ->
                            if (opened.problem == ArchiveProblem.AUTHENTICATION_FAILED) WaveformRestoreResult.WrongSecret else WaveformRestoreResult.Failed
                        is ArchiveOpened.Ok -> {
                            val entries = entriesOf(opened.data)
                            val gone = withoutDeleted(place, Opened(kdf, key, entries.toMutableMap()))
                            putBack(place, key, entries - gone, gone.size)
                        }
                    }
                } finally {
                    key.destroy()
                }
            }
        }
    } catch (ex: CancellationException) {
        throw ex
    } catch (ex: Exception) {
        WaveformRestoreResult.Failed
    }

    /**
     * Remove from the set in [place] every recording the person deleted ([DeletedRecordings]), opening it with [key] (the automatic
     * backup's kept key, or null where none is kept), and say how it ended. A set no key here opens is left as it is: the app cannot tell
     * which file is which, and the person removes all of it or opens it with its code or passphrase at a backup or restore.
     */
    suspend fun removeDeleted(place: MigrationPlace, key: BackupKey?): WaveformRemoval = try {
        if (place.store.get(INDEX_NAME) == null) {
            // A set with no index cannot be read either; a place with no file of a set holds none of them.
            if (place.store.list(ARCHIVE_PREFIX).isEmpty()) {
                deleted?.done(place.id)
                WaveformRemoval.NoneInBackup
            } else {
                WaveformRemoval.Locked
            }
        } else {
            val set = key?.let { openIndex(place, it) }
            if (set == null) {
                WaveformRemoval.Locked
            } else {
                try {
                    val deletedNames = deleted?.names().orEmpty()
                    val gone = set.entries.keys.filter { it in deletedNames }
                    gone.forEach { set.entries.remove(it) }
                    if (gone.isNotEmpty()) writeIndex(place, set)
                    removeOrphans(place, set)
                    deleted?.done(place.id)
                    WaveformRemoval.Removed(gone.size)
                } finally {
                    set.key.destroy()
                }
            }
        }
    } catch (ex: CancellationException) {
        throw ex
    } catch (ex: Exception) {
        WaveformRemoval.Unreachable
    }

    /**
     * Remove every recording of the backup in [place], its index first: the person's choice for a set this phone has no key to, which
     * may hold recordings that were never on this device. The bundle beside it is left alone; it holds no recording.
     */
    suspend fun removeAll(place: MigrationPlace): WaveformRemoval = try {
        val files = place.store.list(ARCHIVE_PREFIX)
        // The index goes first, so a stop part-way leaves files no index names, which no restore opens.
        if (INDEX_NAME in files) place.store.delete(INDEX_NAME)
        for (name in files) if (name != INDEX_NAME) place.store.delete(name)
        deleted?.done(place.id)
        if (files.isEmpty()) WaveformRemoval.NoneInBackup else WaveformRemoval.Removed(files.count { it != INDEX_NAME })
    } catch (ex: CancellationException) {
        throw ex
    } catch (ex: Exception) {
        WaveformRemoval.Unreachable
    }

    /**
     * The recordings in [set] the person deleted on this device, removed from it in [place] where the place takes the change; they are
     * left out of the restore either way. A recording the app holds again is no longer deleted.
     */
    private suspend fun withoutDeleted(place: MigrationPlace, set: Opened): Set<String> {
        val deleted = deleted ?: return emptySet()
        deleted.heldAgain(folder.store.list(SOURCE_PREFIX).filter { isRecordingName(it) })
        val deletedNames = deleted.names()
        val gone = set.entries.keys.filter { it in deletedNames }.toSet()
        if (gone.isEmpty() && place.id !in deleted.folders()) return gone
        try {
            gone.forEach { set.entries.remove(it) }
            if (gone.isNotEmpty()) writeIndex(place, set)
            removeOrphans(place, set)
            deleted.done(place.id)
        } catch (ex: CancellationException) {
            throw ex
        } catch (ex: Exception) {
            // A place that will not take the change (read-only, gone part-way) keeps them listed; the next run that opens the set tries again.
        }
        return gone
    }

    private suspend fun putBack(place: MigrationPlace, key: BundleKey, entries: Map<String, String>, withheld: Int): WaveformRestoreResult {
        var restored = 0
        var here = 0
        var unreadable = 0
        for ((name, archiveName) in entries) {
            if (!isRecordingName(name) || !archiveName.startsWith(ARCHIVE_PREFIX)) { unreadable++; continue }
            if (folder.store.get(name) != null) { here++; continue }
            val archive = place.store.get(archiveName)
            val opened = archive?.let { RecordingArchive.open(it, key, recordingId(name)) }
            if (opened is ArchiveOpened.Ok) {
                folder.store.put(name, opened.data)
                folder.protect(name)
                restored++
            } else {
                unreadable++
            }
        }
        return WaveformRestoreResult.Done(restored, here, unreadable, withheld)
    }

    private suspend fun openIndex(place: MigrationPlace, source: BackupKey): Opened? {
        val bytes = place.store.get(INDEX_NAME) ?: return null
        val kdf = RecordingArchive.readKdf(bytes) ?: return null
        val key = source.keyFor(kdf) ?: return null
        val opened = RecordingArchive.open(bytes, key, INDEX_ID)
        if (opened !is ArchiveOpened.Ok) { key.destroy(); return null }
        return Opened(kdf, key, entriesOf(opened.data).toMutableMap())
    }

    private fun newSet(source: BackupKey): Opened? {
        val kdf = source.newKdf(random)
        return source.keyFor(kdf)?.let { Opened(kdf, it, mutableMapOf()) }
    }

    private suspend fun writeIndex(place: MigrationPlace, set: Opened) {
        val index = buildJsonObject { put(ENTRIES, buildJsonObject { set.entries.forEach { (k, v) -> put(k, v) } }) }
        place.store.put(INDEX_NAME, RecordingArchive.seal(index.toString().encodeToByteArray(), set.key, INDEX_ID, random, set.kdf))
    }

    private suspend fun removeOrphans(place: MigrationPlace, set: Opened) {
        val keep = set.entries.values.toSet() + INDEX_NAME
        for (name in place.store.list(ARCHIVE_PREFIX)) if (name !in keep) place.store.delete(name)
    }

    private fun entriesOf(plain: ByteArray): Map<String, String> =
        Json.parseToJsonElement(plain.decodeToString()).jsonObject[ENTRIES]!!.jsonObject.mapValues { it.value.jsonPrimitive.content }

    private fun hex(bytes: ByteArray): String = bytes.joinToString("") { (it.toInt() and 0xff).toString(16).padStart(2, '0') }

    companion object {
        private const val SOURCE_PREFIX = "session_"
        private const val SOURCE_SUFFIX = ".edf"
        const val ARCHIVE_PREFIX = "wf-"
        private const val ARCHIVE_SUFFIX = ".npa"
        const val INDEX_NAME = "wf-index.npa"
        private const val ENTRIES = "entries"
        private const val ID_BYTES = 16

        /** What the index is sealed as. No recording can be sealed as it: a recording's ID starts with [RECORDING_ID_PREFIX]. */
        private const val INDEX_ID = "index"
        private const val RECORDING_ID_PREFIX = "recording:"

        /** What the recording the app calls [name] is sealed as: the name the sealed index lists it under, never its file name in the backup. */
        private fun recordingId(name: String): String = RECORDING_ID_PREFIX + name

        /** A name the app would have given a recording: a hub session id between the prefix and the suffix. */
        fun isRecordingName(name: String): Boolean =
            name.startsWith(SOURCE_PREFIX) && name.endsWith(SOURCE_SUFFIX) &&
                name.removePrefix(SOURCE_PREFIX).removeSuffix(SOURCE_SUFFIX).let { id -> id.isNotEmpty() && id.all { it in '0'..'9' } }
    }
}
