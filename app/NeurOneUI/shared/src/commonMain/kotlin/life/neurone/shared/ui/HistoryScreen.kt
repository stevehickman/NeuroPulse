package life.neurone.shared.ui

import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.unit.dp
import life.neurone.core.platform.formatFixed
import life.neurone.core.session.AdaptationEvent
import life.neurone.core.session.CompletedSessionSummary
import life.neurone.core.session.SessionHistoryStore
import life.neurone.core.session.SessionRecord
import org.jetbrains.compose.resources.stringResource
import life.neurone.shared.KeepOffScreenCapture
import life.neurone.shared.resources.Res
import life.neurone.shared.resources.*

// Port of SessionHistoryView + AdaptiveAdjustmentsCard from the retired SwiftUI app. Day-granularity list of completed
// sessions (exact timestamps are UHDR-class and never stored); tapping opens a detail with the
// session metrics and the Adaptive Adjustments card. Adaptation events are not persisted (they
// live in UHDR), so the history-opened card shows its empty state — as in the retired SwiftUI app.

@Composable
fun HistoryScreen(
    store: SessionHistoryStore,
    modifier: Modifier = Modifier,
    /** Download: the recording download, or null where the host keeps none. */
    edfDownload: life.neurone.shared.session.EdfDownloadModel? = null,
    fileTransfer: life.neurone.shared.migration.FileTransfer? = null,
    /**
     * The person's session files, for their dose per wavelength (`REQ-SW03-82`), or null where the app holds none: no transport brings them
     * yet (`OI-SIMFW-71`), so the shipped app passes none and no dose card is drawn.
     */
    map2Dose: life.neurone.shared.session.Map2DoseSource? = null,
    /** The active profile, whose dose the card shows; null when none is chosen. */
    profileId: String? = null,
) {
    // Kept out of screenshots, screen recording and the app switcher while on show (REQ-SW03-36 (b)).
    KeepOffScreenCapture()
    var selected by remember { mutableStateOf<SessionRecord?>(null) }

    val record = selected
    if (record != null) {
        SessionDetail(record = record, onBack = { selected = null }, modifier = modifier, edfDownload = edfDownload, fileTransfer = fileTransfer)
        return
    }

    // REQ-SW03-47 (f): sessions from before profiles belong to no one until the person who unlocks the install gives or deletes them.
    var keptApart by remember(store) { mutableStateOf(store.hasKeptApart()) }

    if (store.records.isEmpty()) {
        Column(modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(24.dp)) {
            if (keptApart) KeptApartCard(store) { keptApart = store.hasKeptApart() }
            Text(stringResource(Res.string.history_session_history), style = MaterialTheme.typography.headlineMedium)
            Spacer(Modifier.height(8.dp))
            Text(stringResource(Res.string.history_your_completed_sessions_will_appear_here), style = MaterialTheme.typography.bodyMedium)
            if (map2Dose != null) {
                Spacer(Modifier.height(16.dp))
                Map2DoseCard(map2Dose, profileId)
            }
        }
        return
    }

    LazyColumn(modifier = modifier.fillMaxSize().padding(16.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
        if (keptApart) item(key = KEPT_APART_CARD_TAG) { KeptApartCard(store) { keptApart = store.hasKeptApart() } }
        if (map2Dose != null) {
            item(key = MAP2_DOSE_CARD_TAG) { Map2DoseCard(map2Dose, profileId) }
        }
        items(store.records, key = { it.id }) { record ->
            Card(Modifier.fillMaxWidth().clickable { selected = record }) {
                Column(Modifier.padding(12.dp)) {
                    Text(record.protocolName, style = MaterialTheme.typography.titleMedium)
                    Text(record.sessionDay, style = MaterialTheme.typography.bodySmall) // day granularity — UHDR boundary
                    record.averageCoherenceScore?.let { Text(stringResource(Res.string.history_coherence_1f, formatFixed(it.toDouble(), 1))) }
                    Text(stringResource(Res.string.history_impedance_0_8_electrodes, record.impedancePassCount))
                }
            }
        }
    }
}

@Composable
private fun SessionDetail(
    record: SessionRecord,
    onBack: () -> Unit,
    modifier: Modifier = Modifier,
    edfDownload: life.neurone.shared.session.EdfDownloadModel?,
    fileTransfer: life.neurone.shared.migration.FileTransfer?,
) {
    val summary = remember(record.id) { CompletedSessionSummary.fromRecord(record) }
    Column(modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(16.dp)) {
        TextButton(onClick = onBack) { Text(stringResource(Res.string.consent_back_button)) }
        Text(record.protocolName, style = MaterialTheme.typography.headlineSmall)
        Text(record.sessionDay, style = MaterialTheme.typography.bodySmall)
        Spacer(Modifier.height(12.dp))

        Card(Modifier.fillMaxWidth()) {
            Column(Modifier.padding(16.dp)) {
                Text(stringResource(Res.string.history_0_min_session, summary.durationSeconds / 60), style = MaterialTheme.typography.titleMedium)
                summary.averageCoherenceScore?.let { Text(stringResource(Res.string.history_average_coherence_1f, formatFixed(it.toDouble(), 1))) }
                summary.rmssdMilliseconds?.let { Text(stringResource(Res.string.history_rmssd_0_ms, it)) }
                Text(stringResource(Res.string.history_impedance_0_8_electrodes_passed, summary.impedancePassCount))
            }
        }

        Spacer(Modifier.height(16.dp))
        AdaptiveAdjustmentsCard(events = summary.adaptationEvents)

        // The hub's session id is held in memory only (REQ-SW03-06), so only a session finished in this run can be downloaded.
        val sessionId = record.edfSessionId
        if (edfDownload != null && sessionId != null) {
            Spacer(Modifier.height(16.dp))
            EdfDownloadSection(edfDownload, sessionId, fileTransfer)
        }
    }
}

/**
 * Port of AdaptiveAdjustmentsCard from the retired SwiftUI app. Shows up to 5 closed-loop adjustments inline (plain
 * language, no raw biometrics), with "View all N" to expand; empty state when none were
 * recorded. GDPR Art. 13(2)(f) transparency surface.
 */
@Composable
fun AdaptiveAdjustmentsCard(events: List<AdaptationEvent>, modifier: Modifier = Modifier) {
    var expanded by remember { mutableStateOf(false) }
    Card(modifier.fillMaxWidth()) {
        Column(Modifier.padding(16.dp)) {
            Text(stringResource(Res.string.history_adaptive_adjustments), style = MaterialTheme.typography.titleMedium)
            Spacer(Modifier.height(8.dp))
            if (events.isEmpty()) {
                Text(
                    stringResource(Res.string.history_no_automatic_adjustments_were_recorded_for_t),
                    style = MaterialTheme.typography.bodySmall,
                )
            } else {
                val shown = if (expanded) events else events.take(5)
                for (event in shown) {
                    Text("• ${event.trigger.plainLanguageDescription}", style = MaterialTheme.typography.bodySmall)
                    Spacer(Modifier.height(6.dp))
                }
                if (!expanded && events.size > 5) {
                    TextButton(onClick = { expanded = true }) { Text(stringResource(Res.string.history_view_all_0, events.size)) }
                }
            }
        }
    }
}

const val KEPT_APART_CARD_TAG = "history_kept_apart"

/**
 * The sessions recorded before profiles existed, which belong to no profile (`REQ-SW03-47` (f)): how many there are, never what they are,
 * and the two things the person who unlocks the install may do with them, give them to the profile open now or delete them.
 */
@Composable
private fun KeptApartCard(store: SessionHistoryStore, onDone: () -> Unit) {
    var confirmDelete by remember { mutableStateOf(false) }
    Card(Modifier.fillMaxWidth().testTag(KEPT_APART_CARD_TAG)) {
        Column(Modifier.padding(12.dp)) {
            Text(stringResource(Res.string.history_kept_apart_title), style = MaterialTheme.typography.titleMedium)
            Spacer(Modifier.height(4.dp))
            Text(stringResource(Res.string.history_kept_apart_body), style = MaterialTheme.typography.bodyMedium)
            store.keptApartCount()?.takeIf { it > 0 }?.let { n ->
                Text(stringResource(Res.string.history_kept_apart_count, n.toString()), style = MaterialTheme.typography.bodySmall)
            }
            Spacer(Modifier.height(8.dp))
            Button(onClick = { store.adoptKeptApart(); onDone() }, modifier = Modifier.fillMaxWidth()) {
                Text(stringResource(Res.string.history_kept_apart_adopt))
            }
            TextButton(onClick = { confirmDelete = true }) {
                Text(stringResource(Res.string.history_kept_apart_delete), color = MaterialTheme.colorScheme.error)
            }
        }
    }
    if (confirmDelete) {
        AlertDialog(
            onDismissRequest = { confirmDelete = false },
            text = { Text(stringResource(Res.string.history_kept_apart_delete_confirm)) },
            confirmButton = {
                TextButton(onClick = { store.deleteKeptApart(); confirmDelete = false; onDone() }) {
                    Text(stringResource(Res.string.ui_delete), color = MaterialTheme.colorScheme.error)
                }
            },
            dismissButton = { TextButton(onClick = { confirmDelete = false }) { Text(stringResource(Res.string.common_cancel)) } },
        )
    }
}
