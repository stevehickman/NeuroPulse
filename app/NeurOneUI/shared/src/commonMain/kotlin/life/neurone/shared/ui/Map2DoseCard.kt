package life.neurone.shared.ui

import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.material3.Card
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.produceState
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.unit.dp
import kotlin.coroutines.cancellation.CancellationException
import life.neurone.core.dose.Map2DoseGap
import life.neurone.core.dose.Map2DoseTotals
import life.neurone.core.dose.PbmWavelength
import life.neurone.core.platform.formatFixed
import life.neurone.shared.resources.Res
import life.neurone.shared.resources.*
import life.neurone.shared.session.Map2DoseSource
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource

// The person's PBM dose per wavelength, built on this device from their own UHDR session files (`REQ-SW03-82`, `OI-NVRAM-29`;
// `NP-FW-NVRAM-001` §8.3, §8.5, D-38, D-41). The principal ruled that the dose is kept per wavelength because that can be clinically useful
// to the person, that it is theirs for their own app, and that it never reaches the fleet (`docs/human-input/oi-nvram-22-dose-accum-wavelengths.md`
// §7). So the card computes in memory from what its source reads and keeps nothing: no total is stored, sent or written back to the helmet
// (`DOSE-01`, D-19). It is drawn on the History tab, inside the presence gate and kept off screen capture with the rest of that tab.
//
// WHAT IT NEVER DOES. It never shows a 0 for a wavelength nothing measured: that row says "not measured". A total that leaves something out is
// shown as "at least", rounded down so the figure is still a floor, and every gap the totals carry is said in words beside them, the
// intranasal probe's always (`REQ-SW03-43`, `REQ-SW03-81`).

/** What the card is showing. */
private sealed interface Map2DoseState {
    data object Loading : Map2DoseState
    data object NoProfile : Map2DoseState
    data object Unreadable : Map2DoseState
    class Ready(val totals: Map2DoseTotals) : Map2DoseState
}

const val MAP2_DOSE_CARD_TAG = "map2_dose_card"

/** The test tag of the row for [w]. */
fun map2DoseRowTag(w: PbmWavelength): String = "map2_dose_row_" + w.nanometres

/**
 * [owner]'s dose per wavelength, from the session files [source] holds for them. [owner] is the active profile, or null when none is
 * chosen: the card then asks for one and reads nothing.
 */
@Composable
fun Map2DoseCard(source: Map2DoseSource, owner: String?, modifier: Modifier = Modifier) {
    val state by produceState<Map2DoseState>(Map2DoseState.Loading, source, owner) {
        value = if (owner == null) {
            Map2DoseState.NoProfile
        } else {
            try {
                Map2DoseState.Ready(Map2DoseTotals.ofFiles(owner, source.filesOf(owner)))
            } catch (ex: CancellationException) {
                throw ex
            } catch (ex: Exception) {
                Map2DoseState.Unreadable
            }
        }
    }
    Card(modifier.fillMaxWidth().testTag(MAP2_DOSE_CARD_TAG)) {
        Column(Modifier.padding(16.dp)) {
            Text(stringResource(Res.string.map2_dose_title), style = MaterialTheme.typography.titleMedium)
            Text(stringResource(Res.string.map2_dose_subtitle), style = MaterialTheme.typography.bodySmall)
            Spacer(Modifier.height(8.dp))
            when (val s = state) {
                Map2DoseState.Loading -> Unit
                Map2DoseState.NoProfile -> Text(stringResource(Res.string.map2_dose_no_profile), style = MaterialTheme.typography.bodyMedium)
                Map2DoseState.Unreadable -> Text(stringResource(Res.string.map2_dose_files_unreadable), style = MaterialTheme.typography.bodyMedium)
                is Map2DoseState.Ready -> Map2DoseTotalsView(s.totals)
            }
        }
    }
}

@Composable
private fun Map2DoseTotalsView(totals: Map2DoseTotals) {
    if (totals.sessionsCounted == 0) {
        Text(stringResource(Res.string.map2_dose_no_files), style = MaterialTheme.typography.bodyMedium)
        return
    }
    for (w in PbmWavelength.entries) {
        val nm = w.nanometres.toString()
        val total = totals.total(w).measuredJPerCm2
        val text = when {
            total == null -> stringResource(Res.string.map2_dose_row_not_measured, nm)
            totals.isFloor(w) -> stringResource(Res.string.map2_dose_row_at_least, nm, map2DoseShown(total, floor = true))
            else -> stringResource(Res.string.map2_dose_row_total, nm, map2DoseShown(total, floor = false))
        }
        Text(text, Modifier.testTag(map2DoseRowTag(w)), style = MaterialTheme.typography.bodyLarge)
    }
    Spacer(Modifier.height(4.dp))
    Text(
        pluralString(
            PluralForms(
                Res.string.map2_dose_sessions_one, Res.string.map2_dose_sessions_other, Res.string.map2_dose_sessions_zero,
                Res.string.map2_dose_sessions_two, Res.string.map2_dose_sessions_few, Res.string.map2_dose_sessions_many,
            ),
            totals.sessionsCounted,
        ),
        style = MaterialTheme.typography.bodySmall,
    )
    for (gap in Map2DoseGap.entries) {
        if (gap in totals.gaps) {
            Spacer(Modifier.height(6.dp))
            Text(stringResource(map2DoseGapText(gap)), style = MaterialTheme.typography.bodySmall)
        }
    }
}

/** The words for [gap]. Every gap has its own, so none is shown as no dose. */
fun map2DoseGapText(gap: Map2DoseGap): StringResource = when (gap) {
    Map2DoseGap.NOT_MEASURED -> Res.string.map2_dose_gap_not_measured
    Map2DoseGap.BASE_TILE_1064_NOT_MEASURED -> Res.string.map2_dose_gap_base_tile_1064
    Map2DoseGap.INTRANASAL_NOT_PER_WAVELENGTH -> Res.string.map2_dose_gap_intranasal
    Map2DoseGap.UNREADABLE_RECORDS -> Res.string.map2_dose_gap_unreadable_records
    Map2DoseGap.FILE_NOT_READ_TO_END -> Res.string.map2_dose_gap_file_not_read_to_end
    Map2DoseGap.SESSION_NOT_ENDED -> Res.string.map2_dose_gap_session_not_ended
}

/**
 * [value] J/cm² as the card shows it: to one decimal place (`UC-350`), rounded to the nearest, or for a [floor] rounded down, so that
 * "at least" is never above the figure the files give.
 */
fun map2DoseShown(value: Double, floor: Boolean): String {
    val nearest = formatFixed(value, 1)
    if (!floor || nearest.toDouble() <= value) return nearest
    return formatFixed(nearest.toDouble() - 0.1, 1)
}
