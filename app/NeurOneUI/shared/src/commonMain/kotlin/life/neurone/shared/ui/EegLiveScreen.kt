package life.neurone.shared.ui

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.focusable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.foundation.verticalScroll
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
import androidx.compose.runtime.remember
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
import life.neurone.shared.KeepOffScreenCapture
import life.neurone.shared.eeg.EegContact
import life.neurone.shared.eeg.EegFrame
import life.neurone.shared.eeg.EegLabel
import life.neurone.shared.eeg.EegLiveModel
import life.neurone.shared.eeg.EegProblem
import life.neurone.shared.eeg.EegTrace
import life.neurone.shared.resources.*
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource

const val EEG_LIVE_BAND_TAG = "eeg_live_band"
const val EEG_LIVE_PICTURE_TAG = "eeg_live_picture"

/**
 * The EEG kit: pairing, then the live picture (`REQ-SW03-88` to `REQ-SW03-90`). It covers the app, shows no name, profile, score or
 * reading of the signal, and leaving it ends the session. The window is kept out of captures while it is on show (`REQ-SW03-36` (b)).
 */
@Composable
fun EegLiveScreen(model: EegLiveModel, onDone: () -> Unit) {
    KeepOffScreenCapture()
    DisposableEffect(model) {
        model.refresh()
        onDispose {
            model.stop()
            model.blank(false)
        }
    }
    val viewing by model.viewing.collectAsState()
    Surface(Modifier.fillMaxSize(), color = MaterialTheme.colorScheme.background) { if (viewing) Live(model) else Setup(model, onDone) }
}

@Composable
private fun Setup(model: EegLiveModel, onDone: () -> Unit) {
    val linked by model.linked.collectAsState()
    val paired by model.paired.collectAsState()
    val step by model.step.collectAsState()
    val problem by model.problem.collectAsState()
    val mains by model.mainsHz.collectAsState()
    var code by remember { mutableStateOf("") }
    val waiting = step != EegLiveModel.Step.IDLE
    Column(Modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(24.dp), verticalArrangement = Arrangement.spacedBy(12.dp)) {
        Text(stringResource(Res.string.eeg_kit_title), style = MaterialTheme.typography.headlineMedium)
        Text(stringResource(Res.string.eeg_kit_body))
        Text(stringResource(if (linked) Res.string.eeg_kit_linked else Res.string.eeg_kit_not_linked))
        problem?.let { Text(stringResource(it.text), color = MaterialTheme.colorScheme.error) }
        if (waiting) Text(stringResource(Res.string.eeg_kit_waiting))
        if (paired) {
            Text(stringResource(Res.string.eeg_kit_mains), style = MaterialTheme.typography.titleSmall)
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                for (hz in listOf(null, 50, 60)) {
                    FilterChip(selected = mains == hz, onClick = { model.mainsHz.value = hz }, label = { Text(hz?.let { stringResource(Res.string.eeg_kit_hz, it) } ?: stringResource(Res.string.ui_none)) })
                }
            }
            Button(onClick = { model.start() }, enabled = linked && !waiting) { Text(stringResource(Res.string.eeg_kit_start)) }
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
        TextButton(onClick = onDone) { Text(stringResource(Res.string.common_close)) }
    }
}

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
    }

@OptIn(ExperimentalLayoutApi::class)
@Composable
private fun Live(model: EegLiveModel) {
    val blanked by model.blanked.collectAsState()
    var microvolts by remember { mutableIntStateOf(DEFAULT_MICROVOLTS) }
    // A clock and not the messages: the label has to change when none come.
    var frame by remember { mutableStateOf(model.frame()) }
    LaunchedEffect(model, blanked) {
        while (true) {
            frame = model.frame()
            delay(FRAME_MS)
        }
    }
    val focus = remember { FocusRequester() }
    LaunchedEffect(Unit) { focus.requestFocus() }
    Column(
        Modifier.fillMaxSize()
            .onKeyEvent { e -> (e.key == Key.B && e.type == KeyEventType.KeyDown).also { if (it) model.blank(!model.blanked.value) } }
            .focusRequester(focus).focusable(),
    ) {
        EegPicture(frame, microvolts, Modifier.weight(1f))
        FlowRow(Modifier.fillMaxWidth().padding(horizontal = 12.dp, vertical = 4.dp), horizontalArrangement = Arrangement.spacedBy(8.dp), verticalArrangement = Arrangement.Center) {
            Button(onClick = { model.blank(!blanked) }) { Text(stringResource(if (blanked) Res.string.eeg_live_unblank else Res.string.eeg_live_blank)) }
            OutlinedButton(onClick = { model.stop() }) { Text(stringResource(Res.string.eeg_kit_stop)) }
            Text(stringResource(Res.string.eeg_live_scale), Modifier.align(Alignment.CenterVertically), style = MaterialTheme.typography.bodySmall)
            for (uv in SCALES) {
                FilterChip(selected = microvolts == uv, onClick = { microvolts = uv }, label = { Text(stringResource(Res.string.eeg_live_microvolts, uv)) })
            }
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
private val LIVE_BAND = Color(0xFF14632F)
private val OTHER_BAND = Color(0xFF8A3B00)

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
        EegContact.GOOD -> Res.string.eeg_live_contact_good
        EegContact.POOR -> Res.string.eeg_live_contact_poor
        EegContact.OFF -> Res.string.eeg_live_contact_off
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

/**
 * One frame. It takes an [EegFrame] and nothing else of the signal, so there is no way to draw a trace without the band that says what
 * it is. [microvolts] is what the scale mark stands for.
 */
@Composable
internal fun EegPicture(frame: EegFrame, microvolts: Int, modifier: Modifier = Modifier) {
    Column(modifier.fillMaxSize().background(PAPER)) {
        Band(frame.label)
        if (!frame.arriving && frame.label != EegLabel.NO_SIGNAL) Band(EegLabel.NO_SIGNAL)
        val trace = frame.trace
        if (frame.blanked || trace == null) {
            Box(Modifier.weight(1f).fillMaxWidth(), contentAlignment = Alignment.Center) {
                Text(stringResource(if (frame.blanked) Res.string.eeg_live_blanked else Res.string.eeg_kit_waiting), color = FAINT)
            }
            return@Column
        }
        Row(Modifier.fillMaxWidth().padding(horizontal = 12.dp, vertical = 6.dp), horizontalArrangement = Arrangement.spacedBy(24.dp)) {
            val clock = "${(frame.seconds / 60).toString().padStart(2, '0')}:${(frame.seconds % 60).toString().padStart(2, '0')}"
            Text(stringResource(Res.string.eeg_live_time, clock), color = FAINT, style = MaterialTheme.typography.bodyMedium)
            Text(stringResource(Res.string.eeg_live_lost, frame.lost.toString()), color = FAINT, style = MaterialTheme.typography.bodyMedium)
            Text(stringResource(Res.string.eeg_live_reference, frame.reference), color = FAINT, style = MaterialTheme.typography.bodyMedium)
        }
        Row(Modifier.weight(1f).fillMaxWidth().padding(start = 12.dp, end = 12.dp, bottom = 6.dp)) {
            // Kept level with the strips beside it: the same margin under both.
            val under = with(LocalDensity.current) { rememberTextMeasurer().measure(stringResource(Res.string.eeg_live_second), MaterialTheme.typography.labelSmall).size.height.toDp() } + 8.dp
            Column(Modifier.width(132.dp).fillMaxHeight().padding(bottom = under)) {
                frame.channels.forEachIndexed { i, name ->
                    Column(Modifier.weight(1f), verticalArrangement = Arrangement.Center) {
                        Text(name, color = INK, fontWeight = FontWeight.Bold, style = MaterialTheme.typography.bodyMedium)
                        val contact = frame.contacts[i]
                        val bad = contact == EegContact.OFF || contact == EegContact.POOR
                        Text(stringResource(contact.text), color = if (bad) OTHER_BAND else FAINT, style = MaterialTheme.typography.labelSmall)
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
                inset(0f, 0f, right, bottom) { clipRect { traces(frame, trace, microvolts) } }
                val corner = Offset(size.width - right + 4.dp.toPx(), size.height - bottom + 4.dp.toPx())
                drawLine(FAINT, corner.copy(x = corner.x - wide), corner, 2.dp.toPx())
                drawLine(FAINT, corner, corner.copy(y = corner.y - tall), 2.dp.toPx())
                drawText(height, topLeft = Offset(corner.x + 4.dp.toPx(), corner.y - (tall + height.size.height) / 2))
                drawText(second, topLeft = Offset(corner.x - (wide + second.size.width) / 2, corner.y + 2.dp.toPx()))
            }
        }
    }
}

/** UC-484: a channel's own strip is this many scale marks high. A larger swing runs into the next strip, as on paper. */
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
                last = down
            }
            if (broken) last = null
            n += step
        }
        drawPath(unsettled, UNSETTLED, style = Stroke(1.2.dp.toPx()))
        drawPath(drawn, INK, style = Stroke(1.2.dp.toPx()))
    }
}
