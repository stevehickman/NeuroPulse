package life.neurone.shared.migration

import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Job
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.launch
import life.neurone.shared.MigrationPlace

/** A place to back up into or restore from, and the file it stands for where this device has no place of its own. */
class PlaceInHand(
    /** The host's place as it was when this was made; null when there is none. */
    val chosen: MigrationPlace?,
    transfer: FileTransfer?,
) {
    /** The file the person carries, when that is the place. */
    val file: PortableFilePlace? = if (chosen == null && transfer != null) PortableFilePlace(transfer) else null
    val place: MigrationPlace? get() = chosen ?: file?.place
}

/** A dialog that fails is one that saved or opened nothing, which its page says. */
internal suspend fun answered(dialog: suspend () -> Boolean): Boolean = try {
    dialog()
} catch (cancelled: CancellationException) {
    throw cancelled
} catch (ignored: Exception) {
    false
}

/**
 * A backup into a folder, a cloud account or a file, from its choice in Settings until the person leaves it (SWR-MG-02, SWR-MG-03).
 *
 * The run holds it and not a screen, as it holds a direct move ([SendingPhone]) and for the same reason. While [page] is set it is the only
 * page there is. The recovery code is the page's all the same: it goes with it ([MigrationBackupModel.forgetCode]).
 */
class BackingUpPhone(
    /** The run's own scope. */
    private val run: CoroutineScope,
    /** Where this device keeps a backup, which the person may change on the page itself. */
    private val chosenPlace: StateFlow<MigrationPlace?>,
    private val newModel: (PlaceInHand) -> MigrationBackupModel,
) {
    class Page(val into: PlaceInHand, val model: MigrationBackupModel) {
        internal val fileSaved = MutableStateFlow<Boolean?>(null)

        /** Whether the backup was saved as a file; null until the person has answered the dialog. */
        val saved: StateFlow<Boolean?> = fileSaved.asStateFlow()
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
            chosenPlace.collect { if (it !== inHand.value?.into?.chosen && inHand.value?.model?.step?.value != BackupStep.Running) open(transfer) }
        }
    }

    private fun open(transfer: FileTransfer?) {
        working?.cancel()
        checking?.cancel()
        inHand.value?.model?.forgetCode()
        val into = PlaceInHand(chosenPlace.value, transfer)
        val page = Page(into, newModel(into))
        inHand.value = page
        checking = run.launch { page.model.checkStorage() }
    }

    /** Makes the backup, once [unlockedBy] has given the model what is to open it. */
    fun make(unlockedBy: suspend MigrationBackupModel.() -> Unit) {
        val model = inHand.value?.model ?: return
        if (model.step.value == BackupStep.Running) return
        working?.cancel()
        working = run.launch { model.unlockedBy() }
    }

    /** Offers the backup to the person as a file. Asked again, the last dialog is the one that counts. */
    fun saveFile() {
        val page = inHand.value ?: return
        val file = page.into.file ?: return
        working?.cancel()
        working = run.launch { page.fileSaved.value = answered(file::saveBackup) }
    }

    /** Back to the app. A backup that is being made ends unmade. */
    fun leave() {
        following?.cancel()
        checking?.cancel()
        working?.cancel()
        inHand.value?.model?.forgetCode()
        inHand.value = null
    }
}
