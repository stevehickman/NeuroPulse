package life.neurone.shared.migration

import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.serialization.json.boolean
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.common.ClearRecord
import life.neurone.core.common.KeyValueStore
import life.neurone.core.data.RandomSource
import life.neurone.core.data.SystemRandomSource
import life.neurone.core.migration.ClearActions
import life.neurone.core.migration.FileStore
import life.neurone.core.migration.MigrationFlow
import life.neurone.core.migration.MigrationItemStore
import life.neurone.core.migration.StandardMigrationHost
import life.neurone.shared.MigrationPlace

// The old phone's clear screen, with no Compose in it (SWR-MG-06, SWR-MG-08, SWR-MG-09; issue #569 package 6p). The core
// clears only against the new phone's confirmation of the very backup on the place, never on a timer, and one that stopped
// part way is finished without asking again. This holds the order of the screens: look at the backup, ask the person to
// confirm an erase that cannot be undone, run the clear.

sealed interface ClearStep {
    /** This host cannot clear itself: it has nowhere a backup could be, or does not supply the platform's two clear steps. */
    data object NotAvailable : ClearStep

    data object Looking : ClearStep

    /** The backup on file; the person must confirm before anything is erased. */
    class Confirm(val info: BundleInfo) : ClearStep

    data object Running : ClearStep

    /** The clear finished. [removeBluetoothBond] is true when the person must also remove the pairing in the system settings. */
    class Done(val removeBluetoothBond: Boolean) : ClearStep, Wiped

    /** The core's reason code (`no_confirmation`, `other_bundle`, `step_failed`, ...); a clear that stopped part way is finished by the next try, or by the next launch ([StoppedClear]). */
    class Failed(val reason: String) : ClearStep
}

class MigrationClearModel(
    private val place: MigrationPlace?,
    private val keys: KeyValueStore,
    private val actions: ClearActions?,
    private val files: FileStore? = null,
    private val items: List<MigrationItemStore> = emptyList(),
    private val random: RandomSource = SystemRandomSource,
    /** Read before the clear, with no side effect: the analytics IDs this install holds events under (`OI-ANALYTICS-01` (5c)). */
    private val idsBeforeClear: (() -> List<String>)? = null,
    /** Run only once the core has accepted the clear, with the IDs read before it (often none); best effort, never fails the clear. */
    private val afterClear: (suspend (List<String>) -> Unit)? = null,
) {
    private val state = MutableStateFlow<ClearStep>(if (place == null || actions == null) ClearStep.NotAvailable else ClearStep.Looking)
    val step: StateFlow<ClearStep> = state.asStateFlow()

    private var info: BundleInfo? = null

    /**
     * Whether the core has accepted the clear and written down that it began. The first thing it deletes is the key, so all that the run still
     * has of the last person's is what it holds in memory, and going back to the app would write that down again.
     */
    var begun = false
        private set

    /** What [idsBeforeClear] gave at each try. A later one cannot read them: they were sealed under the key. */
    private var ids = emptyList<String>()

    suspend fun look() {
        val place = place ?: return
        if (actions == null) return
        // One that has begun needs nothing more of the backup, which may be on a drive that is no longer there (SWR-MG-08).
        info?.takeIf { begun }?.let { state.value = ClearStep.Confirm(it); return }
        state.value = ClearStep.Looking
        state.value = when (val r = inspectBundle(place, keys, random)) {
            is Inspected.Found -> { info = r.info; ClearStep.Confirm(r.info) }
            is Inspected.Failed -> ClearStep.Failed(r.reason)
        }
    }

    /** The person has confirmed the erase. Clears against the backup that was shown: the core refuses if the new phone confirmed another. */
    suspend fun clear() {
        val place = place ?: return
        val actions = actions ?: return
        val shown = (state.value as? ClearStep.Confirm)?.info ?: info ?: return
        state.value = ClearStep.Running
        ids = (ids + try { idsBeforeClear?.invoke().orEmpty() } catch (ignored: Exception) { emptyList() }).distinct()
        val host = StandardMigrationHost(items, null, actions)
        val params = buildJsonObject {
            if (begun) put("resume", true) else put("bundleHash", shown.bundleHash)
            put("canRemoveOsBond", false)
        }
        val done = try {
            MigrationFlow.run("clear", params, host, null, keys, place.store, files, random = random)
        } catch (cancelled: kotlinx.coroutines.CancellationException) {
            throw cancelled
        } catch (ignored: Exception) {
            // The key-value store itself failed (a full disk): a step that was not done, as one of the files' is.
            buildJsonObject { put("ok", false); put("reason", "step_failed") }
        }
        val ok = done["ok"]!!.jsonPrimitive.boolean
        // A store that cannot say is taken to hold the record: the app must not be used on over what may be half gone.
        begun = ok || try { ClearRecord.begun(keys) != null } catch (ignored: Exception) { true }
        // Only an accepted clear asks the vendor: a refused one leaves this phone's data, and its ID, as they were.
        if (ok) {
            try { afterClear?.invoke(ids) } catch (cancelled: kotlinx.coroutines.CancellationException) { throw cancelled } catch (ignored: Exception) { }
        }
        state.value = if (ok) {
            ClearStep.Done(done["removeOsBond"]?.jsonPrimitive?.boolean == true)
        } else {
            ClearStep.Failed(done["reason"]!!.jsonPrimitive.content)
        }
    }

    /** After a failure the person may look again; a clear that stopped part way is then done again from its first step (SWR-MG-08). */
    suspend fun retry() = look()
}
