package life.neurone.shared.ui

import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Surface
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.unit.dp
import androidx.compose.ui.window.Dialog
import androidx.compose.ui.window.DialogProperties
import life.neurone.core.consent.TreatmentConsentStore
import life.neurone.core.protocol.NPModalityTier
import life.neurone.core.protocol.NPModalityType
import life.neurone.core.protocol.tier
import life.neurone.shared.resources.*
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource

/**
 * The one consent to treatment, for every modality (`NP-SW-001` `SWR-TC-01`, `SWR-TC-03`; the principal, 2026-12-03). It says what
 * is known about each modality, grouped by modality (`NP-IFU-001` IFU-34 to IFU-49), and the person either consents in general or
 * chooses modality by modality. [focus] are modalities a refused protocol needs; they are marked so the person finds them.
 */
@Composable
fun TreatmentConsentScreen(
    store: TreatmentConsentStore,
    onDone: () -> Unit,
    modifier: Modifier = Modifier,
    focus: List<NPModalityType> = emptyList(),
) {
    // Read again after a lock or an unlock: a locked store shows nothing and takes no grant (`SWR-TC-02` (b)).
    var revision by remember { mutableStateOf(0) }
    DisposableEffect(store) {
        val remove = store.onChanged { revision++ }
        onDispose { remove() }
    }
    val readable = revision >= 0 && store.isReadable
    var all by remember(readable) { mutableStateOf(store.consentedToAll) }
    var chosen by remember(readable) {
        mutableStateOf(NPModalityType.entries.filter { store.consent?.modalities?.contains(it.rawValue) == true }.toSet())
    }

    Column(modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(24.dp).testTag("treatment_consent")) {
        Text(stringResource(Res.string.treatment_consent_title), style = MaterialTheme.typography.headlineMedium)
        Spacer(Modifier.height(12.dp))
        Text(stringResource(Res.string.treatment_consent_intro), style = MaterialTheme.typography.bodyMedium)
        Spacer(Modifier.height(16.dp))

        if (!readable) {
            Text(stringResource(Res.string.treatment_consent_locked), style = MaterialTheme.typography.bodyMedium)
            Spacer(Modifier.height(16.dp))
            TextButton(onClick = onDone) { Text(stringResource(Res.string.common_cancel)) }
            return@Column
        }

        Card(Modifier.fillMaxWidth()) {
            Column(Modifier.padding(16.dp)) {
                Text(stringResource(Res.string.treatment_consent_general_title), style = MaterialTheme.typography.titleMedium)
                Spacer(Modifier.height(6.dp))
                Text(stringResource(Res.string.treatment_consent_general_issues), style = MaterialTheme.typography.bodyMedium)
            }
        }
        Spacer(Modifier.height(16.dp))

        Row(verticalAlignment = Alignment.CenterVertically) {
            Column(Modifier.weight(1f)) {
                Text(stringResource(Res.string.treatment_consent_all), style = MaterialTheme.typography.titleMedium)
                Text(stringResource(Res.string.treatment_consent_all_hint), style = MaterialTheme.typography.bodySmall)
            }
            Switch(checked = all, onCheckedChange = { all = it }, modifier = Modifier.testTag("treatment_consent_all"))
        }
        Spacer(Modifier.height(16.dp))

        for (modality in NPModalityType.entries) {
            val focused = modality in focus
            Card(
                Modifier.fillMaxWidth().padding(vertical = 6.dp),
                border = if (focused) BorderStroke(2.dp, MaterialTheme.colorScheme.primary) else null,
            ) {
                Column(Modifier.padding(16.dp)) {
                    Text(stringResource(modalityNameRes(modality)), style = MaterialTheme.typography.titleMedium)
                    if (modality.tier == NPModalityTier.T2) {
                        Text(stringResource(Res.string.treatment_consent_pro_only), style = MaterialTheme.typography.labelSmall)
                    }
                    Spacer(Modifier.height(6.dp))
                    Text(stringResource(treatmentIssuesRes(modality)), style = MaterialTheme.typography.bodyMedium)
                    Spacer(Modifier.height(8.dp))
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        Text(stringResource(Res.string.treatment_consent_modality_switch), Modifier.weight(1f))
                        Switch(
                            checked = all || modality in chosen,
                            enabled = !all,
                            onCheckedChange = { on -> chosen = if (on) chosen + modality else chosen - modality },
                            modifier = Modifier.testTag(CONSENT_SWITCH_TAG_PREFIX + modality.rawValue),
                        )
                    }
                }
            }
        }

        Spacer(Modifier.height(16.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Button(onClick = { if (store.record(all, chosen)) onDone() }, modifier = Modifier.testTag("treatment_consent_save")) {
                Text(stringResource(Res.string.treatment_consent_save))
            }
            TextButton(onClick = onDone) { Text(stringResource(Res.string.common_cancel)) }
        }
    }
}

/** The consent screen as a full-screen dialog, for where a refused protocol sends the person (`SWR-TC-04` (a)). */
@Composable
fun TreatmentConsentDialog(store: TreatmentConsentStore, focus: List<NPModalityType>, onDone: () -> Unit) {
    Dialog(onDismissRequest = onDone, properties = DialogProperties(usePlatformDefaultWidth = false)) {
        Surface(Modifier.fillMaxSize()) {
            TreatmentConsentScreen(store = store, onDone = onDone, focus = focus)
        }
    }
}

/** A one-line summary of the person's treatment consent, for Settings. */
@Composable
fun treatmentConsentSummary(store: TreatmentConsentStore): String = stringResource(
    when {
        store.consentedToAll -> Res.string.treatment_consent_summary_all
        NPModalityType.entries.any { store.isConsented(it) } -> Res.string.treatment_consent_summary_some
        else -> Res.string.treatment_consent_summary_none
    },
)

/** What is known about each modality (`TREATMENT_CONSENT_ISSUES_<ID>`; `NP-IFU-001` IFU-35 to IFU-49). */
internal fun treatmentIssuesRes(type: NPModalityType): StringResource =
    when (type) {
        NPModalityType.PBM_TRANSCRANIAL -> Res.string.treatment_consent_issues_pbm_transcranial
        NPModalityType.PBM_INTRANASAL -> Res.string.treatment_consent_issues_pbm_intranasal
        NPModalityType.EEG_NEUROFEEDBACK -> Res.string.treatment_consent_issues_eeg_neurofeedback
        NPModalityType.BES_TACS -> Res.string.treatment_consent_issues_bes_tacs
        NPModalityType.TDCS -> Res.string.treatment_consent_issues_tdcs
        NPModalityType.VNS_HRV -> Res.string.treatment_consent_issues_vns_hrv
        NPModalityType.AUDIO_ENTRAINMENT -> Res.string.treatment_consent_issues_audio_entrainment
        NPModalityType.VISUAL_STIMULATION -> Res.string.treatment_consent_issues_visual_stimulation
        NPModalityType.QEEG_21CH -> Res.string.treatment_consent_issues_qeeg_21ch
        NPModalityType.TMS -> Res.string.treatment_consent_issues_tms
        NPModalityType.PBM_DEEP_1170NM -> Res.string.treatment_consent_issues_pbm_deep_1170nm
        NPModalityType.CLINICAL_TACS -> Res.string.treatment_consent_issues_clinical_tacs
        NPModalityType.HD_TDCS -> Res.string.treatment_consent_issues_hd_tdcs
        NPModalityType.CERVICAL_VNS -> Res.string.treatment_consent_issues_cervical_vns
        NPModalityType.VIBROTACTILE_40HZ -> Res.string.treatment_consent_issues_vibrotactile_40hz
    }

/** The test tag prefix of each modality's switch; the tag ends with the modality's `.npps` token. */
internal const val CONSENT_SWITCH_TAG_PREFIX = "treatment_consent_"
