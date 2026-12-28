package life.neurone.shared.session

import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.sync.withLock
import kotlinx.coroutines.withContext
import life.neurone.core.common.KeyValueStore
import life.neurone.core.data.ArchiveOpened
import life.neurone.core.data.BundleKey
import life.neurone.core.data.BundleKeyDerivation
import life.neurone.core.data.KeptKeySealer
import life.neurone.core.data.RandomSource
import life.neurone.core.data.RecordingArchive
import life.neurone.core.data.SystemRandomSource
import life.neurone.core.migration.ObjectStore
import life.neurone.shared.migration.WaveformBackup
import kotlin.coroutines.cancellation.CancellationException

// The recordings, sealed at rest (REQ-SW03-87; OI-EDF-01 Q2, the principal, 2026-12-11). A recording is raw EEG and HRV waveform
// (UHDR, CLAUDE.md §5.1), the largest UHDR the app holds. Each one is sealed as it lands, on every host, with the core's archive
// (`RecordingArchive`, the seal the backup already uses), under a key that is itself kept only sealed under the data key the app seals
// the rest of the person's UHDR with. So a recording opens where that UHDR opens and nowhere else: under the presence gate, only while
// the person is present (NP-APP-PRESENCE-001). Everything that reads the folder reads through this: the download, the backup and its
// restore, the deletion and the export. Plain EDF+ leaves the app only when the person exports a recording.
//
// The host's folder keeps `session_<id>.edf.npa` for a sealed recording. A plain `session_<id>.edf` is a recording that has just
// landed from the hub, or one an earlier build kept: it is sealed the first time anything reads it and at every launch, and its plain
// copy is deleted once the sealed one is written. While its key cannot be opened it stays where it landed, in a folder only the app
// reaches, under the host's protection (REQ-UHDRFP-01), and is never written anywhere else in the clear.
//
// The key store is the app's, and its reads and writes stay on the caller's context (the app's main thread, as FleetUploadWiring keeps
// them); only the archive's work on a recording's bytes, and the one slow derivation that makes the key, run on a background thread.

/**
 * The key the recordings are sealed under at rest: a key the core keeps for the archive, made once for this install from random bytes
 * no one is shown ([BundleKeyDerivation.newKeptKey]) and stored only sealed under the data key of the person's UHDR (`keySeal`,
 * [KeptKeySealer]; `SWR-MG-32` (i)), as the automatic backup keeps its key. It never leaves the core as bytes, it belongs to this install
 * (no move or backup carries it: a backup seals the recordings again under its own key), and a clear or an erase, which destroys the
 * data key, leaves nothing that opens it.
 */
class RecordingKey(
    private val keys: KeyValueStore,
    private val sealer: KeptKeySealer,
    private val random: RandomSource = SystemRandomSource,
) {
    private val lock = Mutex()

    /**
     * The key, in a new handle the caller destroys; made and stored the first time. Null when it cannot be opened or made now: the
     * keystore cannot be asked, or the presence gate is locked. One caller at a time, so two first uses cannot make two keys.
     */
    suspend fun open(): BundleKey? = lock.withLock {
        // A store that cannot be read now says nothing about whether a key exists, so none is made.
        val stored = try {
            keys.getString(KEY)
        } catch (ex: Exception) {
            return@withLock null
        }
        if (stored != null) sealer.openKept(KEY, stored) else make()
    }

    /**
     * A new key, sealed and stored. Making one needs the data key ([KeptKeySealer.sealKept] seals under it), so a run on which the stored
     * key could not be read because the data key is out of reach makes none either, and a key already in use is never replaced. A key
     * replaced here is one whose record no longer opens, and nothing sealed under it could be opened again anyway.
     */
    private suspend fun make(): BundleKey? {
        val key = try {
            withContext(Dispatchers.Default) { BundleKeyDerivation.newKeptKey(random) }
        } catch (ex: CancellationException) {
            throw ex
        } catch (ex: Exception) {
            return null
        }
        val sealed = sealer.sealKept(KEY, key)
        if (sealed == null) {
            key.destroy()
            return null
        }
        return try {
            keys.putString(KEY, sealed)
            key
        } catch (ex: Exception) {
            key.destroy()
            null
        }
    }

    companion object {
        /** Where the sealed key is kept: per install, in the person's UHDR tier (`common/npps/migration-keys.json`, `perInstall`). */
        const val KEY = "np.recordings.at-rest-key"
    }
}

/** The recordings cannot be sealed on this run, so nothing was written: the key is out of reach and the run keeps no UHDR in the clear. */
class RecordingNotSealedException : IllegalStateException("the recording could not be sealed, so it was not written")

/**
 * The app's recordings folder as everything in the app reads it: the host's folder ([host]) with every recording sealed at rest. A name
 * here is the recording's own (`session_<id>.edf`); the bytes read and written through [store] are the recording as the hub made it
 * (`REQ-SW03-27`), and what the host's folder holds is the sealed archive.
 *
 * Three kinds of run: one whose UHDR is sealed ([key] given) seals every recording; one whose UHDR is not sealed on this host at all
 * ([plainAllowed]; `StorageProtection.UNSEALED`) keeps a recording as it keeps the rest of its UHDR, which is in the clear and which the
 * app says; and one that cannot reach its key this time (neither: `StorageProtection.LOCKED`) writes no recording at all, so nothing
 * lands in the clear on a run that keeps the rest of its UHDR off the disk.
 */
class SealedUhdrFolder(
    private val host: UhdrFolder,
    private val key: RecordingKey?,
    private val plainAllowed: Boolean = false,
    private val random: RandomSource = SystemRandomSource,
) : UhdrFolder {
    override val store: ObjectStore = Store()

    /** Whether this run seals what it keeps here. False where the run's UHDR is in the clear, and where it has no key. */
    val seals: Boolean get() = !plainAllowed && key != null

    /** [seals], and the key opens now. */
    suspend fun canSealNow(): Boolean = seals && key?.open()?.also { it.destroy() } != null

    /**
     * Keep [bytes] sealed as [name], or throw [RecordingNotSealedException]: for a recording the app makes itself (`REQ-SW03-91`), which is
     * never kept in the clear, on any run.
     */
    suspend fun putSealed(name: String, bytes: ByteArray) {
        if (!seals) throw RecordingNotSealedException()
        store.put(name, bytes)
    }

    override fun protect(name: String) {
        host.protect(sealedName(name))
        host.protect(name)
    }

    /**
     * Seal every recording in the host's folder that is still plain: one an earlier build kept, or one that landed while its key could
     * not be opened. Run at every launch. Returns how many are still plain afterwards, or -1 when the folder could not be listed.
     */
    suspend fun sealWaiting(): Int = try {
        var left = 0
        for (name in host.store.list(PREFIX).filter(WaveformBackup::isRecordingName)) {
            store.get(name)
            if (name in host.store.list(name)) left++
        }
        left
    } catch (ex: CancellationException) {
        throw ex
    } catch (ex: Exception) {
        -1
    }

    private inner class Store : ObjectStore {
        /**
         * The recording [name] holds, opened. A plain one is sealed as it is read; a sealed one that does not open (its key is out of
         * reach, or the file was changed) reads as absent, unless a plain copy of the same recording is still beside it.
         */
        override suspend fun get(name: String): ByteArray? {
            host.store.get(sealedName(name))?.let { sealed ->
                open(name, sealed)?.let { plain ->
                    // A plain copy left beside a sealed one (a stop between writing the one and deleting the other) goes once the sealed one opens.
                    host.store.delete(name)
                    return plain
                }
            }
            val plain = host.store.get(name) ?: return null
            if (!plainAllowed && key != null) {
                try {
                    writeSealed(name, plain)
                    host.store.delete(name)
                } catch (ex: CancellationException) {
                    throw ex
                } catch (ex: Exception) {
                    // Not sealed this time: it stays where it landed, under the host's protection, and the next read or launch tries again.
                }
            }
            return plain
        }

        /** Keep [bytes] as the recording [name]: sealed, then any plain copy of it removed. Throws [RecordingNotSealedException] when it cannot be sealed. */
        override suspend fun put(name: String, bytes: ByteArray) {
            if (plainAllowed) {
                host.store.put(name, bytes)
                return
            }
            writeSealed(name, bytes)
            host.store.delete(name)
        }

        override suspend fun createIfAbsent(name: String, bytes: ByteArray): Boolean {
            if (plainAllowed) return host.store.createIfAbsent(name, bytes)
            if (host.store.get(name) != null) return false
            return host.store.createIfAbsent(sealedName(name), seal(name, bytes))
        }

        /** Remove the recording: its sealed file and any plain copy of it. */
        override suspend fun delete(name: String) {
            host.store.delete(sealedName(name))
            host.store.delete(name)
        }

        /** The recordings' own names: a sealed file is listed by the name of the recording it holds, once. */
        override suspend fun list(prefix: String): List<String> =
            host.store.list(prefix).map { it.removeSuffix(SEALED_SUFFIX) }.distinct()

        override suspend fun freeSpace(): Long? = host.store.freeSpace()
    }

    private suspend fun writeSealed(name: String, bytes: ByteArray) {
        host.store.put(sealedName(name), seal(name, bytes))
        host.protect(sealedName(name))
    }

    private suspend fun seal(name: String, bytes: ByteArray): ByteArray {
        val k = key?.open() ?: throw RecordingNotSealedException()
        try {
            return withContext(Dispatchers.Default) { RecordingArchive.seal(bytes, k, objectId(name), random) }
        } finally {
            k.destroy()
        }
    }

    private suspend fun open(name: String, sealed: ByteArray): ByteArray? {
        val k = key?.open() ?: return null
        try {
            return withContext(Dispatchers.Default) { (RecordingArchive.open(sealed, k, objectId(name)) as? ArchiveOpened.Ok)?.data }
        } finally {
            k.destroy()
        }
    }

    companion object {
        private const val PREFIX = "session_"

        /** What a sealed recording's file is called in the host's folder: the recording's own name and this. */
        const val SEALED_SUFFIX = ".npa"

        /**
         * What a recording is sealed as: its own name, behind a prefix that no file of a backup carries (a backup seals a recording as
         * `recording:` and its index as `index`), so a file sealed in the folder never opens as another recording or as a backup's file.
         */
        private const val OBJECT_ID_PREFIX = "at-rest:"

        fun sealedName(name: String): String = name + SEALED_SUFFIX

        private fun objectId(name: String): String = OBJECT_ID_PREFIX + name
    }
}
