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
import androidx.compose.material3.Card
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.unit.dp
import life.neurone.core.migration.LinkSendSession
import life.neurone.core.migration.LinkSendState
import life.neurone.shared.KeepOffScreenCapture
import life.neurone.shared.KeepScreenOn
import life.neurone.shared.AppServices
import life.neurone.shared.migration.MessageGroup
import life.neurone.shared.migration.SendPhase
import life.neurone.shared.resources.*
import org.jetbrains.compose.resources.stringResource

// Move to another phone on the same Wi-Fi (SWR-MG-10; issue #569 package 6u). The old phone makes the backup into memory,
// shows the code and serves the bundle to the phone that proves it knows the code. The pairing, the proof, the sealed link
// and the claim are the core's, and the move is the run's ([AppServices.sending]): the screen draws the step it is on.

@Composable
fun MigrationLinkSendScreen(app: AppServices, phase: SendPhase, onDone: () -> Unit, modifier: Modifier = Modifier) {
    // Kept out of screenshots, screen recording and the app switcher while on show (REQ-SW03-36 (b)).
    KeepOffScreenCapture()
    when (phase) {
        is SendPhase.Backup -> MigrationBackupScreen(app = app, onDone = onDone, modifier = modifier, direct = phase.model)
        is SendPhase.Code -> CodePhase(app, phase.session, onDone, modifier)
        SendPhase.Clear -> MigrationClearScreen(app = app, onDone = onDone, modifier = modifier)
    }
}

@Composable
private fun CodePhase(app: AppServices, session: LinkSendSession, onDone: () -> Unit, modifier: Modifier) {
    val step by session.step.collectAsState()
    if (step.waitsForTheOtherPhone) KeepScreenOn()

    Column(modifier = modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(24.dp)) {
        Text(stringResource(Res.string.migration_link_send_title), style = MaterialTheme.typography.headlineMedium)
        Spacer(Modifier.height(16.dp))
        when (val s = step) {
            LinkSendState.Idle -> Busy(Res.string.migration_link_waiting)
            LinkSendState.Paired -> {
                Busy(Res.string.migration_link_waiting)
                Spacer(Modifier.height(12.dp))
                // The new phone may be gone before this one can tell, and then its person needs a code to start again.
                OutlinedButton(onClick = app.sending::showCode) { Text(stringResource(Res.string.migration_link_new_code)) }
            }
            is LinkSendState.Waiting -> {
                Text(stringResource(Res.string.migration_link_code_title), style = MaterialTheme.typography.titleMedium)
                Text(stringResource(Res.string.migration_link_code_body), style = MaterialTheme.typography.bodySmall)
                Spacer(Modifier.height(12.dp))
                // Not selectable (REQ-SW03-36 (a)): a copy would put the code, which with the backup opens all UHDR, in clipboard
                // history and clipboard sync. The person writes it down.
                Card(Modifier.fillMaxWidth()) {
                    Text(
                        s.display,
                        modifier = Modifier.padding(16.dp).testTag(RECOVERY_CODE_TAG),
                        style = MaterialTheme.typography.displaySmall,
                        fontFamily = FontFamily.Monospace,
                    )
                }
                Spacer(Modifier.height(8.dp))
                Text(stringResource(Res.string.migration_link_tries_left, s.offer.triesLeft.toString()), style = MaterialTheme.typography.bodyMedium)
                Spacer(Modifier.height(12.dp))
                Busy(Res.string.migration_link_waiting)
            }
            LinkSendState.Sent -> {
                Text(stringResource(Res.string.migration_link_sent_title), style = MaterialTheme.typography.titleMedium)
                Text(stringResource(Res.string.migration_link_sent_body))
                Spacer(Modifier.height(12.dp))
                Button(onClick = app.sending::clear) { Text(stringResource(Res.string.migration_link_clear_button)) }
            }
            LinkSendState.Unconfirmed -> {
                Text(stringResource(Res.string.migration_link_failed_title), style = MaterialTheme.typography.titleMedium)
                Text(words(MessageGroup.REASONS, "no_confirmation"))
                Spacer(Modifier.height(12.dp))
                Button(onClick = app.sending::begin) { Text(stringResource(Res.string.migration_restore_try_again)) }
            }
            is LinkSendState.Spent -> {
                Text(stringResource(Res.string.migration_link_spent_title), style = MaterialTheme.typography.titleMedium)
                Text(words(MessageGroup.REASONS, s.reason))
                Spacer(Modifier.height(12.dp))
                Button(onClick = app.sending::showCode) { Text(stringResource(Res.string.migration_link_new_code)) }
            }
            LinkSendState.Failed -> {
                Text(stringResource(Res.string.migration_link_unavailable))
                Spacer(Modifier.height(12.dp))
                Button(onClick = app.sending::showCode) { Text(stringResource(Res.string.migration_restore_try_again)) }
            }
        }
        Spacer(Modifier.height(24.dp))
        OutlinedButton(onClick = onDone) { Text(stringResource(Res.string.common_back)) }
    }
}

/**
 * Whether the other phone may come, or is there, so that a screen that goes dark would cost the move (SWR-MG-10). Each of these ends by
 * itself: the code when its time is up, and each wait for the new phone, once it has paired, after [life.neurone.core.migration.LinkLimits.person].
 */
private val LinkSendState.waitsForTheOtherPhone: Boolean
    get() = when (this) {
        LinkSendState.Idle, is LinkSendState.Waiting, LinkSendState.Paired -> true
        LinkSendState.Sent, LinkSendState.Unconfirmed, LinkSendState.Failed, is LinkSendState.Spent -> false
    }
