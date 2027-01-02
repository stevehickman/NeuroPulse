package life.neurone.shared.eeg

import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.CoroutineStart
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.launch
import kotlinx.datetime.Clock
import kotlinx.datetime.TimeZone
import kotlinx.datetime.todayIn
import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.JsonElement
import kotlinx.serialization.json.JsonNull
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.JsonObjectBuilder
import kotlinx.serialization.json.JsonPrimitive
import kotlinx.serialization.json.boolean
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.contentOrNull
import kotlinx.serialization.json.double
import kotlinx.serialization.json.doubleOrNull
import kotlinx.serialization.json.float
import kotlinx.serialization.json.int
import kotlinx.serialization.json.intOrNull
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.long
import kotlinx.serialization.json.put
import life.neurone.core.npps.NppsCore
import life.neurone.core.platform.secureRandomBytes

/** What a frame of the picture says it is. **Every frame has one**, so a picture cannot be drawn without saying so (`REQ-SW03-89`). */
enum class EegLabel { LIVE, SIMULATED, TEST_SIGNAL, CONTACT_CHECK, RECORDED, NO_SIGNAL }

/** What is known of an electrode's contact. [NOT_CHECKED] is said, and never taken for good. The words are `hardware/design/demonstrator/demonstrator.md` §6's: a choice for a showing, not a clinical limit. */
enum class EegContact { GOOD_ENOUGH, USABLE, POOR, OFF, NOT_CHECKED, CHECKING }

/** Why the last thing asked did not happen. Each has its own sentence on the screen. */
enum class EegProblem {
    NO_CONSENT, CONSENT_WITHDRAWN, BAD_CODE, WRONG_CODE, WINDOW_CLOSED, LIMIT_REACHED, KIT_REFUSED, NOT_PAIRED, LINK_TOO_SMALL, NOT_KEPT, FAILED,
    /** The kit stopped by itself, and why (`REQ-SW03-89` (h)). */
    KIT_BATTERY, KIT_SELF_CHECK, KIT_SIGNAL, KIT_CURRENT, KIT_RESISTOR, KIT_ZERO, KIT_NO_ZEROS, KIT_NET_OUT,
    NET_NOT_PASSED,
    RECORDING_NOT_SEALED, RECORDING_NOT_SAVED, RECORDING_LINK_LOST, RECORDING_SOURCE_CHANGED, RECORDING_LIMIT,
}

/** Where the contact's words change, in kilohms. The kit's own figures say the rest. The core's own are 40 and 100 (`UC-479`). */
class ContactSettings(val goodEnoughKohm: Double, val usableKohm: Double)

/** What the app may ask of the kit in a session (`common/npps-channel/src/kit_message.rs`). Its Stop needs none: it ends the session. */
enum class EegAsk(internal val core: String, internal val sends: String? = null) {
    CHECK_CONTACT("checkContact", "contactCheck"), ELECTRODES("electrodes", "electrodes"), TEST_SIGNAL("testSignal", "testSignal"),

    /** Bench only: with 0 ohm at every electrode, measure and keep the zeros of this kit and this net. */
    STORE_ZEROS("storeZeros"),

    /** Bench only, the same way: check every electrode, and forget a possible short if all are good enough. */
    RECHECK("recheck"),
}

/** A run with nobody wearing the net and every electrode joined at 0 ohm. It shows no picture and records nothing, and the kit ends it with its result. */
enum class EegBench(internal val asks: EegAsk) {
    /** Measure the zeros of this kit and this net, and keep them. */
    ZEROS(EegAsk.STORE_ZEROS),

    /** After [EegProblem.KIT_RESISTOR]: the kit and this app must both find every electrode good enough before the live view is offered again. */
    RETEST(EegAsk.RECHECK),
}

/** The filters the picture was made with, as the core states them. [mainsHz] is null when the hum filter is off. */
class EegFilters(val driftHz: Double, val mainsHz: Int?, val topHz: Double? = null) {
    companion object {
        internal fun read(o: JsonObject) = EegFilters(o.getValue("driftHz").jsonPrimitive.double, o["mainsHz"]?.jsonPrimitive?.doubleOrNull?.toInt(), o["topHz"]?.jsonPrimitive?.doubleOrNull)
    }
}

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
    /** What each electrode may be at worst, in kilohms, beside its word. */
    val kohms: List<Int?> = emptyList(),
    val lost: Long = 0,
    val filters: EegFilters? = null,
    /** Seconds recorded so far, while a recording is being made: the picture then carries the recording mark. */
    val recording: Long? = null,
    /** What a recorded signal came from, when it was not a person's electrodes. */
    val origin: EegLabel? = null,
    /** The reference and the bias electrode. A poor reference spoils every channel. */
    val referenceContact: EegContact = EegContact.NOT_CHECKED,
    val referenceKohm: Int? = null,
    val biasContact: EegContact = EegContact.NOT_CHECKED,
    val biasKohm: Int? = null,
    val batteryLow: Boolean = false,
    /** The kit has no zeros for its net, so no contact can be judged. */
    val noZeros: Boolean = false,
    /** Up to how many kilohms [EegContact.GOOD_ENOUGH] reaches. Null for a recording, which holds the word alone. */
    val goodEnoughKohm: Int? = null,
)

internal fun contactWord(found: JsonElement): EegContact = when ((found as? JsonObject)?.get("word")?.jsonPrimitive?.contentOrNull) {
    "goodEnough" -> EegContact.GOOD_ENOUGH
    "usable" -> EegContact.USABLE
    "poor" -> EegContact.POOR
    "off" -> EegContact.OFF
    else -> EegContact.NOT_CHECKED
}

internal fun contactKohm(found: JsonElement): Int? = (found as? JsonObject)?.get("kohm")?.jsonPrimitive?.intOrNull

/**
 * The EEG kit as the app sees it: pairing with the code printed on the kit, the session, and the live picture (`REQ-SW03-89` to
 * `REQ-SW03-91`). The cryptography, the message reading and the filters are the shared core's (`common/npps-core/src/eeg_kit.rs`).
 *
 * - **Only a sealed message of a session with the paired kit gives a sample.** There is no other way into [trace].
 * - **Nothing without the person's EEG consent**, their profile open and their data unlocked, asked again at every message.
 * - **Nothing here protects the wearer.** The resistors in the kit's leads do. The kit refuses what [netHeld] refuses by itself, for every app.
 * - **Nothing is kept unless the person records.** The last seconds are in memory for the picture. A recording ([startRecording]) is sealed
 *   part by part on this device ([EegRecordings]) and ends with whatever ends the view. Nothing here uploads or logs.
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
    /** Null: the core's own limits. */
    private val contactSettings: ContactSettings? = null,
    private val randomBytes: (Int) -> ByteArray = ::secureRandomBytes,
    /** Where recordings go. Null: this app cannot record. */
    val recordings: EegRecordings? = null,
    /** Runs the sealing of a recording's parts, on the app's main thread but for the work itself. */
    private val scope: CoroutineScope? = null,
    /** Days from 1970-01-01. */
    private val today: () -> Int = { Clock.System.todayIn(TimeZone.currentSystemDefault()).toEpochDays() },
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

    /** The mains hum to take out of the picture: 50, 60, or null for none. Used from the next session. `UC-477`: 60 at first. */
    val mainsHz = MutableStateFlow<Int?>(60)

    /** Show 1 to 30 Hz alone, or everything above the drift. Used from the next session. The recording is the same either way. `UC-477`. */
    val showingBand = MutableStateFlow(true)

    private val _recording = MutableStateFlow<Long?>(null)

    /** Seconds recorded so far, or null when nothing is being recorded. */
    val recording: StateFlow<Long?> = _recording
    private val _recordingNotice = MutableStateFlow<EegProblem?>(null)

    /** Why a recording did not start, or ended without the person's Stop. It stays until the next one, whatever the view does. */
    val recordingNotice: StateFlow<EegProblem?> = _recordingNotice
    private var place: EegRecordings.Place? = null
    private var beginning = false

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

    /** What the kit's check found, by place: the channels, the reference, the bias. A place it has not reached is not here. */
    private val checked = mutableMapOf<Int, Pair<EegContact, Int?>>()

    /** The electrode the kit is measuring now. */
    private var driven: Int? = null
    private var batteryLow = false
    private var noZeros = false
    private var goodEnoughKohm: Int? = null

    private val _source = MutableStateFlow<EegAsk?>(null)

    /** What the kit sends now, as the request it answers. */
    val sending: StateFlow<EegAsk?> = _source

    private val _bench = MutableStateFlow<EegBench?>(null)

    /** The bench run under way. */
    val bench: StateFlow<EegBench?> = _bench
    private val _benchDone = MutableStateFlow<EegBench?>(null)

    /** The bench run that ended well, until the next start. */
    val benchDone: StateFlow<EegBench?> = _benchDone

    private val _netHeld = MutableStateFlow(false)

    /** A protection resistor may be shorted: no live view until [EegBench.RETEST] has passed (`REQ-SW03-89` (i)). */
    val netHeld: StateFlow<Boolean> = _netHeld
    private var filters: EegFilters? = null
    private var off = emptySet<Int>()

    init {
        link.listen(::received, ::linkChanged)
    }

    fun refresh() {
        _paired.value = keys.paired
        _netHeld.value = keys.netHeld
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

    /**
     * Start the live view. The link's return starts it again until [stop]. **Not while the net is held** ([netHeld]). Or run [bench], after
     * the person has said that nobody wears the net and every electrode is joined at 0 ohm: neither the kit nor the app can see that.
     */
    fun start(bench: EegBench? = null) {
        close()
        _benchDone.value = null
        _netHeld.value = keys.netHeld
        if (bench == null && _netHeld.value) return fail(EegProblem.KIT_RESISTOR)
        if (!mayShow()) return fail(EegProblem.NO_CONSENT)
        val mine = keys.load() ?: return fail(EegProblem.NOT_PAIRED).also { refresh() }
        _viewing.value = bench == null
        _bench.value = bench
        retryAt = nowMs() + RETRY_MS
        val random = randomBytes(START_RANDOM_BYTES)
        val answer = ask("eegKitStart", "secret" to mine.secret, "random" to random) {
            put("hub", mine.hub)
            put("mainsHz", mainsHz.value)
            put("showing", showingBand.value)
            put("contact", contactSettings?.let {
                buildJsonObject { put("goodEnoughKohm", it.goodEnoughKohm); put("usableKohm", it.usableKohm) }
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

    /** The EEG consent was withdrawn: stop at once (`REQ-SW03-91`). */
    fun consentWithdrawn() {
        val was = _step.value != Step.IDLE || trace != null
        close()
        if (was) _problem.value = EegProblem.CONSENT_WITHDRAWN
    }

    /** Send the kit a request, sealed. It is answered by what the kit then sends, and the picture's label follows that. */
    fun ask(what: EegAsk) {
        if (_step.value != Step.RUNNING) return
        if (!mayShow()) return consentWithdrawn()
        ask("eegKitAsk") { put("ask", what.core) }?.get("message")?.jsonPrimitive?.content?.let { link.send(it.hexToBytes()) }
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

    // ── Recording ───────────────────────────────────────────────────────

    /** The person's own act: keep the signal from here on, as the kit sends it, sealed on this device (`REQ-SW03-92`). */
    fun startRecording() {
        if (_step.value != Step.RUNNING || _bench.value != null || trace == null || place != null || beginning) return
        if (!mayShow()) return consentWithdrawn()
        _recordingNotice.value = null
        val into = recordings
        val run = scope
        if (into == null || run == null || !into.possible) {
            _recordingNotice.value = EegProblem.RECORDING_NOT_SEALED
            return
        }
        beginning = true
        val session = kit
        run.launch(start = CoroutineStart.UNDISPATCHED) {
            val found = into.begin()
            beginning = false
            // The view ended meanwhile, or another began: that is not the signal the person asked to keep.
            if (kit != session || _step.value != Step.RUNNING) return@launch
            val started = found != null && ask("eegKitRecordStart") { put("simulated", link.simulated); put("day", today()) }?.ok == true
            if (!started) {
                _recordingNotice.value = EegProblem.RECORDING_NOT_SEALED
                return@launch
            }
            place = found
            _recording.value = 0
        }
    }

    /** The person's stop. What was recorded is kept until they delete it. */
    fun stopRecording() = endRecording(null)

    private fun endRecording(why: EegProblem?) {
        if (place == null) return
        // First, because the sealing may answer at once, and what it says about the last part is the later news.
        _recordingNotice.value = why
        keepPart(last = true)
    }

    /** Take what the core has kept since the last part, and seal it. The parts are sealed in the order they are taken. */
    private fun keepPart(last: Boolean) {
        val into = place ?: return
        val taken = askWhole("eegKitRecordPart", arrayOf()) { put("last", last) }
        if (last) {
            place = null
            _recording.value = null
        }
        taken?.secrets?.firstOrNull()?.let { seal(into, it) }
    }

    private fun seal(into: EegRecordings.Place, bytes: ByteArray) {
        scope?.launch(start = CoroutineStart.UNDISPATCHED) {
            val kept = try {
                into.save(bytes)
            } finally {
                bytes.fill(0)
            }
            if (kept) return@launch
            if (place === into) {
                askWhole("eegKitRecordPart", arrayOf()) { put("last", true) }?.clear()
                place = null
                _recording.value = null
            }
            _recordingNotice.value = EegProblem.RECORDING_NOT_SAVED
        }
    }

    /** The link came up or went. */
    private fun linkChanged(present: Boolean) {
        val again = _viewing.value
        if (!present) {
            if (place != null) endRecording(EegProblem.RECORDING_LINK_LOST)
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
            ?: return EegFrame(label, arriving, _blanked.value, lost = trace?.lost ?: 0, filters = filters, recording = _recording.value, batteryLow = batteryLow, noZeros = noZeros)
        // Up to a message's jitter the edge is the newest sample; past it, silence moves the edge on.
        val silent = (since ?: 0).coerceAtMost(EegTrace.SECONDS * 1000L).takeIf { it > QUIET_MS } ?: 0
        val words = channels.indices.map { if (it in off) EegContact.OFF else word(it) }
        val ohms = channels.indices.map { if (it in off) null else checked[it]?.second }
        val (ref, bias) = channels.size to channels.size + 1
        val edge = shown.end + silent * shown.rate / 1000
        return EegFrame(
            label, arriving, false, shown, edge, channels, reference, edge / shown.rate, words, ohms, shown.lost, filters, _recording.value,
            referenceContact = word(ref), referenceKohm = checked[ref]?.second, biasContact = word(bias), biasKohm = checked[bias]?.second, batteryLow = batteryLow, noZeros = noZeros, goodEnoughKohm = goodEnoughKohm,
        )
    }

    private fun word(place: Int): EegContact = if (place == driven) EegContact.CHECKING else checked[place]?.first ?: EegContact.NOT_CHECKED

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
                // At once: a kit that may show no electrodes waits only a moment for it.
                _bench.value?.let { ask(it.asks) }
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
        val whole = askWhole("eegKitOpen", arrayOf("message" to message)) {} ?: return
        val answer = whole.answer
        if (!answer.ok) {
            // The description was lost on the way: only a new session brings it for certain.
            if (answer["refusal"]?.jsonPrimitive?.contentOrNull == "NoDescription" && nowMs() >= retryAt) start()
            return
        }
        when (answer["what"]?.jsonPrimitive?.contentOrNull) {
            "description" -> {
                described(answer.getValue("description").jsonObject)
                goodEnoughKohm = answer.getValue("contact").jsonObject.getValue("goodEnoughKohm").jsonPrimitive.double.toInt()
            }
            "eeg" -> drawn(answer.getValue("eeg").jsonObject)
            "step" -> measuring(answer.getValue("place").jsonPrimitive.int)
            "contact" -> {
                val place = answer.getValue("place").jsonPrimitive.int
                val found = answer.getValue("found")
                if (place == driven) driven = null
                checked[place] = contactWord(found) to contactKohm(found)
                noZeros = noZeros || answer["why"]?.jsonPrimitive?.contentOrNull == "noZero"
            }
            "status" -> batteryLow = answer.getValue("batteryLow").jsonPrimitive.boolean
            "stopped" -> {
                val why = answer.getValue("why").jsonPrimitive.content
                if (benchEnds(why)) return
                close()
                _problem.value = stopped(why)
                if (_problem.value == EegProblem.KIT_RESISTOR) {
                    keys.netHeld = true
                    _netHeld.value = true
                }
            }
            "end" -> {
                kit = null
                place?.let { into -> whole.secrets.firstOrNull()?.let { seal(into, it) } }
                place = null
                close()
            }
        }
    }

    /** The kit now measures [place]. Its first one is a new check, and what an earlier one found says nothing about the net now. */
    private fun measuring(place: Int) {
        driven = place
        if (place != 0) return
        checked.clear()
        noZeros = false
    }

    /** The kit says a bench run ended as it should. True when that was the run this app asked for. */
    private fun benchEnds(why: String): Boolean {
        val run = _bench.value ?: return false
        if (why != if (run == EegBench.ZEROS) "ZerosKept" else "NetPassed") return false
        // The kit judged them by the same rule. This app clears its own mark only on what it saw itself.
        val passed = run == EegBench.ZEROS || (checked.size == channels.size + 2 && checked.values.all { it.first == EegContact.GOOD_ENOUGH })
        close()
        if (!passed) return true.also { fail(EegProblem.NET_NOT_PASSED) }
        if (run == EegBench.RETEST) keys.netHeld = false
        _netHeld.value = keys.netHeld
        _benchDone.value = run
        return true
    }

    private fun stopped(why: String): EegProblem? = when (why) {
        "Asked" -> null
        "SupplyLow" -> EegProblem.KIT_BATTERY
        "Setup", "TestSignal" -> EegProblem.KIT_SELF_CHECK
        "TestCurrent" -> EegProblem.KIT_CURRENT
        "ResistorShort" -> EegProblem.KIT_RESISTOR
        "Zero" -> EegProblem.KIT_ZERO
        "NoZeros" -> EegProblem.KIT_NO_ZEROS
        "NetNotPassed" -> EegProblem.NET_NOT_PASSED
        "NetOut" -> EegProblem.KIT_NET_OUT
        "LinkTooSmall" -> EegProblem.LINK_TOO_SMALL
        else -> EegProblem.KIT_SIGNAL
    }

    private fun described(d: JsonObject) {
        if (trace != null) return
        channels = d.getValue("channels").jsonArray.map { it.jsonPrimitive.content }
        reference = d.getValue("reference").jsonPrimitive.content
        filters = EegFilters.read(d.getValue("filters").jsonObject)
        trace = EegTrace(channels.size, d.getValue("rateHz").jsonPrimitive.int)
    }

    private fun drawn(m: JsonObject) {
        val into = trace ?: return
        val from = m.getValue("source").jsonPrimitive.content
        // One picture never holds two kinds of signal, so its label is true of all of it.
        if (from != source) into.clear()
        source = from
        _source.value = EegAsk.entries.find { it.sends == from }
        if (from != "contactCheck") driven = null
        lastArrival = nowMs()
        m["gap"]?.takeIf { it is JsonObject }?.let { into.lost += it.jsonObject.getValue("missing").jsonPrimitive.long }
        // Whatever the screen hides: the person asked for the recording, and its mark stays on show.
        (m["recording"] as? JsonObject)?.let { r ->
            _recording.value = r.getValue("seconds").jsonPrimitive.long
            when (r.getValue("closed").jsonPrimitive.contentOrNull) {
                "source" -> endRecording(EegProblem.RECORDING_SOURCE_CHANGED)
                "limit" -> endRecording(EegProblem.RECORDING_LIMIT)
                else -> if (r.getValue("full").jsonPrimitive.boolean) keepPart(last = false)
            }
        }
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
                if (c in off || (from == "electrodes" && checked[c]?.first == EegContact.OFF)) Float.NaN else row.jsonArray[c].jsonPrimitive.float
            }
            into.put(first + i, sample, unsettled = i < settling)
        }
    }

    // ── Asking the core ─────────────────────────────────────────────────

    /** A message of another kind, such as a reading still on its way when a new session starts: the step goes on waiting. */
    private val JsonObject?.isForAnotherStep: Boolean get() = this?.get("refusal")?.jsonPrimitive?.contentOrNull == "NotThisStep"

    private val JsonObject.ok: Boolean get() = this["ok"]?.jsonPrimitive?.boolean == true

    /** Ask the core, each of [bytes] beside the request. Null when it could not be done at all; what was asked is in no message. */
    private fun ask(op: String, vararg bytes: Pair<String, ByteArray>, more: JsonObjectBuilder.() -> Unit = {}): JsonObject? = askWhole(op, bytes, more)?.answer

    /** [ask], with the bytes beside the answer. */
    private fun askWhole(op: String, bytes: Array<out Pair<String, ByteArray>>, more: JsonObjectBuilder.() -> Unit): NppsCore.SecretAnswer? = runCatching {
        NppsCore.migrationSecret(
            buildJsonObject {
                put("op", op)
                kit?.let { put("kit", it) }
                bytes.forEachIndexed { i, (name, _) -> put(name, NppsCore.secretRef(i)) }
                more()
            },
            bytes.map { it.second },
        )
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
        endRecording(null)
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
        _source.value = null
        checked.clear()
        driven = null
        batteryLow = false
        noZeros = false
        goodEnoughKohm = null
        _bench.value = null
        filters = null
        off = emptySet()
        place = null
        _recording.value = null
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
