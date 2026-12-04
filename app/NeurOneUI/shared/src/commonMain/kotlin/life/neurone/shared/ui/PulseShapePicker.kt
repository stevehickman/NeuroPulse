package life.neurone.shared.ui

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.DropdownMenu
import androidx.compose.material3.DropdownMenuItem
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.unit.dp
import life.neurone.core.protocol.NPProtocolLibrary
import life.neurone.core.protocol.NPPulseShapeDefinition
import life.neurone.core.protocol.NPPulseShapes
import life.neurone.shared.resources.*
import org.jetbrains.compose.resources.stringResource

// =============================================================================
// The pulse shape picker and editor (NP-NPPS-REF-001 §7b, OI-AUDIOHW-19, REQ-NPPS-36 (f), REQ-NPPS-38).
//
// An isochronic tone has no default shape: until one is chosen the field holds an unread value, which blocks Save, and the
// error says why. Choosing pins the shape's hash with the name, so editing a shape later never changes what the protocol
// plays. A shape is made here with a waveform preview drawn from the core's own samples (the same synthesis the hub
// mirrors), so the picture is never a second implementation.
// =============================================================================

/** The library the pickers draw their shapes from and save new ones to; null where a picker is shown without one. */
internal val LocalShapeLibrary = androidx.compose.runtime.compositionLocalOf<NPProtocolLibrary?> { null }

/** A chosen shape's name and the hash it had when chosen. */
@Composable
internal fun PulseShapePicker(selected: String?, rateHz: Double, onPick: (name: String, hash: String) -> Unit) {
    val library = LocalShapeLibrary.current ?: return
    var open by remember { mutableStateOf(false) }
    var editing by remember { mutableStateOf(false) }
    ReportUnread(selected == null)
    Column(Modifier.fillMaxWidth().padding(vertical = 3.dp)) {
        Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween) {
            Text(stringResource(Res.string.shape_picker_label), Modifier.padding(top = 10.dp))
            Box {
                OutlinedButton(onClick = { open = true }) { Text(selected ?: stringResource(Res.string.shape_picker_choose)) }
                DropdownMenu(expanded = open, onDismissRequest = { open = false }) {
                    for (s in library.pickableShapes) {
                        DropdownMenuItem(text = { Text(s.name) }, onClick = {
                            open = false
                            runCatching { NPPulseShapes.hash(s) }.onSuccess { onPick(s.name, it) }
                        })
                    }
                    DropdownMenuItem(text = { Text(stringResource(Res.string.shape_new)) }, onClick = { open = false; editing = true })
                }
            }
        }
        if (selected == null) {
            Text(stringResource(Res.string.validate_msg_audio_entrainment_shape_required), color = MaterialTheme.colorScheme.error, style = MaterialTheme.typography.bodySmall)
        } else {
            library.pulseShapes.firstOrNull { it.name == selected }?.let { WaveformPreview(it, rateHz) }
        }
    }
    if (editing) ShapeEditorDialog(library, rateHz, onDismiss = { editing = false }, onSaved = { s ->
        editing = false
        runCatching { NPPulseShapes.hash(s) }.onSuccess { onPick(s.name, it) }
    })
}

/** One period of the shape's envelope at [rateHz], from the core's samples. */
@Composable
internal fun WaveformPreview(shape: NPPulseShapeDefinition, rateHz: Double, modifier: Modifier = Modifier) {
    val samples = remember(shape, rateHz) { runCatching { NPPulseShapes.preview(shape, rateHz, PREVIEW_POINTS) }.getOrNull() }
    Text(stringResource(Res.string.shape_preview_label, fmtHz(rateHz)), style = MaterialTheme.typography.bodySmall)
    val line = MaterialTheme.colorScheme.primary
    Canvas(modifier.fillMaxWidth().height(64.dp)) {
        val s = samples ?: return@Canvas
        val path = Path()
        s.forEachIndexed { i, v ->
            val x = size.width * i / (s.size - 1)
            val y = size.height * (1f - v.toFloat())
            if (i == 0) path.moveTo(x, y) else path.lineTo(x, y)
        }
        drawPath(path, line, style = Stroke(width = 2.dp.toPx()))
        drawLine(line.copy(alpha = 0.3f), Offset(0f, size.height), Offset(size.width, size.height))
    }
}

private const val PREVIEW_POINTS = 128

private fun fmtHz(v: Double): String = if (v == v.toLong().toDouble()) v.toLong().toString() else v.toString()

private fun trimmed(v: Double): String = if (v == v.toLong().toDouble()) v.toLong().toString() else v.toString()

private enum class RampUnit { MS, PERCENT }

/** Make a new shape: the figures, a preview that follows them, and a save that refuses a name already taken or figures the core cannot render. */
@Composable
internal fun ShapeEditorDialog(
    library: NPProtocolLibrary,
    rateHz: Double,
    onDismiss: () -> Unit,
    onSaved: (NPPulseShapeDefinition) -> Unit,
    /** The shape being edited, or null for a new one. An edit is saved as a new shape and the original stays as it was. */
    editing: NPPulseShapeDefinition? = null,
) {
    var name by remember { mutableStateOf("") }
    var duty by remember { mutableStateOf(editing?.dutyPercent?.let(::trimmed) ?: "100") }
    var ramp by remember { mutableStateOf(editing?.let { (it.rampMs ?: it.rampPercent)?.let(::trimmed) } ?: "50") }
    var unit by remember { mutableStateOf(if (editing?.rampMs != null) RampUnit.MS else RampUnit.PERCENT) }
    var curve by remember { mutableStateOf(editing?.curve ?: NPPulseShapeDefinition.CURVE_RAISED_COSINE) }
    var message by remember { mutableStateOf<String?>(null) }
    val taken = stringResource(Res.string.shape_name_taken, name.trim())
    val refused = stringResource(Res.string.shapes_edit_refused)
    val draft = typedDouble(duty)?.let { d ->
        typedDouble(ramp)?.let { r ->
            NPPulseShapeDefinition(
                name = name.trim(), dutyPercent = d, curve = curve,
                rampMs = r.takeIf { unit == RampUnit.MS }, rampPercent = r.takeIf { unit == RampUnit.PERCENT },
            )
        }
    }
    val renderResult = draft?.let { d -> runCatching { NPPulseShapes.hash(d) }.map { d } }
    val rendered = renderResult?.getOrNull()
    val renderError = renderResult?.exceptionOrNull()?.message
    AlertDialog(
        onDismissRequest = onDismiss,
        title = { Text(stringResource(if (editing == null) Res.string.shape_new else Res.string.shapes_edit_title)) },
        text = {
            Column {
                if (editing != null) Text(stringResource(Res.string.shapes_edit_note), style = MaterialTheme.typography.bodySmall)
                OutlinedTextField(name, { name = it; message = null }, label = { Text(stringResource(Res.string.shape_editor_name)) }, modifier = Modifier.fillMaxWidth())
                ShapeNumber(stringResource(Res.string.shape_editor_duty), duty) { duty = numberText(duty, it); message = null }
                ShapeNumber(stringResource(if (unit == RampUnit.MS) Res.string.shape_editor_ramp_ms else Res.string.shape_editor_ramp_percent), ramp) { ramp = numberText(ramp, it); message = null }
                Row {
                    TextButton({ unit = if (unit == RampUnit.MS) RampUnit.PERCENT else RampUnit.MS }) { Text(stringResource(Res.string.shape_editor_ramp_unit)) }
                    TextButton({ curve = if (curve == NPPulseShapeDefinition.CURVE_LINEAR) NPPulseShapeDefinition.CURVE_RAISED_COSINE else NPPulseShapeDefinition.CURVE_LINEAR }) {
                        Text(stringResource(if (curve == NPPulseShapeDefinition.CURVE_LINEAR) Res.string.shape_curve_linear else Res.string.shape_curve_raised_cosine))
                    }
                }
                rendered?.let { WaveformPreview(it, rateHz) }
                (message ?: renderError)?.let { Text(it, color = MaterialTheme.colorScheme.error, style = MaterialTheme.typography.bodySmall) }
            }
        },
        confirmButton = {
            TextButton(enabled = rendered != null && name.isNotBlank(), onClick = {
                val s = rendered ?: return@TextButton
                if (editing != null) {
                    // The core clones: the original is untouched and the clone has a name no other shape has, and no signature.
                    when (val result = library.editPulseShape(editing.name, s.copy(author = editing.author, description = editing.description, source = editing.source), s.name.trim())) {
                        is NPProtocolLibrary.ShapeEditResult.Cloned -> onSaved(result.shape)
                        else -> message = refused
                    }
                } else when (library.addUserPulseShape(s)) {
                    NPProtocolLibrary.ShapeResult.Saved -> onSaved(s.copy(name = s.name.trim()))
                    NPProtocolLibrary.ShapeResult.NameTaken -> message = taken
                    else -> Unit
                }
            }) { Text(stringResource(Res.string.shape_editor_save)) }
        },
        dismissButton = { TextButton(onDismiss) { Text(stringResource(Res.string.shape_editor_cancel)) } },
    )
}

@Composable
private fun ShapeNumber(label: String, value: String, onChange: (String) -> Unit) {
    OutlinedTextField(
        value, onChange, label = { Text(label) }, isError = typedDouble(value) == null,
        keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Decimal), modifier = Modifier.fillMaxWidth().padding(vertical = 3.dp),
    )
}
