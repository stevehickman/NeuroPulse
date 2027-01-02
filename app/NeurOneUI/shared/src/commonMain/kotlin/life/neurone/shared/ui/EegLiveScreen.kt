package life.neurone.shared.ui

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.focusable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.FlowRowScope
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.FilterChip
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.produceState
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.focus.FocusRequester
import androidx.compose.ui.focus.focusRequester
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.drawscope.clipRect
import androidx.compose.ui.graphics.drawscope.inset
import androidx.compose.ui.input.key.Key
import androidx.compose.ui.input.key.KeyEventType
import androidx.compose.ui.input.key.key
import androidx.compose.ui.input.key.onKeyEvent
import androidx.compose.ui.input.key.type
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.text.drawText
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.text.rememberTextMeasurer
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import kotlinx.datetime.LocalDate
import life.neurone.shared.KeepOffScreenCapture
import life.neurone.shared.eeg.EegAsk
import life.neurone.shared.eeg.EegBench
import life.neurone.shared.eeg.EegContact
import life.neurone.shared.eeg.EegFrame
import life.neurone.shared.eeg.EegLabel
import life.neurone.shared.eeg.EegLiveModel
import life.neurone.shared.eeg.EegPlayback
import life.neurone.shared.eeg.EegProblem
import life.neurone.shared.eeg.EegRecording
import life.neurone.shared.eeg.EegRecordings
import life.neurone.shared.eeg.EegTrace
import life.neurone.shared.migration.FileTransfer
import life.neurone.shared.resources.*
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource

const val EEG_LIVE_BAND_TAG = "eeg_live_band"
const val EEG_LIVE_PICTURE_TAG = "eeg_live_picture"
const val EEG_RECORDING_MARK_TAG = "eeg_recording_mark"

/**
 * The EEG kit: pairing, then the live picture (`REQ-SW03-89` to `REQ-SW03-91`), and the person's recordings of it (`REQ-SW03-92`,
 * `REQ-SW03-93`). It covers the app, shows no name, profile, score or reading of the signal, and leaving it ends the session. The window is kept out of captures while it is on show (`REQ-SW03-36` (b)).
 */
@Composable
fun EegLiveScreen(model: EegLiveModel, playback: EegPlayback? = null, fileTransfer: FileTransfer? = null, onDone: () -> Unit) {
    KeepOffScreenCapture()
    DisposableEffect(model) {
        model.refresh()
        onDispose {
            model.stop()
            model.blank(false)
            playback?.stop()
        }
    }
    val viewing by model.viewing.collectAsState()
    val playing = playback?.playing?.collectAsState()?.value
    Surface(Modifier.fillMaxSize(), color = MaterialTheme.colorScheme.background) {
        when {
            viewing -> Live(model)
            playback != null && playing != null -> Playback(playback)
            else -> Setup(model, playback, fileTransfer, onDone)
        }
    }
}

@Composable
private fun Setup(model: EegLiveModel, playback: EegPlayback?, fileTransfer: FileTransfer?, onDone: () -> Unit) {
    val notice by model.recordingNotice.collectAsState()
    val linked by model.linked.collectAsState()
    val paired by model.paired.collectAsState()
    val step by model.step.collectAsState()
    val problem by model.problem.collectAsState()
    val mains by model.mainsHz.collectAsState()
    var code by remember { mutableStateOf("") }
    val showing by model.showingBand.collectAsState()
    val bench by model.bench.collectAsState()
    val benchDone by model.benchDone.collectAsState()
    val held by model.netHeld.collectAsState()
    var asking by remember { mutableStateOf<EegBench?>(null) }
    val waiting = step != EegLiveModel.Step.IDLE
    asking?.let { run ->
        val (title, body, yes) = when (run) {
            EegBench.ZEROS -> Triple(Res.string.eeg_kit_zeros_title, Res.string.eeg_kit_zeros_body, Res.string.eeg_kit_zeros_confirm)
            EegBench.RETEST -> Triple(Res.string.eeg_kit_retest_title, Res.string.eeg_kit_retest_body, Res.string.eeg_kit_retest_confirm)
        }
        Ask(title, body, yes, onNo = { asking = null }) {
            asking = null
            model.start(run)
        }
    }
    Column(Modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(24.dp), verticalArrangement = Arrangement.spacedBy(12.dp)) {
        Text(stringResource(Res.string.eeg_kit_title), style = MaterialTheme.typography.headlineMedium)
        Text(stringResource(Res.string.eeg_kit_body))
        Text(stringResource(if (linked) Res.string.eeg_kit_linked else Res.string.eeg_kit_not_linked))
        // First and for as long as it holds, whatever else went wrong since.
        if (held) Text(stringResource(Res.string.eeg_kit_stopped_resistor), color = MaterialTheme.colorScheme.error, fontWeight = FontWeight.Bold)
        problem?.takeIf { it != EegProblem.KIT_RESISTOR || !held }?.let { Text(stringResource(it.text), color = MaterialTheme.colorScheme.error) }
        benchDone?.let { Text(stringResource(if (it == EegBench.ZEROS) Res.string.eeg_kit_zeros_saved else Res.string.eeg_kit_retest_passed)) }
        notice?.let { Text(stringResource(it.text), color = MaterialTheme.colorScheme.error) }
        if (waiting) Text(stringResource(if (bench != null) Res.string.eeg_kit_measuring else Res.string.eeg_kit_waiting))
        if (bench != null) OutlinedButton(onClick = { model.stop() }) { Text(stringResource(Res.string.eeg_kit_stop)) }
        if (paired) {
            Text(stringResource(Res.string.eeg_kit_mains), style = MaterialTheme.typography.titleSmall)
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                for (hz in listOf(null, 50, 60)) {
                    FilterChip(selected = mains == hz, onClick = { model.mainsHz.value = hz }, label = { Text(hz?.let { stringResource(Res.string.eeg_kit_hz, it) } ?: stringResource(Res.string.ui_none)) })
                }
            }
            Text(stringResource(Res.string.eeg_kit_band), style = MaterialTheme.typography.titleSmall)
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                FilterChip(selected = showing, onClick = { model.showingBand.value = true }, label = { Text(stringResource(Res.string.eeg_kit_band_showing)) })
                FilterChip(selected = !showing, onClick = { model.showingBand.value = false }, label = { Text(stringResource(Res.string.eeg_kit_band_wide)) })
            }
            if (held) {
                Button(onClick = { asking = EegBench.RETEST }, enabled = linked && !waiting) { Text(stringResource(Res.string.eeg_kit_retest_button)) }
            } else {
                Button(onClick = { model.start() }, enabled = linked && !waiting) { Text(stringResource(Res.string.eeg_kit_start)) }
            }
            OutlinedButton(onClick = { asking = EegBench.ZEROS }, enabled = linked && !waiting) { Text(stringResource(Res.string.eeg_kit_zeros_button)) }
            OutlinedButton(onClick = { model.forgetKit() }) { Text(stringResource(Res.string.eeg_kit_forget)) }
        } else {
            Text(stringResource(Res.string.eeg_kit_pair_help))
            OutlinedTextField(
                value = code, onValueChange = { code = it.take(MOST_TYPED) }, modifier = Modifier.width(360.dp), singleLine = true,
                label = { Text(stringResource(Res.string.eeg_kit_code_label)) },
                keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number),
            )
            Button(onClick = { model.pair(code); code = "" }, enabled = linked && !waiting && code.isNotBlank()) { Text(stringResource(Res.string.eeg_kit_pair)) }
        }
        model.recordings?.let {
            // A run that cannot seal one offers none, and says why rather than leaving the button out in silence.
            if (it.possible) Recordings(it, playback, fileTransfer) else Text(stringResource(Res.string.eeg_rec_not_possible), style = MaterialTheme.typography.bodySmall)
        }
        TextButton(onClick = onDone) { Text(stringResource(Res.string.common_close)) }
    }
}

/** The open person's recordings: play one, export a copy of it, or delete it. It needs no EEG consent, as withdrawing it deletes nothing. */
@Composable
private fun Recordings(recordings: EegRecordings, playback: EegPlayback?, fileTransfer: FileTransfer?) {
    val scope = rememberCoroutineScope()
    val changes by recordings.changes.collectAsState()
    val held by produceState<List<EegRecording>>(emptyList(), recordings, changes) { value = recordings.list() }
    var said by remember { mutableStateOf<StringResource?>(null) }
    var exporting by remember { mutableStateOf<EegRecording?>(null) }
    var deleting by remember { mutableStateOf<EegRecording?>(null) }
    if (held.isEmpty()) return
    Text(stringResource(Res.string.eeg_rec_heading), style = MaterialTheme.typography.titleMedium)
    Text(stringResource(Res.string.eeg_rec_note), style = MaterialTheme.typography.bodySmall)
    said?.let { Text(stringResource(it)) }
    for (r in held) {
        val found = r.found
        Column {
            if (found == null) {
                Text(stringResource(Res.string.eeg_rec_unreadable))
            } else {
                Text("${LocalDate.fromEpochDays(found.day)}, ${clock(found.seconds)}, ${stringResource(if (found.from == EegLabel.LIVE) Res.string.eeg_rec_from_electrodes else found.from.text)}")
                if (!found.complete) Text(stringResource(Res.string.eeg_rec_ended_early), style = MaterialTheme.typography.bodySmall)
            }
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                if (found != null) {
                    if (playback != null) Button(onClick = { playback.play(r) }) { Text(stringResource(Res.string.eeg_rec_play)) }
                    if (fileTransfer != null) OutlinedButton(onClick = { exporting = r }) { Text(stringResource(Res.string.edf_export_button)) }
                }
                OutlinedButton(onClick = { deleting = r }) { Text(stringResource(Res.string.eeg_recordings_delete_confirm_button)) }
            }
        }
    }
    val leaving = exporting
    if (leaving != null && fileTransfer != null) {
        // A plain copy leaves the app only here, and only once the person has been told that it is not protected (REQ-SW03-87 (d)).
        Ask(Res.string.edf_export_title, Res.string.eeg_rec_export_body, Res.string.edf_export_confirm, onNo = { exporting = null }) {
            exporting = null
            scope.launch {
                val file = recordings.export(leaving)
                val saved = file != null && try { fileTransfer.save(leaving.fileName, file) } finally { file.fill(0) }
                said = if (saved) Res.string.edf_exported else Res.string.edf_export_failed
            }
        }
    }
    deleting?.let { r ->
        Ask(Res.string.eeg_rec_delete_title, Res.string.eeg_rec_delete_body, Res.string.eeg_recordings_delete_confirm_button, onNo = { deleting = null }) {
            deleting = null
            scope.launch {
                said = if (recordings.delete(r)) null else Res.string.eeg_recordings_delete_failed
            }
        }
    }
}

@Composable
private fun Ask(title: StringResource, body: StringResource, yes: StringResource, onNo: () -> Unit, onYes: () -> Unit) = AlertDialog(
    onDismissRequest = onNo,
    title = { Text(stringResource(title)) },
    text = { Text(stringResource(body)) },
    confirmButton = { TextButton(onClick = onYes) { Text(stringResource(yes)) } },
    dismissButton = { TextButton(onClick = onNo) { Text(stringResource(Res.string.common_cancel)) } },
)

private fun clock(seconds: Long): String = "${(seconds / 60).toString().padStart(2, '0')}:${(seconds % 60).toString().padStart(2, '0')}"

/** Eight digits and the separators a label may be printed with. The core reads the code; this only bounds the field. */
private const val MOST_TYPED = 16

private val EegProblem.text: StringResource
    get() = when (this) {
        EegProblem.NO_CONSENT -> Res.string.eeg_kit_problem_no_consent
        EegProblem.CONSENT_WITHDRAWN -> Res.string.eeg_kit_problem_consent_withdrawn
        EegProblem.BAD_CODE -> Res.string.eeg_kit_problem_bad_code
        EegProblem.WRONG_CODE -> Res.string.eeg_kit_problem_wrong_code
        EegProblem.WINDOW_CLOSED -> Res.string.eeg_kit_problem_window_closed
        EegProblem.LIMIT_REACHED -> Res.string.eeg_kit_problem_limit_reached
        EegProblem.KIT_REFUSED -> Res.string.eeg_kit_problem_kit_refused
        EegProblem.NOT_PAIRED -> Res.string.eeg_kit_problem_not_paired
        EegProblem.LINK_TOO_SMALL -> Res.string.eeg_kit_problem_link_too_small
        EegProblem.NOT_KEPT -> Res.string.eeg_kit_problem_not_kept
        EegProblem.FAILED -> Res.string.eeg_kit_problem_failed
        EegProblem.KIT_BATTERY -> Res.string.eeg_kit_stopped_battery
        EegProblem.KIT_SELF_CHECK -> Res.string.eeg_kit_stopped_self_check
        EegProblem.KIT_SIGNAL -> Res.string.eeg_kit_stopped_signal
        EegProblem.KIT_CURRENT -> Res.string.eeg_kit_stopped_current
        EegProblem.KIT_RESISTOR -> Res.string.eeg_kit_stopped_resistor
        EegProblem.KIT_ZERO -> Res.string.eeg_kit_stopped_zeros
        EegProblem.KIT_NO_ZEROS -> Res.string.eeg_live_no_zeros
        EegProblem.NET_NOT_PASSED -> Res.string.eeg_kit_retest_not_passed
        EegProblem.KIT_NET_OUT -> Res.string.eeg_kit_stopped_net_out
        EegProblem.RECORDING_NOT_SEALED -> Res.string.eeg_rec_problem_not_sealed
        EegProblem.RECORDING_NOT_SAVED -> Res.string.eeg_rec_problem_not_saved
        EegProblem.RECORDING_LINK_LOST -> Res.string.eeg_rec_problem_link_lost
        EegProblem.RECORDING_SOURCE_CHANGED -> Res.string.eeg_rec_problem_source_changed
        EegProblem.RECORDING_LIMIT -> Res.string.eeg_rec_problem_limit
    }

@OptIn(ExperimentalLayoutApi::class)
@Composable
private fun Live(model: EegLiveModel) {
    val blanked by model.blanked.collectAsState()
    val recording by model.recording.collectAsState()
    val notice by model.recordingNotice.collectAsState()
    val sending by model.sending.collectAsState()
    Watched(blanked, { model.blank(it) }, { model.frame() }, notice) {
        OutlinedButton(onClick = { model.stop() }) { Text(stringResource(Res.string.eeg_kit_stop)) }
        if (recording != null) {
            Button(onClick = { model.stopRecording() }) { Text(stringResource(Res.string.eeg_rec_stop)) }
        } else if (model.recordings?.possible == true) {
            OutlinedButton(onClick = { model.startRecording() }) { Text(stringResource(Res.string.eeg_rec_start)) }
        }
        OutlinedButton(onClick = { model.ask(EegAsk.CHECK_CONTACT) }, enabled = sending != null && sending != EegAsk.CHECK_CONTACT) { Text(stringResource(Res.string.eeg_kit_check_contact)) }
        if (sending == EegAsk.TEST_SIGNAL) {
            OutlinedButton(onClick = { model.ask(EegAsk.ELECTRODES) }) { Text(stringResource(Res.string.eeg_kit_show_electrodes)) }
        } else {
            OutlinedButton(onClick = { model.ask(EegAsk.TEST_SIGNAL) }, enabled = sending == EegAsk.ELECTRODES) { Text(stringResource(Res.string.eeg_kit_show_test_signal)) }
        }
    }
}

/** A recording shown again: the same picture, and never the word LIVE (`REQ-SW03-93`). */
@OptIn(ExperimentalLayoutApi::class)
@Composable
private fun Playback(playback: EegPlayback) {
    val blanked by playback.blanked.collectAsState()
    val paused by playback.paused.collectAsState()
    val failed by playback.failed.collectAsState()
    if (failed) {
        Column(Modifier.fillMaxSize().padding(24.dp), verticalArrangement = Arrangement.spacedBy(12.dp)) {
            Text(stringResource(Res.string.eeg_rec_unreadable))
            OutlinedButton(onClick = { playback.stop() }) { Text(stringResource(Res.string.common_close)) }
        }
        return
    }
    Watched(blanked, { playback.blanked.value = it }, { playback.frame() }, null) {
        OutlinedButton(onClick = { playback.stop() }) { Text(stringResource(Res.string.eeg_kit_stop)) }
        OutlinedButton(onClick = { playback.paused.value = !paused }) { Text(stringResource(if (paused) Res.string.eeg_rec_resume else Res.string.eeg_rec_pause)) }
    }
}

/** The picture, asked for again on a clock and not on the messages, because its label has to change when none come; and what is under it. */
@OptIn(ExperimentalLayoutApi::class)
@Composable
private fun Watched(blanked: Boolean, blank: (Boolean) -> Unit, next: () -> EegFrame, notice: EegProblem?, buttons: @Composable FlowRowScope.() -> Unit) {
    var microvolts by remember { mutableIntStateOf(DEFAULT_MICROVOLTS) }
    var frame by remember { mutableStateOf(next()) }
    LaunchedEffect(blanked) {
        while (true) {
            frame = next()
            delay(FRAME_MS)
        }
    }
    val hidden by rememberUpdatedState(blanked)
    val focus = remember { FocusRequester() }
    LaunchedEffect(Unit) { focus.requestFocus() }
    Column(
        Modifier.fillMaxSize()
            .onKeyEvent { e -> (e.key == Key.B && e.type == KeyEventType.KeyDown).also { if (it) blank(!hidden) } }
            .focusRequester(focus).focusable(),
    ) {
        EegPicture(frame, microvolts, Modifier.weight(1f))
        notice?.let { Text(stringResource(it.text), Modifier.padding(horizontal = 12.dp), color = MaterialTheme.colorScheme.error) }
        FlowRow(Modifier.fillMaxWidth().padding(horizontal = 12.dp, vertical = 4.dp), horizontalArrangement = Arrangement.spacedBy(8.dp), verticalArrangement = Arrangement.Center) {
            Button(onClick = { blank(!blanked) }) { Text(stringResource(if (blanked) Res.string.eeg_live_unblank else Res.string.eeg_live_blank)) }
            buttons()
            Text(stringResource(Res.string.eeg_live_scale), Modifier.align(Alignment.CenterVertically), style = MaterialTheme.typography.bodySmall)
            for (uv in SCALES) {
                FilterChip(selected = microvolts == uv, onClick = { microvolts = uv }, label = { Text(stringResource(Res.string.eeg_live_microvolts, uv)) })
            }
            Text(stringResource(Res.string.eeg_live_cut), Modifier.align(Alignment.CenterVertically), color = OTHER_BAND, style = MaterialTheme.typography.bodySmall)
        }
    }
}

/** UC-484: thirty frames a second, and the heights the scale mark can stand for. */
private const val FRAME_MS = 33L
private val SCALES = listOf(20, 50, 100, 200)
private const val DEFAULT_MICROVOLTS = 100

/** Behind the traces, whatever the app's theme: the colours below are chosen against it. */
private val PAPER = Color(0xFFFFFFFF)
private val INK = Color(0xFF12324A)
private val UNSETTLED = Color(0xFF9DB2C1)
private val GAP = Color(0xFFE4E7EB)
private val FAINT = Color(0xFF52606D)
/** Where a trace is cut at the edge of its strip. */
private val CUT = Color(0xFFE8590C)
private val LIVE_BAND = Color(0xFF14632F)
private val OTHER_BAND = Color(0xFF8A3B00)
private val RECORDING_BAND = Color(0xFFB3141D)

private val EegLabel.text: StringResource
    get() = when (this) {
        EegLabel.LIVE -> Res.string.eeg_live_live
        EegLabel.SIMULATED -> Res.string.eeg_live_simulated
        EegLabel.TEST_SIGNAL -> Res.string.eeg_live_test_signal
        EegLabel.CONTACT_CHECK -> Res.string.eeg_live_contact_check
        EegLabel.RECORDED -> Res.string.eeg_live_recorded
        EegLabel.NO_SIGNAL -> Res.string.eeg_live_no_signal
    }

private val EegContact.text: StringResource
    get() = when (this) {
        EegContact.GOOD_ENOUGH -> Res.string.eeg_live_contact_good_enough
        EegContact.USABLE -> Res.string.eeg_live_contact_usable
        EegContact.POOR -> Res.string.eeg_live_contact_poor
        EegContact.OFF -> Res.string.eeg_live_contact_off
        EegContact.CHECKING -> Res.string.eeg_live_contact_checking
        EegContact.NOT_CHECKED -> Res.string.eeg_live_contact_not_checked
    }

@Composable
private fun Band(label: EegLabel) {
    Text(
        stringResource(label.text),
        Modifier.fillMaxWidth().background(if (label == EegLabel.LIVE) LIVE_BAND else OTHER_BAND).padding(vertical = 6.dp).testTag(EEG_LIVE_BAND_TAG),
        color = Color.White, textAlign = TextAlign.Center, fontWeight = FontWeight.Bold, style = MaterialTheme.typography.titleMedium,
    )
}

@Composable
private fun Said(text: String) = Text(text, Modifier.padding(horizontal = 12.dp, vertical = 2.dp), color = OTHER_BAND, fontWeight = FontWeight.Bold, style = MaterialTheme.typography.bodyMedium)

/** An electrode with no trace of its own, once its contact is known or being found. */
@Composable
private fun Place(name: StringResource, contact: EegContact, kohm: Int?) {
    if (contact == EegContact.NOT_CHECKED) return
    val word = stringResource(contact.text)
    val said = stringResource(Res.string.eeg_live_place_contact, stringResource(name), kohm?.let { "$word, ${stringResource(Res.string.eeg_live_contact_kohm, it)}" } ?: word)
    Text(said, color = if (contact == EegContact.POOR || contact == EegContact.OFF) OTHER_BAND else FAINT, style = MaterialTheme.typography.bodyMedium)
}

/**
 * One frame. It takes an [EegFrame] and nothing else of the signal, so there is no way to draw a trace without the band that says what
 * it is. [microvolts] is what the scale mark stands for.
 */
@OptIn(ExperimentalLayoutApi::class)
@Composable
internal fun EegPicture(frame: EegFrame, microvolts: Int, modifier: Modifier = Modifier) {
    Column(modifier.fillMaxSize().background(PAPER)) {
        Band(frame.label)
        frame.origin?.let { Band(it) }
        if (!frame.arriving && frame.label != EegLabel.NO_SIGNAL) Band(EegLabel.NO_SIGNAL)
        // In the frame and not beside it, so nothing is recorded without its mark, the signal hidden or not.
        frame.recording?.let {
            Text(
                stringResource(Res.string.eeg_rec_mark, clock(it)),
                Modifier.fillMaxWidth().background(RECORDING_BAND).padding(vertical = 3.dp).testTag(EEG_RECORDING_MARK_TAG),
                color = Color.White, textAlign = TextAlign.Center, fontWeight = FontWeight.Bold,
            )
        }
        val trace = frame.trace
        if (frame.batteryLow) Said(stringResource(Res.string.eeg_live_battery_low))
        if (frame.noZeros) Said(stringResource(Res.string.eeg_live_no_zeros))
        if (frame.blanked || trace == null) {
            Box(Modifier.weight(1f).fillMaxWidth(), contentAlignment = Alignment.Center) {
                Text(stringResource(if (frame.blanked) Res.string.eeg_live_blanked else Res.string.eeg_kit_waiting), color = FAINT)
            }
            return@Column
        }
        FlowRow(Modifier.fillMaxWidth().padding(horizontal = 12.dp, vertical = 6.dp), horizontalArrangement = Arrangement.spacedBy(24.dp)) {
            Text(stringResource(Res.string.eeg_live_time, clock(frame.seconds)), color = FAINT, style = MaterialTheme.typography.bodyMedium)
            Text(stringResource(Res.string.eeg_live_lost, frame.lost.toString()), color = FAINT, style = MaterialTheme.typography.bodyMedium)
            Text(stringResource(Res.string.eeg_live_reference, frame.reference), color = FAINT, style = MaterialTheme.typography.bodyMedium)
            // Before the channels: a poor reference spoils every one of them.
            Place(Res.string.eeg_live_reference_electrode, frame.referenceContact, frame.referenceKohm)
            Place(Res.string.eeg_live_bias_electrode, frame.biasContact, frame.biasKohm)
            frame.filters?.let { f ->
                val top = f.topHz?.let(::hertz)
                val band = if (top != null) stringResource(Res.string.eeg_live_band, hertz(f.driftHz), top) else stringResource(Res.string.eeg_live_band_wide, hertz(f.driftHz))
                Text(
                    f.mainsHz?.let { stringResource(Res.string.eeg_live_filter, band, it) } ?: stringResource(Res.string.eeg_live_filter_no_hum, band),
                    color = FAINT, style = MaterialTheme.typography.bodyMedium,
                )
            }
            // What the short word beside a trace means, once.
            if (EegContact.GOOD_ENOUGH in frame.contacts + frame.referenceContact + frame.biasContact) {
                Text(frame.goodEnoughKohm?.let { stringResource(Res.string.eeg_live_enough, it) } ?: stringResource(Res.string.eeg_live_enough_no_limit), color = FAINT, style = MaterialTheme.typography.bodyMedium)
            }
        }
        Row(Modifier.weight(1f).fillMaxWidth().padding(start = 12.dp, end = 12.dp, bottom = 6.dp)) {
            // Kept level with the strips beside it: the same margin under both.
            val under = with(LocalDensity.current) { rememberTextMeasurer().measure(stringResource(Res.string.eeg_live_second), MaterialTheme.typography.labelSmall).size.height.toDp() } + 8.dp
            Column(Modifier.width(168.dp).fillMaxHeight().padding(bottom = under)) {
                frame.channels.forEachIndexed { i, name ->
                    Row(Modifier.weight(1f), horizontalArrangement = Arrangement.spacedBy(6.dp), verticalAlignment = Alignment.CenterVertically) {
                        Text(name, Modifier.width(32.dp), color = INK, fontWeight = FontWeight.Bold, style = MaterialTheme.typography.bodyMedium)
                        val contact = frame.contacts[i]
                        val bad = contact == EegContact.OFF || contact == EegContact.POOR
                        Text(stringResource(contact.text), color = if (bad) OTHER_BAND else FAINT, style = MaterialTheme.typography.labelMedium)
                        // What the contact may be at worst, so the number never says more than the word.
                        frame.kohms.getOrNull(i)?.let { Text(stringResource(Res.string.eeg_live_contact_kohm, it), color = FAINT, style = MaterialTheme.typography.labelSmall) }
                    }
                }
            }
            val measurer = rememberTextMeasurer()
            val style = MaterialTheme.typography.labelSmall.copy(color = FAINT)
            val height = measurer.measure(stringResource(Res.string.eeg_live_microvolts, microvolts), style)
            val second = measurer.measure(stringResource(Res.string.eeg_live_second), style)
            Canvas(Modifier.weight(1f).fillMaxHeight().testTag(EEG_LIVE_PICTURE_TAG)) {
                // The mark has a margin of its own, so it never covers a trace.
                val right = height.size.width + 12.dp.toPx()
                val bottom = second.size.height + 8.dp.toPx()
                val tall = (size.height - bottom) / trace.channels / LANE_MARKS
                val wide = (size.width - right) / EegTrace.SECONDS
                inset(0f, 0f, right, bottom) { traces(frame, trace, microvolts) }
                val corner = Offset(size.width - right + 4.dp.toPx(), size.height - bottom + 4.dp.toPx())
                drawLine(FAINT, corner.copy(x = corner.x - wide), corner, 2.dp.toPx())
                drawLine(FAINT, corner, corner.copy(y = corner.y - tall), 2.dp.toPx())
                drawText(height, topLeft = Offset(corner.x + 4.dp.toPx(), corner.y - (tall + height.size.height) / 2))
                drawText(second, topLeft = Offset(corner.x - (wide + second.size.width) / 2, corner.y + 2.dp.toPx()))
            }
        }
    }
}

/** A frequency without a needless ".0". */
private fun hertz(hz: Double) = hz.toString().removeSuffix(".0")

/** UC-484: a channel's own strip is this many scale marks high. A larger swing is cut at the strip's edge, and marked there. */
private const val LANE_MARKS = 1.5f

private fun DrawScope.laneHeight(trace: EegTrace) = size.height / trace.channels

/** The nine traces. Every sample is drawn: a column of the screen that holds several has their lowest and highest. */
private fun DrawScope.traces(frame: EegFrame, trace: EegTrace, microvolts: Int) {
    val from = frame.edge - EegTrace.SECONDS * trace.rate
    val x = size.width / (EegTrace.SECONDS * trace.rate)
    val lane = laneHeight(trace)
    val y = lane / LANE_MARKS / microvolts
    // Where samples never came: marked across every channel, so a gap is not taken for a flat signal.
    var gapFrom = -1L
    for (n in from..frame.edge) {
        val gap = n < frame.edge && trace.isGap(n)
        if (gap && gapFrom < 0) gapFrom = n
        if (!gap && gapFrom >= 0) {
            drawRect(GAP, Offset((gapFrom - from) * x, 0f), Size(((n - gapFrom) * x).coerceAtLeast(1f), size.height))
            gapFrom = -1
        }
    }
    val step = (1 / x).toInt().coerceAtLeast(1)
    for (c in 0 until trace.channels) {
        val middle = lane * (c + 0.5f)
        val drawn = Path()
        val unsettled = Path()
        // Each trace is cut at its own strip, the top one like the rest, and the cut is marked, so a tall peak is not read as a flat one.
        val cut = Path()
        val (top, foot) = middle - lane / 2 to middle + lane / 2
        var last: Offset? = null
        var n = from - from.mod(step)
        while (n < frame.edge) {
            var low = Float.NaN
            var high = Float.NaN
            var broken = false
            for (k in n until minOf(n + step, frame.edge)) {
                val v = trace.at(c, k)
                if (v.isNaN()) broken = true
                else { low = if (low.isNaN()) v else minOf(low, v); high = if (high.isNaN()) v else maxOf(high, v) }
            }
            if (!low.isNaN()) {
                val into = if (trace.isSettling(minOf(n + step, trace.end) - 1)) unsettled else drawn
                val at = Offset((n - from) * x, middle - high * y)
                // Up is positive. No line is drawn from one side of a missing sample to the other.
                last?.takeIf { !broken }?.let { into.moveTo(it.x, it.y); into.lineTo(at.x, at.y) } ?: into.moveTo(at.x, at.y)
                val down = Offset(at.x, middle - low * y)
                into.lineTo(down.x, down.y + if (low == high) 0.1f else 0f)
                val wide = maxOf(step * x, 2.dp.toPx())
                if (at.y < top) { cut.moveTo(at.x - wide / 2, top + 1.5.dp.toPx()); cut.lineTo(at.x + wide / 2, top + 1.5.dp.toPx()) }
                if (down.y > foot) { cut.moveTo(at.x - wide / 2, foot - 1.5.dp.toPx()); cut.lineTo(at.x + wide / 2, foot - 1.5.dp.toPx()) }
                last = down
            }
            if (broken) last = null
            n += step
        }
        clipRect(0f, top, size.width, foot) {
            drawPath(unsettled, UNSETTLED, style = Stroke(1.2.dp.toPx()))
            drawPath(drawn, INK, style = Stroke(1.2.dp.toPx()))
            drawPath(cut, CUT, style = Stroke(3.dp.toPx()))
        }
    }
}
