package life.neurone.shared.ui

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.Checkbox
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import org.jetbrains.compose.resources.stringResource
import androidx.compose.ui.unit.dp
import life.neurone.shared.resources.Res
import life.neurone.shared.resources.*

/**
 * Minimum age gate — parity with AgeGateView.swift of the retired SwiftUI app (NP-PRIV-001 Rev B
 * MEDIUM-03). Must appear before ANY screen that collects or displays
 * personal data. Checkbox is never pre-ticked; Continue is disabled until
 * checked. The minimum age is 18 (the principal, 2026-12-27), the same as the treatment consent screen and the
 * intended users in NP-RM-001 §6.1. OI-PA-01 (legal counsel confirms it) remains open.
 */
@Composable
fun AgeGateScreen(onConfirmed: () -> Unit) {
    var checked by remember { mutableStateOf(false) }
    var showUnderMinimum by remember { mutableStateOf(false) }

    if (showUnderMinimum) {
        UnderMinimumAgeScreen(onBack = { showUnderMinimum = false })
        return
    }

    Column(
        modifier = Modifier.fillMaxSize().padding(24.dp).verticalScroll(rememberScrollState()),
        verticalArrangement = Arrangement.Center,
    ) {
        Text(stringResource(Res.string.setup_title_welcome), style = MaterialTheme.typography.headlineMedium)
        Spacer(Modifier.height(16.dp))
        Text(
            stringResource(Res.string.age_neurone_is_designed_for_adults) +
                stringResource(Res.string.age_please_confirm_your_age_to_continue),
            style = MaterialTheme.typography.bodyLarge,
        )
        Spacer(Modifier.height(24.dp))
        Row(verticalAlignment = Alignment.CenterVertically) {
            Checkbox(checked = checked, onCheckedChange = { checked = it })
            Text(stringResource(Res.string.age_gate_declaration))
        }
        Spacer(Modifier.height(24.dp))
        Button(onClick = onConfirmed, enabled = checked) {
            Text(stringResource(Res.string.setup_continue_button))
        }
        Spacer(Modifier.height(8.dp))
        TextButton(onClick = { showUnderMinimum = true }) { Text(stringResource(Res.string.age_gate_under_minimum)) }
    }
}

/**
 * Shown when a user indicates they are under 18 — parity with Under16View of the retired SwiftUI app. NeurOne
 * onboarding does not proceed for users under 18; legal confirmation of the
 * age threshold is OI-PA-01.
 */
@Composable
fun UnderMinimumAgeScreen(onBack: () -> Unit) {
    Column(
        modifier = Modifier.fillMaxSize().padding(24.dp).verticalScroll(rememberScrollState()),
        verticalArrangement = Arrangement.Center,
    ) {
        Text(stringResource(Res.string.age_thanks_for_your_interest), style = MaterialTheme.typography.headlineMedium)
        Spacer(Modifier.height(16.dp))
        Text(
            stringResource(Res.string.age_neurone_is_intended_for_adults) +
                stringResource(Res.string.age_up_a_device_for_younger_users_at_this_time_i) +
                stringResource(Res.string.age_back_and_confirm_your_age),
            style = MaterialTheme.typography.bodyLarge,
        )
        Spacer(Modifier.height(24.dp))
        TextButton(onClick = onBack) { Text(stringResource(Res.string.consent_back_button)) }
    }
}

/**
 * Biometric data written release — parity with the BIPA consent flow of the retired SwiftUI app
 * (NP-PRIV-001 Rev B HIGH-01). Shown to ALL users regardless of location
 * (OI-PA-03 resolution: locale gate removed). EEG neurofeedback and
 * closed-loop adaptive stimulation stay disabled until accepted.
 *
 * The person must answer: there is no skip, and declining is as explicit as agreeing (ISC-88 of the retired SwiftUI app). A decline leaves the
 * app usable without EEG, and the release can be given later from Settings.
 */
@Composable
fun BipaConsentScreen(onAccepted: () -> Unit, onDeclined: () -> Unit) {
    var checked by remember { mutableStateOf(false) }

    Column(
        modifier = Modifier.fillMaxSize().padding(24.dp).verticalScroll(rememberScrollState()),
        verticalArrangement = Arrangement.Center,
    ) {
        Text(stringResource(Res.string.age_your_brainwave_data), style = MaterialTheme.typography.headlineMedium)
        Spacer(Modifier.height(16.dp))
        Text(
            stringResource(Res.string.age_neurone_records_eeg_brainwave_signals_during) +
                stringResource(Res.string.age_biometric_information_your_recordings_are_en) +
                stringResource(Res.string.age_only_you_hold_neurone_cannot_read_them_ever) +
                stringResource(Res.string.age_retention_your_recordings_stay_on_your_devic) +
                stringResource(Res.string.age_withdrawing_this_release_stops_new_recordings) +
                stringResource(Res.string.age_neurone_s_biometric_data_retention_and_destr) +
                stringResource(Res.string.age_neurone_life_biometric_policy) +
                stringResource(Res.string.age_by_continuing_you_provide_written_release_fo) +
                stringResource(Res.string.age_on_your_device_for_session_delivery_and_neur),
            style = MaterialTheme.typography.bodyLarge,
        )
        // What NeurOne will not do with the data: BIPA 15(b) asks for it in the written release, and the SwiftUI release had it
        // (`REQ-ONBOARD-03`). Without it, deleting that app would drop the disclosure.
        Spacer(Modifier.height(16.dp))
        Text(stringResource(Res.string.bipa_step3_limits_heading), style = MaterialTheme.typography.titleSmall)
        Text("\u2022 " + stringResource(Res.string.bipa_step3_limit_1), style = MaterialTheme.typography.bodyLarge)
        Text("\u2022 " + stringResource(Res.string.bipa_step3_limit_2), style = MaterialTheme.typography.bodyLarge)
        Spacer(Modifier.height(24.dp))
        Row(verticalAlignment = Alignment.CenterVertically) {
            Checkbox(checked = checked, onCheckedChange = { checked = it })
            Text(stringResource(Res.string.age_i_have_read_and_agree_to_the_biometric_data))
        }
        Spacer(Modifier.height(24.dp))
        Button(onClick = onAccepted, enabled = checked) {
            Text(stringResource(Res.string.age_agree_and_continue))
        }
        OutlinedButton(onClick = onDeclined) {
            Text(stringResource(Res.string.bipa_step4_decline_button))
        }
        Spacer(Modifier.height(16.dp))
        Text(
            stringResource(Res.string.regulatory_footer),
            style = MaterialTheme.typography.bodySmall,
        )
    }
}
