package life.neurone.shared.migration

import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Job
import kotlinx.coroutines.cancel
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.launch

/**
 * The clear of this phone from the moment the person has confirmed it, and the end of the run that made it (SWR-MG-06).
 *
 * The run holds it, not the screen it was asked for on: leaving that screen, or turning the phone, must not stop it part way. While [model]
 * is set it is the only page there is, because every other one shows, and would write back, what the last person had.
 *
 * A cleared run still holds the old state in memory, as an erased one does (SWR-MG-17), so it ends in the same ways. A phone drops it and
 * starts a fresh one, which says that the phone was cleared. A host with no [restart] stops everything the run has going and stays on the
 * clear's last page, from which a computer closes the app.
 */
class ClearingPhone(
    /** The run's own scope: what [restart] cancels. */
    private val run: CoroutineScope,
    private val restart: ((ClearStep.Done) -> Unit)?,
) {
    private val inHand = MutableStateFlow<MigrationClearModel?>(null)

    /** The clear the person confirmed, until they leave one that was refused. */
    val model: StateFlow<MigrationClearModel?> = inHand.asStateFlow()

    private var clearing: Job? = null

    fun start(confirmed: MigrationClearModel) {
        if (clearing?.isActive == true) return
        inHand.value = confirmed
        clearing = run.launch {
            confirmed.clear()
            // One that failed ends nothing: the person is told why and tries again (SWR-MG-08).
            val done = confirmed.step.value as? ClearStep.Done ?: return@launch
            if (restart != null) restart(done) else run.cancel()
        }
    }

    /** Back to the app, from a clear that was refused. One that has begun leaves nothing to go back to ([MigrationClearModel.begun]). */
    fun leave() {
        if (clearing?.isActive == true || inHand.value?.begun == true) return
        inHand.value = null
    }
}
