package life.neurone.shared.migration

import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.serialization.json.boolean
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.migration.ClearActions
import life.neurone.core.migration.MigrationFlow
import life.neurone.core.migration.StandardMigrationHost
import life.neurone.shared.PlatformServices

/**
 * A clear or an erase of this device that an earlier run of the app began and did not finish (SWR-MG-08): the app was ended, or a step failed
 * and nobody tried again. It works on what the host has, with no run of the app, because a run would read what is left of the last person's
 * data and keep things beside it that the clear would then take.
 */
class StoppedClear(private val platform: PlatformServices, val isErase: Boolean) {
    /** A backup folder that the person chose inside the app's own is not known here, as it is not to a locked run's erase (`OI-PRIV-19`). */
    private val files = platform.migrationFiles?.let { fixed -> DeferredFileStore { platform.migrationFilesExcluding(null) ?: fixed } }

    /** As [life.neurone.shared.AppServices.isWiping]. */
    val isWiping: Boolean get() = files?.isInUse == true

    private val failed = MutableStateFlow(false)

    /** Whether the last try to finish it stopped too. */
    val hasFailed: StateFlow<Boolean> = failed.asStateFlow()

    /** One try at every step, from the first: the run that was ended may have written something since any of them. Answers whether it is finished. */
    suspend fun finish(): Boolean {
        failed.value = false
        val params = buildJsonObject {
            put("resume", true)
            put("canRemoveOsBond", false)
        }
        val done = try {
            MigrationFlow.run("clear", params, StandardMigrationHost(emptyList(), null, actions()), null, platform.keyValueStore, null, files)["ok"]!!
                .jsonPrimitive.boolean
        } catch (cancelled: CancellationException) {
            throw cancelled
        } catch (ignored: Exception) {
            false
        }
        failed.value = !done
        return done
    }

    private fun actions(): ClearActions {
        val forgetHub = {
            platform.bleCentral.disconnect()
            platform.bleCentral.forgetHub()
        }
        if (isErase) return EraseActions(platform.secretKeyStore, forgetHub, platform.gatedKeyStore, platform.ownerKeyStore)
        // Only a run that has a key store can begin a clear. A launch that has none now cannot say that the key is gone.
        return SharedClearActions({ checkNotNull(platform.secretKeyStore).destroy() }, forgetHub, platform.gatedKeyStore)
    }
}
