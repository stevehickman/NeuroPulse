package life.neurone.shared.eeg

import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.JsonElement
import kotlinx.serialization.json.JsonNull
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.JsonObjectBuilder
import kotlinx.serialization.json.JsonPrimitive
import kotlinx.serialization.json.boolean
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.contentOrNull
import kotlinx.serialization.json.float
import kotlinx.serialization.json.int
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.long
import kotlinx.serialization.json.put
import life.neurone.core.npps.NppsCore
import life.neurone.core.platform.secureRandomBytes

/** What a frame of the picture says it is. **Every frame has one**, so a picture cannot be drawn without saying so (`REQ-SW03-88`). */
enum class EegLabel { LIVE, SIMULATED, TEST_SIGNAL, CONTACT_CHECK, RECORDED, NO_SIGNAL }

/** What is known of an electrode's contact. [NOT_CHECKED] is said, and never taken for good. */
enum class EegContact { GOOD, POOR, OFF, NOT_CHECKED }

/** Why the last thing asked did not happen. Each has its own sentence on the screen. */
enum class EegProblem { NO_CONSENT, CONSENT_WITHDRAWN, BAD_CODE, WRONG_CODE, WINDOW_CLOSED, LIMIT_REACHED, KIT_REFUSED, NOT_PAIRED, LINK_TOO_SMALL, NOT_KEPT, FAILED }

/** The kit's current and the resistor before each electrode, as built, for the contact check (`OI-SIMFW-89`). */
class ContactSettings(val samplesPerCycle: Int, val beforeKohm: Double, val nanoamps: Double, val tolerance: Double)

/** One frame: what to draw, and what to call it. The trace is null when there is nothing to draw. */
class EegFrame(
    val label: EegLabel,
    /** Nothing has come for [EegLiveModel.LIVE_FOR_MS], whatever [label] says. */
    val arriving: Boolean,
    val blanked: Boolean,
    val trace: EegTrace? = null,
    /** The sample number at the right edge: it moves with the clock when no sample comes, so silence is seen as a gap. */
    val edge: Long = 0,
    val channels: List<String> = emptyList(),
    val reference: String = "",
    /** Seconds since the kit's first sample of this session, by the kit's own count. */
    val seconds: Long = 0,
    val contacts: List<EegContact> = emptyList(),
    val lost: Long = 0,
)

/**
 * The EEG kit as the app sees it: pairing with the code printed on the kit, the session, and the live picture (`REQ-SW03-88` to
 * `REQ-SW03-90`). The cryptography, the message reading and the filters are the shared core's (`common/npps-core/src/eeg_kit.rs`).
 *
 * - **Only a sealed message of a session with the paired kit gives a sample.** There is no other way into [trace].
 * - **Nothing without the person's EEG consent**, their profile open and their data unlocked, asked again at every message.
 * - **Nothing is kept.** The last seconds are in memory for the picture. Nothing here writes, uploads or logs.
 *
 * Used from the app's main thread alone, as the link is.
 */
class EegLiveModel(
    private val link: EegKitLink,
    private val keys: EegKitKeys,
    /** The person's EEG consent, read now. */
    private val consent: () -> Boolean,
    /** Whether a person's profile is open and their data can be read, now. */
    private val personPresent: () -> Boolean,
    private val nowMs: () -> Long,
    /** Null until a kit states its current and resistor: the words are then "not checked", and never a guess. */
    private val contactSettings: ContactSettings? = null,
    private val randomBytes: (Int) -> ByteArray = ::secureRandomBytes,
) {
    enum class Step { IDLE, PAIRING, STARTING, RUNNING }

    private val _step = MutableStateFlow(Step.IDLE)
    val step: StateFlow<Step> = _step
    private val _problem = MutableStateFlow<EegProblem?>(null)
    val problem: StateFlow<EegProblem?> = _problem
    private val _blanked = MutableStateFlow(false)
    val blanked: StateFlow<Boolean> = _blanked
    private val _paired = MutableStateFlow(false)

    /** Whether a kit is paired, as last read ([refresh]). */
    val paired: StateFlow<Boolean> = _paired
    val linked: StateFlow<Boolean> get() = link.present

    /** Whether the live screen is asked for. */
    val open = MutableStateFlow(false)

    /** The mains hum to take out of the picture: 50, 60, or null for none. Used from the next session. */
    val mainsHz = MutableStateFlow<Int?>(null)

    /** The core's name for the pairing or session under way. */
    private var kit: Long? = null
    private var pairingSecret: ByteArray? = null

    /** True from the person's Start to their Stop: the picture is on show, and a link that comes back starts a new session. */
    private val _viewing = MutableStateFlow(false)
    val viewing: StateFlow<Boolean> = _viewing
    private var retryAt = Long.MIN_VALUE

    private var trace: EegTrace? = null
    private var channels = emptyList<String>()
    private var reference = ""
    private var source: String? = null
    private var lastArrival: Long? = null
    private var checked = emptyList<EegContact>()
    private var off = emptySet<Int>()

    init {
        link.listen(::received, ::linkChanged)
    }

    fun refresh() {
        _paired.value = keys.paired
    }

    private fun mayShow(): Boolean = consent() && personPresent()

    /** Pair with the code printed on the kit, while the kit's button has its window open. */
    fun pair(code: String) {
        close()
        if (!mayShow()) return fail(EegProblem.NO_CONSENT)
        val secret = randomBytes(KEY_BYTES)
        pairingSecret = secret
        val random = randomBytes(PAIR_RANDOM_BYTES)
        val typed = code.encodeToByteArray()
        step(Step.PAIRING, ask("eegKitPairStart", "code" to typed, "secret" to secret, "random" to random))
        typed.fill(0)
        random.fill(0)
    }

    /** Start the live view. The link's return starts it again until [stop]. */
    fun start() {
        close()
        if (!mayShow()) return fail(EegProblem.NO_CONSENT)
        val mine = keys.load() ?: return fail(EegProblem.NOT_PAIRED).also { refresh() }
        _viewing.value = true
        retryAt = nowMs() + RETRY_MS
        val random = randomBytes(START_RANDOM_BYTES)
        val answer = ask("eegKitStart", "secret" to mine.secret, "random" to random) {
            put("hub", mine.hub)
            put("mainsHz", mainsHz.value)
            put("contact", contactSettings?.let {
                buildJsonObject {
                    put("samplesPerCycle", it.samplesPerCycle); put("beforeKohm", it.beforeKohm); put("nanoamps", it.nanoamps); put("tolerance", it.tolerance)
                }
            } ?: JsonNull)
        }
        mine.clear()
        random.fill(0)
        step(Step.STARTING, answer)
    }

    /** The person's stop. The kit is told, and nothing of the signal is left. */
    fun stop() {
        close()
        _problem.value = null
    }

    /** The EEG consent was withdrawn: stop at once (`REQ-SW03-90`). */
    fun consentWithdrawn() {
        val was = _step.value != Step.IDLE || trace != null
        close()
        if (was) _problem.value = EegProblem.CONSENT_WITHDRAWN
    }

    fun forgetKit() {
        close()
        keys.forget()
        refresh()
    }

    /** Hide the signal, or show it again. While hidden nothing of it is kept, so showing again starts an empty picture. */
    fun blank(hidden: Boolean) {
        _blanked.value = hidden
        trace?.clear()
    }

    /** The link came up or went. */
    private fun linkChanged(present: Boolean) {
        val again = _viewing.value
        if (!present) {
            // No end can be sent. The picture goes with the session: the next one numbers from its own start.
            release()
            _viewing.value = again
        } else if (again) {
            start()
        }
    }

    /** What to draw at this moment. */
    fun frame(): EegFrame {
        val since = lastArrival?.let { nowMs() - it }
        val arriving = _step.value == Step.RUNNING && since != null && since < LIVE_FOR_MS
        val label = when {
            link.simulated -> EegLabel.SIMULATED
            !arriving -> EegLabel.NO_SIGNAL
            source == "electrodes" -> EegLabel.LIVE
            source == "contactCheck" -> EegLabel.CONTACT_CHECK
            else -> EegLabel.TEST_SIGNAL
        }
        val shown = trace?.takeIf { !_blanked.value && it.end >= 0 }
            ?: return EegFrame(label, arriving, _blanked.value, lost = trace?.lost ?: 0)
        // Up to a message's jitter the edge is the newest sample; past it, silence moves the edge on.
        val silent = (since ?: 0).coerceAtMost(EegTrace.SECONDS * 1000L).takeIf { it > QUIET_MS } ?: 0
        val words = channels.indices.map { if (it in off) EegContact.OFF else checked.getOrElse(it) { EegContact.NOT_CHECKED } }
        val edge = shown.end + silent * shown.rate / 1000
        return EegFrame(label, arriving, false, shown, edge, channels, reference, edge / shown.rate, words, shown.lost)
    }

    // ── The kit's messages ──────────────────────────────────────────────

    private fun received(message: ByteArray) {
        if (_step.value == Step.IDLE) return
        if (!mayShow()) return consentWithdrawn()
        when (_step.value) {
            Step.PAIRING -> if (pairingSecret != null && kit != null) pairing(message)
            Step.STARTING -> {
                val answer = ask("eegKitAnswer", "message" to message)
                if (answer != null && answer.ok) _step.value = Step.RUNNING
                step(Step.RUNNING, answer)
            }
            else -> opened(message)
        }
    }

    private var keysSent = false

    private fun pairing(message: ByteArray) {
        if (!keysSent) {
            val reply = ask("eegKitPairReply", "message" to message)
            keysSent = !reply.isForAnotherStep
            return step(Step.PAIRING, reply)
        }
        val answer = ask("eegKitPairResult", "message" to message)
        if (answer.isForAnotherStep) return
        val hub = answer?.get("hub")?.jsonPrimitive?.contentOrNull
        val secret = pairingSecret
        kit = null
        if (answer == null || !answer.ok || hub == null || secret == null) return step(Step.PAIRING, answer)
        val kept = keys.save(secret, hub)
        close()
        refresh()
        _problem.value = if (kept) null else EegProblem.NOT_KEPT
    }

    private fun opened(message: ByteArray) {
        // A message the session refuses changes nothing: not the picture, not the time of the last arrival.
        val answer = ask("eegKitOpen", "message" to message) ?: return
        if (!answer.ok) {
            // The description was lost on the way: only a new session brings it for certain.
            if (answer["refusal"]?.jsonPrimitive?.contentOrNull == "NoDescription" && nowMs() >= retryAt) start()
            return
        }
        when (answer["what"]?.jsonPrimitive?.contentOrNull) {
            "description" -> described(answer.getValue("description").jsonObject)
            "eeg" -> drawn(answer.getValue("eeg").jsonObject)
            "end" -> { kit = null; close() }
        }
    }

    private fun described(d: JsonObject) {
        if (trace != null) return
        channels = d.getValue("channels").jsonArray.map { it.jsonPrimitive.content }
        reference = d.getValue("reference").jsonPrimitive.content
        trace = EegTrace(channels.size, d.getValue("rateHz").jsonPrimitive.int)
    }

    private fun drawn(m: JsonObject) {
        val into = trace ?: return
        val from = m.getValue("source").jsonPrimitive.content
        // One picture never holds two kinds of signal, so its label is true of all of it.
        if (from != source) into.clear()
        source = from
        lastArrival = nowMs()
        m["gap"]?.takeIf { it is JsonObject }?.let { into.lost += it.jsonObject.getValue("missing").jsonPrimitive.long }
        (m["contact"] as? JsonArray)?.let { checked = it.map(::contact) }
        val loose = (m["loose"] as? JsonArray)?.map { it.jsonPrimitive.int }.orEmpty()
        val overloaded = m.getValue("overloaded").jsonArray.map { it.jsonPrimitive.int }
        // A loose reference takes every channel with it.
        off = if (channels.size in loose) channels.indices.toSet() else (loose + overloaded).toSet()
        if (_blanked.value) return
        val first = m.getValue("first").jsonPrimitive.long
        val settling = m.getValue("settling").jsonPrimitive.int
        m.getValue("microvolts").jsonArray.forEachIndexed { i, row ->
            // An electrode that is off shows no line, rather than one that looks like a signal.
            val sample = FloatArray(channels.size) { c ->
                if (c in off || (from == "electrodes" && checked.getOrNull(c) == EegContact.OFF)) Float.NaN else row.jsonArray[c].jsonPrimitive.float
            }
            into.put(first + i, sample, unsettled = i < settling)
        }
    }

    private fun contact(word: JsonElement) = when ((word as? JsonPrimitive)?.contentOrNull) {
        "good" -> EegContact.GOOD
        "poor" -> EegContact.POOR
        "off" -> EegContact.OFF
        else -> EegContact.NOT_CHECKED
    }

    // ── Asking the core ─────────────────────────────────────────────────

    /** A message of another kind, such as a reading still on its way when a new session starts: the step goes on waiting. */
    private val JsonObject?.isForAnotherStep: Boolean get() = this?.get("refusal")?.jsonPrimitive?.contentOrNull == "NotThisStep"

    private val JsonObject.ok: Boolean get() = this["ok"]?.jsonPrimitive?.boolean == true

    /** Ask the core, each of [bytes] beside the request. Null when it could not be done at all; what was asked is in no message. */
    private fun ask(op: String, vararg bytes: Pair<String, ByteArray>, more: JsonObjectBuilder.() -> Unit = {}): JsonObject? = runCatching {
        NppsCore.migrationSecret(
            buildJsonObject {
                put("op", op)
                kit?.let { put("kit", it) }
                bytes.forEachIndexed { i, (name, _) -> put(name, NppsCore.secretRef(i)) }
                more()
            },
            bytes.map { it.second },
        ).answer
    }.getOrNull()

    /** The next message of a pairing or a session start goes out, or it is over and says why. */
    private fun step(next: Step, answer: JsonObject?) {
        if (answer.isForAnotherStep) return
        if (answer == null || !answer.ok) {
            kit = if (answer == null) kit else null
            val why = when (answer?.get("refusal")?.jsonPrimitive?.contentOrNull) {
                "BadCode" -> EegProblem.BAD_CODE
                "WrongCode" -> EegProblem.WRONG_CODE
                "WindowClosed" -> EegProblem.WINDOW_CLOSED
                "LimitReached" -> EegProblem.LIMIT_REACHED
                null -> EegProblem.FAILED
                else -> EegProblem.KIT_REFUSED
            }
            close()
            return fail(why)
        }
        answer["kit"]?.jsonPrimitive?.long?.let { kit = it }
        val message = answer.getValue("message").jsonPrimitive.content.hexToBytes()
        // Cutting a message up would be a second format nobody checks: a link too small for one is refused, and the screen says so.
        if (message.size > link.writeLength) {
            close()
            return fail(EegProblem.LINK_TOO_SMALL)
        }
        _problem.value = null
        _step.value = next
        link.send(message)
    }

    private fun fail(why: EegProblem) {
        _problem.value = why
    }

    /** End what is under way, telling the kit where there is a session to end, and wipe the picture. */
    private fun close() {
        if (_step.value == Step.RUNNING && kit != null) {
            ask("eegKitEnd")?.get("message")?.jsonPrimitive?.content?.let { link.send(it.hexToBytes()) }
            kit = null
        }
        release()
    }

    private fun release() {
        if (kit != null) ask("eegKitRelease")
        kit = null
        pairingSecret?.fill(0)
        pairingSecret = null
        keysSent = false
        _viewing.value = false
        trace?.clear()
        trace = null
        channels = emptyList()
        reference = ""
        source = null
        lastArrival = null
        checked = emptyList()
        off = emptySet()
        _step.value = Step.IDLE
    }

    companion object {
        /** UC-483: the label LIVE is taken away when nothing has come for this long (the demonstration's plan states one second). */
        const val LIVE_FOR_MS = 1_000L

        /** UC-483: silence shorter than this is a message's jitter and does not move the picture's edge. */
        const val QUIET_MS = 200L

        /** UC-483: a session that never got its description is not started again sooner than this. */
        private const val RETRY_MS = 3_000L

        /** X25519. */
        private const val KEY_BYTES = 32

        /** What the core's pairing and session start draw (`eeg_kit.rs`): a scalar and a key; a key. */
        private const val PAIR_RANDOM_BYTES = 96
        private const val START_RANDOM_BYTES = 32

        private fun String.hexToBytes() = ByteArray(length / 2) { substring(2 * it, 2 * it + 2).toInt(16).toByte() }
    }
}
