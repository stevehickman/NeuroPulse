package life.neurone.shared.ui

import androidx.compose.material3.AlertDialog
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import kotlinx.coroutines.launch
import life.neurone.shared.resources.*
import life.neurone.shared.session.UhdrFolder
import life.neurone.shared.session.deleteRecordings
import life.neurone.shared.session.recordingNames
import org.jetbrains.compose.resources.stringResource

// Deleting the EEG recordings on this device, as an act of its own (REQ-SW03-37 (b); OI-PRIV-80, the principal, 2026-12-01).
// Withdrawing consent to process EEG data acts from then on only, so deleting what was already recorded is a separate decision,
// reached from EEG recordings in Settings whether or not consent is given, and it changes no consent. The confirmation says what
// goes (every recording in the app's UHDR folder) and what does not (the headset's copies and any backup's), and nothing is
// deleted until the person confirms.

private enum class DeleteStep { Loading, None, Confirm, Deleted, NotAllDeleted }

/** Asks before deleting every recording in [folder], the app's UHDR folder, and reports what happened. */
@Composable
fun EegRecordingsDeleteDialog(folder: UhdrFolder, onDismiss: () -> Unit) {
    var step by remember(folder) { mutableStateOf(DeleteStep.Loading) }
    LaunchedEffect(folder) {
        val held = runCatching { folder.recordingNames().size }.getOrDefault(0)
        step = if (held > 0) DeleteStep.Confirm else DeleteStep.None
    }
    var busy by remember { mutableStateOf(false) }
    val scope = rememberCoroutineScope()

    AlertDialog(
        onDismissRequest = { if (!busy) onDismiss() },
        title = { Text(stringResource(Res.string.eeg_recordings_delete_title)) },
        text = {
            when (step) {
                DeleteStep.Loading -> Unit
                DeleteStep.None -> Text(stringResource(Res.string.eeg_recordings_none))
                DeleteStep.Confirm ->
                    Text(stringResource(Res.string.eeg_recordings_delete_confirm), style = MaterialTheme.typography.bodyMedium)
                DeleteStep.Deleted -> Text(stringResource(Res.string.eeg_recordings_deleted))
                DeleteStep.NotAllDeleted -> Text(stringResource(Res.string.eeg_recordings_delete_failed))
            }
        },
        confirmButton = {
            if (step == DeleteStep.Confirm) {
                TextButton(enabled = !busy, onClick = {
                    busy = true
                    scope.launch {
                        val left = folder.deleteRecordings()
                        step = if (left == 0) DeleteStep.Deleted else DeleteStep.NotAllDeleted
                        busy = false
                    }
                }) { Text(stringResource(Res.string.eeg_recordings_delete_confirm_button)) }
            }
        },
        dismissButton = {
            TextButton(enabled = !busy, onClick = onDismiss) {
                Text(stringResource(if (step == DeleteStep.Confirm) Res.string.common_cancel else Res.string.common_close))
            }
        },
    )
}
