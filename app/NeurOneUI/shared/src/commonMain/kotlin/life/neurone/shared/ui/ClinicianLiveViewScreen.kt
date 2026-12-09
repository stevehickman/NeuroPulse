package life.neurone.shared.ui

import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import life.neurone.core.consent.ClinicianLiveView
import life.neurone.core.consent.ConsentStore
import life.neurone.core.models.ClinicianConsentGrant
import life.neurone.core.models.PacerPhase
import life.neurone.core.models.SessionProgress
import life.neurone.core.models.SessionState
import life.neurone.core.models.SessionStatus
import life.neurone.core.platform.formatFixed
import life.neurone.core.platform.todayIso
import life.neurone.shared.resources.*
import org.jetbrains.compose.resources.stringResource

// The in-room clinician live view (docs/reference/consent-engine.md §6.5, REQ-CONSENT-29; OI-PRIV-95). The person opens it
// from the Session tab, on the device the helmet is connected to, with their presence established; it shows a supervising
// clinician only what one of the person's grants reaches, of what the helmet's own link gives this app, and nothing once the
// grant ends, the lock closes or the helmet goes. NeurOne's servers are not involved: the values never leave this screen.

/** The grants that would show something live today: in force, and reaching at least one live value. */
fun grantsForLiveView(store: ConsentStore, today: String = todayIso()): List<ClinicianConsentGrant> =
    store.clinicianGrants.filter { ClinicianLiveView.visibleValues(it, today).isNotEmpty() }

/**
 * The view, under [grantId]. It opens a record in the person's audit trail when it appears (`REQ-CONSENT-29` (d)) and ends that
 * record the first time it has nothing to show (grant revoked or lapsed, lock closed, helmet not connected) or when it leaves the
 * screen. Once it has ended it stays ended: the person opens it again to start a new view, and a new record.
 */
@Composable
fun ClinicianLiveViewHost(
    store: ConsentStore,
    grantId: String,
    connected: Boolean,
    session: SessionState,
    progress: SessionProgress?,
    onClose: () -> Unit,
    modifier: Modifier = Modifier,
    today: () -> String = ::todayIso,
) {
    var recordId by remember { mutableStateOf<String?>(null) }
    var opened by remember { mutableStateOf(false) }
    var stopped by remember { mutableStateOf(false) }
    DisposableEffect(grantId) {
        val id = store.startClinicianView(grantId, today())
        recordId = id
        opened = true
        onDispose { id?.let { store.endClinicianView(it) } }
    }
    // Read again on every live update: the grant as the store holds it now, which is none once revoked or locked.
    val grant = store.clinicianGrants.firstOrNull { it.id == grantId }
    val frame = if (connected) ClinicianLiveView.frame(session, progress, grant, today()) else null
    val nothingToShow = opened && (recordId == null || frame == null)
    LaunchedEffect(nothingToShow) {
        if (nothingToShow && !stopped) {
            stopped = true
            recordId?.let { store.endClinicianView(it) }
        }
    }
    ClinicianLiveViewPanel(
        clinicianName = grant?.clinicianName.orEmpty(),
        frame = if (stopped || nothingToShow) null else frame,
        onClose = onClose,
        modifier = modifier,
    )
}

/** What the view draws: each value the grant reaches, or the notice that the view has ended when [frame] is null. */
@Composable
fun ClinicianLiveViewPanel(
    clinicianName: String,
    frame: ClinicianLiveView.Frame?,
    onClose: () -> Unit,
    modifier: Modifier = Modifier,
) {
    Column(
        modifier = modifier
            .fillMaxWidth()
            .verticalScroll(rememberScrollState())
            .padding(24.dp),
    ) {
        Text(stringResource(Res.string.clinician_view_title_format, clinicianName), style = MaterialTheme.typography.headlineSmall)
        Spacer(Modifier.height(8.dp))
        Text(stringResource(Res.string.clinician_view_notice_format, clinicianName), style = MaterialTheme.typography.bodyMedium)
        Spacer(Modifier.height(16.dp))
        if (frame == null) {
            Card(Modifier.fillMaxWidth()) {
                Text(stringResource(Res.string.clinician_view_ended), Modifier.padding(16.dp), style = MaterialTheme.typography.bodyLarge)
            }
        } else {
            Card(Modifier.fillMaxWidth()) {
                Column(Modifier.padding(16.dp)) {
                    frame.status?.let { Value(stringResource(Res.string.session_status), statusLabel(it)) }
                    frame.protocolId?.let { Value(stringResource(Res.string.clinician_view_protocol_format, it.toString()), "") }
                    frame.elapsedMs?.let { Value(stringResource(Res.string.session_progress_elapsed), SessionProgress.formatClock(it)) }
                    frame.remainingMs?.let { Value(stringResource(Res.string.session_progress_remaining), SessionProgress.formatClock(it)) }
                    frame.hrvCoherence?.let { Value(stringResource(Res.string.session_metric_coherence), formatFixed(it.toDouble(), 1)) }
                    frame.hrvRmssdMs?.let { Value(stringResource(Res.string.session_metric_rmssd), "$it ms") }
                    frame.pacerPhase?.let { phase ->
                        val label = if (phase == PacerPhase.INHALE) Res.string.session_breathe_in else Res.string.session_breathe_out
                        Value(stringResource(label), frame.pacerElapsedPercent?.let { "$it%" }.orEmpty())
                    }
                    frame.electrodeContactFlags?.let { flags ->
                        Value(stringResource(Res.string.session_impedance), "${(0 until 8).count { (flags and (1 shl it)) != 0 }}/8")
                    }
                }
            }
        }
        Spacer(Modifier.height(16.dp))
        Button(onClick = onClose, modifier = Modifier.fillMaxWidth()) { Text(stringResource(Res.string.common_close)) }
    }
}

/** The person chooses which of their grants the view follows, when more than one would show something. */
@Composable
fun ClinicianGrantChooser(grants: List<ClinicianConsentGrant>, onChoose: (String) -> Unit, onCancel: () -> Unit) {
    AlertDialog(
        onDismissRequest = onCancel,
        title = { Text(stringResource(Res.string.clinician_view_choose_title)) },
        text = {
            Column {
                grants.forEach { g ->
                    TextButton(onClick = { onChoose(g.id) }) { Text("${g.clinicianName} · ${g.clinicianOrganization}") }
                }
            }
        },
        confirmButton = {},
        dismissButton = { TextButton(onClick = onCancel) { Text(stringResource(Res.string.common_cancel)) } },
    )
}

@Composable
private fun Value(label: String, value: String) {
    Text(if (value.isEmpty()) label else "$label: $value", style = MaterialTheme.typography.bodyLarge)
    Spacer(Modifier.height(4.dp))
}

@Composable
private fun statusLabel(status: SessionStatus): String = when (status) {
    SessionStatus.IDLE -> stringResource(Res.string.session_idle_ready_to_start)
    SessionStatus.RUNNING -> stringResource(Res.string.session_session_running)
    SessionStatus.PAUSED -> stringResource(Res.string.session_status_paused)
    SessionStatus.COMPLETED -> stringResource(Res.string.session_session_complete)
}
