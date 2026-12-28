package life.neurone.shared.eeg

import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.NonCancellable
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import kotlinx.serialization.json.JsonNull
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.boolean
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.float
import kotlinx.serialization.json.int
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.long
import kotlinx.serialization.json.put
import life.neurone.core.npps.NppsCore

/**
 * A recording shown again (`REQ-SW03-92`). **Every frame it makes is labelled [EegLabel.RECORDED]**: there is no other label in it, and it
 * has no way to the live picture nor the live picture to it. What the signal was recorded from is a second band ([EegFrame.origin]).
 */
class EegPlayback(private val recordings: EegRecordings, private val nowMs: () -> Long, private val scope: CoroutineScope) {
    private val _playing = MutableStateFlow<EegRecording?>(null)

    /** The recording on show, or null. */
    val playing: StateFlow<EegRecording?> = _playing
    val paused = MutableStateFlow(false)
    val blanked = MutableStateFlow(false)

    /** True when a recording did not open. */
    val failed = MutableStateFlow(false)

    private class Sample(val number: Long, val values: FloatArray, val settling: Boolean)

    private var kit: Long? = null
    private var trace: EegTrace? = null
    private var template: EegFrame? = null
    private val waiting = ArrayDeque<Sample>()
    private var first = 0L
    private var nextPart = 0
    private var lastSeen = false
    private var loading: Job? = null
    private var busy = false

    /** The sample number the picture has come to, and when it was last moved. */
    private var at = 0.0
    private var movedAt = 0L

    fun play(recording: EegRecording) {
        stop()
        _playing.value = recording
        load(recording)
    }

    /** End it, and leave nothing of the signal. Another person, a locked app and the person's Stop all come here. */
    fun stop() {
        loading?.cancel()
        loading = null
        busy = false
        kit?.let(::release)
        kit = null
        trace?.clear()
        trace = null
        template = null
        waiting.forEach { it.values.fill(0f) }
        waiting.clear()
        nextPart = 0
        lastSeen = false
        failed.value = false
        paused.value = false
        blanked.value = false
        _playing.value = null
    }

    fun frame(): EegFrame {
        val now = nowMs()
        val into = trace
        val of = template
        val recording = _playing.value
        if (into == null || of == null || recording == null) return EegFrame(EegLabel.RECORDED, arriving = true, blanked = blanked.value)
        // The picture stops where the samples in hand do, until more are read, so a slow read is not seen as a gap.
        if (!paused.value) at = minOf(at + (now - movedAt) * into.rate / 1000.0, (waiting.lastOrNull()?.number?.plus(1) ?: into.end).toDouble())
        movedAt = now
        while (waiting.isNotEmpty() && waiting.first().number < at) {
            val s = waiting.removeFirst()
            if (into.end >= 0) into.lost += s.number - into.end
            into.put(s.number, s.values, s.settling)
        }
        if (!lastSeen && !busy && waiting.size < AHEAD_SECONDS * into.rate) load(recording)
        val edge = maxOf(at.toLong(), into.end)
        return EegFrame(
            EegLabel.RECORDED, arriving = true, blanked = blanked.value, trace = into.takeIf { !blanked.value && it.end >= 0 }, edge = edge, channels = of.channels, reference = of.reference,
            seconds = (edge - first) / into.rate, contacts = of.contacts, kohms = of.kohms, lost = into.lost, filters = of.filters, origin = of.origin,
        )
    }

    private fun load(recording: EegRecording) {
        val part = nextPart++
        busy = true
        loading = scope.launch {
            val bytes = recordings.part(recording, part)
            val was = kit
            // Not to be cancelled half way: a stop meanwhile would leave the core holding a recording that nobody lets go.
            val answer = bytes?.let {
                withContext(NonCancellable + Dispatchers.Default) {
                    try {
                        NppsCore.migrationSecret(buildJsonObject { put("op", "eegPlay"); put("kit", was); put("part", NppsCore.secretRef(0)) }, listOf(it)).answer
                    } catch (_: Exception) {
                        null
                    } finally {
                        it.fill(0)
                    }
                }
            }
            if (!isActive) {
                answer?.let { release(it.getValue("kit").jsonPrimitive.long) }
                return@launch
            }
            if (answer != null) take(answer)
            // The end of a recording the app did not finish, or one that does not open.
            else { lastSeen = true; if (part == 0) failed.value = true }
            busy = false
        }
    }

    private fun take(answer: JsonObject) {
        kit = answer.getValue("kit").jsonPrimitive.long
        lastSeen = answer.getValue("last").jsonPrimitive.boolean
        val samples = answer.getValue("samples").jsonArray.map { s ->
            val (number, settling, values) = s.jsonArray
            Sample(
                number.jsonPrimitive.long,
                FloatArray(values.jsonArray.size) { c -> values.jsonArray[c].let { if (it is JsonNull) Float.NaN else it.jsonPrimitive.float } },
                settling.jsonPrimitive.boolean,
            )
        }
        waiting += samples
        if (trace == null) {
            val d = answer.getValue("description").jsonObject
            val contacts = answer.getValue("contact").jsonArray
            first = samples.first().number
            at = first.toDouble()
            movedAt = nowMs()
            template = EegFrame(
                EegLabel.RECORDED, arriving = true, blanked = false, channels = d.getValue("channels").jsonArray.map { it.jsonPrimitive.content },
                reference = d.getValue("reference").jsonPrimitive.content, contacts = contacts.map(::contactWord), kohms = contacts.map(::contactKohm),
                filters = EegFilters.read(answer.getValue("filters").jsonObject), origin = recordedFrom(answer).takeIf { it != EegLabel.LIVE },
            )
            trace = EegTrace(contacts.size, d.getValue("rateHz").jsonPrimitive.int)
        }
    }

    private fun release(kit: Long) {
        runCatching { NppsCore.migrationSecret(buildJsonObject { put("op", "eegKitRelease"); put("kit", kit) }, emptyList()) }
    }

    private companion object {
        /** The next part is read this long before it is needed. A part takes far less to open. */
        const val AHEAD_SECONDS = 5
    }
}
