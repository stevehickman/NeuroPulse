package life.neurone.shared.migration

import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Job
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.launch

/**
 * A move from another phone straight to this one, from its choice in Settings until it is done or the person leaves it (SWR-MG-10).
 *
 * The run holds it, as it holds the clear ([ClearingPhone]), not the screen it was asked for on: a phone that is turned, or a helmet that
 * connects, must not end it, because both people would have to start again. While [model] is set its page is the only one there is.
 */
class ReceivingPhone(
    /** The run's own scope. */
    private val run: CoroutineScope,
    /** Told what the move restored, for the app to say. */
    private val onDone: (RestoreReport) -> Unit,
    private val newModel: () -> LinkReceiveModel,
) {
    private val inHand = MutableStateFlow<LinkReceiveModel?>(null)

    val model: StateFlow<LinkReceiveModel?> = inHand.asStateFlow()

    private var moving: Job? = null

    fun begin() {
        if (inHand.value == null) inHand.value = newModel()
    }

    /** The whole move, from the phone that shows [code]. */
    fun find(code: String) {
        val model = inHand.value ?: return
        if (moving?.isActive == true) return
        moving = run.launch {
            model.submitCode(code)
            // One that failed stays: the person is told why and tries again.
            val done = model.step.value as? LinkReceiveStep.Done ?: return@launch
            onDone(done.report)
            inHand.value = null
        }
    }

    /** Back to the app. Not while the phone restores: that backup is claimed and cannot be sent again, and it ends soon either way. */
    fun leave() {
        if (inHand.value?.step?.value != LinkReceiveStep.Restoring) stop()
    }

    /** Ends the move whatever it is at: nothing can be read or written any more, because the gate has closed ([life.neurone.shared.PresenceLock]). */
    fun stop() {
        moving?.cancel()
        inHand.value = null
    }
}
