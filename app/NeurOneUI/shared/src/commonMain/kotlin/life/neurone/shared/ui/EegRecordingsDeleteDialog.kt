package life.neurone.shared.ui

import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.height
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
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import kotlinx.coroutines.launch
import life.neurone.shared.migration.BackupRecordingsRemoval
import life.neurone.shared.migration.FolderRemoval
import life.neurone.shared.resources.*
import life.neurone.shared.session.UhdrFolder
import life.neurone.shared.session.allRecordingFiles
import life.neurone.shared.session.deleteRecordings
import org.jetbrains.compose.resources.stringResource

// Deleting the EEG recordings on this device, as an act of its own (REQ-SW03-37 (b); OI-PRIV-80, the principal, 2026-12-01).
// Withdrawing consent to process EEG data acts from then on only, so deleting what was already recorded is a separate decision,
// reached from EEG recordings in Settings whether or not consent is given, and it changes no consent. Deleting also removes the
// recordings from every folder backup the app can open (OI-PRIV-80 (2), the principal, 2026-12-11, option B). The confirmation says
// what goes and what does not (the headset's copies, a folder the app no longer uses), nothing is deleted until the person confirms,
// and the result says, for each folder backup, whether the recordings were removed from it or are still there, and why.

private sealed interface DeleteStep {
    data object Loading : DeleteStep
    data object None : DeleteStep
    data object Confirm : DeleteStep

    /** [left] as `deleteRecordings` counts it, or null when only the backups were tried again; what each folder backup did. */
    class Result(val left: Int?, val backups: List<FolderRemoval>) : DeleteStep
}

/**
 * Asks before deleting every recording in [folder], the app's UHDR folder, removes them from the folder backups [backups] can open, and
 * reports what happened. With [backupsOnly] it deletes nothing on this device: it tries again to remove the recordings already deleted
 * from the backups that still hold them (the Settings line that says some do).
 */
@Composable
fun EegRecordingsDeleteDialog(
    folder: UhdrFolder,
    onDismiss: () -> Unit,
    backups: BackupRecordingsRemoval? = null,
    backupsOnly: Boolean = false,
) {
    var step by remember(folder) { mutableStateOf<DeleteStep>(DeleteStep.Loading) }
    var busy by remember { mutableStateOf(false) }
    LaunchedEffect(folder) {
        step = if (backupsOnly) {
            DeleteStep.Result(null, backups?.retry().orEmpty())
        } else {
            val held = runCatching { folder.allRecordingFiles().size }.getOrDefault(0)
            if (held > 0) DeleteStep.Confirm else DeleteStep.None
        }
    }
    val scope = rememberCoroutineScope()

    AlertDialog(
        onDismissRequest = { if (!busy) onDismiss() },
        title = {
            Text(stringResource(if (backupsOnly) Res.string.eeg_recordings_backup_title else Res.string.eeg_recordings_delete_title))
        },
        text = {
            when (val s = step) {
                DeleteStep.Loading -> Unit
                DeleteStep.None -> Text(stringResource(Res.string.eeg_recordings_none))
                DeleteStep.Confirm ->
                    Text(stringResource(Res.string.eeg_recordings_delete_confirm), style = MaterialTheme.typography.bodyMedium)
                is DeleteStep.Result -> Column {
                    when (s.left) {
                        null -> Unit
                        0 -> Text(stringResource(Res.string.eeg_recordings_deleted))
                        else -> Text(stringResource(Res.string.eeg_recordings_delete_failed))
                    }
                    val said = s.backups.filter { it !is FolderRemoval.NothingThere }
                    if (s.left == null && said.isEmpty()) Text(stringResource(Res.string.eeg_recordings_backup_clear))
                    for (reached in said) {
                        Spacer(Modifier.height(8.dp))
                        BackupLine(reached, enabled = !busy) {
                            val folderId = reached.folder
                            busy = true
                            scope.launch {
                                val after = backups?.removeAll(folderId) ?: reached
                                step = DeleteStep.Result(s.left, s.backups.map { if (it.folder == folderId) after else it })
                                busy = false
                            }
                        }
                    }
                }
            }
        },
        confirmButton = {
            if (step == DeleteStep.Confirm) {
                TextButton(enabled = !busy, onClick = {
                    busy = true
                    scope.launch {
                        val done = folder.deleteRecordings(backups)
                        step = DeleteStep.Result(done.left, done.backups)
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

/** What deleting did in one folder backup; a locked one offers to remove all of its recordings ([onRemoveAll]). */
@Composable
private fun BackupLine(reached: FolderRemoval, enabled: Boolean, onRemoveAll: () -> Unit) {
    when (reached) {
        is FolderRemoval.NothingThere -> Unit
        is FolderRemoval.Removed -> Text(stringResource(Res.string.eeg_recordings_backup_removed, reached.label))
        is FolderRemoval.NotReached -> Text(stringResource(Res.string.eeg_recordings_backup_not_reached))
        is FolderRemoval.NotInUse -> Text(stringResource(Res.string.eeg_recordings_backup_not_in_use))
        is FolderRemoval.Locked -> Column {
            Text(stringResource(Res.string.eeg_recordings_backup_locked, reached.label))
            TextButton(enabled = enabled, onClick = onRemoveAll) { Text(stringResource(Res.string.eeg_recordings_backup_remove_all_button)) }
        }
    }
}
