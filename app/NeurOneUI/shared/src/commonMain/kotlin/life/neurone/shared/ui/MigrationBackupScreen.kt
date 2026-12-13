package life.neurone.shared.ui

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
import androidx.compose.material3.Checkbox
import androidx.compose.material3.TextButton
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.input.PasswordVisualTransformation
import androidx.compose.ui.unit.dp
import kotlinx.coroutines.launch
import life.neurone.shared.KeepOffScreenCapture
import life.neurone.shared.AppServices
import life.neurone.shared.MigrationPlace
import life.neurone.shared.migration.BackupKind
import life.neurone.shared.migration.BackupStep
import life.neurone.shared.migration.LIST_MARK
import life.neurone.shared.migration.MessageGroup
import life.neurone.shared.migration.MigrationBackupModel
import life.neurone.shared.migration.PortableFilePlace
import life.neurone.shared.migration.ScheduledBackup
import life.neurone.shared.migration.StorageCheck
import life.neurone.shared.migration.WaveformBackupResult
import life.neurone.shared.migration.SecretProblem
import life.neurone.shared.resources.*
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource

// Back up, or move to a new phone (SWR-MG-02, SWR-MG-03; issue #569 package 6o). The screen draws the step the model is on and
// says what the chosen kind leaves out BEFORE the backup is made. It decides nothing: which items a kind carries, what a
// secret must be and what ends a backup are the shared core's, and every word it shows for them is a locale key the core names.

/** The recovery code as the backup and the direct move show it, for a test to find. */
const val RECOVERY_CODE_TAG = "recovery_code"

@Composable
fun MigrationBackupScreen(
    app: AppServices,
    onDone: () -> Unit,
    modifier: Modifier = Modifier,
    /** Back up into this place instead of the host's own: the bundle for a direct move to another phone (SWR-MG-10). */
    linkPlace: MigrationPlace? = null,
    /** With [linkPlace]: what the person does once the backup is made, which is to be shown the code. */
    onBackedUp: (() -> Unit)? = null,
) {
    // Kept out of screenshots, screen recording and the app switcher while on show (REQ-SW03-36 (b)).
    KeepOffScreenCapture()
    val transfer = app.platform.rememberFileTransfer()
    val hostPlace by app.backupPlace.collectAsState()
    val portable = remember(transfer, hostPlace == null) {
        if (linkPlace == null && hostPlace == null && transfer != null) PortableFilePlace(transfer) else null
    }
    val place = linkPlace ?: hostPlace ?: portable?.place
    // Automatic backup needs a place the app can write without a dialog: the host's own folder, not a saved file or a direct move.
    val unattended = portable == null && linkPlace == null && place != null
    val model = remember(place) {
        MigrationBackupModel(
            place, app.keyValueStore, app.migrationItems,
            scheduled = if (unattended) app.scheduledBackup else null,
            // A folder can hold the recordings beside the bundle; a saved file or a direct move holds the bundle alone.
            waveforms = if (unattended) app.waveformBackup else null,
            // A folder or a cloud account is an object store the check can probe; a saved file and a direct move are not.
            storageChecks = unattended,
        )
    }
    val step by model.step.collectAsState()
    val storage by model.storage.collectAsState()
    // Check the place when it is picked (and so again when the person picks another folder or account).
    LaunchedEffect(model) { model.checkStorage() }
    val scope = rememberCoroutineScope()
    // A move to another phone is a migration and nothing else: there is no kind to choose.
    LaunchedEffect(model) { if (linkPlace != null) model.chooseKind(BackupKind.MIGRATE) }

    Column(modifier = modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(24.dp)) {
        Text(stringResource(Res.string.migration_backup_title), style = MaterialTheme.typography.headlineMedium)
        Spacer(Modifier.height(8.dp))
        Text(stringResource(Res.string.migration_backup_intro), style = MaterialTheme.typography.bodyMedium)
        // Where to keep it, when a cloud account could be chosen (SWR-MG-21); a direct move to another phone has no choice.
        if (linkPlace == null) BackupDestinationRow(app)
        if (place != null && portable == null && linkPlace == null) {
            Spacer(Modifier.height(4.dp))
            Text(stringResource(Res.string.migration_backup_place, place.label), style = MaterialTheme.typography.bodySmall)
            // A folder whose files show when they were written (Android's folder dialog) is said before any backup is made, so the person
            // chooses the place knowing it (`REQ-SW03-29` (f); the principal, 2026-12-11, `OI-BACKUP-02` A).
            if (place.showsWriteTimes) {
                Text(stringResource(Res.string.migration_backup_folder_shows_times), style = MaterialTheme.typography.bodySmall)
            }
            BackupFolderRow(app)
            storage?.let { StorageCheckNote(it) }
            AutomaticBackupStatus(app)
        }
        Spacer(Modifier.height(16.dp))

        when (val s = step) {
            BackupStep.NoPlace -> Text(stringResource(Res.string.migration_backup_no_place))
            BackupStep.ChooseKind -> {
                if (model.canMigrate) {
                    KindCard(Res.string.migration_backup_kind_migrate_title, Res.string.migration_backup_kind_migrate_body) {
                        model.chooseKind(BackupKind.MIGRATE)
                    }
                } else {
                    // The core withholds this place from a migration; say so rather than offer what would be refused.
                    Text(words(MessageGroup.PROBE, "backup_only"), style = MaterialTheme.typography.bodySmall)
                }
                if (linkPlace == null) {
                    Spacer(Modifier.height(12.dp))
                    KindCard(Res.string.migration_backup_kind_uhdr_title, Res.string.migration_backup_kind_uhdr_body) {
                        model.chooseKind(BackupKind.UHDR)
                    }
                }
            }
            is BackupStep.Preview -> {
                ItemList(Res.string.migration_backup_carried_title, s.preview.carried)
                ItemList(Res.string.migration_backup_left_out_title, s.preview.omitted)
                ItemList(Res.string.migration_backup_never_moved_title, s.preview.neverMoved)
                ItemList(Res.string.migration_backup_not_sorted_title, s.preview.notYetSorted)
                Spacer(Modifier.height(16.dp))
                Button(onClick = { model.continueToMethod() }) { Text(stringResource(Res.string.migration_backup_continue)) }
            }
            is BackupStep.ChooseMethod -> {
                Text(stringResource(Res.string.migration_backup_method_title), style = MaterialTheme.typography.titleMedium)
                Spacer(Modifier.height(12.dp))
                if (unattended && s.preview.kind == BackupKind.UHDR) AutomaticBackupChoice(model)
                Button(onClick = { model.useRecoveryCode() }) { Text(stringResource(Res.string.migration_backup_method_code)) }
                Spacer(Modifier.height(8.dp))
                OutlinedButton(onClick = { model.usePassphrase() }) {
                    Text(stringResource(Res.string.migration_backup_method_passphrase))
                }
            }
            is BackupStep.ShowCode -> {
                var saved by remember(s.code) { mutableStateOf(false) }
                Text(stringResource(Res.string.migration_backup_code_title), style = MaterialTheme.typography.titleMedium)
                Text(stringResource(Res.string.migration_backup_code_body), style = MaterialTheme.typography.bodySmall)
                Spacer(Modifier.height(12.dp))
                // Not selectable (REQ-SW03-36 (a)): a copy would put the code, which with the backup opens all UHDR, in clipboard
                // history and clipboard sync. The person writes it down.
                Card(Modifier.fillMaxWidth()) {
                    Text(
                        s.code,
                        modifier = Modifier.padding(16.dp).testTag(RECOVERY_CODE_TAG),
                        style = MaterialTheme.typography.titleLarge,
                        fontFamily = FontFamily.Monospace,
                    )
                }
                Spacer(Modifier.height(12.dp))
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Checkbox(checked = saved, onCheckedChange = { saved = it })
                    Text(stringResource(Res.string.migration_backup_code_saved))
                }
                Spacer(Modifier.height(8.dp))
                Button(enabled = saved, onClick = { scope.launch { model.confirmCodeSaved() } }) {
                    Text(stringResource(Res.string.migration_backup_continue))
                }
            }
            is BackupStep.EnterPassphrase -> {
                var text by remember { mutableStateOf("") }
                OutlinedTextField(
                    value = text,
                    onValueChange = { text = it },
                    label = { Text(stringResource(Res.string.migration_backup_passphrase_label)) },
                    visualTransformation = PasswordVisualTransformation(),
                    isError = s.problem != null,
                    supportingText = if (s.problem != null) ({ ProblemText(s.problem) }) else null,
                    singleLine = true,
                    modifier = Modifier.fillMaxWidth(),
                )
                Spacer(Modifier.height(8.dp))
                Button(onClick = { scope.launch { model.submitPassphrase(text) } }) {
                    Text(stringResource(Res.string.migration_backup_continue))
                }
            }
            BackupStep.Running -> Busy(Res.string.migration_backup_running)
            is BackupStep.Done -> {
                Text(stringResource(Res.string.migration_backup_done_title), style = MaterialTheme.typography.titleMedium)
                Text(stringResource(Res.string.migration_backup_done_body, s.bundleHash.take(12)))
                ItemList(Res.string.migration_backup_carried_title, s.written)
                ItemList(Res.string.migration_backup_left_out_title, s.omitted)
                when (val w = s.waveforms) {
                    is WaveformBackupResult.Done -> {
                        Text(stringResource(Res.string.migration_backup_waveforms_done, w.total, w.written))
                        if (w.removed > 0) Text(stringResource(Res.string.migration_backup_waveforms_removed, w.removed))
                    }
                    WaveformBackupResult.Failed -> Text(stringResource(Res.string.migration_backup_waveforms_failed), color = MaterialTheme.colorScheme.error)
                    WaveformBackupResult.NothingToBackUp, null -> {}
                }
                if (onBackedUp != null) {
                    Spacer(Modifier.height(12.dp))
                    Button(onClick = onBackedUp) { Text(stringResource(Res.string.migration_link_show_code)) }
                }
                if (portable != null) {
                    var saved by remember { mutableStateOf<Boolean?>(null) }
                    Spacer(Modifier.height(12.dp))
                    Button(onClick = { scope.launch { saved = portable.saveBackup() } }) {
                        Text(stringResource(Res.string.migration_file_save))
                    }
                    saved?.let {
                        Text(stringResource(if (it) Res.string.migration_file_saved else Res.string.migration_file_not_saved))
                    }
                }
            }
            is BackupStep.Failed -> {
                Text(stringResource(Res.string.migration_backup_failed_title), style = MaterialTheme.typography.titleMedium)
                Text(words(MessageGroup.REASONS, s.reason))
            }
        }

        Spacer(Modifier.height(24.dp))
        OutlinedButton(
            onClick = {
                when (step) {
                    BackupStep.NoPlace, BackupStep.ChooseKind, is BackupStep.Done -> onDone()
                    BackupStep.Running -> {}
                    else -> model.back()
                }
            },
        ) { Text(stringResource(Res.string.common_back)) }
    }
}

@Composable
internal fun Busy(label: StringResource) {
    Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(12.dp)) {
        CircularProgressIndicator()
        Text(stringResource(label))
    }
}

@Composable
internal fun ProblemText(problem: SecretProblem) {
    val res = MigrationBackupModel.messageKey(problem.group, problem.reason)?.let(::migrationText)
    if (res != null) Text(stringResource(res, problem.minChars?.toString() ?: ""))
}

@Composable
private fun KindCard(title: StringResource, body: StringResource, onChoose: () -> Unit) {
    Card(Modifier.fillMaxWidth()) {
        Column(Modifier.padding(16.dp)) {
            Text(stringResource(title), style = MaterialTheme.typography.titleMedium)
            Text(stringResource(body), style = MaterialTheme.typography.bodySmall)
            Spacer(Modifier.height(8.dp))
            Button(onClick = onChoose) { Text(stringResource(Res.string.migration_backup_continue)) }
        }
    }
}

@Composable
internal fun ItemList(title: StringResource, codes: List<String>) {
    if (codes.isEmpty()) return
    Spacer(Modifier.height(12.dp))
    Text(stringResource(title), style = MaterialTheme.typography.titleSmall)
    codes.forEach { Text("$LIST_MARK " + words(MessageGroup.ITEMS, it), style = MaterialTheme.typography.bodyMedium) }
}

/** The words for a core code: its locale key from the core's table, found in the resources; the code itself if there is none. */
@Composable
internal fun words(group: MessageGroup, code: String): String {
    val res = MigrationBackupModel.messageKey(group, code)?.let(::migrationText)
    return if (res != null) stringResource(res) else code
}

/**
 * The choice to keep backing up, for a health-data backup into a place the app can write unattended. Offered only where the run keeps the
 * code or passphrase sealed; elsewhere the screen says why it is not (`SWR-MG-13` (e)), and the backup itself is still made.
 */
@Composable
internal fun AutomaticBackupChoice(model: MigrationBackupModel) {
    if (!model.automaticAvailable) {
        // The storage is not sealed on this run, so the code or passphrase would be kept in the clear.
        Text(stringResource(Res.string.migration_backup_auto_unavailable_unsealed), style = MaterialTheme.typography.bodySmall)
        Spacer(Modifier.height(12.dp))
        return
    }
    var keep by remember { mutableStateOf(model.keepAutomatic) }
    Row(verticalAlignment = Alignment.CenterVertically) {
        Checkbox(checked = keep, onCheckedChange = { keep = it; model.keepAutomatic = it })
        Text(stringResource(Res.string.migration_backup_auto_option))
    }
    Text(stringResource(Res.string.migration_backup_auto_option_note), style = MaterialTheme.typography.bodySmall)
    Spacer(Modifier.height(12.dp))
}

/** Whether the automatic backup is on and when it last ran, with the way to turn it off. Draws nothing when it is off. */
@Composable
internal fun AutomaticBackupStatus(app: AppServices) {
    val scheduled = app.scheduledBackup
    var on by remember { mutableStateOf(scheduled.isOn) }
    if (!on) return
    val last = scheduled.lastBackupSeconds?.let { kotlinx.datetime.Instant.fromEpochSeconds(it).toString().substringBefore('T') }
    Spacer(Modifier.height(8.dp))
    Text(
        if (last != null) stringResource(Res.string.migration_backup_auto_on, last) else stringResource(Res.string.migration_backup_auto_on_never),
        style = MaterialTheme.typography.bodySmall,
    )
    scheduled.lastFailure?.let { reason ->
        Text(
            if (reason == ScheduledBackup.WAVEFORMS_FAILED) stringResource(Res.string.migration_backup_auto_waveforms_failed)
            else stringResource(Res.string.migration_backup_auto_failed, words(MessageGroup.REASONS, reason)),
            style = MaterialTheme.typography.bodySmall,
        )
    }
    app.platform.loginItem?.let { LoginItemRow(it) }
    TextButton(onClick = { scheduled.turnOff(); on = false }) { Text(stringResource(Res.string.migration_backup_auto_off_button)) }
}

/**
 * The choice to start the app when the person signs in (the desktop apps), offered only while the automatic backup is on. It is off until
 * they turn it on, and a system that refuses says so.
 */
@Composable
internal fun LoginItemRow(item: life.neurone.shared.LoginItem) {
    var on by remember { mutableStateOf(item.isOn) }
    var refused by remember { mutableStateOf(false) }
    Row(verticalAlignment = Alignment.CenterVertically) {
        Switch(checked = on, onCheckedChange = { want -> refused = !item.set(want); on = item.isOn })
        Text(stringResource(Res.string.login_item_option), style = MaterialTheme.typography.bodySmall)
    }
    if (refused) Text(stringResource(Res.string.login_item_failed), style = MaterialTheme.typography.bodySmall, color = MaterialTheme.colorScheme.error)
}

/** What the check of the place found: the verdict, and for a failure the operation and what to do (SWR-MG-12). */
@Composable
internal fun StorageCheckNote(check: StorageCheck) {
    Spacer(Modifier.height(4.dp))
    val bad = !check.canMigrate
    Text(
        words(MessageGroup.PROBE, check.verdict.wire),
        style = MaterialTheme.typography.bodySmall,
        color = if (bad) MaterialTheme.colorScheme.error else MaterialTheme.colorScheme.onSurface,
    )
    check.failedOperation?.let { Text(words(MessageGroup.PROBE_OPS, it), style = MaterialTheme.typography.bodySmall) }
    // A place that cannot say how much room it has passes; the person is told the room was not confirmed (the principal, 2026-11-13).
    if (!check.spaceConfirmed && check.canBackUp) Text(words(MessageGroup.PROBE, "space_unconfirmed"), style = MaterialTheme.typography.bodySmall)
}
