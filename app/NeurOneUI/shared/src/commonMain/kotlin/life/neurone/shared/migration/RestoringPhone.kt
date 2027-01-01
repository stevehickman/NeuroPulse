package life.neurone.shared.migration

import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Job
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.launch
import life.neurone.shared.MigrationPlace

/**
 * A restore from a folder, a cloud account or a file, from its choice in Settings until it is done or the person leaves it (SWR-MG-02,
 * SWR-MG-03).
 *
 * The run holds it and not a screen, as it holds a move from another phone ([ReceivingPhone]): a restore of a move that is cut off leaves the
 * backup claimed (SWR-MG-07) and a part of it on this phone. While [page] is set it is the only page there is.
 */
class RestoringPhone(
    /** The run's own scope. */
    private val run: CoroutineScope,
    /** Where this device keeps a backup, which the person may change on the page itself. */
    private val chosenPlace: StateFlow<MigrationPlace?>,
    /** Told what the restore did, for the app to say. */
    private val onDone: (RestoreReport) -> Unit,
    private val newModel: (PlaceInHand) -> MigrationRestoreModel,
) {
    class Page(val from: PlaceInHand, val model: MigrationRestoreModel) {
        internal val fileOpened = MutableStateFlow<Boolean?>(null)

        /** Whether the person has chosen the file to restore; null until they have answered the dialog. */
        val opened: StateFlow<Boolean?> = fileOpened.asStateFlow()
    }

    private val inHand = MutableStateFlow<Page?>(null)
    val page: StateFlow<Page?> = inHand.asStateFlow()

    private var following: Job? = null
    private var checking: Job? = null
    private var working: Job? = null

    /** [transfer] is the host's dialogs for a file, the same for the whole run ([life.neurone.shared.PlatformServices.rememberFileTransfer]). */
    fun begin(transfer: FileTransfer?) {
        if (inHand.value != null) return
        open(transfer)
        following = run.launch {
            chosenPlace.collect { if (it !== inHand.value?.from?.chosen && inHand.value?.model?.step?.value != RestoreStep.Running) open(transfer) }
        }
    }

    private fun open(transfer: FileTransfer?) {
        checking?.cancel()
        val from = PlaceInHand(chosenPlace.value, transfer)
        val page = Page(from, newModel(from))
        inHand.value = page
        checking = run.launch { page.model.checkStorage() }
        // A backup that is a file is looked at once the person has chosen the file; any other place is looked at now.
        if (from.file == null) work { look() }
    }

    private fun work(step: suspend MigrationRestoreModel.() -> Unit) {
        val model = inHand.value?.model ?: return
        if (model.step.value == RestoreStep.Running) return
        working?.cancel()
        working = run.launch {
            model.step()
            // One that failed stays: the person is told why and tries again.
            val done = model.step.value as? RestoreStep.Done ?: return@launch
            onDone(done.report)
            close()
        }
    }

    /** Asks the person for the file, and looks at it. Asked again, the last dialog is the one that counts. */
    fun openFile() {
        val page = inHand.value ?: return
        val file = page.from.file ?: return
        work {
            val opened = answered(file::openBackup)
            page.fileOpened.value = opened
            if (opened) look()
        }
    }

    /** The whole restore, under the recovery code or passphrase the person typed. */
    fun submitSecret(text: String) = work { submitSecret(text) }

    fun retry() = work { retry() }

    fun releaseClaim() = work { releaseClaim() }

    /** Back to the app. Not while it restores: a part of the backup may be here already. */
    fun leave() {
        if (inHand.value?.model?.step?.value != RestoreStep.Running) stop()
    }

    /** Ends the restore whatever it is at: nothing can be read or written any more, because the gate has closed ([life.neurone.shared.PresenceLock]). */
    fun stop() {
        working?.cancel()
        close()
    }

    private fun close() {
        following?.cancel()
        checking?.cancel()
        inHand.value = null
    }
}
