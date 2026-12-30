package life.neurone.shared.ui

import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.runtime.withFrameNanos
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import kotlinx.coroutines.launch
import life.neurone.shared.AppServices
import life.neurone.shared.KeepOffScreenCapture
import life.neurone.shared.migration.MessageGroup
import life.neurone.shared.migration.OwnerBackupModel
import life.neurone.shared.migration.OwnerBackupStep
import life.neurone.shared.migration.OwnerBundleResult
import life.neurone.shared.migration.OwnerRestoreModel
import life.neurone.shared.migration.OwnerRestoreStep
import life.neurone.shared.resources.*
import org.jetbrains.compose.resources.stringResource

// The warranty owner's backup and restore (REQ-SHDR-10 (t)), opened from the owner's page. They draw the step their model is on.
// They show the place the install's backups are kept and offer no way to change it: that choice is also a person's.

@Composable
internal fun OwnerBackupScreen(
    app: AppServices,
    onDone: () -> Unit,
    modifier: Modifier = Modifier,
    /** The first backup of someone who has just taken the role over ([OwnerTakeOverScreen]). */
    first: Boolean = false,
) {
    val transfer = app.platform.rememberFileTransfer()
    val place by app.backupPlace.collectAsState()
    val me by app.openProfile.idFlow.collectAsState()
    val model = remember(place, transfer, me) {
        val holder = me
        OwnerBackupModel(
            app.ownerBackup, place, transfer,
            firstOwed = { app.ownerHandOver.owesFirstBackup(holder) }, onMade = { app.ownerHandOver.firstBackupMade(holder) },
        )
    }
    val step by model.step.collectAsState()
    val scope = rememberCoroutineScope()

    Column(modifier = modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(24.dp)) {
        Text(stringResource(Res.string.warranty_owner_backup_screen_title), style = MaterialTheme.typography.headlineMedium)
        Spacer(Modifier.height(8.dp))
        if (first) {
            Text(stringResource(Res.string.warranty_owner_take_over_backup), style = MaterialTheme.typography.bodyMedium)
            Spacer(Modifier.height(8.dp))
        }
        Text(stringResource(Res.string.warranty_owner_backup_intro), style = MaterialTheme.typography.bodyMedium)
        Spacer(Modifier.height(16.dp))
        when (val s = step) {
            OwnerBackupStep.Choose -> {
                model.place?.let {
                    Button(onClick = { scope.launch { model.toPlace() } }) { Text(stringResource(Res.string.warranty_owner_backup_to_place, it.label)) }
                    Spacer(Modifier.height(8.dp))
                }
                if (model.offersFile) {
                    OutlinedButton(onClick = { scope.launch { model.toFile() } }) { Text(stringResource(Res.string.warranty_owner_backup_to_file)) }
                }
                if (model.place == null && !model.offersFile) Text(stringResource(Res.string.migration_backup_no_place))
            }
            OwnerBackupStep.Running -> Busy(Res.string.migration_backup_running)
            OwnerBackupStep.AskReplace -> {
                Text(stringResource(Res.string.migration_reason_owner_bundle_present))
                Spacer(Modifier.height(8.dp))
                Text(stringResource(Res.string.warranty_owner_backup_replace_warning))
                Spacer(Modifier.height(8.dp))
                OutlinedButton(onClick = { scope.launch { model.replace() } }) { Text(stringResource(Res.string.warranty_owner_backup_replace)) }
            }
            is OwnerBackupStep.SaveFile -> {
                Text(stringResource(Res.string.warranty_owner_backup_file_ready))
                Spacer(Modifier.height(8.dp))
                Button(onClick = { scope.launch { model.saveFile() } }) { Text(stringResource(Res.string.migration_file_save)) }
                if (s.notSaved) Text(stringResource(Res.string.migration_file_not_saved), color = MaterialTheme.colorScheme.error)
            }
            is OwnerBackupStep.Done -> {
                Text(stringResource(Res.string.migration_backup_done_title), style = MaterialTheme.typography.titleMedium)
                s.place?.let { Text(stringResource(Res.string.migration_backup_place, it)) }
                Text(stringResource(Res.string.warranty_owner_backup_done_body))
            }
            is OwnerBackupStep.Stopped -> {
                Text(stringResource(Res.string.migration_backup_failed_title), style = MaterialTheme.typography.titleMedium)
                Text(whyStopped(s.why))
            }
        }
        Spacer(Modifier.height(24.dp))
        OutlinedButton(
            enabled = step != OwnerBackupStep.Running,
            onClick = { if (step is OwnerBackupStep.Choose || step is OwnerBackupStep.Done) onDone() else model.back() },
        ) { Text(stringResource(Res.string.common_back)) }
    }
}

@Composable
internal fun OwnerRestoreScreen(app: AppServices, onDone: () -> Unit, onRestored: () -> Unit, modifier: Modifier = Modifier) {
    // The code is typed here (REQ-SW03-36 (b)).
    KeepOffScreenCapture()
    val transfer = app.platform.rememberFileTransfer()
    val place by app.backupPlace.collectAsState()
    val model = remember(place, transfer) { OwnerRestoreModel(app.ownerBackup, place, transfer) }
    val step by model.step.collectAsState()
    val scope = rememberCoroutineScope()
    // Kept over a refused code, so the owner corrects what they typed, and over nothing else.
    var typed by remember(model) { mutableStateOf("") }

    Column(modifier = modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(24.dp)) {
        Text(stringResource(Res.string.warranty_owner_restore_title), style = MaterialTheme.typography.headlineMedium)
        Spacer(Modifier.height(8.dp))
        if (step !is OwnerRestoreStep.Done) {
            Text(stringResource(Res.string.warranty_owner_restore_intro), style = MaterialTheme.typography.bodyMedium)
            Spacer(Modifier.height(16.dp))
        }
        when (val s = step) {
            is OwnerRestoreStep.Choose -> {
                model.place?.let {
                    Button(onClick = { model.fromPlace() }) { Text(stringResource(Res.string.warranty_owner_restore_from_place, it.label)) }
                    Spacer(Modifier.height(8.dp))
                }
                if (model.offersFile) {
                    OutlinedButton(onClick = { scope.launch { model.fromFile() } }) { Text(stringResource(Res.string.migration_file_open)) }
                }
                if (s.noFile) Text(stringResource(Res.string.migration_file_not_opened), style = MaterialTheme.typography.bodySmall)
                if (model.place == null && !model.offersFile) Text(stringResource(Res.string.migration_backup_no_place))
            }
            is OwnerRestoreStep.EnterCode -> {
                OutlinedTextField(
                    value = typed,
                    onValueChange = { typed = it },
                    label = { Text(stringResource(Res.string.migration_restore_code_label)) },
                    isError = s.problem != null,
                    supportingText = if (s.problem != null) ({ ProblemText(s.problem) }) else null,
                    singleLine = true,
                    modifier = Modifier.fillMaxWidth(),
                )
                Spacer(Modifier.height(8.dp))
                Button(
                    onClick = {
                        scope.launch {
                            // Two frames: the first may already be under way with the step before.
                            model.submit(typed) { repeat(2) { withFrameNanos {} } }
                            val ended = model.step.value
                            if (ended !is OwnerRestoreStep.EnterCode) typed = ""
                            if (ended is OwnerRestoreStep.Done && !ended.empty) onRestored()
                        }
                    },
                ) { Text(stringResource(Res.string.migration_restore_button)) }
            }
            OwnerRestoreStep.Running -> Busy(Res.string.migration_restore_running)
            is OwnerRestoreStep.Done -> if (s.empty) {
                Text(stringResource(Res.string.warranty_owner_restore_empty))
            } else {
                Text(stringResource(Res.string.migration_restore_done_title), style = MaterialTheme.typography.titleMedium)
                Text(stringResource(Res.string.warranty_owner_restore_done_body))
                Spacer(Modifier.height(8.dp))
                Text(stringResource(Res.string.warranty_owner_restore_other_device))
            }
            is OwnerRestoreStep.Stopped -> {
                Text(stringResource(Res.string.migration_restore_failed_title), style = MaterialTheme.typography.titleMedium)
                Text(whyStopped(s.why))
            }
        }
        Spacer(Modifier.height(24.dp))
        OutlinedButton(
            enabled = step != OwnerRestoreStep.Running,
            onClick = {
                typed = ""
                if (step is OwnerRestoreStep.Choose || step is OwnerRestoreStep.Done) onDone() else model.back()
            },
        ) { Text(stringResource(Res.string.common_back)) }
    }
}

@Composable
private fun whyStopped(why: OwnerBundleResult): String = when (why) {
    is OwnerBundleResult.Failed -> words(MessageGroup.REASONS, why.reason)
    OwnerBundleResult.CannotKeep -> stringResource(Res.string.warranty_owner_backup_unavailable)
    OwnerBundleResult.NoCode -> stringResource(Res.string.warranty_owner_backup_needs_code)
    else -> words(MessageGroup.REASONS, "step_failed")
}
