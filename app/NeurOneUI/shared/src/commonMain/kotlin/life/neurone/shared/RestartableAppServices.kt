package life.neurone.shared

import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import life.neurone.shared.migration.EraseStep

/**
 * The app's services for a host that cannot end its own run after an erase (the phones, `SWR-MG-17` (d)): the composition root, built
 * again in place, as the browser reloads its page.
 *
 * An erase deletes the files and the stored keys, but the run that made it still holds the old state in memory, and a store, a gate or a
 * coroutine of that run would write it back. A computer ends the process ([PlatformServices.endRunAfterErase]); an iOS app is not to quit
 * itself, and an Android app that kills its own process looks like a crash. So [restart] does what a new process would: it cancels every
 * coroutine the old [AppServices] started (each runs in a scope of its own, a child of [parent]), lets go of it, and builds a fresh one
 * from the same [PlatformServices], whose stores now read what the erase left on disk. The screens follow [current], so nothing keeps a
 * reference to the old run once they recompose.
 *
 * The platform itself is kept: its raw store, keystore and Bluetooth central are views onto the system, not copies of the app's state, and
 * they already reflect the erase. The Bluetooth link is dropped, and the new GATT manager takes the central's listener over.
 */
class RestartableAppServices(
    private val parent: CoroutineScope,
    private val build: (scope: CoroutineScope) -> AppServices,
) {
    private var runScope: CoroutineScope = childScope()

    private val services = MutableStateFlow(build(runScope))

    /** The run the screens show. Replaced by [restart]; read it each time rather than keeping it. */
    val current: StateFlow<AppServices> = services.asStateFlow()

    private val erased = MutableStateFlow<EraseStep.Done?>(null)

    /**
     * What the erase that started this run reported, until the person has read it ([acknowledgeErase]); null otherwise. The old run's
     * screen is gone with it, so the fresh one says that the erase happened and what it could not do.
     */
    val lastErase: StateFlow<EraseStep.Done?> = erased.asStateFlow()

    /**
     * Drops the current run after an erase and starts a fresh one. The old run's coroutines are cancelled **before** the new run is built,
     * so none of them writes its state into the store the erase just emptied.
     */
    fun restart(after: EraseStep.Done) {
        val old = services.value
        runScope.cancel()
        try { old.platform.bleCentral.disconnect() } catch (ignored: Exception) {
            // The erase already forgot the helmet; a central that cannot disconnect now is not worth stopping the restart for.
        }
        runScope = childScope()
        erased.value = after
        services.value = build(runScope)
    }

    /** The person has read what the erase reported. */
    fun acknowledgeErase() {
        erased.value = null
    }

    private fun childScope(): CoroutineScope = CoroutineScope(parent.coroutineContext + SupervisorJob(parent.coroutineContext[Job]))
}
