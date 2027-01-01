package life.neurone.shared.migration

import kotlinx.coroutines.NonCancellable
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.withContext
import life.neurone.shared.MigrationPlace

// The order of the warranty owner's backup and restore screens (REQ-SHDR-10 (t)), with no Compose in it. What a run may do is decided by
// the shared core and OwnerBackup.
//
// The owner chooses a place for each run: the place the install's backups are kept, or a file to carry. Neither screen changes the place
// itself, which is also where a person's own backup goes, and the owner's is kept apart from it (the principal, 2026-11-20, OI-PRIV-04 Q4).

/** Where the owner's backup screen stands. */
sealed interface OwnerBackupStep {
    data object Choose : OwnerBackupStep
    data object Running : OwnerBackupStep

    /** The place holds this owner's backup from another device, which may cover helmets this one has never met: replaced only on the owner's word. */
    data object AskReplace : OwnerBackupStep

    /** The backup is made and held in memory only. It is no backup until the owner has saved the file. */
    class SaveFile(val notSaved: Boolean) : OwnerBackupStep

    /** [place] is the label of the place it went to, or null for a file the owner saved. */
    class Done(val place: String?) : OwnerBackupStep
    class Stopped(val why: OwnerBundleResult) : OwnerBackupStep
}

class OwnerBackupModel(
    private val runs: OwnerBackup,
    /** The place the install's backups are kept, or null when there is none. */
    val place: MigrationPlace?,
    /** The system's file dialogs, or null where there are none. */
    private val transfer: FileTransfer?,
    /** True while a new holder of the role owes their first backup, which is made even when it is empty (`REQ-SW03-48` (f)). */
    private val firstOwed: () -> Boolean = { false },
    /** Told when a backup is made and where, with null for a file, and for a file not before it is saved. */
    private val onMade: (MigrationPlace?) -> Unit = {},
) {
    private var file = newFile()
    private val state = MutableStateFlow<OwnerBackupStep>(OwnerBackupStep.Choose)
    val step: StateFlow<OwnerBackupStep> = state.asStateFlow()

    val offersFile: Boolean get() = file != null

    suspend fun toPlace() {
        run(place ?: return, replaceOther = false)
    }

    /** The owner's word to replace the other device's backup. */
    suspend fun replace() {
        if (state.value is OwnerBackupStep.AskReplace) run(place ?: return, replaceOther = true)
    }

    suspend fun toFile() {
        // A file of its own each time: an empty first backup is written only where none stands, and one not saved is still in the last file.
        file = newFile()
        run((file ?: return).place, replaceOther = false)
    }

    /** Show the save dialog. Until the file is saved the step stays where it is, so the owner may try again. */
    suspend fun saveFile() {
        val asked = state.value as? OwnerBackupStep.SaveFile ?: return
        val saved = file?.saveBackup() == true
        // The dialog may answer after the owner has gone on to something else.
        if (saved) onMade(null)
        if (state.value === asked) state.value = if (saved) OwnerBackupStep.Done(null) else OwnerBackupStep.SaveFile(notSaved = true)
    }

    fun back() {
        if (state.value !is OwnerBackupStep.Running) state.value = OwnerBackupStep.Choose
    }

    private fun newFile() = transfer?.let { PortableFilePlace(it, ownersBundle = true) }

    private suspend fun run(to: MigrationPlace, replaceOther: Boolean) {
        if (state.value is OwnerBackupStep.Running) return
        state.value = OwnerBackupStep.Running
        val toFile = to === file?.place
        // To its end though the page is left: a backup written and not recorded as made would be asked for again.
        val ended = withContext(NonCancellable) {
            val owed = firstOwed()
            val done = runs.backUp(to, replaceOther, evenIfEmpty = owed)
            // An empty first backup is refused only where this owner's own stands already: an earlier run wrote it and stopped before saying so.
            val stands = owed && done is OwnerBundleResult.Failed && done.reason == OwnerBackup.NOTHING_TO_BACK_UP
            if (!toFile && (done is OwnerBundleResult.Done || stands)) { onMade(to); OwnerBundleResult.Done("") } else done
        }
        state.value = when {
            ended is OwnerBundleResult.Done -> if (toFile) OwnerBackupStep.SaveFile(notSaved = false) else OwnerBackupStep.Done(to.label)
            ended is OwnerBundleResult.Failed && ended.reason == OwnerBackup.OTHER_DEVICES -> OwnerBackupStep.AskReplace
            else -> OwnerBackupStep.Stopped(ended)
        }
    }
}

/** Where the owner's restore screen stands. */
sealed interface OwnerRestoreStep {
    /** [noFile] when the owner was asked for a file and chose none. */
    class Choose(val noFile: Boolean = false) : OwnerRestoreStep

    /** [problem] is why the code typed last was refused. */
    class EnterCode(val problem: SecretProblem?) : OwnerRestoreStep
    data object Running : OwnerRestoreStep

    /** [empty] when the code opened a backup that holds no helmet, so no choice was restored. */
    class Done(val empty: Boolean) : OwnerRestoreStep
    class Stopped(val why: OwnerBundleResult) : OwnerRestoreStep
}

class OwnerRestoreModel(private val runs: OwnerBackup, val place: MigrationPlace?, transfer: FileTransfer?) {
    private val file = transfer?.let { PortableFilePlace(it, ownersBundle = true) }
    private val state = MutableStateFlow<OwnerRestoreStep>(OwnerRestoreStep.Choose())
    val step: StateFlow<OwnerRestoreStep> = state.asStateFlow()

    val offersFile: Boolean get() = file != null

    private var from: MigrationPlace? = null

    fun fromPlace() {
        from = place ?: return
        state.value = OwnerRestoreStep.EnterCode(null)
    }

    suspend fun fromFile() {
        val f = file ?: return
        val asked = state.value as? OwnerRestoreStep.Choose ?: return
        val opened = f.openBackup()
        // The dialog may answer after the owner has chosen the place instead.
        if (state.value !== asked) return
        if (opened) from = f.place
        state.value = if (opened) OwnerRestoreStep.EnterCode(null) else OwnerRestoreStep.Choose(noFile = true)
    }

    /**
     * Restore with the code the owner [typed]. A code that is refused leaves them on the same step, to try again. [shown] runs once the
     * screen says it is restoring: making the key is slow and holds the thread that draws.
     */
    suspend fun submit(typed: String, shown: suspend () -> Unit = {}) {
        val source = from ?: return
        if (state.value !is OwnerRestoreStep.EnterCode) return
        state.value = OwnerRestoreStep.Running
        shown()
        state.value = when (val ended = runs.restore(source, typed)) {
            is OwnerBundleResult.Done -> OwnerRestoreStep.Done(ended.empty)
            is OwnerBundleResult.CodeRefused -> OwnerRestoreStep.EnterCode(ended.problem)
            else -> OwnerRestoreStep.Stopped(ended)
        }
    }

    fun back() {
        if (state.value !is OwnerRestoreStep.Running) state.value = OwnerRestoreStep.Choose()
    }
}
