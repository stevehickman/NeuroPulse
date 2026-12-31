package life.neurone.shared.ui

import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.material3.Card
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import life.neurone.core.prediction.PredictedPart
import life.neurone.core.prediction.PredictionReminders
import life.neurone.core.prediction.ShownPrediction
import life.neurone.shared.AppServices
import life.neurone.shared.resources.*
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource

// The faults the fleet predicts for the connected helmet (NP-SW-001 §6.3.11). Which are shown, and to whom, is the core's
// (PredictionReminders); this file words them. A prediction names a part and a fault, and nothing here says how much or when the helmet
// was used, because nothing sent says it (SWR-PF-04 (d)).

/**
 * The words of the catalogue's parts and faults, by the key a row names (`SWR-PF-03` (a)). Empty with the catalogue:
 * `scripts/check-prediction-catalogue.ts` fails a row whose keys are not here.
 */
internal val PREDICTION_NAMES: Map<String, StringResource> = mapOf()

/** The part, and where it is: "PBM tile (socket 5)". */
@Composable
private fun partText(p: ShownPrediction, names: Map<String, StringResource>): String? {
    val name = stringResource(names[p.row.partNameKey] ?: return null)
    val socket = p.fault.socket
    val slot = p.fault.slot
    return when {
        socket != null -> "$name (${stringResource(Res.string.prediction_part_socket, socket.toString())})"
        p.fault.part == PredictedPart.PORT && slot != null -> "$name (${stringResource(Res.string.prediction_part_port, slot.toString())})"
        else -> name
    }
}

@Composable
private fun PredictionText(p: ShownPrediction, names: Map<String, StringResource>) {
    val part = partText(p, names) ?: return
    val fault = stringResource(names[p.row.faultNameKey] ?: return)
    Text(stringResource(Res.string.prediction_reminder_body, part, fault), style = MaterialTheme.typography.bodyMedium)
    if (p.measured.isNotEmpty()) {
        Text(stringResource(Res.string.prediction_reminder_measured, p.measured.joinToString(", ")), style = MaterialTheme.typography.bodySmall)
    }
}

/** The reminders for whoever is about to start a session. They hold nothing back: each can be read past, and put off up to its limit. */
@Composable
internal fun PredictionReminderCards(app: AppServices) {
    val read by app.predictionsRead.collectAsState()
    var snoozed by remember { mutableIntStateOf(0) }
    val shown = remember(read, snoozed) { app.predictionReminders.forWearer() }
    PredictionReminderList(shown, onSnooze = { app.predictionReminders.snooze(it); snoozed++ })
}

@Composable
internal fun PredictionReminderList(shown: List<ShownPrediction>, onSnooze: (ShownPrediction) -> Unit, names: Map<String, StringResource> = PREDICTION_NAMES) {
    shown.forEach { p ->
        Card(Modifier.fillMaxWidth()) {
            Column(Modifier.padding(16.dp)) {
                Text(stringResource(Res.string.prediction_reminder_title), style = MaterialTheme.typography.titleMedium)
                Spacer(Modifier.height(4.dp))
                PredictionText(p, names)
                if (p.canSnooze) {
                    TextButton(onClick = { onSnooze(p) }) { Text(stringResource(Res.string.consumable_snooze)) }
                }
            }
        }
        Spacer(Modifier.height(12.dp))
    }
}

/** The warranty owner's list (`SWR-PF-04`, `SWR-PF-05` (c)). */
@Composable
internal fun PredictedFaultsSection(app: AppServices) {
    val read by app.predictionsRead.collectAsState()
    PredictedFaultsList(remember(read) { app.predictionReminders.forOwner() })
}

/** Nothing at all where nothing true can be said. */
@Composable
internal fun PredictedFaultsList(view: PredictionReminders.OwnerView, names: Map<String, StringResource> = PREDICTION_NAMES) {
    if (view == PredictionReminders.OwnerView.Unknown) return
    Spacer(Modifier.height(24.dp))
    Text(stringResource(Res.string.prediction_owner_heading), style = MaterialTheme.typography.titleMedium)
    Spacer(Modifier.height(8.dp))
    when (view) {
        PredictionReminders.OwnerView.NoneYet -> Text(stringResource(Res.string.prediction_owner_none_yet), style = MaterialTheme.typography.bodyMedium)
        PredictionReminders.OwnerView.None -> Text(stringResource(Res.string.prediction_owner_none), style = MaterialTheme.typography.bodyMedium)
        is PredictionReminders.OwnerView.Faults -> {
            view.shown.forEach { p ->
                PredictionText(p, names)
                p.fault.unfittedUid?.let {
                    Text(stringResource(Res.string.prediction_owner_unfitted_module, it.uppercase()), style = MaterialTheme.typography.bodySmall)
                }
                Spacer(Modifier.height(8.dp))
            }
            Text(stringResource(Res.string.prediction_owner_claim_hint), style = MaterialTheme.typography.bodySmall)
        }
        PredictionReminders.OwnerView.Unknown -> Unit
    }
}
