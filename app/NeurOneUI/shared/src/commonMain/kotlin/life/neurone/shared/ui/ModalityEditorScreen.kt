package life.neurone.shared.ui

import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.DropdownMenu
import androidx.compose.material3.DropdownMenuItem
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.compositionLocalOf
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateMapOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.runtime.snapshots.SnapshotStateMap
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.focus.onFocusChanged
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.unit.dp
import life.neurone.core.protocol.NPAudioEntrainmentParams
import life.neurone.core.protocol.NPBESTacsParams
import life.neurone.core.protocol.NPEEGNeurofeedbackParams
import life.neurone.core.protocol.NPHardwareLimits
import life.neurone.core.protocol.NPPBMTarget
import life.neurone.core.protocol.NPModalityParams
import life.neurone.core.protocol.NPModalityType
import life.neurone.core.protocol.NPPBMIntranasalParams
import life.neurone.core.protocol.NPPBMTranscranialParams
import life.neurone.core.protocol.NPProtocolDefinition
import life.neurone.core.protocol.NPProtocolEntry
import life.neurone.core.protocol.SaveResult
import life.neurone.core.protocol.NPProtocolLibrary
import life.neurone.core.protocol.NPProtocolModality
import life.neurone.core.protocol.NPTDCSParams
import life.neurone.core.protocol.NPVNSHRVParams
import life.neurone.core.protocol.NPVisualStimParams
import life.neurone.core.protocol.NPZoneRegistry
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource
import life.neurone.shared.resources.Res
import life.neurone.shared.resources.*

// Port of ModalityEditorView from the retired SwiftUI app — the deep per-modality parameter editor. Each enabled
// modality is an expandable card with an enable toggle and typed controls; T1 modalities have
// full widget editing here (T2/accessory show a note to edit via the script editor). Add a
// modality from the picker, tune params, Save writes the updated protocol to the library.

/**
 * The number fields of the open editor that hold text that is not a number (blank, or a lone point). Each field reports
 * itself here and Save is disabled while any does. A field that is not in the editor reports nowhere (null).
 */
private val LocalUnreadFields = compositionLocalOf<SnapshotStateMap<Any, Unit>?> { null }

/** What a number field holds: the number, or null when the text is not one (blank, a lone point) or is not finite. */
internal fun typedDouble(text: String): Double? = text.toDoubleOrNull()?.takeIf { it.isFinite() }

/**
 * Whether a typed rate that must be above 0 is at or below it. An isochronic rate of 0 is refused by the validator and the
 * compiler (`OI-NPPS-AUDIO-01`), so the field says so as soon as focus leaves it. Text that is not a number is the unread
 * case, not this one.
 */
internal fun notAboveZero(text: String): Boolean = typedDouble(text)?.let { it <= 0.0 } == true

/** What a whole-number field holds: the number, or null when the text is not one (blank) or is too large for an Int. */
internal fun typedInt(text: String): Int? = text.toIntOrNull()

/**
 * The text a decimal field takes after an edit. Characters that are not digits or a point are dropped, and an edit that
 * could not be the start of a number (a second point, or digits too many to be finite) is refused, leaving [previous].
 * Blank and a lone point are kept: a person passes through them while typing, and the field marks them unread, so what
 * the field shows is never different from what is stored without the field saying so (`NP-SW-001` SWR-UI-01 (f)).
 */
internal fun numberText(previous: String, edited: String): String {
    val kept = edited.filter { it.isDigit() || it == '.' }
    if (kept.count { it == '.' } > 1) return previous
    if (kept.isNotEmpty() && kept != "." && typedDouble(kept) == null) return previous
    return kept
}

/** As [numberText] for a whole-number field: digits only, and an edit too large for an Int is refused. */
internal fun wholeNumberText(previous: String, edited: String): String {
    val kept = edited.filter { it.isDigit() }
    if (kept.isNotEmpty() && kept.toIntOrNull() == null) return previous
    return kept
}

@Composable
fun ModalityEditorScreen(
    library: NPProtocolLibrary,
    existing: NPProtocolDefinition,
    onSaved: () -> Unit,
    onCancel: () -> Unit,
    modifier: Modifier = Modifier,
) {
    var modalities by remember { mutableStateOf(existing.modalities) }
    var refusal by remember { mutableStateOf<Pair<NPProtocolEntry, SaveResult>?>(null) }
    var expanded by remember { mutableStateOf<Int?>(0) }
    val unreadFields = remember { mutableStateMapOf<Any, Unit>() }

    fun updateAt(index: Int, transform: (NPProtocolModality) -> NPProtocolModality) {
        modalities = modalities.mapIndexed { i, m -> if (i == index) transform(m) else m }
    }

    CompositionLocalProvider(LocalUnreadFields provides unreadFields, LocalShapeLibrary provides library) {
    Column(modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(16.dp)) {
        refusal?.let { (e, r) ->
            SaveRefusalDialog(library, e, r, onResolved = { refusal = null; onSaved() }, onDismiss = { refusal = null })
        }
        Row(
            Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
            verticalAlignment = Alignment.CenterVertically,
        ) {
            TextButton(onClick = onCancel) { Text(stringResource(Res.string.common_cancel)) }
            Text(stringResource(Res.string.and_modality_edit_modalities), style = MaterialTheme.typography.titleMedium)
            Button(onClick = {
                val entry = NPProtocolEntry.Single(existing.copy(modalities = modalities))
                val result = library.save(entry)
                if (result is SaveResult.RefusedFamilyUsed || result is SaveResult.RefusedVariantExists) refusal = entry to result else onSaved()
            }, enabled = unreadFields.isEmpty()) { Text(stringResource(Res.string.protocol_composer_save)) }
        }

        Spacer(Modifier.height(12.dp))
        modalities.forEachIndexed { index, modality ->
            ModalityCard(
                modality = modality,
                isExpanded = expanded == index,
                onToggleExpand = { expanded = if (expanded == index) null else index },
                onChange = { updateAt(index) { _ -> it } },
                onRemove = {
                    modalities = modalities.filterIndexed { i, _ -> i != index }
                    expanded = null
                },
            )
            Spacer(Modifier.height(8.dp))
        }

        Spacer(Modifier.height(8.dp))
        AddModalityButton(onAdd = { type ->
            defaultModality(type)?.let { modalities = modalities + it; expanded = modalities.lastIndex }
        })
    }
    }
}

@Composable
private fun ModalityCard(
    modality: NPProtocolModality,
    isExpanded: Boolean,
    onToggleExpand: () -> Unit,
    onChange: (NPProtocolModality) -> Unit,
    onRemove: () -> Unit,
) {
    Card(Modifier.fillMaxWidth()) {
        Column(Modifier.padding(12.dp)) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Switch(checked = modality.enabled, onCheckedChange = { onChange(modality.copy(enabled = it)) })
                Spacer(Modifier.height(0.dp))
                Text(
                    modalityLabel(modality.modalityType),
                    style = MaterialTheme.typography.titleSmall,
                    modifier = Modifier.padding(start = 8.dp).clickable { onToggleExpand() },
                )
                Spacer(Modifier.weight(1f))
                TextButton(onClick = onToggleExpand) { Text(if (isExpanded) stringResource(Res.string.and_modality_hide) else stringResource(Res.string.ui_edit)) }
                TextButton(onClick = onRemove) { Text(stringResource(Res.string.web_remove)) }
            }
            if (isExpanded) {
                Spacer(Modifier.height(8.dp))
                ParamControls(modality) { onChange(modality.copy(params = it)) }
            }
        }
    }
}

@Composable
private fun ParamControls(modality: NPProtocolModality, onParams: (NPModalityParams) -> Unit) {
    when (val p = modality.params) {
        is NPModalityParams.PbmTranscranial -> PbmTranscranial(p.params) { onParams(NPModalityParams.PbmTranscranial(it)) }
        is NPModalityParams.PbmIntranasal -> PbmIntranasal(p.params) { onParams(NPModalityParams.PbmIntranasal(it)) }
        is NPModalityParams.EegNeurofeedback -> Eeg(p.params) { onParams(NPModalityParams.EegNeurofeedback(it)) }
        is NPModalityParams.BesTacs -> Bes(p.params) { onParams(NPModalityParams.BesTacs(it)) }
        is NPModalityParams.Tdcs -> Tdcs(p.params) { onParams(NPModalityParams.Tdcs(it)) }
        is NPModalityParams.VnsHRV -> Vns(p.params) { onParams(NPModalityParams.VnsHRV(it)) }
        is NPModalityParams.AudioEntrainment -> Audio(p.params) { onParams(NPModalityParams.AudioEntrainment(it)) }
        is NPModalityParams.VisualStimulation -> Visual(p.params) { onParams(NPModalityParams.VisualStimulation(it)) }
        else -> Text(
            stringResource(Res.string.and_modality_edit_this_modality_s_parameters_in_the_scrip),
            style = MaterialTheme.typography.bodySmall,
        )
    }
}

// ── Per-modality param editors (T1) ─────────────────────────────────────────

@Composable
private fun PbmTranscranial(p: NPPBMTranscranialParams, on: (NPPBMTranscranialParams) -> Unit) {
    NumField(stringResource(Res.string.and_modality_irradiance), p.irradianceMWcm2) { on(p.copy(irradianceMWcm2 = it)) }
    NumField(stringResource(Res.string.and_modality_frequency_hz_0_cw), p.frequencyHz) { on(p.copy(frequencyHz = it)) }
    IntField(stringResource(Res.string.and_modality_duty_cycle), p.dutyCyclePercent) { on(p.copy(dutyCyclePercent = it)) }
    // A zone is a named set of modules, not one of five fixed slots. The picker
    // offers the authored zone names plus clinician_selected; multi-zone targets
    // are authored in .npps until the multi-select picker lands (NP-CFG-UI-001).
    ZoneDropdown(p.target) { on(p.copy(target = it)) }
    EnumDropdown(stringResource(Res.string.modality_wavelength), p.wavelength, (NPPBMTranscranialParams.Wavelength.entries + p.wavelength).distinct(), { it.rawValue }) { on(p.copy(wavelength = it)) }
}

@Composable
private fun ZoneDropdown(target: NPPBMTarget, on: (NPPBMTarget) -> Unit) {
    val clinicianLabel = stringResource(Res.string.pbm_target_clinician_selected)
    val options = NPZoneRegistry.zoneNames + clinicianLabel
    val current = when (target) {
        is NPPBMTarget.Named -> target.zoneNames.firstOrNull() ?: NPZoneRegistry.zoneNames.first()
        is NPPBMTarget.ClinicianSelected -> clinicianLabel
    }
    EnumDropdown(stringResource(Res.string.and_modality_zone), current, options) { picked ->
        on(
            if (picked == clinicianLabel) NPPBMTarget.ClinicianSelected
            else NPPBMTarget.Named(listOf(picked)),
        )
    }
}

@Composable
private fun PbmIntranasal(p: NPPBMIntranasalParams, on: (NPPBMIntranasalParams) -> Unit) {
    EnumDropdown(stringResource(Res.string.modality_wavelength), p.wavelength, (listOf(NPPBMTranscranialParams.Wavelength.NM_660, NPPBMTranscranialParams.Wavelength.NM_808) + p.wavelength).distinct(), { it.rawValue }) { on(p.copy(wavelength = it)) }
    NumField(stringResource(Res.string.and_modality_irradiance), p.irradianceMWcm2) { on(p.copy(irradianceMWcm2 = it)) }
    NumField(stringResource(Res.string.and_modality_frequency_hz), p.frequencyHz) { on(p.copy(frequencyHz = it)) }
    IntField(stringResource(Res.string.and_modality_duty_cycle), p.dutyCyclePercent) { on(p.copy(dutyCyclePercent = it)) }
}

@Composable
private fun Eeg(p: NPEEGNeurofeedbackParams, on: (NPEEGNeurofeedbackParams) -> Unit) {
    EnumDropdown(stringResource(Res.string.modality_band), p.band, NPEEGNeurofeedbackParams.EEGBand.entries, { it.rawValue }) { on(p.copy(band = it)) }
    EnumDropdown(stringResource(Res.string.modality_channels), p.channels, NPEEGNeurofeedbackParams.ChannelSelection.entries) { on(p.copy(channels = it)) }
    ToggleRow(stringResource(Res.string.and_modality_closed_loop), p.closedLoopEnabled) { on(p.copy(closedLoopEnabled = it)) }
}

@Composable
private fun Bes(p: NPBESTacsParams, on: (NPBESTacsParams) -> Unit) {
    NumField(stringResource(Res.string.and_modality_frequency_hz), p.frequencyHz) { on(p.copy(frequencyHz = it)) }
    NumField(stringResource(Res.string.and_modality_intensity_ma), p.intensityMilliamps) { on(p.copy(intensityMilliamps = it)) }
    EnumDropdown(stringResource(Res.string.modality_waveform), p.waveform, NPBESTacsParams.Waveform.entries, { it.rawValue }) { on(p.copy(waveform = it)) }
}

@Composable
private fun Tdcs(p: NPTDCSParams, on: (NPTDCSParams) -> Unit) {
    NumField(stringResource(Res.string.and_modality_intensity_ma), p.intensityMilliamps) { on(p.copy(intensityMilliamps = it)) }
    Text(stringResource(Res.string.and_modality_ramp_0_s_minimum_1_s, p.rampSeconds, NPHardwareLimits.TDCS_RAMP_SECONDS), style = MaterialTheme.typography.bodySmall)
    Text(stringResource(Res.string.and_modality_electrode_pairs_0, p.electrodePairs.joinToString("; ") { it.joinToString("–") }), style = MaterialTheme.typography.bodySmall)
}

@Composable
private fun Vns(p: NPVNSHRVParams, on: (NPVNSHRVParams) -> Unit) {
    NumField(stringResource(Res.string.and_modality_frequency_hz), p.frequencyHz) { on(p.copy(frequencyHz = it)) }
    NumField(stringResource(Res.string.and_modality_intensity_ma), p.intensityMilliamps) { on(p.copy(intensityMilliamps = it)) }
    EnumDropdown(stringResource(Res.string.and_modality_hrv_protocol), p.hrvProtocol, NPVNSHRVParams.HRVProtocol.entries, { it.rawValue }) { on(p.copy(hrvProtocol = it)) }
    NumField(stringResource(Res.string.and_modality_breathing_rate_breaths_min), p.resonanceBreathingRate) { on(p.copy(resonanceBreathingRate = it)) }
    OptionalPulseWidth(p.pulseWidthUs) { on(p.copy(pulseWidthUs = it)) }
}

/** The pulse width the helmet runs when a `vns_hrv` block states none, in µs (`VNS_DEFAULT_PULSE_WIDTH_SECONDS`). */
internal const val VNS_DEFAULT_PULSE_WIDTH_US: Double = NPHardwareLimits.VNS_DEFAULT_PULSE_WIDTH_SECONDS * 1_000_000.0

/**
 * The pulse width a `vns_hrv` block holds once its switch is set: none (null, the protocol states no width and the helmet
 * runs its default) when off, and the helmet's default when switched on, so stating the width changes nothing until it is
 * edited (`NP-NPPS-REF-001` §4.6 `pulse_width_us`; `OI-NPPS-VNS-01` (c)).
 */
internal fun pulseWidthWhenSwitched(on: Boolean): Double? = if (on) VNS_DEFAULT_PULSE_WIDTH_US else null

/**
 * The auricular pulse width: absent, or a typed width in µs. Absent and a stated width are different protocols, so the
 * switch is the only way to say "none", as for a tone ([OptionalTone]). The typed width is stored as typed and never held
 * to a range here: the core's validator refuses one outside 50–500 µs (`VNS_MIN_PULSE_WIDTH_US`, `UC-071`).
 */
@Composable
private fun OptionalPulseWidth(widthUs: Double?, onChange: (Double?) -> Unit) {
    ToggleRow(stringResource(Res.string.validate_param_pulse_width), widthUs != null) { on -> onChange(pulseWidthWhenSwitched(on)) }
    if (widthUs != null) NumField(stringResource(Res.string.and_modality_pulse_width_us), widthUs) { onChange(it) }
}

@Composable
private fun Audio(p: NPAudioEntrainmentParams, on: (NPAudioEntrainmentParams) -> Unit) {
    OptionalTone(stringResource(Res.string.modality_binaural_beats), stringResource(Res.string.and_modality_binaural_beat_hz), p.binauralBeatsHz, BINAURAL_START_HZ) { on(p.copy(binauralBeatsHz = it)) }
    OptionalTone(stringResource(Res.string.modality_isochronic_tones), stringResource(Res.string.and_modality_isochronic_tone_hz), p.isochronicTonesHz, ISOCHRONIC_START_HZ, mustExceedZero = true) { on(p.copy(isochronicTonesHz = it)) }
    if (p.isochronicTonesHz != null) {
        PulseShapePicker(p.shape, p.isochronicTonesHz!!) { name, hash -> on(p.copy(shape = name, shapeHash = hash)) }
    }
    NumField(stringResource(Res.string.and_modality_volume_db), p.volumeDb) { on(p.copy(volumeDb = it)) }
    ToggleRow(stringResource(Res.string.and_modality_eeg_adaptive), p.eegAdaptive) { on(p.copy(eegAdaptive = it)) }
    ToggleRow(stringResource(Res.string.and_modality_bone_conduction_pacer), p.boneConductionPacer) { on(p.copy(boneConductionPacer = it)) }
}

@Composable
private fun Visual(p: NPVisualStimParams, on: (NPVisualStimParams) -> Unit) {
    NumField(stringResource(Res.string.and_modality_frequency_hz), p.frequencyHz) { on(p.copy(frequencyHz = it)) }
    EnumDropdown(stringResource(Res.string.validate_param_mode), p.mode, NPVisualStimParams.VisualMode.entries, { it.rawValue }) { on(p.copy(mode = it)) }
    NumField(stringResource(Res.string.and_modality_emdr_cadence_hz), p.emdrCadenceHz) { on(p.copy(emdrCadenceHz = it)) }
    ToggleRow(stringResource(Res.string.and_modality_irlt_invisible_nir), p.enableIrlt) { on(p.copy(enableIrlt = it)) }
}

// ── Add-modality picker ─────────────────────────────────────────────────────

private val T1_TYPES = listOf(
    NPModalityType.PBM_TRANSCRANIAL, NPModalityType.PBM_INTRANASAL, NPModalityType.EEG_NEUROFEEDBACK,
    NPModalityType.BES_TACS, NPModalityType.TDCS, NPModalityType.VNS_HRV,
    NPModalityType.AUDIO_ENTRAINMENT, NPModalityType.VISUAL_STIMULATION,
)

private fun defaultModality(type: NPModalityType): NPProtocolModality? {
    val params: NPModalityParams = when (type) {
        NPModalityType.PBM_TRANSCRANIAL -> NPModalityParams.PbmTranscranial(NPPBMTranscranialParams())
        NPModalityType.PBM_INTRANASAL -> NPModalityParams.PbmIntranasal(NPPBMIntranasalParams())
        NPModalityType.EEG_NEUROFEEDBACK -> NPModalityParams.EegNeurofeedback(NPEEGNeurofeedbackParams())
        NPModalityType.BES_TACS -> NPModalityParams.BesTacs(NPBESTacsParams())
        NPModalityType.TDCS -> NPModalityParams.Tdcs(NPTDCSParams())
        NPModalityType.VNS_HRV -> NPModalityParams.VnsHRV(NPVNSHRVParams())
        NPModalityType.AUDIO_ENTRAINMENT -> NPModalityParams.AudioEntrainment(NPAudioEntrainmentParams())
        NPModalityType.VISUAL_STIMULATION -> NPModalityParams.VisualStimulation(NPVisualStimParams())
        else -> return null
    }
    return NPProtocolModality(params = params)
}

@Composable
private fun AddModalityButton(onAdd: (NPModalityType) -> Unit) {
    var open by remember { mutableStateOf(false) }
    Box {
        OutlinedButton(onClick = { open = true }, modifier = Modifier.fillMaxWidth()) { Text(stringResource(Res.string.and_modality_add_modality)) }
        DropdownMenu(expanded = open, onDismissRequest = { open = false }) {
            for (type in T1_TYPES) {
                DropdownMenuItem(text = { Text(modalityLabel(type)) }, onClick = { onAdd(type); open = false })
            }
        }
    }
}

// ── Reusable controls ───────────────────────────────────────────────────────

/** Reports whether the calling field holds unread text, and stops reporting when the field leaves the screen. */
@Composable
internal fun ReportUnread(unread: Boolean) {
    val registry = LocalUnreadFields.current
    val key = remember { Any() }
    DisposableEffect(unread) {
        if (unread) registry?.put(key, Unit)
        onDispose { registry?.remove(key) }
    }
}

@Composable
private fun NumField(label: String, value: Double, mustExceedZero: Boolean = false, onChange: (Double) -> Unit) {
    var text by remember { mutableStateOf(fmt(value)) }
    var focused by remember { mutableStateOf(false) }
    var left by remember { mutableStateOf(false) }
    val unread = typedDouble(text) == null
    val refused = mustExceedZero && notAboveZero(text)
    // A refused value blocks Save at once; the message waits for focus to leave the field, so typing "0." on the way to
    // "0.5" is not flagged mid-edit.
    ReportUnread(unread || refused)
    val showsError = unread || (refused && left)
    OutlinedTextField(
        value = text,
        onValueChange = { raw ->
            text = numberText(text, raw)
            typedDouble(text)?.let(onChange)
        },
        isError = showsError,
        supportingText = when {
            unread -> { { Text(stringResource(Res.string.validate_msg_general_required_parameter, label)) } }
            refused && left -> { { Text(stringResource(Res.string.validate_msg_audio_entrainment_isochronictoneshz_2, text, "0")) } }
            else -> null
        },
        label = { Text(label) },
        keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Decimal),
        modifier = Modifier.fillMaxWidth().padding(vertical = 3.dp).bringErrorIntoView(showsError).onFocusChanged {
            if (focused && !it.isFocused) left = true
            focused = it.isFocused
        },
    )
}

@Composable
private fun IntField(label: String, value: Int, onChange: (Int) -> Unit) {
    var text by remember { mutableStateOf(value.toString()) }
    val unread = typedInt(text) == null
    ReportUnread(unread)
    OutlinedTextField(
        value = text,
        onValueChange = { raw ->
            text = wholeNumberText(text, raw)
            typedInt(text)?.let(onChange)
        },
        isError = unread,
        supportingText = if (unread) { { Text(stringResource(Res.string.validate_msg_general_required_parameter, label)) } } else null,
        label = { Text(label) },
        keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number),
        modifier = Modifier.fillMaxWidth().padding(vertical = 3.dp).bringErrorIntoView(unread),
    )
}

/** The rate a tone starts at when it is switched on, as on iOS (20 Hz binaural, 40 Hz isochronic). */
private const val BINAURAL_START_HZ = 20.0
private const val ISOCHRONIC_START_HZ = 40.0

/**
 * A tone that is either absent (null: the switch is off) or present at a typed rate, as on iOS. Absent and a rate of 0 Hz
 * are different protocols: the compiler uses a tone only when it is present, so the switch is the only way to say "none",
 * and a typed 0 is stored as 0, never turned into none (`NP-SW-001` SWR-UI-01 (f)). The rate has no stated bounds beyond
 * not being below 0 (`NPBounds.Param.Audio.beatRate`), so it is a typed field.
 */
@Composable
private fun OptionalTone(toggleLabel: String, rateLabel: String, rateHz: Double?, startHz: Double, mustExceedZero: Boolean = false, onChange: (Double?) -> Unit) {
    ToggleRow(toggleLabel, rateHz != null) { on -> onChange(if (on) startHz else null) }
    if (rateHz != null) NumField(rateLabel, rateHz, mustExceedZero) { onChange(it) }
}

@Composable
private fun ToggleRow(label: String, checked: Boolean, onChange: (Boolean) -> Unit) {
    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween, verticalAlignment = Alignment.CenterVertically) {
        Text(label, Modifier.weight(1f))
        Switch(checked = checked, onCheckedChange = onChange)
    }
}

@Composable
private fun <T> EnumDropdown(
    label: String,
    current: T,
    options: List<T>,
    display: (T) -> String = { it.toString() },
    onSelect: (T) -> Unit,
) {
    var open by remember { mutableStateOf(false) }
    Row(Modifier.fillMaxWidth().padding(vertical = 3.dp), verticalAlignment = Alignment.CenterVertically) {
        Text(label, Modifier.weight(1f), style = MaterialTheme.typography.bodyMedium)
        Box {
            OutlinedButton(onClick = { open = true }) { Text(display(current)) }
            DropdownMenu(expanded = open, onDismissRequest = { open = false }) {
                for (o in options) {
                    DropdownMenuItem(text = { Text(display(o)) }, onClick = { onSelect(o); open = false })
                }
            }
        }
    }
}

private fun fmt(v: Double): String = if (v == v.toLong().toDouble()) v.toLong().toString() else v.toString()

@Composable
private fun modalityLabel(type: NPModalityType): String = stringResource(modalityNameRes(type))
