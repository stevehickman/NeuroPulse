package life.neurone.shared.ui

import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ColumnScope
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.selection.selectable
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.RadioButton
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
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
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.unit.dp
import kotlinx.coroutines.launch
import life.neurone.shared.AppServices
import life.neurone.shared.migration.OwnerCodeStep
import life.neurone.shared.migration.OwnerStanding
import life.neurone.shared.resources.*
import org.jetbrains.compose.resources.stringResource

// Who owns the helmets on this device, and the hand-over from one person here to another (REQ-SW03-48 (f), (h)). The rules are the core's
// (OwnerRoleRecord), reached through OwnerHandOver; these screens draw them.

/** The name of the profile [id] as the app shows it. */
@Composable
internal fun AppServices.nameOf(id: String?): String =
    limitsStore.profiles.firstOrNull { it.id == id }?.shownName() ?: stringResource(Res.string.profile_unnamed)

/** The owner's page for someone it is closed to: whose it is, and what that person can do here. */
@Composable
internal fun OwnerPageClosed(
    app: AppServices, standing: OwnerStanding, modifier: Modifier, onDone: () -> Unit, onAnswer: () -> Unit, onTakenUp: () -> Unit,
) {
    val me by app.openProfile.idFlow.collectAsState()
    OwnerColumn(modifier) {
        Text(stringResource(Res.string.warranty_owner_title), style = MaterialTheme.typography.headlineMedium)
        Spacer(Modifier.height(8.dp))
        when (standing) {
            is OwnerStanding.Another -> Text(stringResource(Res.string.warranty_owner_role_closed, app.nameOf(standing.holder)))
            OwnerStanding.Missing -> MissingHolder(app, me, enabled = true, onTakenUp)
            else -> Text(stringResource(Res.string.warranty_owner_role_unreadable))
        }
        app.ownerHandOver.handedBy(me)?.let { HandedToMe(app.nameOf(it), onAnswer) }
        Spacer(Modifier.height(24.dp))
        OutlinedButton(onClick = onDone) { Text(stringResource(Res.string.common_back)) }
    }
}

/** The holder's profile is gone from this device: a person here may take the role up for every helmet it was for. */
@Composable
private fun MissingHolder(app: AppServices, me: String?, enabled: Boolean, onTakenUp: () -> Unit) {
    val scope = rememberCoroutineScope()
    var failed by remember { mutableStateOf(false) }
    Text(stringResource(Res.string.warranty_owner_role_missing))
    Spacer(Modifier.height(8.dp))
    Button(enabled = enabled, onClick = { scope.launch { if (app.ownerHandOver.takeUpFromMissing(me)) onTakenUp() else failed = true } }) {
        Text(stringResource(Res.string.warranty_owner_role_missing_take_up))
    }
    if (failed) Failed()
}

@Composable
private fun Failed() = Text(stringResource(Res.string.warranty_owner_take_over_failed), color = MaterialTheme.colorScheme.error)

@Composable
private fun HandedToMe(from: String, onAnswer: () -> Unit) {
    Spacer(Modifier.height(16.dp))
    Text(stringResource(Res.string.warranty_owner_role_handed_to_you, from))
    Spacer(Modifier.height(8.dp))
    Button(onClick = onAnswer) { Text(stringResource(Res.string.warranty_owner_role_answer)) }
}

/**
 * Who owns the helmets on this device, on the owner's page. [settled] is false while a code is on show, which leaving the page would destroy.
 */
@Composable
internal fun OwnerRoleSection(app: AppServices, hub: String?, settled: Boolean, onChanged: () -> Unit, onHandOver: () -> Unit, onTakeOver: () -> Unit) {
    val me by app.openProfile.idFlow.collectAsState()
    val handOver = app.ownerHandOver
    var failed by remember { mutableStateOf(false) }
    Text(stringResource(Res.string.warranty_owner_role_title), style = MaterialTheme.typography.titleMedium)
    if (handOver.standing(me, hub) == OwnerStanding.Nobody) {
        Text(stringResource(Res.string.warranty_owner_role_nobody), style = MaterialTheme.typography.bodyMedium)
        Spacer(Modifier.height(8.dp))
        val other = handOver.otherHolder(me)
        when {
            handOver.isUnreadable -> Text(stringResource(Res.string.warranty_owner_role_unreadable_elsewhere), style = MaterialTheme.typography.bodyMedium)
            other != null -> Text(stringResource(Res.string.warranty_owner_role_one_owner, app.nameOf(other)), style = MaterialTheme.typography.bodyMedium)
            handOver.someoneMissing -> {
                if (hub != null) {
                    Text(stringResource(Res.string.warranty_owner_role_missing_elsewhere), style = MaterialTheme.typography.bodyMedium)
                    Spacer(Modifier.height(8.dp))
                }
                MissingHolder(app, me, settled, onTakeOver)
            }
            hub == null -> Text(stringResource(Res.string.warranty_owner_role_no_helmet), style = MaterialTheme.typography.bodyMedium)
            else -> {
                Text(stringResource(Res.string.warranty_owner_role_take_up_note), style = MaterialTheme.typography.bodySmall)
                Text(stringResource(Res.string.warranty_owner_role_no_lock), style = MaterialTheme.typography.bodySmall)
                // Until now the page was open to everyone, so the code may be another person's.
                if (settled && app.ownerRecoveryCode.isMade) {
                    Text(stringResource(Res.string.warranty_owner_role_code_exists), style = MaterialTheme.typography.bodySmall)
                }
                Spacer(Modifier.height(8.dp))
                OutlinedButton(enabled = settled, onClick = { if (handOver.takeUp(me, hub)) onChanged() else failed = true }) {
                    Text(stringResource(Res.string.warranty_owner_role_take_up))
                }
                if (failed) Failed()
            }
        }
        handOver.handedBy(me)?.let { HandedToMe(app.nameOf(it), onTakeOver) }
        return
    }
    Text(stringResource(Res.string.warranty_owner_role_mine), style = MaterialTheme.typography.bodyMedium)
    Text(stringResource(Res.string.warranty_owner_role_no_lock), style = MaterialTheme.typography.bodySmall)
    Spacer(Modifier.height(8.dp))
    if (handOver.owesFirstBackup(me)) {
        Text(stringResource(Res.string.warranty_owner_role_unfinished), style = MaterialTheme.typography.bodyMedium)
        Spacer(Modifier.height(8.dp))
        Button(enabled = settled, onClick = onTakeOver) { Text(stringResource(Res.string.warranty_owner_role_finish)) }
        Spacer(Modifier.height(8.dp))
    }
    val waiting = handOver.waitingFor(me)
    when {
        waiting != null -> {
            Text(stringResource(Res.string.warranty_owner_role_waiting, app.nameOf(waiting)), style = MaterialTheme.typography.bodyMedium)
            Spacer(Modifier.height(8.dp))
            OutlinedButton(onClick = { handOver.withdraw(me); onChanged() }) { Text(stringResource(Res.string.warranty_owner_role_take_back)) }
        }
        handOver.canHandOver(me) -> OutlinedButton(enabled = settled, onClick = onHandOver) { Text(stringResource(Res.string.warranty_owner_role_hand_over)) }
        // One person owns every helmet here, so all that is left is a line this version cannot read.
        else -> Text(stringResource(Res.string.warranty_owner_role_unreadable_elsewhere), style = MaterialTheme.typography.bodyMedium)
    }
}

/** The holder chooses who takes over. Nothing changes until that person accepts. */
@Composable
internal fun OwnerHandOverScreen(app: AppServices, onDone: () -> Unit, modifier: Modifier = Modifier) {
    val me by app.openProfile.idFlow.collectAsState()
    val others = remember(me) { app.limitsStore.profiles.filter { it.id != me } }
    var chosen by remember { mutableStateOf<String?>(null) }
    var failed by remember { mutableStateOf(false) }
    OwnerColumn(modifier) {
        Text(stringResource(Res.string.warranty_owner_hand_over_title), style = MaterialTheme.typography.headlineMedium)
        Spacer(Modifier.height(8.dp))
        Text(stringResource(Res.string.warranty_owner_hand_over_body), style = MaterialTheme.typography.bodyMedium)
        Spacer(Modifier.height(8.dp))
        Text(stringResource(Res.string.warranty_owner_hand_over_backups), style = MaterialTheme.typography.bodyMedium)
        Spacer(Modifier.height(8.dp))
        Text(stringResource(Res.string.warranty_owner_hand_over_here_only), style = MaterialTheme.typography.bodyMedium)
        Spacer(Modifier.height(16.dp))
        if (others.isEmpty()) {
            Text(stringResource(Res.string.warranty_owner_hand_over_nobody))
        } else {
            Text(stringResource(Res.string.warranty_owner_hand_over_choose), style = MaterialTheme.typography.titleMedium)
            others.forEach { p ->
                Row(
                    Modifier.fillMaxWidth().selectable(selected = chosen == p.id, role = Role.RadioButton) { chosen = p.id }.padding(vertical = 8.dp),
                    verticalAlignment = Alignment.CenterVertically,
                ) {
                    RadioButton(selected = chosen == p.id, onClick = null)
                    Text(p.shownName(), Modifier.padding(start = 8.dp))
                }
            }
            chosen?.let { to ->
                Spacer(Modifier.height(8.dp))
                Button(onClick = { if (app.ownerHandOver.handOver(me, to)) onDone() else failed = true }) {
                    Text(stringResource(Res.string.warranty_owner_hand_over_confirm, app.nameOf(to)))
                }
            }
            if (failed) Failed()
        }
        Spacer(Modifier.height(24.dp))
        OutlinedButton(onClick = onDone) { Text(stringResource(Res.string.common_back)) }
    }
}

private enum class TakeOver { ASK, CODE, BACKUP, DONE }

/**
 * The other person's side: accept or turn down, then a recovery code of their own and the first backup under it, which is made even when it is
 * empty. Opened again after stopping half way, it goes on from there.
 */
@Composable
internal fun OwnerTakeOverScreen(app: AppServices, onDone: () -> Unit, modifier: Modifier = Modifier) {
    val me by app.openProfile.idFlow.collectAsState()
    val handOver = app.ownerHandOver
    val code by app.ownerRecoveryCode.step.collectAsState()
    val scope = rememberCoroutineScope()
    fun next() = when {
        !handOver.owesFirstBackup(me) -> TakeOver.DONE
        app.ownerRecoveryCode.isMade -> TakeOver.BACKUP
        else -> TakeOver.CODE
    }
    var at by remember { mutableStateOf(if (handOver.handedBy(me) != null) TakeOver.ASK else next()) }
    val from = remember { handOver.handedBy(me) }
    var working by remember { mutableStateOf(false) }
    var failed by remember { mutableStateOf(false) }
    // The code is kept when its slow setting up ends, and the backup comes next. Asked afresh each time and never remembered: before the
    // hand-over is accepted the code kept here is the earlier holder's.
    val now = if (at == TakeOver.CODE && code == OwnerCodeStep.Idle && app.ownerRecoveryCode.isMade) TakeOver.BACKUP else at

    // Answered, or taken back, since this was opened for it: there is nothing here to say.
    val nothing = remember { from == null && at == TakeOver.DONE }
    if (nothing) {
        LaunchedEffect(Unit) { onDone() }
        return
    }
    if (now == TakeOver.BACKUP) {
        OwnerBackupScreen(app, onDone = { if (handOver.owesFirstBackup(me)) onDone() else at = TakeOver.DONE }, modifier, first = true)
        return
    }
    OwnerColumn(modifier) {
        Text(stringResource(Res.string.warranty_owner_take_over_title), style = MaterialTheme.typography.headlineMedium)
        Spacer(Modifier.height(8.dp))
        when (now) {
            TakeOver.ASK -> {
                val name = app.nameOf(from)
                Text(stringResource(Res.string.warranty_owner_take_over_body, name))
                Spacer(Modifier.height(8.dp))
                Text(stringResource(Res.string.warranty_owner_take_over_backups, name))
                Spacer(Modifier.height(16.dp))
                Button(enabled = !working, onClick = {
                    working = true
                    failed = false
                    scope.launch {
                        if (handOver.accept(me)) at = next() else failed = true
                        working = false
                    }
                }) { Text(stringResource(Res.string.warranty_owner_take_over_accept)) }
                if (failed) Failed()
                Spacer(Modifier.height(8.dp))
                OutlinedButton(enabled = !working, onClick = { handOver.withdraw(me); onDone() }) { Text(stringResource(Res.string.warranty_owner_take_over_decline)) }
                TextButton(enabled = !working, onClick = onDone) { Text(stringResource(Res.string.warranty_owner_take_over_not_now)) }
            }
            TakeOver.CODE -> {
                Text(stringResource(Res.string.warranty_owner_take_over_code))
                Spacer(Modifier.height(16.dp))
                OwnerCodeSection(app.ownerRecoveryCode)
                Spacer(Modifier.height(24.dp))
                OutlinedButton(enabled = code == OwnerCodeStep.Idle || code == OwnerCodeStep.Failed, onClick = onDone) {
                    Text(stringResource(Res.string.warranty_owner_take_over_later))
                }
            }
            else -> {
                Text(stringResource(Res.string.warranty_owner_take_over_done))
                Spacer(Modifier.height(24.dp))
                OutlinedButton(onClick = onDone) { Text(stringResource(Res.string.common_close)) }
            }
        }
    }
}

@Composable
private fun OwnerColumn(modifier: Modifier, content: @Composable ColumnScope.() -> Unit) =
    Column(modifier = modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(24.dp), content = content)
