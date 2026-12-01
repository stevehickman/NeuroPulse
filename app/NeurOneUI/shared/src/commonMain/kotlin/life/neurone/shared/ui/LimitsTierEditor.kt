package life.neurone.shared.ui

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.material3.Button
import androidx.compose.material3.Checkbox
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Switch
import androidx.compose.material3.Tab
import androidx.compose.material3.TabRow
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.unit.dp
import life.neurone.core.protocol.NPAudioEntrainmentLimits
import life.neurone.core.protocol.NPBESTacsLimits
import life.neurone.core.protocol.NPBounds
import life.neurone.core.protocol.NPCervicalVnsLimits
import life.neurone.core.protocol.NPClinicalTacsLimits
import life.neurone.core.protocol.NPDeepPBMLimits
import life.neurone.core.protocol.NPEEGNeurofeedbackLimits
import life.neurone.core.protocol.NPEEGNeurofeedbackParams
import life.neurone.core.protocol.NPHDTdcsLimits
import life.neurone.core.protocol.NPHDTdcsParams
import life.neurone.core.protocol.NPLimitsSet
import life.neurone.core.protocol.NPPBMIntranasalLimits
import life.neurone.core.protocol.NPPBMTranscranialLimits
import life.neurone.core.protocol.NPTDCSLimits
import life.neurone.core.protocol.NPTMSLimits
import life.neurone.core.protocol.NPVNSHRVLimits
import life.neurone.core.protocol.NPVNSHRVParams
import life.neurone.core.protocol.NPVibrotactileLimits
import life.neurone.core.protocol.NPVisualStimLimits
import life.neurone.core.protocol.NPVisualStimParams
import life.neurone.shared.resources.*
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource

// Port of the tier editor of the retired SwiftUI app (LimitsSettingsView, the Form and its field views): every modality's caps,
// each section switched on to create its block, each field optional. A blank field is "no configured cap".
// The sections are a table (below), so a modality's fields are declared once. The ranges are that editor's
// input bounds; they are not the hardware ceilings, which the validator enforces whatever is typed here.
// The auricular VNS frequency has no upper bound (OI-VNSCLIP-08), so its range is open at the top.

/** One input in a section: how to read it from, and write it into, the working set. */
private sealed interface LimitField {
    class Num(
        val label: StringResource, val unit: String, val range: ClosedFloatingPointRange<Double>,
        val get: (NPLimitsSet) -> Double?, val set: (NPLimitsSet, Double?) -> NPLimitsSet,
    ) : LimitField {
        /** A unit that is a word, not a symbol, so it is a string resource; replaces [unit] when set. */
        var unitLabel: StringResource? = null
    }
    class Whole(
        val label: StringResource, val unit: String, val range: IntRange,
        val get: (NPLimitsSet) -> Int?, val set: (NPLimitsSet, Int?) -> NPLimitsSet,
    ) : LimitField
    class Duration(
        val label: StringResource, val get: (NPLimitsSet) -> Int?, val set: (NPLimitsSet, Int?) -> NPLimitsSet,
    ) : LimitField
    class Flag(
        val label: StringResource, val get: (NPLimitsSet) -> Boolean?, val set: (NPLimitsSet, Boolean?) -> NPLimitsSet,
    ) : LimitField
    class Allowed(
        val label: StringResource, val options: List<Pair<String, StringResource>>,
        val get: (NPLimitsSet) -> List<String>?, val set: (NPLimitsSet, List<String>?) -> NPLimitsSet,
    ) : LimitField
    class Note(val text: StringResource) : LimitField
}

private class LimitSection(
    val title: StringResource,
    val present: (NPLimitsSet) -> Boolean,
    val enable: (NPLimitsSet, Boolean) -> NPLimitsSet,
    val fields: List<LimitField>,
)

private val MAX_SESSION_DURATION = Res.string.web_lim_max_session_duration

private val eegBands = listOf(
    NPEEGNeurofeedbackParams.EEGBand.DELTA.rawValue to Res.string.eeg_band_delta, NPEEGNeurofeedbackParams.EEGBand.THETA.rawValue to Res.string.eeg_band_theta, NPEEGNeurofeedbackParams.EEGBand.ALPHA.rawValue to Res.string.eeg_band_alpha,
    NPEEGNeurofeedbackParams.EEGBand.BETA.rawValue to Res.string.eeg_band_beta, NPEEGNeurofeedbackParams.EEGBand.GAMMA.rawValue to Res.string.eeg_band_gamma,
    NPEEGNeurofeedbackParams.EEGBand.ALPHA_THETA.rawValue to Res.string.eeg_band_alphatheta, NPEEGNeurofeedbackParams.EEGBand.GAMMA_THETA.rawValue to Res.string.eeg_band_gammatheta,
)
private val hrvProtocols = listOf(
    NPVNSHRVParams.HRVProtocol.STANDALONE.rawValue to Res.string.hrv_protocol_standalone, NPVNSHRVParams.HRVProtocol.TAVNS_SYNC.rawValue to Res.string.hrv_protocol_tavnssync,
    NPVNSHRVParams.HRVProtocol.EEG_BIOFEEDBACK.rawValue to Res.string.hrv_protocol_eegbiofeedback, NPVNSHRVParams.HRVProtocol.COMBINED_PBM.rawValue to Res.string.hrv_protocol_combinedpbm,
)
private val visualModes = listOf(
    NPVisualStimParams.VisualMode.BINOCULAR.rawValue to Res.string.visual_mode_binocular, NPVisualStimParams.VisualMode.EMDR.rawValue to Res.string.visual_mode_emdr,
    NPVisualStimParams.VisualMode.RETINAL_PBM.rawValue to Res.string.visual_mode_retinalpbm, NPVisualStimParams.VisualMode.MODE_F.rawValue to Res.string.visual_mode_modef,
)
private val hdMontages = listOf(
    NPHDTdcsParams.Montage.RING_4X1.rawValue to Res.string.hdtdcs_montage_ring4x1, NPHDTdcsParams.Montage.BILATERAL_4X1.rawValue to Res.string.hdtdcs_montage_bilateral4x1,
    NPHDTdcsParams.Montage.STANDARD_2EL.rawValue to Res.string.hdtdcs_montage_standard2el,
)

private val sections: List<LimitSection> = listOf(
    LimitSection(
        Res.string.web_lim_section_pbm_transcranial,
        { it.pbmTranscranial != null }, { l, on -> l.copy(pbmTranscranial = if (on) NPPBMTranscranialLimits() else null) },
        listOf(
            LimitField.Num(Res.string.web_lim_max_irradiance, "mW/cm²", NPBounds.Limit.PbmTranscranial.maxIrradianceMWcm2.range, { it.pbmTranscranial?.maxIrradianceMWcm2 }) { l, v -> l.copy(pbmTranscranial = l.pbmTranscranial?.copy(maxIrradianceMWcm2 = v)) },
            LimitField.Num(Res.string.web_lim_max_frequency, "Hz", NPBounds.Limit.PbmTranscranial.maxFrequencyHz.range, { it.pbmTranscranial?.maxFrequencyHz }) { l, v -> l.copy(pbmTranscranial = l.pbmTranscranial?.copy(maxFrequencyHz = v)) },
            LimitField.Whole(Res.string.web_lim_max_duty_cycle, "%", NPBounds.Limit.PbmTranscranial.maxDutyCyclePercent.intRange, { it.pbmTranscranial?.maxDutyCyclePercent }) { l, v -> l.copy(pbmTranscranial = l.pbmTranscranial?.copy(maxDutyCyclePercent = v)) },
            LimitField.Num(Res.string.web_lim_max_session_dose, "J/cm²", NPBounds.Limit.PbmTranscranial.maxSessionDoseJCm2.range, { it.pbmTranscranial?.maxSessionDoseJCm2 }) { l, v -> l.copy(pbmTranscranial = l.pbmTranscranial?.copy(maxSessionDoseJCm2 = v)) },
            LimitField.Num(Res.string.web_lim_max_daily_dose, "J/cm²", NPBounds.Limit.PbmTranscranial.maxDailyDoseJCm2.range, { it.pbmTranscranial?.maxDailyDoseJCm2 }) { l, v -> l.copy(pbmTranscranial = l.pbmTranscranial?.copy(maxDailyDoseJCm2 = v)) },
        ),
    ),
    LimitSection(
        Res.string.web_lim_section_pbm_intranasal,
        { it.pbmIntranasal != null }, { l, on -> l.copy(pbmIntranasal = if (on) NPPBMIntranasalLimits() else null) },
        listOf(
            LimitField.Num(Res.string.web_lim_max_irradiance, "mW/cm²", NPBounds.Limit.PbmIntranasal.maxIrradianceMWcm2.range, { it.pbmIntranasal?.maxIrradianceMWcm2 }) { l, v -> l.copy(pbmIntranasal = l.pbmIntranasal?.copy(maxIrradianceMWcm2 = v)) },
            LimitField.Num(Res.string.web_lim_max_session_dose, "J/cm²", NPBounds.Limit.PbmIntranasal.maxSessionDoseJCm2.range, { it.pbmIntranasal?.maxSessionDoseJCm2 }) { l, v -> l.copy(pbmIntranasal = l.pbmIntranasal?.copy(maxSessionDoseJCm2 = v)) },
            LimitField.Duration(MAX_SESSION_DURATION, { it.pbmIntranasal?.maxSessionDurationSeconds }) { l, v -> l.copy(pbmIntranasal = l.pbmIntranasal?.copy(maxSessionDurationSeconds = v)) },
        ),
    ),
    LimitSection(
        Res.string.web_lim_section_eeg,
        { it.eegNeurofeedback != null }, { l, on -> l.copy(eegNeurofeedback = if (on) NPEEGNeurofeedbackLimits() else null) },
        listOf(
            LimitField.Flag(Res.string.web_lim_require_closed_loop, { it.eegNeurofeedback?.requireClosedLoop }) { l, v -> l.copy(eegNeurofeedback = l.eegNeurofeedback?.copy(requireClosedLoop = v)) },
            LimitField.Allowed(Res.string.limits_allowed_eeg_bands, eegBands, { it.eegNeurofeedback?.allowedBands }) { l, v -> l.copy(eegNeurofeedback = l.eegNeurofeedback?.copy(allowedBands = v)) },
        ),
    ),
    LimitSection(
        Res.string.web_lim_section_bes_tacs,
        { it.besTacs != null }, { l, on -> l.copy(besTacs = if (on) NPBESTacsLimits() else null) },
        listOf(
            LimitField.Num(Res.string.web_lim_max_intensity, "mA", NPBounds.Limit.BesTacs.maxIntensityMilliamps.range, { it.besTacs?.maxIntensityMilliamps }) { l, v -> l.copy(besTacs = l.besTacs?.copy(maxIntensityMilliamps = v)) },
            LimitField.Num(Res.string.web_lim_max_frequency, "Hz", NPBounds.Limit.BesTacs.maxFrequencyHz.range, { it.besTacs?.maxFrequencyHz }) { l, v -> l.copy(besTacs = l.besTacs?.copy(maxFrequencyHz = v)) },
            LimitField.Num(Res.string.web_lim_min_frequency, "Hz", NPBounds.Limit.BesTacs.minFrequencyHz.range, { it.besTacs?.minFrequencyHz }) { l, v -> l.copy(besTacs = l.besTacs?.copy(minFrequencyHz = v)) },
            LimitField.Duration(MAX_SESSION_DURATION, { it.besTacs?.maxSessionDurationSeconds }) { l, v -> l.copy(besTacs = l.besTacs?.copy(maxSessionDurationSeconds = v)) },
            LimitField.Whole(Res.string.web_lim_max_sessions_day, "", NPBounds.Limit.BesTacs.maxSessionsPerDay.intRange, { it.besTacs?.maxSessionsPerDay }) { l, v -> l.copy(besTacs = l.besTacs?.copy(maxSessionsPerDay = v)) },
        ),
    ),
    LimitSection(
        Res.string.web_lim_section_tdcs,
        { it.tdcs != null }, { l, on -> l.copy(tdcs = if (on) NPTDCSLimits() else null) },
        listOf(
            LimitField.Num(Res.string.web_lim_max_intensity, "mA", NPBounds.Limit.Tdcs.maxIntensityMilliamps.range, { it.tdcs?.maxIntensityMilliamps }) { l, v -> l.copy(tdcs = l.tdcs?.copy(maxIntensityMilliamps = v)) },
            LimitField.Duration(MAX_SESSION_DURATION, { it.tdcs?.maxSessionDurationSeconds }) { l, v -> l.copy(tdcs = l.tdcs?.copy(maxSessionDurationSeconds = v)) },
            LimitField.Whole(Res.string.web_lim_max_sessions_day, "", NPBounds.Limit.Tdcs.maxSessionsPerDay.intRange, { it.tdcs?.maxSessionsPerDay }) { l, v -> l.copy(tdcs = l.tdcs?.copy(maxSessionsPerDay = v)) },
        ),
    ),
    LimitSection(
        Res.string.web_lim_section_vns_hrv,
        { it.vnsHrv != null }, { l, on -> l.copy(vnsHrv = if (on) NPVNSHRVLimits() else null) },
        listOf(
            LimitField.Num(Res.string.web_lim_max_intensity, "mA", NPBounds.Limit.VnsHrv.maxIntensityMilliamps.range, { it.vnsHrv?.maxIntensityMilliamps }) { l, v -> l.copy(vnsHrv = l.vnsHrv?.copy(maxIntensityMilliamps = v)) },
            LimitField.Num(Res.string.web_lim_max_frequency, "Hz", NPBounds.Limit.VnsHrv.maxFrequencyHz.range, { it.vnsHrv?.maxFrequencyHz }) { l, v -> l.copy(vnsHrv = l.vnsHrv?.copy(maxFrequencyHz = v)) },
            LimitField.Duration(MAX_SESSION_DURATION, { it.vnsHrv?.maxSessionDurationSeconds }) { l, v -> l.copy(vnsHrv = l.vnsHrv?.copy(maxSessionDurationSeconds = v)) },
            LimitField.Allowed(Res.string.ui_lim_allowed_hrv, hrvProtocols, { it.vnsHrv?.allowedProtocols }) { l, v -> l.copy(vnsHrv = l.vnsHrv?.copy(allowedProtocols = v)) },
        ),
    ),
    LimitSection(
        Res.string.web_lim_section_audio,
        { it.audioEntrainment != null }, { l, on -> l.copy(audioEntrainment = if (on) NPAudioEntrainmentLimits() else null) },
        listOf(
            LimitField.Num(Res.string.web_lim_max_volume, "", NPBounds.Limit.AudioEntrainment.maxVolumeDb.range, { it.audioEntrainment?.maxVolumeDb }) { l, v -> l.copy(audioEntrainment = l.audioEntrainment?.copy(maxVolumeDb = v)) }.also { it.unitLabel = Res.string.unit_db_spl },
            LimitField.Num(Res.string.limits_max_binaural_beats, "Hz", NPBounds.Limit.AudioEntrainment.maxBinauralBeatsHz.range, { it.audioEntrainment?.maxBinauralBeatsHz }) { l, v -> l.copy(audioEntrainment = l.audioEntrainment?.copy(maxBinauralBeatsHz = v)) },
            LimitField.Num(Res.string.limits_max_isochronic_tones, "Hz", NPBounds.Limit.AudioEntrainment.maxIsochronicTonesHz.range, { it.audioEntrainment?.maxIsochronicTonesHz }) { l, v -> l.copy(audioEntrainment = l.audioEntrainment?.copy(maxIsochronicTonesHz = v)) },
        ),
    ),
    LimitSection(
        Res.string.web_lim_section_visual,
        { it.visualStimulation != null }, { l, on -> l.copy(visualStimulation = if (on) NPVisualStimLimits() else null) },
        listOf(
            LimitField.Num(Res.string.web_lim_max_frequency, "Hz", NPBounds.Limit.VisualStimulation.maxFrequencyHz.range, { it.visualStimulation?.maxFrequencyHz }) { l, v -> l.copy(visualStimulation = l.visualStimulation?.copy(maxFrequencyHz = v)) },
            LimitField.Num(Res.string.web_lim_min_frequency, "Hz", NPBounds.Limit.VisualStimulation.minFrequencyHz.range, { it.visualStimulation?.minFrequencyHz }) { l, v -> l.copy(visualStimulation = l.visualStimulation?.copy(minFrequencyHz = v)) },
            LimitField.Flag(Res.string.limits_block_3_30_hz_risk_range, { it.visualStimulation?.blockHighRiskRange }) { l, v -> l.copy(visualStimulation = l.visualStimulation?.copy(blockHighRiskRange = v)) },
            LimitField.Allowed(Res.string.limits_allowed_visual_modes, visualModes, { it.visualStimulation?.allowedModes }) { l, v -> l.copy(visualStimulation = l.visualStimulation?.copy(allowedModes = v)) },
        ),
    ),
    LimitSection(
        Res.string.web_lim_section_tms,
        { it.tms != null }, { l, on -> l.copy(tms = if (on) NPTMSLimits() else null) },
        listOf(
            LimitField.Whole(Res.string.limits_max_intensity_mt, "%MT", NPBounds.Limit.Tms.maxIntensityPercentMT.intRange, { it.tms?.maxIntensityPercentMT }) { l, v -> l.copy(tms = l.tms?.copy(maxIntensityPercentMT = v)) },
            LimitField.Whole(Res.string.web_lim_max_pulses_session, "", NPBounds.Limit.Tms.maxPulsesPerSession.intRange, { it.tms?.maxPulsesPerSession }) { l, v -> l.copy(tms = l.tms?.copy(maxPulsesPerSession = v)) },
            LimitField.Whole(Res.string.web_lim_max_pulses_day, "", NPBounds.Limit.Tms.maxPulsesPerDay.intRange, { it.tms?.maxPulsesPerDay }) { l, v -> l.copy(tms = l.tms?.copy(maxPulsesPerDay = v)) },
            LimitField.Whole(Res.string.web_lim_max_sessions_week, "", NPBounds.Limit.Tms.maxSessionsPerWeek.intRange, { it.tms?.maxSessionsPerWeek }) { l, v -> l.copy(tms = l.tms?.copy(maxSessionsPerWeek = v)) },
        ),
    ),
    LimitSection(
        Res.string.modality_pbm_deep_1170nm_name,
        { it.pbmDeep1170nm != null }, { l, on -> l.copy(pbmDeep1170nm = if (on) NPDeepPBMLimits() else null) },
        listOf(
            LimitField.Num(Res.string.web_lim_max_intensity, "mW/cm²", NPBounds.Limit.PbmDeep1170nm.maxIntensityMWcm2.range, { it.pbmDeep1170nm?.maxIntensityMWcm2 }) { l, v -> l.copy(pbmDeep1170nm = l.pbmDeep1170nm?.copy(maxIntensityMWcm2 = v)) },
            LimitField.Duration(MAX_SESSION_DURATION, { it.pbmDeep1170nm?.maxSessionDurationSeconds }) { l, v -> l.copy(pbmDeep1170nm = l.pbmDeep1170nm?.copy(maxSessionDurationSeconds = v)) },
        ),
    ),
    LimitSection(
        Res.string.web_lim_section_clinical_tacs,
        { it.clinicalTacs != null }, { l, on -> l.copy(clinicalTacs = if (on) NPClinicalTacsLimits() else null) },
        listOf(
            LimitField.Num(Res.string.web_lim_max_intensity, "mA", NPBounds.Limit.ClinicalTacs.maxIntensityMilliamps.range, { it.clinicalTacs?.maxIntensityMilliamps }) { l, v -> l.copy(clinicalTacs = l.clinicalTacs?.copy(maxIntensityMilliamps = v)) },
            LimitField.Duration(MAX_SESSION_DURATION, { it.clinicalTacs?.maxSessionDurationSeconds }) { l, v -> l.copy(clinicalTacs = l.clinicalTacs?.copy(maxSessionDurationSeconds = v)) },
        ),
    ),
    LimitSection(
        Res.string.web_lim_section_hd_tdcs,
        { it.hdTdcs != null }, { l, on -> l.copy(hdTdcs = if (on) NPHDTdcsLimits() else null) },
        listOf(
            LimitField.Num(Res.string.web_lim_max_intensity_electrode, "mA", NPBounds.Limit.HdTdcs.maxIntensityMilliamps.range, { it.hdTdcs?.maxIntensityMilliamps }) { l, v -> l.copy(hdTdcs = l.hdTdcs?.copy(maxIntensityMilliamps = v)) },
            LimitField.Duration(MAX_SESSION_DURATION, { it.hdTdcs?.maxSessionDurationSeconds }) { l, v -> l.copy(hdTdcs = l.hdTdcs?.copy(maxSessionDurationSeconds = v)) },
            LimitField.Allowed(Res.string.ui_lim_allowed_montages, hdMontages, { it.hdTdcs?.allowedMontages }) { l, v -> l.copy(hdTdcs = l.hdTdcs?.copy(allowedMontages = v)) },
        ),
    ),
    LimitSection(
        Res.string.web_lim_section_cervical_vns,
        { it.cervicalVns != null }, { l, on -> l.copy(cervicalVns = if (on) NPCervicalVnsLimits() else null) },
        listOf(
            LimitField.Num(Res.string.web_lim_max_intensity, "mA", NPBounds.Limit.CervicalVns.maxIntensityMilliamps.range, { it.cervicalVns?.maxIntensityMilliamps }) { l, v -> l.copy(cervicalVns = l.cervicalVns?.copy(maxIntensityMilliamps = v)) },
            LimitField.Duration(MAX_SESSION_DURATION, { it.cervicalVns?.maxSessionDurationSeconds }) { l, v -> l.copy(cervicalVns = l.cervicalVns?.copy(maxSessionDurationSeconds = v)) },
            LimitField.Note(Res.string.limits_cardiac_interlock_is_always_enforced_by_the),
        ),
    ),
    LimitSection(
        Res.string.web_lim_section_vibrotactile,
        { it.vibrotactile40hz != null }, { l, on -> l.copy(vibrotactile40hz = if (on) NPVibrotactileLimits() else null) },
        listOf(
            LimitField.Num(Res.string.web_lim_max_intensity, "G", NPBounds.Limit.Vibrotactile40hz.maxIntensityG.range, { it.vibrotactile40hz?.maxIntensityG }) { l, v -> l.copy(vibrotactile40hz = l.vibrotactile40hz?.copy(maxIntensityG = v)) },
            LimitField.Duration(MAX_SESSION_DURATION, { it.vibrotactile40hz?.maxSessionDurationSeconds }) { l, v -> l.copy(vibrotactile40hz = l.vibrotactile40hz?.copy(maxSessionDurationSeconds = v)) },
        ),
    ),
)

private enum class EditorMode(val label: StringResource) {
    FIELDS(Res.string.limits_dosage_limits), SCRIPT(Res.string.ui_tab_script),
}

/**
 * True when any numeric limit in [limits] is outside the range its field states (the web's `limitsOutOfRange`,
 * SWR-UI-01 (f)). Such a set is refused when it is saved, never changed: the limit a clinician typed is the limit
 * they meant, and holding it inside its range would save one they did not choose. An absent limit is "no limit"
 * and never fails. It reads the section table, so it checks exactly the ranges the fields show.
 */
internal fun limitsOutOfRange(limits: NPLimitsSet): Boolean = sections.any { section ->
    section.fields.any { field ->
        when (field) {
            is LimitField.Num -> field.get(limits)?.let { !it.isFinite() || it !in field.range } ?: false
            is LimitField.Whole -> field.get(limits)?.let { it !in field.range } ?: false
            else -> false
        }
    }
}

/**
 * The editor for one tier's [initial] limits (null = none yet): the modality sections, or the same limits as
 * an `.npps` script that is parsed as it is typed. [exportScript] and [importScript] are the store's.
 */
@Composable
internal fun LimitsTierEditor(
    initial: NPLimitsSet?,
    name: String,
    clearLabel: String,
    exportScript: (NPLimitsSet) -> String,
    importScript: (String) -> NPLimitsSet,
    onSave: (NPLimitsSet) -> Unit,
    onClear: () -> Unit,
) {
    var working by remember { mutableStateOf(initial ?: NPLimitsSet(name = name)) }
    var mode by remember { mutableStateOf(EditorMode.FIELDS) }
    // A script import replaces every field, so the field state is rebuilt from the new value.
    var generation by remember { mutableStateOf(0) }

    Column {
        TabRow(selectedTabIndex = mode.ordinal) {
            EditorMode.entries.forEach {
                Tab(selected = mode == it, onClick = { mode = it }, text = { Text(stringResource(if (it == EditorMode.FIELDS) Res.string.ui_limits else it.label)) })
            }
        }
        Spacer(Modifier.height(8.dp))
        when (mode) {
            EditorMode.FIELDS -> androidx.compose.runtime.key(generation) {
                sections.forEach { section ->
                    val on = section.present(working)
                    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween, verticalAlignment = Alignment.CenterVertically) {
                        Text(stringResource(section.title), Modifier.weight(1f), style = MaterialTheme.typography.titleSmall)
                        Switch(checked = on, onCheckedChange = { working = section.enable(working, it) })
                    }
                    if (on) section.fields.forEach { field -> FieldRow(field, working) { working = it } }
                    Spacer(Modifier.height(8.dp))
                }
                if (sections.none { it.present(working) }) {
                    Text(stringResource(Res.string.web_no_modality_limits), style = MaterialTheme.typography.bodySmall)
                }
            }
            EditorMode.SCRIPT -> ScriptPane(
                initialText = remember(generation) { exportScript(working) },
                importScript = importScript,
                onParsed = { working = it.copy(name = working.name, description = working.description); },
            )
        }
        Spacer(Modifier.height(16.dp))
        val outOfRange = limitsOutOfRange(working)
        if (outOfRange) {
            Text(stringResource(Res.string.web_limits_out_of_range), color = MaterialTheme.colorScheme.error, style = MaterialTheme.typography.bodySmall)
            Spacer(Modifier.height(4.dp))
        }
        Button(onClick = { onSave(working.copy(name = name)) }, enabled = !outOfRange, modifier = Modifier.fillMaxWidth()) {
            Text(stringResource(Res.string.protocol_composer_save))
        }
        Spacer(Modifier.height(8.dp))
        OutlinedButton(onClick = onClear, modifier = Modifier.fillMaxWidth()) { Text(clearLabel) }
    }
}

@Composable
private fun ScriptPane(initialText: String, importScript: (String) -> NPLimitsSet, onParsed: (NPLimitsSet) -> Unit) {
    var text by remember { mutableStateOf(initialText) }
    var error by remember { mutableStateOf<String?>(null) }
    error?.let {
        Text(stringResource(Res.string.limits_script_error) + ": " + it, color = MaterialTheme.colorScheme.error, style = MaterialTheme.typography.bodySmall)
        Spacer(Modifier.height(4.dp))
    }
    OutlinedTextField(
        value = text,
        onValueChange = { v ->
            text = v
            // Live, as on iOS: a script that parses replaces the working limits, one that does not leaves them.
            runCatching { importScript(v) }.fold(
                onSuccess = { error = null; onParsed(it) },
                onFailure = { error = it.message ?: it.toString() },
            )
        },
        modifier = Modifier.fillMaxWidth().height(320.dp),
        textStyle = MaterialTheme.typography.bodySmall.copy(fontFamily = androidx.compose.ui.text.font.FontFamily.Monospace),
    )
}

@Composable
private fun FieldRow(field: LimitField, working: NPLimitsSet, update: (NPLimitsSet) -> Unit) {
    when (field) {
        is LimitField.Num -> OptionalNumber(
            stringResource(field.label), field.unitLabel?.let { stringResource(it) } ?: field.unit, field.get(working)?.let(::formatNumber), field.range.start, field.range.endInclusive,
            toValue = { it.toDoubleOrNull() }, onChange = { update(field.set(working, it)) },
        )
        is LimitField.Whole -> OptionalNumber(
            stringResource(field.label), field.unit, field.get(working)?.toString(), field.range.first.toDouble(), field.range.last.toDouble(),
            toValue = { it.toIntOrNull()?.toDouble() }, onChange = { update(field.set(working, it?.toInt())) },
        )
        is LimitField.Duration -> OptionalDuration(stringResource(field.label), field.get(working)) { update(field.set(working, it)) }
        is LimitField.Flag -> {
            val v = field.get(working)
            Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween, verticalAlignment = Alignment.CenterVertically) {
                Text(stringResource(field.label), Modifier.weight(1f))
                if (v == null) {
                    TextButton(onClick = { update(field.set(working, true)) }) { Text(stringResource(Res.string.limits_set_limit)) }
                } else {
                    Switch(checked = v, onCheckedChange = { update(field.set(working, it)) })
                    TextButton(onClick = { update(field.set(working, null)) }) { Text("✕") }
                }
            }
        }
        is LimitField.Allowed -> {
            val allowed = field.get(working)
            Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween, verticalAlignment = Alignment.CenterVertically) {
                Text(stringResource(field.label), Modifier.weight(1f))
                if (allowed == null) {
                    TextButton(onClick = { update(field.set(working, field.options.map { it.first })) }) { Text(stringResource(Res.string.limits_restrict)) }
                } else {
                    TextButton(onClick = { update(field.set(working, null)) }) { Text(stringResource(Res.string.limits_allow_all)) }
                }
            }
            allowed?.let { list ->
                field.options.forEach { (raw, label) ->
                    Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) {
                        Checkbox(
                            checked = raw in list,
                            onCheckedChange = { on -> update(field.set(working, if (on) list + raw else list - raw)) },
                        )
                        Text(stringResource(label), style = MaterialTheme.typography.bodySmall)
                    }
                }
            }
        }
        is LimitField.Note -> Text(stringResource(field.text), style = MaterialTheme.typography.bodySmall, color = MaterialTheme.colorScheme.onSurfaceVariant)
    }
}

/**
 * A number that is either unset ("Set limit") or typed. The value is committed as it is typed and is never pulled
 * into [min]..[max]: a value outside them is marked as an error, and the limits cannot be saved until it is fixed
 * (SWR-UI-01 (f), as on the web).
 */
@Composable
private fun OptionalNumber(
    label: String, unit: String, current: String?, min: Double, max: Double,
    toValue: (String) -> Double?, onChange: (Double?) -> Unit,
) {
    var text by remember(current == null) { mutableStateOf(current ?: "") }
    val outOfRange = current?.let(toValue)?.let { it < min || it > max } ?: false
    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween, verticalAlignment = Alignment.CenterVertically) {
        Text(label, Modifier.weight(1f))
        if (current == null) {
            TextButton(onClick = { val mid = if (max.isFinite()) (min + max) / 2 else maxOf(min, 1.0); text = formatNumber(mid); onChange(mid) }) {
                Text(stringResource(Res.string.limits_set_limit))
            }
        } else {
            OutlinedTextField(
                value = text,
                onValueChange = { v ->
                    val filtered = v.filter { it.isDigit() || it == '.' }
                    text = filtered
                    toValue(filtered)?.let { onChange(it) }
                },
                isError = outOfRange,
                keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Decimal),
                singleLine = true,
                modifier = Modifier.width(110.dp),
            )
            Text(unit, Modifier.padding(horizontal = 4.dp), style = MaterialTheme.typography.bodySmall)
            TextButton(onClick = { text = ""; onChange(null) }) { Text("✕") }
        }
    }
}

@Composable
private fun OptionalDuration(label: String, seconds: Int?, onChange: (Int?) -> Unit) {
    var text by remember(seconds == null) { mutableStateOf(seconds?.let(::formatDuration) ?: "") }
    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween, verticalAlignment = Alignment.CenterVertically) {
        Text(label, Modifier.weight(1f))
        if (seconds == null) {
            TextButton(onClick = { text = formatDuration(DEFAULT_DURATION_SECONDS); onChange(DEFAULT_DURATION_SECONDS) }) {
                Text(stringResource(Res.string.limits_set_limit))
            }
        } else {
            OutlinedTextField(
                value = text,
                onValueChange = { v -> text = v; parseDuration(v)?.let { onChange(it) } },
                singleLine = true,
                placeholder = { Text("20m") },
                modifier = Modifier.width(110.dp),
            )
            TextButton(onClick = { text = ""; onChange(null) }) { Text("✕") }
        }
    }
}

/** Twenty minutes: the value a freshly set duration limit starts at (as in the editor of the retired SwiftUI app). */
internal const val DEFAULT_DURATION_SECONDS = 1200

internal fun formatNumber(v: Double): String = if (v == v.toLong().toDouble()) v.toLong().toString() else v.toString()

internal fun formatDuration(seconds: Int): String = when {
    seconds % 3600 == 0 -> "${seconds / 3600}h"
    seconds % 60 == 0 -> "${seconds / 60}m"
    else -> "${seconds}s"
}

/** `90`, `90s`, `20m`, `1.5h` to seconds; null when it is not a duration. */
internal fun parseDuration(text: String): Int? {
    val t = text.trim()
    if (t.isEmpty()) return null
    val unit = t.last()
    val scale = when (unit) { 'h' -> 3600.0; 'm' -> 60.0; 's' -> 1.0; else -> return t.toDoubleOrNull()?.toInt() }
    return t.dropLast(1).toDoubleOrNull()?.let { (it * scale).toInt() }
}
