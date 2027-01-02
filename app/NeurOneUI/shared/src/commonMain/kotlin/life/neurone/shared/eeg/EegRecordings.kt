package life.neurone.shared.eeg

import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.launch
import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.sync.withLock
import kotlinx.coroutines.withContext
import kotlinx.datetime.LocalDate
import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.boolean
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.int
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.long
import kotlinx.serialization.json.put
import life.neurone.core.common.KeyValueStore
import life.neurone.core.npps.NppsCore
import life.neurone.shared.session.EEG_KIT_RECORDING_PREFIX
import life.neurone.shared.session.SealedUhdrFolder
import kotlin.coroutines.cancellation.CancellationException

/** One recording as a list shows it. With no [found] its first or last part does not open now; it can still be deleted. */
class EegRecording(val number: Int, internal val parts: List<String>, val found: Found?) {
    /** What an exported copy is called: no name of a person, and no time. */
    val fileName: String get() = "eeg-kit-${found?.let { LocalDate.fromEpochDays(it.day) }}-$number.edf"

    /** [day] in days from 1970-01-01: the time is not kept. [complete] is false when the app stopped before the recording did. */
    class Found(val day: Int, val from: EegLabel, val seconds: Long, val complete: Boolean)
}

/** What a recording's source is called: never [EegLabel.LIVE] on a screen, which says [EegLabel.RECORDED] above it. */
internal fun recordedFrom(source: JsonObject): EegLabel = when {
    source.getValue("simulated").jsonPrimitive.boolean -> EegLabel.SIMULATED
    source.getValue("source").jsonPrimitive.content == "electrodes" -> EegLabel.LIVE
    source.getValue("source").jsonPrimitive.content == "contactCheck" -> EegLabel.CONTACT_CHECK
    else -> EegLabel.TEST_SIGNAL
}

/**
 * The EEG kit's recordings, made by the app because the kit keeps none (`REQ-SW03-92`, the principal, 2026-12-28; for this kit alone, and
 * `REQ-SW03-27` stands for a helmet). They are the wearer's raw EEG (UHDR, `CLAUDE.md` §5.1):
 *
 * - **Sealed or not at all.** Every part goes through [SealedUhdrFolder], under the key every recording at rest is sealed under. A run
 *   that would keep one in the clear, or cannot reach its key, records nothing ([begin]).
 * - **On this device only.** A backup takes files named `session_<id>.edf` and none of these, and nothing here sends one.
 * - **One person's.** A part's name says whose profile it is of, and the name is sealed with it, so it opens under no other. They go when
 *   the profile is removed ([eraseFor]).
 * - **In parts,** so a crash leaves whole sealed parts and never a plain one (`common/npps-core/src/eeg_recording.rs`).
 */
class EegRecordings(
    private val folder: SealedUhdrFolder?,
    private val store: KeyValueStore,
    /** The open person's profile, or null when there is none or their data is locked. */
    private val person: () -> String?,
    private val scope: CoroutineScope,
) {
    /** One at a time and in the order asked, so a part is never written after its person's recordings were erased. */
    private val lock = Mutex()
    private val erased = mutableSetOf<String>()
    private var halted = false

    private val _changes = MutableStateFlow(0)

    /** Counts what was written and deleted, so a list on show is read again: a part is sealed after the recording's stop. */
    val changes: StateFlow<Int> = _changes

    /** Whether this run can seal a recording at all. */
    val possible: Boolean get() = folder?.seals == true

    /** Where one recording's parts go. */
    inner class Place internal constructor(private val owner: String, private val number: Int) {
        private var next = 0
        private var broken = false

        /** Seal [bytes] as the next part. False when it was not kept, and then no later part is, so a recording has no hole nobody sees. */
        suspend fun save(bytes: ByteArray): Boolean {
            val part = next++
            return lock.withLock {
                if (broken || halted || owner in erased) return@withLock false
                try {
                    folder!!.putSealed(name(owner, number, part), bytes)
                    _changes.value++
                    true
                } catch (ex: CancellationException) {
                    throw ex
                } catch (_: Exception) {
                    broken = true
                    false
                }
            }
        }
    }

    /** A place for a new recording of the open person, or null when it could not be sealed. */
    suspend fun begin(): Place? {
        val owner = person() ?: return null
        val into = folder ?: return null
        return lock.withLock {
            if (halted || owner in erased || !into.canSealNow()) return@withLock null
            try {
                Place(owner, (names(owner).maxOfOrNull { it.first } ?: 0) + 1)
            } catch (ex: CancellationException) {
                throw ex
            } catch (_: Exception) {
                null
            }
        }
    }

    /** The open person's recordings, newest first. */
    suspend fun list(): List<EegRecording> {
        val owner = person() ?: return emptyList()
        return attempt {
            names(owner).groupBy { it.first }.entries.sortedByDescending { it.key }.map { (number, held) ->
                val parts = held.sortedBy { it.second }.takeWhileIndexed { i, p -> p.second == i }.map { name(owner, number, it.second) }
                EegRecording(number, held.map { name(owner, number, it.second) }, parts.takeIf { it.isNotEmpty() }?.let { found(it) })
            }
        }.orEmpty()
    }

    private suspend fun found(parts: List<String>): EegRecording.Found? = opened(listOf(parts.first(), parts.last())) { bytes ->
        val answer = NppsCore.migrationSecret(
            buildJsonObject { put("op", "eegRecordingInfo"); put("first", NppsCore.secretRef(0)); put("final", NppsCore.secretRef(1)) }, bytes,
        ).answer
        EegRecording.Found(
            answer.getValue("day").jsonPrimitive.int, recordedFrom(answer), answer.getValue("seconds").jsonPrimitive.long, answer.getValue("complete").jsonPrimitive.boolean,
        )
    }

    /** Part [index] of [recording], for playing it. Null past the last, or when it does not open. The caller wipes it. */
    internal suspend fun part(recording: EegRecording, index: Int): ByteArray? {
        if (person() == null) return null
        return recording.parts.sortedBy(::partOf).getOrNull(index)?.let { attempt { folder?.store?.get(it) } }
    }

    /**
     * The whole recording as a plain EDF+ file, for the person to save where they choose once they were told that it is not protected
     * (`REQ-SW03-87` (d)). Null when a part does not open. The caller wipes it.
     */
    suspend fun export(recording: EegRecording): ByteArray? = opened(recording.parts.sortedBy(::partOf)) { parts ->
        val answer = NppsCore.migrationSecret(
            buildJsonObject { put("op", "eegRecordingEdf"); put("parts", JsonArray(parts.indices.map(NppsCore::secretRef))) }, parts,
        )
        answer.secrets.single()
    }

    /** Delete [recording]. False when some of it is still here. The last part goes first, so what is left is still listed. */
    suspend fun delete(recording: EegRecording): Boolean = lock.withLock {
        (attempt { recording.parts.sortedByDescending(::partOf).forEach { folder!!.store.delete(it) }; true } ?: false).also { _changes.value++ }
    }

    /**
     * The person's profile is removed: their recordings go with it. The profile is written down first and struck off when nothing of
     * theirs is left, so a stop in between is finished at the next start ([finishErasing]).
     */
    fun eraseFor(id: String) {
        erased += id
        if (folder == null) return
        store.putString(ERASING, (erasing() + id).joinToString(" "))
        scope.launch { finishErasing() }
    }

    suspend fun finishErasing() = lock.withLock {
        for (id in runCatching(::erasing).getOrDefault(emptySet())) {
            attempt {
                names(id).sortedByDescending { it.second }.forEach { folder!!.store.delete(name(id, it.first, it.second)) }
                if (names(id).isEmpty()) {
                    val left = erasing() - id
                    if (left.isEmpty()) store.remove(ERASING) else store.putString(ERASING, left.joinToString(" "))
                }
            }
        }
    }

    private fun erasing(): Set<String> = store.getString(ERASING)?.split(' ')?.filter { it.isNotEmpty() }?.toSet().orEmpty()

    /** The app's data is about to be cleared or erased: no part is written from here on, and one being written is finished first. */
    suspend fun halt() = lock.withLock { halted = true }

    /** Each part the folder holds of [owner]: the recording's number and the part's. */
    private suspend fun names(owner: String): List<Pair<Int, Int>> {
        val prefix = "$EEG_KIT_RECORDING_PREFIX${owner}_"
        return folder?.store?.list(prefix).orEmpty().mapNotNull { n ->
            val at = n.removePrefix(prefix).removeSuffix(SUFFIX).split('_')
            val number = at.getOrNull(0)?.toIntOrNull()
            val part = at.getOrNull(1)?.toIntOrNull()
            if (at.size == 2 && number != null && part != null && n.endsWith(SUFFIX)) number to part else null
        }
    }

    private fun partOf(name: String): Int = name.removeSuffix(SUFFIX).substringAfterLast('_').toInt()

    private suspend fun <T> opened(names: List<String>, use: (List<ByteArray>) -> T): T? {
        if (person() == null) return null
        val held = mutableListOf<ByteArray>()
        return try {
            for (n in names) held += folder?.store?.get(n) ?: return null
            withContext(Dispatchers.Default) { use(held) }
        } catch (ex: CancellationException) {
            throw ex
        } catch (_: Exception) {
            null
        } finally {
            held.forEach { it.fill(0) }
        }
    }

    private suspend fun <T> attempt(what: suspend () -> T): T? = try {
        what()
    } catch (ex: CancellationException) {
        throw ex
    } catch (_: Exception) {
        null
    }

    companion object {
        /** The profiles whose recordings are still to be erased. Per install, sealed with the person's data. */
        const val ERASING = "np.eeg-kit.recordings-to-erase"

        private const val SUFFIX = ".nekr"
        private fun name(owner: String, number: Int, part: Int) = "$EEG_KIT_RECORDING_PREFIX${owner}_${number}_$part$SUFFIX"
    }
}

private inline fun <T> List<T>.takeWhileIndexed(keep: (Int, T) -> Boolean): List<T> {
    val end = withIndex().firstOrNull { !keep(it.index, it.value) }?.index ?: size
    return subList(0, end)
}
