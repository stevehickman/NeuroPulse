package life.neurone.shared

import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.launch
import life.neurone.core.common.ClearRecord
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.ProtectedStorage
import life.neurone.shared.migration.ClearStep
import life.neurone.shared.migration.DeviceKeys
import life.neurone.shared.migration.EraseStep
import life.neurone.shared.migration.StoppedClear
import life.neurone.shared.migration.Wiped

/**
 * The app's services for a host that keeps its state on disk: the composition root, built when the app starts and, on a phone, built again in
 * place.
 *
 * **When the app starts**, a clear or an erase that an earlier run began and did not finish is finished first ([stopped], `SWR-MG-08`). Until
 * then there is no run ([current]), so nothing else reads the store or writes to it.
 *
 * **In place**, for a host that cannot end its own run after an erase (the phones, `SWR-MG-17` (d)) or after the clear that follows a move
 * (`SWR-MG-06`), as the browser reloads its page. Either one deletes the files and the stored keys, but the run that made it still holds the
 * old state in memory, and a store, a gate or a coroutine of that run would write it back. A computer ends the process
 * ([PlatformServices.endRunAfterErase]); an iOS app is not to quit itself, and an Android app that kills its own process looks like a crash. So
 * [restart] does what a new process would: it cancels every coroutine the old [AppServices] started (each runs in a scope of its own, a child of
 * [parent]), lets go of it, and builds a fresh one from the same [platform], whose stores now read what the erase left on disk. The screens
 * follow [current], so nothing keeps a reference to the old run once they recompose.
 *
 * The platform itself is kept: its raw store, keystore and Bluetooth central are views onto the system, not copies of the app's state, and
 * they already reflect the erase. The Bluetooth link is dropped, and the new GATT manager takes the central's listener over.
 */
class RestartableAppServices(
    private val parent: CoroutineScope,
    val platform: PlatformServices,
    private val build: (scope: CoroutineScope) -> AppServices = { AppServices(platform, it) },
) {
    private var runScope: CoroutineScope = childScope()

    private val services = MutableStateFlow<AppServices?>(null)

    /** The run the screens show, or null until [stopped] is finished. Replaced by [restart]; read it each time rather than keeping it. */
    val current: StateFlow<AppServices?> = services.asStateFlow()

    private val erased = MutableStateFlow<Wiped?>(null)

    /**
     * What the last erase or clear of this device reported, until the person has read it ([acknowledgeErase]); null otherwise. The screen that
     * made it is gone with its run, so the fresh one says that it happened and what it could not do, and every launch says it again until then.
     */
    val lastErase: StateFlow<Wiped?> = erased.asStateFlow()

    /** The clear or the erase that had begun and was not finished when the app started, or null when there was none. */
    val stopped: StoppedClear? = recorded(ClearRecord::begun)?.let { StoppedClear(platform, it.isErase) }

    /** Keeps the screen on while [stopped] is finished: there is no run yet, and so no guard of a run's ([AppServices.screenAwakeGuard]). */
    val screenAwakeGuard = ScreenAwakeGuard(platform.screenKeeper)

    private var finishing: Job? = null

    // Last, because the first try can be made, and the run built, before this returns.
    init { if (stopped == null) start() else finish() }

    /** One try at finishing [stopped], and then the first run. */
    fun finish() {
        val clear = stopped ?: return
        if (finishing?.isActive == true) return
        finishing = parent.launch { if (clear.finish()) start() }
    }

    private fun start() {
        removeAKeyLeftBehind()
        erased.value = recorded(ClearRecord::finished)?.let { if (it.isErase) EraseStep.Done(it.keyKept) else ClearStep.Done(it.removeOsBond) }
        services.value = build(runScope)
    }

    /**
     * Tries again for a key that an erase of this device had to leave ([EraseStep.Done.keyKept]), and answers whether it is gone now. Asked
     * before a run is built, and only until a run has sealed something: from then on the key can be the one that opens it.
     */
    private fun removeAKeyLeftBehind(): Boolean = runCatching {
        val host = platform.keyValueStore
        if (!ClearRecord.leftAKey(host)) return false
        val sealedAtRest = EncryptedKeyValueStore.uhdrKeys() + EncryptedKeyValueStore.warrantyOwnerKeys()
        if (ProtectedStorage.holdsSealedValue(host, sealedAtRest) || DeviceKeys(platform).destroy(leftBefore = true)) return false
        ClearRecord.keyIsGone(host)
        true
    }.getOrDefault(false)

    /** Null also when the core does not load. The run then says what is wrong, as it does whenever it cannot open what is stored. */
    private fun recorded(read: (KeyValueStore) -> ClearRecord?): ClearRecord? = runCatching { read(platform.keyValueStore) }.getOrNull()

    /** Whether the app's files are being overwritten and deleted now, before a run or by one ([AppServices.isWiping]). */
    val isWiping: Boolean get() = stopped?.isWiping == true || services.value?.isWiping == true

    /**
     * What a host calls when the system wakes the app for the backup ([AppServices.runBackgroundBackup]). The time the system gives for it goes
     * to finishing [stopped] first, and where that fails there is nothing to back up.
     */
    suspend fun runBackgroundBackup() {
        finishing?.join()
        services.value?.runBackgroundBackup()
    }

    /**
     * Drops the current run after an erase or a clear and starts a fresh one. The old run's coroutines are cancelled **before** the new run
     * is built, so none of them writes its state into the store that was just emptied.
     */
    fun restart(after: Wiped) {
        runScope.cancel()
        try { platform.bleCentral.disconnect() } catch (ignored: Exception) {
            // The helmet is already forgotten; a central that cannot disconnect now is not worth stopping the restart for.
        }
        runScope = childScope()
        erased.value = if (after is EraseStep.Done && removeAKeyLeftBehind()) after.copy(keyKept = false) else after
        services.value = build(runScope)
    }

    /** The person has read what the erase or the clear reported. A store that cannot write that down has the next launch say it again. */
    fun acknowledgeErase() {
        erased.value = null
        runCatching { ClearRecord.wasRead(platform.keyValueStore) }
    }

    private fun childScope(): CoroutineScope = CoroutineScope(parent.coroutineContext + SupervisorJob(parent.coroutineContext[Job]))
}
