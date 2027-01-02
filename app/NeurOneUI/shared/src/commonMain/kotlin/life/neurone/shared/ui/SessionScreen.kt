package life.neurone.shared.ui

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.Card
import androidx.compose.material3.LinearProgressIndicator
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
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.drawscope.Stroke
import org.jetbrains.compose.resources.stringResource
import androidx.compose.ui.semantics.LiveRegionMode
import androidx.compose.ui.semantics.clearAndSetSemantics
import androidx.compose.ui.semantics.liveRegion
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import life.neurone.core.platform.formatFixed
import life.neurone.shared.resources.Res
import life.neurone.shared.resources.*
import life.neurone.shared.ble.ConnectionState
import life.neurone.core.models.CervicalFaultRecord
import life.neurone.core.models.CervicalFaultStatus
import life.neurone.core.models.CervicalPadStatus
import life.neurone.core.models.PacerPhase
import life.neurone.core.models.RampPhase
import life.neurone.core.models.SessionProgress
import life.neurone.core.models.SessionState
import life.neurone.core.models.SessionStatus

// Ported from the SessionView of the retired SwiftUI app, OI-UI-KMP-05; Connected display.
// Pure renderer of (connectionState, session): connection banner, status card, live
// metrics (coherence, RMSSD, impedance N/8), breathing pacer, protocol picker entry,
// and a stop control with confirmation. Live data flows once an Android BleCentral is
// wired (OI-AND-BLE-01); every value here comes from GATT-parsed SessionState.

@Composable
fun SessionScreen(
    connectionState: ConnectionState,
    session: SessionState,
    onConnect: () -> Unit,
    onChooseProtocol: () -> Unit,
    onStop: () -> Unit,
    modifier: Modifier = Modifier,
    /** The helmet's own figures for the session in progress (SWR-SS-07); null before its first frame. */
    progress: SessionProgress? = null,
    onPause: () -> Unit = {},
    onResume: () -> Unit = {},
    // False while the helmet's detector holds the session: its only second step is Stop (REQ-FWHUB-67, REQ-FWHUB-69).
    resumeOffered: Boolean = true,
    cervicalPadAlert: CervicalPadStatus? = null,
    onAcknowledgeCervicalPadAlert: () -> Unit = {},
    cervicalFaultStatus: CervicalFaultStatus? = null,
    unacknowledgedCervicalFaults: List<CervicalFaultRecord> = emptyList(),
    onAcknowledgeCervicalFaults: () -> Unit = {},
    cardiacWarningAcknowledged: Boolean = true,
    onAcknowledgeCardiacWarning: () -> Unit = {},
    /** Sends the re-enable confirmation; false when the hub is not awaiting one. */
    onConfirmCervicalResume: () -> Boolean = { false },
    /** The hub is connected but refuses its encrypted serial read: it is not paired in the operating system. */
    pairingRequired: Boolean = false,
    /** Null when the platform remembers no hub to forget. */
    onForgetHub: (() -> Unit)? = null,
    /**
     * The app is not allowed to use Bluetooth (`AdapterState.UNAUTHORIZED`): while no hub is connected the screen asks for the
     * permission instead of asking for Bluetooth to be turned on (`REQ-SW03-46` (b)).
     */
    bluetoothNotAllowed: Boolean = false,
    /** The phone's own HRV (SDNN, ms) for this session, read-only and for display only; null where the host has none. */
    /** Shown under a finished session: the offer to download its recording (Download), or nothing where the host keeps none. */
    finishedContent: (@Composable () -> Unit)? = null,
    /** Shown above the offer to choose a protocol while no session runs and a helmet is connected; it never holds a session back. */
    beforeSession: (@Composable () -> Unit)? = null,
    /** Opens the protocol menu to program a protocol for Autonomous (no phone needed); null hides the offer (first-run setup not finished). */
    onProgramAutonomous: (() -> Unit)? = null,
    /**
     * Opens the in-room clinician live view (`REQ-CONSENT-29`); null hides the offer, which the host does when no grant of the person's
     * would show anything live.
     */
    onShowClinician: (() -> Unit)? = null,
    /** What the compiler warned of in the protocol last sent (`REQ-NPPS-71` (e)); empty when there is nothing to say, or once dismissed. */
    compileWarnings: List<String> = emptyList(),
    onDismissCompileWarnings: () -> Unit = {},
) {
    var showStopConfirm by remember { mutableStateOf(false) }
    // The controls follow the helmet's state (SWR-SS-05): a paused session is still a session in progress.
    val isRunning = session.status == SessionStatus.RUNNING || session.status == SessionStatus.PAUSED ||
        progress?.isActive == true

    Column(
        modifier = modifier
            .fillMaxWidth()
            .verticalScroll(rememberScrollState())
            .padding(24.dp),
    ) {
        Text(stringResource(Res.string.session_title), style = MaterialTheme.typography.headlineMedium)
        Spacer(Modifier.height(12.dp))

        ConnectionBanner(connectionState)
        Spacer(Modifier.height(16.dp))

        // Shown whether or not the link is still up: it is about the protocol that was sent.
        if (compileWarnings.isNotEmpty()) {
            CompileWarningsCard(compileWarnings, onDismissCompileWarnings)
            Spacer(Modifier.height(16.dp))
        }

        if (connectionState == ConnectionState.CONNECTED) {
            if (pairingRequired) {
                PairingRequiredCard()
                Spacer(Modifier.height(16.dp))
            }
            SessionStatusCard(session.status)
            Spacer(Modifier.height(16.dp))

            if (cervicalFaultStatus?.reenableState == CervicalFaultStatus.ReenableState.AWAIT_CONFIRM) {
                CervicalResumeCard(onConfirmCervicalResume)
                Spacer(Modifier.height(16.dp))
            }

            if (isRunning) {
                if (progress != null) {
                    ProgressCard(progress)
                    Spacer(Modifier.height(16.dp))
                    SessionControls(progress, onPause = onPause, onResume = onResume, resumeOffered = resumeOffered)
                    Spacer(Modifier.height(16.dp))
                }
                LiveMetricsGrid(session)
                Spacer(Modifier.height(16.dp))
                BreathingPacer(session.pacerPhase, session.pacerElapsedPercent)
                Spacer(Modifier.height(16.dp))
                if (onShowClinician != null) {
                    OutlinedButton(onClick = onShowClinician, modifier = Modifier.fillMaxWidth()) {
                        Text(stringResource(Res.string.clinician_view_open_button))
                    }
                    Spacer(Modifier.height(16.dp))
                }
                Button(
                    onClick = { showStopConfirm = true },
                    modifier = Modifier.fillMaxWidth(),
                    colors = ButtonDefaults.buttonColors(containerColor = Color(0xFFD32F2F)),
                ) { Text(stringResource(Res.string.session_end_button)) }
            } else {
                if (session.status == SessionStatus.COMPLETED && finishedContent != null) {
                    finishedContent()
                    Spacer(Modifier.height(16.dp))
                }
                beforeSession?.invoke()
                Button(onClick = onChooseProtocol, modifier = Modifier.fillMaxWidth()) {
                    Text(stringResource(Res.string.session_choose_protocol_button))
                }
                if (onProgramAutonomous != null) {
                    Spacer(Modifier.height(16.dp))
                    AutonomousModeCard(onProgramAutonomous)
                }
            }
        } else {
            Text(stringResource(if (bluetoothNotAllowed) Res.string.ble_permission_needed else Res.string.ble_enable_bluetooth))
            Spacer(Modifier.height(12.dp))
            val connecting = connectionState == ConnectionState.SCANNING ||
                connectionState == ConnectionState.CONNECTING
            Button(
                onClick = onConnect,
                modifier = Modifier.fillMaxWidth(),
                enabled = !connecting,
            ) { Text(if (connecting) stringResource(Res.string.session_conn_connecting) else stringResource(Res.string.session_connect_to_hub)) }
            Spacer(Modifier.height(8.dp))
            // Browsing protocols is allowed while disconnected — each row shows its own
            // availability ("No device connected." / "Requires: …" / EEG-consent message).
            OutlinedButton(
                onClick = onChooseProtocol,
                modifier = Modifier.fillMaxWidth(),
            ) { Text(stringResource(Res.string.session_browse_protocols)) }
        }
        if (onForgetHub != null) {
            Spacer(Modifier.height(8.dp))
            TextButton(onClick = onForgetHub, modifier = Modifier.fillMaxWidth()) {
                Text(stringResource(Res.string.ble_forget_hub))
            }
        }

        Spacer(Modifier.height(24.dp))
        Text(
            stringResource(Res.string.regulatory_footer),
            style = MaterialTheme.typography.bodySmall,
        )
    }

    if (showStopConfirm) {
        AlertDialog(
            onDismissRequest = { showStopConfirm = false },
            title = { Text(stringResource(Res.string.session_stop_confirm_title)) },
            text = { Text(stringResource(Res.string.session_stimulation_will_ramp_down_and_stop)) },
            confirmButton = {
                TextButton(onClick = {
                    showStopConfirm = false
                    onStop()
                }) { Text(stringResource(Res.string.session_end_button)) }
            },
            dismissButton = {
                TextButton(onClick = { showStopConfirm = false }) { Text(stringResource(Res.string.common_cancel)) }
            },
        )
    }

    // OI-ACC-07: the hub refused or stopped cervical VNS on a failed gel pad. The safety MCU
    // has already acted; this only tells the wearer which pad, and where.
    val padMessage = cervicalPadAlert?.let { cervicalPadMessage(it) }
    if (cervicalPadAlert != null && padMessage != null) {
        AlertDialog(
            onDismissRequest = onAcknowledgeCervicalPadAlert,
            title = { Text(stringResource(Res.string.cvns_pad_alert_title)) },
            text = {
                Column(horizontalAlignment = Alignment.CenterHorizontally) {
                    NeckPadDiagram(cervicalPadAlert.failingSides)
                    Spacer(Modifier.height(16.dp))
                    Text(padMessage)
                }
            },
            confirmButton = {
                TextButton(onClick = onAcknowledgeCervicalPadAlert) { Text(stringResource(Res.string.common_ok)) }
            },
        )
    }

    // NP-SW-FAULTMSG-001 P4: faults from sessions that ran without the app. No dismiss on
    // outside tap — the wearer must read it; acknowledging releases nothing on the device.
    if (unacknowledgedCervicalFaults.isNotEmpty()) {
        AlertDialog(
            onDismissRequest = { },
            title = { Text(stringResource(Res.string.cvns_fault_summary_title)) },
            text = {
                Column {
                    Text(stringResource(Res.string.cvns_fault_summary_intro))
                    unacknowledgedCervicalFaults.forEach { fault ->
                        Spacer(Modifier.height(12.dp))
                        Text(cervicalFaultMessage(fault))
                    }
                }
            },
            confirmButton = {
                TextButton(onClick = onAcknowledgeCervicalFaults) {
                    Text(stringResource(Res.string.cvns_fault_acknowledge))
                }
            },
        )
    } else if (cervicalFaultStatus?.outstanding == true && !cardiacWarningAcknowledged) {
        // Per-user cardiac scope: someone on this device has an outstanding cardiac cutoff.
        // Everyone who connects sees this once per connection — it never says who — so
        // switching profiles cannot hide a block.
        AlertDialog(
            onDismissRequest = onAcknowledgeCardiacWarning,
            title = { Text(stringResource(Res.string.cvns_blanket_warning_title)) },
            text = { Text(stringResource(Res.string.cvns_blanket_warning_body)) },
            confirmButton = {
                TextButton(onClick = onAcknowledgeCardiacWarning) { Text(stringResource(Res.string.common_ok)) }
            },
        )
    }
}

@Composable
private fun cervicalFaultMessage(fault: CervicalFaultRecord): String = when (fault.message) {
    CervicalFaultRecord.Message.HR_CHANGE -> stringResource(Res.string.cvns_fault_hr_change)
    CervicalFaultRecord.Message.SIGNAL_LOST -> stringResource(Res.string.cvns_fault_signal_lost)
    CervicalFaultRecord.Message.DEVICE -> stringResource(Res.string.cvns_fault_device)
    CervicalFaultRecord.Message.PAD_LEFT -> stringResource(Res.string.cvns_fault_pad_left)
    CervicalFaultRecord.Message.PAD_RIGHT -> stringResource(Res.string.cvns_fault_pad_right)
    CervicalFaultRecord.Message.PAD_BOTH -> stringResource(Res.string.cvns_fault_pad_both)
}

/**
 * Shown while the hub is waiting for the wearer to confirm resuming cervical stimulation after
 * a cardiac cutoff. Confirming sends the confirmation the hub requires (REQ-CVNS-09); the hub
 * then re-checks the pads, and only then does the safety MCU clear the cutoff. Mirrors the
 * CervicalResumeCard of the retired SwiftUI app.
 */
@Composable
private fun CervicalResumeCard(onConfirm: () -> Boolean) {
    var askConfirm by remember { mutableStateOf(false) }
    var sent by remember { mutableStateOf<Boolean?>(null) }
    Card(modifier = Modifier.fillMaxWidth()) {
        Column(modifier = Modifier.padding(16.dp)) {
            Text(
                stringResource(Res.string.cvns_resume_title),
                style = MaterialTheme.typography.titleMedium,
                color = MaterialTheme.colorScheme.error,
            )
            Spacer(Modifier.height(8.dp))
            Text(stringResource(Res.string.cvns_resume_body))
            sent?.let {
                Spacer(Modifier.height(8.dp))
                Text(
                    stringResource(if (it) Res.string.cvns_resume_sent else Res.string.cvns_resume_rejected),
                    style = MaterialTheme.typography.bodySmall,
                )
            }
            Spacer(Modifier.height(8.dp))
            OutlinedButton(onClick = { askConfirm = true }) { Text(stringResource(Res.string.cvns_resume_button)) }
        }
    }
    if (askConfirm) {
        AlertDialog(
            onDismissRequest = { askConfirm = false },
            title = { Text(stringResource(Res.string.cvns_resume_confirm_title)) },
            text = { Text(stringResource(Res.string.cvns_resume_confirm_body)) },
            confirmButton = {
                TextButton(onClick = {
                    askConfirm = false
                    sent = onConfirm()
                }) { Text(stringResource(Res.string.cvns_resume_button)) }
            },
            dismissButton = {
                TextButton(onClick = { askConfirm = false }) { Text(stringResource(Res.string.common_cancel)) }
            },
        )
    }
}

@Composable
private fun cervicalPadMessage(status: CervicalPadStatus): String? = when (status.message) {
    CervicalPadStatus.Message.PRE_LEFT -> stringResource(Res.string.cvns_pad_alert_pre_left)
    CervicalPadStatus.Message.PRE_RIGHT -> stringResource(Res.string.cvns_pad_alert_pre_right)
    CervicalPadStatus.Message.PRE_BOTH -> stringResource(Res.string.cvns_pad_alert_pre_both)
    CervicalPadStatus.Message.MID_LEFT -> stringResource(Res.string.cvns_pad_alert_mid_left)
    CervicalPadStatus.Message.MID_RIGHT -> stringResource(Res.string.cvns_pad_alert_mid_right)
    CervicalPadStatus.Message.MID_BOTH -> stringResource(Res.string.cvns_pad_alert_mid_both)
    null -> null
}

/**
 * Front view of head and neck, drawn as the wearer sees themself in a mirror: their left side
 * is on the left of the screen. Each side is labelled in words as well, so the diagram never
 * depends on the reader guessing the view. One pad marker per side; a side lights when the hub
 * reports a failing pad there. The pads sit on the neck module, not in a helmet socket.
 * Mirrors NeckPadDiagram of the retired SwiftUI app. Decorative for TalkBack — the message names the side in words.
 */
@Composable
private fun NeckPadDiagram(failingSides: Set<CervicalPadStatus.NeckSide>) {
    val outline = MaterialTheme.colorScheme.onSurfaceVariant
    val alert = MaterialTheme.colorScheme.error
    val leftFailing = CervicalPadStatus.NeckSide.LEFT in failingSides
    val rightFailing = CervicalPadStatus.NeckSide.RIGHT in failingSides
    Column(
        horizontalAlignment = Alignment.CenterHorizontally,
        modifier = Modifier.clearAndSetSemantics { },
    ) {
        Canvas(modifier = Modifier.size(width = 160.dp, height = 140.dp)) {
            val cx = size.width / 2
            val stroke = Stroke(width = 2.dp.toPx())
            drawCircle(outline, radius = 36.dp.toPx(), center = Offset(cx, 34.dp.toPx()), style = stroke)
            drawRoundRect(
                outline,
                topLeft = Offset(cx - 22.dp.toPx(), 70.dp.toPx()),
                size = Size(44.dp.toPx(), 56.dp.toPx()),
                cornerRadius = CornerRadius(8.dp.toPx()),
                style = stroke,
            )
            fun pad(x: Float, failing: Boolean) {
                val topLeft = Offset(x - 7.dp.toPx(), 73.dp.toPx())
                val padSize = Size(14.dp.toPx(), 22.dp.toPx())
                val radius = CornerRadius(4.dp.toPx())
                if (failing) drawRoundRect(alert, topLeft, padSize, radius)
                drawRoundRect(if (failing) alert else outline, topLeft, padSize, radius, style = stroke)
            }
            pad(cx - 26.dp.toPx(), leftFailing)
            pad(cx + 26.dp.toPx(), rightFailing)
        }
        Row(modifier = Modifier.width(150.dp)) {
            Text(
                stringResource(Res.string.cvns_pad_side_left),
                color = if (leftFailing) alert else outline,
                fontWeight = if (leftFailing) FontWeight.Bold else FontWeight.Normal,
                style = MaterialTheme.typography.labelMedium,
            )
            Spacer(Modifier.weight(1f))
            Text(
                stringResource(Res.string.cvns_pad_side_right),
                color = if (rightFailing) alert else outline,
                fontWeight = if (rightFailing) FontWeight.Bold else FontWeight.Normal,
                style = MaterialTheme.typography.labelMedium,
            )
        }
        Text(
            stringResource(Res.string.cvns_pad_diagram_caption),
            color = outline,
            style = MaterialTheme.typography.labelSmall,
        )
    }
}

@Composable
private fun ConnectionBanner(state: ConnectionState) {
    val (label, color) = when (state) {
        ConnectionState.CONNECTED -> stringResource(Res.string.session_connected_to_hub) to Color(0xFF2E7D32)
        ConnectionState.CONNECTING -> stringResource(Res.string.session_conn_connecting) to Color(0xFFF9A825)
        ConnectionState.SCANNING -> stringResource(Res.string.session_conn_searching) to Color(0xFFF9A825)
        ConnectionState.DISCONNECTED -> stringResource(Res.string.session_not_connected) to Color(0xFF757575)
    }
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .clip(MaterialTheme.shapes.small)
            .background(color.copy(alpha = 0.15f))
            .padding(12.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Spacer(
            Modifier
                .height(10.dp)
                .padding(end = 8.dp)
                .clip(CircleShape)
                .background(color),
        )
        Text(label, color = color, fontWeight = FontWeight.Medium)
    }
}

/** Elapsed, remaining and the active part, all the helmet's own figures (SWR-SS-07). */
@Composable
private fun ProgressCard(progress: SessionProgress) {
    Card(Modifier.fillMaxWidth()) {
        Column(Modifier.padding(16.dp)) {
            Text(stringResource(Res.string.session_progress_title), style = MaterialTheme.typography.labelMedium)
            Spacer(Modifier.height(8.dp))
            Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween) {
                Metric(
                    stringResource(Res.string.session_progress_elapsed),
                    SessionProgress.formatClock(progress.elapsedMs),
                    MaterialTheme.colorScheme.onSurface,
                )
                Metric(
                    stringResource(Res.string.session_progress_remaining),
                    SessionProgress.formatClock(progress.remainingMs),
                    MaterialTheme.colorScheme.onSurface,
                )
            }
            Spacer(Modifier.height(8.dp))
            LinearProgressIndicator(
                progress = { if (progress.totalMs > 0L) (progress.elapsedMs.toFloat() / progress.totalMs).coerceIn(0f, 1f) else 0f },
                modifier = Modifier.fillMaxWidth(),
            )
            Spacer(Modifier.height(8.dp))
            Text(
                progress.activePart?.let { stringResource(Res.string.session_progress_part, (it + 1).toString()) }
                    ?: stringResource(Res.string.session_progress_no_part),
                style = MaterialTheme.typography.bodyMedium,
            )
        }
    }
}

/**
 * Pause and resume (SWR-SS-05). What is shown is the helmet's ramp state and not the app's guess: the pause is offered
 * only when the helmet will take it (it refuses one during a ramp-up), and a resume says that stimulation returns only
 * where the helmet's own checks allow it.
 */
@Composable
private fun SessionControls(progress: SessionProgress, onPause: () -> Unit, onResume: () -> Unit, resumeOffered: Boolean) {
    val rampNote = when (progress.rampPhase) {
        RampPhase.DOWN -> stringResource(Res.string.session_ramp_down)
        RampPhase.HELD -> stringResource(Res.string.session_ramp_held)
        RampPhase.PRECHECK -> stringResource(Res.string.session_ramp_precheck)
        RampPhase.UP -> stringResource(Res.string.session_ramp_up)
        RampPhase.NONE -> if (progress.isPaused) stringResource(Res.string.session_ramp_held) else null
    }
    Card(Modifier.fillMaxWidth()) {
        Column(Modifier.padding(16.dp)) {
            rampNote?.let {
                Text(it, style = MaterialTheme.typography.bodyMedium)
                if (progress.rampPhase != RampPhase.NONE && progress.rampPhase != RampPhase.HELD) {
                    Spacer(Modifier.height(8.dp))
                    LinearProgressIndicator(
                        progress = { progress.rampPercent / 100f },
                        modifier = Modifier.fillMaxWidth(),
                    )
                }
                Spacer(Modifier.height(8.dp))
            }
            if (progress.isPaused) {
                if (resumeOffered) {
                    OutlinedButton(onClick = onResume, modifier = Modifier.fillMaxWidth()) {
                        Text(stringResource(Res.string.session_resume_button))
                    }
                    Spacer(Modifier.height(4.dp))
                    Text(stringResource(Res.string.session_resume_note), style = MaterialTheme.typography.bodySmall)
                }
            } else {
                OutlinedButton(
                    onClick = onPause,
                    enabled = progress.state == life.neurone.core.models.HubSessionState.RUNNING &&
                        progress.rampPhase != RampPhase.UP,
                    modifier = Modifier.fillMaxWidth(),
                ) { Text(stringResource(Res.string.session_pause_button)) }
            }
        }
    }
}

@Composable
private fun SessionStatusCard(status: SessionStatus) {
    val label = when (status) {
        SessionStatus.IDLE -> stringResource(Res.string.session_idle_ready_to_start)
        SessionStatus.RUNNING -> stringResource(Res.string.session_session_running)
        SessionStatus.PAUSED -> stringResource(Res.string.session_status_paused)
        SessionStatus.COMPLETED -> stringResource(Res.string.session_session_complete)
    }
    Card(Modifier.fillMaxWidth()) {
        Column(Modifier.padding(16.dp)) {
            Text(stringResource(Res.string.session_status), style = MaterialTheme.typography.labelMedium)
            Text(label, style = MaterialTheme.typography.titleMedium)
        }
    }
}

@Composable
private fun LiveMetricsGrid(session: SessionState) {
    val coherence = session.hrv?.coherenceScore
    val rmssd = session.hrv?.rmssdMilliseconds
    val impedancePass = (0 until 8).count { (session.impedancePassFlags and (1 shl it)) != 0 }

    Card(Modifier.fillMaxWidth()) {
        Column(Modifier.padding(16.dp)) {
            CoherenceAnnouncer(coherence)
            Text(stringResource(Res.string.session_live_metrics), style = MaterialTheme.typography.labelMedium)
            Spacer(Modifier.height(8.dp))
            Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween) {
                Metric(stringResource(Res.string.session_metric_coherence), coherence?.let { formatFixed(it.toDouble(), 1) } ?: "—", coherenceColor(coherence))
                Metric(stringResource(Res.string.session_metric_rmssd), rmssd?.let { "$it ms" } ?: "—", MaterialTheme.colorScheme.onSurface)
                Metric(stringResource(Res.string.session_impedance), "$impedancePass/8", MaterialTheme.colorScheme.onSurface)
            }
        }
    }
}

@Composable
private fun Metric(label: String, value: String, valueColor: Color) {
    Column(horizontalAlignment = Alignment.CenterHorizontally) {
        Text(value, style = MaterialTheme.typography.titleLarge, color = valueColor)
        Text(label, style = MaterialTheme.typography.labelSmall)
    }
}

@Composable
private fun BreathingPacer(phase: PacerPhase, elapsedPercent: Int) {
    val label = if (phase == PacerPhase.INHALE) stringResource(Res.string.session_breathe_in) else stringResource(Res.string.session_breathe_out)
    Card(Modifier.fillMaxWidth()) {
        Column(Modifier.padding(16.dp)) {
            Text(label, style = MaterialTheme.typography.titleMedium)
            Spacer(Modifier.height(8.dp))
            LinearProgressIndicator(
                progress = { (elapsedPercent.coerceIn(0, 100)) / 100f },
                modifier = Modifier.fillMaxWidth(),
            )
        }
    }
}

private fun coherenceColor(score: Float?): Color = when {
    score == null -> Color(0xFF757575)
    score >= 7f -> Color(0xFF2E7D32)
    score >= 4f -> Color(0xFFF9A825)
    else -> Color(0xFFEF6C00)
}

/** The hub is linked but unpaired. Nothing is blocked: the manager retries the serial read until the OS has paired it. */
@Composable
internal fun PairingRequiredCard() {
    Card(modifier = Modifier.fillMaxWidth()) {
        Column(Modifier.padding(16.dp)) {
            Text(stringResource(Res.string.ble_pairing_required_title), style = MaterialTheme.typography.titleMedium)
            Spacer(Modifier.height(4.dp))
            Text(stringResource(Res.string.ble_pairing_required_body), style = MaterialTheme.typography.bodyMedium)
        }
    }
}

/**
 * The compiler's warnings for the protocol that was just sent (`REQ-NPPS-71` (e)). A card in the screen and not a dialog: an accepted
 * upload starts the session at once, and a dialog would cover the panic control (`SWR-SS-09`).
 */
@Composable
private fun CompileWarningsCard(warnings: List<String>, onDismiss: () -> Unit) {
    Card(modifier = Modifier.fillMaxWidth()) {
        Column(Modifier.padding(16.dp)) {
            Text(
                stringResource(Res.string.upload_compile_warnings_title),
                style = MaterialTheme.typography.titleMedium,
                modifier = Modifier.semantics { liveRegion = LiveRegionMode.Polite },
            )
            Spacer(Modifier.height(4.dp))
            Text(stringResource(Res.string.upload_compile_warnings_body), style = MaterialTheme.typography.bodyMedium)
            warnings.forEach { warning ->
                Spacer(Modifier.height(8.dp))
                Text(warning, style = MaterialTheme.typography.bodyMedium)
            }
            TextButton(onClick = onDismiss) { Text(stringResource(Res.string.common_ok)) }
        }
    }
}

/** Autonomous (`CLAUDE.md` §4.6): the offer to store a protocol on the hub so it runs from any USB-C power bank with no phone. */
@Composable
private fun AutonomousModeCard(onChoose: () -> Unit) {
    Card(modifier = Modifier.fillMaxWidth()) {
        Column(Modifier.padding(16.dp)) {
            Text(stringResource(Res.string.setup_autonomous_title), style = MaterialTheme.typography.titleMedium)
            Spacer(Modifier.height(8.dp))
            Text(stringResource(Res.string.setup_autonomous_body), style = MaterialTheme.typography.bodyMedium)
            Spacer(Modifier.height(12.dp))
            OutlinedButton(onClick = onChoose, modifier = Modifier.fillMaxWidth()) {
                Text(stringResource(Res.string.setup_autonomous_choose_button))
            }
        }
    }
}
