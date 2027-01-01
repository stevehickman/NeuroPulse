package life.neurone.shared.migration

import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Job
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.launch
import life.neurone.core.common.KeyValueStore
import life.neurone.core.migration.LINK_ROUTE
import life.neurone.core.migration.LinkSendSession
import life.neurone.core.migration.LinkTransport
import life.neurone.core.migration.MemoryObjectStore
import life.neurone.core.migration.MigrationItemStore
import life.neurone.shared.MigrationPlace

/** How far a move to another phone has got, on the phone that sends it. */
sealed interface SendPhase {
    /** The backup the other phone is to have, until the person asks for the code. */
    class Backup(val model: MigrationBackupModel) : SendPhase

    /** The other phone may come for it, with the code. */
    class Code(val session: LinkSendSession) : SendPhase

    /** The other phone has everything, and this one is to be cleared. */
    data object Clear : SendPhase
}

/**
 * A move from this phone straight to another one, and the clear that follows it, from its choice in Settings until the person leaves it
 * (SWR-MG-10).
 *
 * The run holds it and not a screen, as it holds the move to this phone ([ReceivingPhone]) and for the same reason. While [phase] is set its
 * page is the only one there is. The recovery code is the page's all the same: it goes with it ([MigrationBackupModel.forgetCode]).
 */
class SendingPhone(
    /** The run's own scope. */
    private val run: CoroutineScope,
    /** Null on a host that cannot reach another phone: no move begins there. */
    private val transport: LinkTransport?,
    private val keys: KeyValueStore,
    private val items: List<MigrationItemStore>,
) {
    /**
     * Where a bundle waits while it goes straight to another phone: in memory, behind a claim only this process can take, so nothing of it is
     * left on disk to find. The clear reads the new phone's confirmation from it.
     */
    private val place = MigrationPlace("", MemoryObjectStore(), LINK_ROUTE)

    private val inHand = MutableStateFlow<SendPhase?>(null)
    val phase: StateFlow<SendPhase?> = inHand.asStateFlow()

    private var working: Job? = null

    /** [LAST_MOVE_KEY] as the last backup made here left it. */
    private var made: String? = null

    /**
     * Where the clear finds the new phone's confirmation, if the last backup this phone made for a move was made here; null if it was not. The
     * core clears against that backup and no other, so one made later in a folder sends the clear there again.
     */
    val clearPlace: MigrationPlace? get() = place.takeIf { made != null && made == keys.getString(LAST_MOVE_KEY) }

    /** A move from the start. Also after one that was never confirmed: another phone has claimed that backup, so it cannot be sent again. */
    fun begin() {
        if (transport == null) return
        inHand.value = SendPhase.Backup(MigrationBackupModel(place, keys, items).apply { chooseKind(BackupKind.MIGRATE) })
    }

    /** Makes the backup, once [unlockedBy] has given the model what is to open it. */
    fun make(unlockedBy: suspend MigrationBackupModel.() -> Unit) {
        val model = (inHand.value as? SendPhase.Backup)?.model ?: return
        if (working?.isActive == true) return
        working = run.launch {
            model.unlockedBy()
            if (model.step.value is BackupStep.Done) made = keys.getString(LAST_MOVE_KEY)
        }
    }

    /** Waits for the other phone, with a new code. */
    fun showCode() {
        val transport = transport ?: return
        working?.cancel()
        val session = LinkSendSession(place.store, transport)
        inHand.value = SendPhase.Code(session)
        working = run.launch { session.run() }
    }

    fun clear() {
        inHand.value = SendPhase.Clear
    }

    /** Back to the app. The other phone is hung up on, and the code is good for nothing from here on. */
    fun leave() {
        working?.cancel()
        (inHand.value as? SendPhase.Backup)?.model?.forgetCode()
        inHand.value = null
    }

    private companion object {
        /** The core's record of the last backup made for a move, wherever it went (SWR-MG-08). */
        const val LAST_MOVE_KEY = "np.migration.pending-clear"
    }
}
