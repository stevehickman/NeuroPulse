package life.neurone.shared.ui

import androidx.compose.material3.AlertDialog
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import life.neurone.shared.resources.*
import org.jetbrains.compose.resources.stringResource

// What withdrawing the biometric (EEG) release does, and what it does not (REQ-SW03-37 (a); NP-PRIV-ANALYSIS-006 F-16; OI-PRIV-80).
// The principal ruled 2026-12-01 that withdrawing consent to process EEG data acts from then on only: it does not touch recordings
// already made, and deleting them is a separate act the person takes on its own (EegRecordingsDeleteDialog, under EEG recordings in
// Settings). So this dialog deletes nothing and offers no deletion: it says what stopped, what stays, and where deleting is done.

/** Shown once the EEG release is withdrawn. */
@Composable
fun EegRevokedDialog(onDismiss: () -> Unit) {
    AlertDialog(
        onDismissRequest = onDismiss,
        title = { Text(stringResource(Res.string.eeg_revoked_title)) },
        text = { Text(stringResource(Res.string.eeg_revoked_body), style = MaterialTheme.typography.bodyMedium) },
        confirmButton = {
            TextButton(onClick = onDismiss) { Text(stringResource(Res.string.common_close)) }
        },
    )
}
