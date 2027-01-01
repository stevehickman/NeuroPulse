package life.neurone.shared.migration

import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.JsonElement
import kotlinx.serialization.json.JsonPrimitive
import kotlinx.serialization.json.boolean
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.common.KeyValueStore
import life.neurone.core.data.BundleKeyDerivation
import life.neurone.core.data.BundleKeyMethod
import life.neurone.core.data.BundleSecret
import life.neurone.core.data.BundleSecretResult
import life.neurone.core.data.RandomSource
import life.neurone.core.data.SystemRandomSource
import life.neurone.core.migration.MigrationFlow
import life.neurone.core.migration.MigrationItemStore
import life.neurone.core.migration.StandardMigrationHost
import life.neurone.core.migration.toJson
import life.neurone.shared.MigrationPlace

// The restore screen's flow, with no Compose in it (SWR-MG-02, SWR-MG-03, SWR-MG-04, SWR-MG-05, SWR-MG-07, SWR-MG-08; issue
// #569 package 6p). Like the backup model it holds the order of the screens and nothing the core decides: the core reads the
// header, refuses a backup it cannot read whole, takes the claim only after the backup has opened, applies each item and reads
// it back, and confirms last.

/** What a restore did, as item codes the screen words with the core's `items` keys, and the two notices the core asks for. */
class RestoreReport(
    val kind: BackupKind?,
    val bundleHash: String,
    val restored: List<String>,
    val missing: List<String>,
    val omitted: List<String>,
    val notApplied: List<String>,
    /** The earlier consent choices were not restored, so the person is told and asked again (SWR-MG-04). */
    val consentNotRestored: Boolean,
    /** The backup was marked as received, which is what lets the old phone clear (SWR-MG-08). Only a migration needs it. */
    val confirmed: Boolean,
    /** What happened to the backup's recordings, for a health-data backup; null when it has none to restore or this host keeps none. */
    val waveforms: WaveformRestoreResult? = null,
)

sealed interface RestoreStep {
    data object NoPlace : RestoreStep

    /** Reading the header of the backup on the place. */
    data object Looking : RestoreStep

    /** The backup is there: ask for what it is locked with. [problem] is why the last try failed. */
    class EnterSecret(val info: BundleInfo, val problem: SecretProblem?) : RestoreStep

    data object Running : RestoreStep

    class Done(val report: RestoreReport) : RestoreStep

    /** The core's reason code; the screen words it with [MigrationBackupModel.messageKey]. */
    class Failed(val reason: String) : RestoreStep
}

class MigrationRestoreModel(
    private val place: MigrationPlace?,
    private val keys: KeyValueStore,
    private val items: List<MigrationItemStore> = emptyList(),
    private val random: RandomSource = SystemRandomSource,
    /** Puts the backup's recordings back in the UHDR folder; null where the host keeps none. */
    private val waveforms: WaveformBackup? = null,
    /**
     * Whether the place is checked on throwaway objects (SWR-MG-12): when it is picked ([checkStorage]) and again before a migration
     * is restored, which writes a claim and a confirmation there. Off for a saved file, which is not a store the app can probe.
     */
    private val storageChecks: Boolean = false,
    /**
     * Runs when a restore has put keys in the store. The restore writes them straight to it, under every store that read them when the
     * app started, so the host passes the call that makes those stores read them again (`OI-PRIV-19`). Also run for one that was cut short or
     * that failed once it could write: it may have put a part there, or everything and told the old phone so, which may then be cleared.
     */
    private val onRestored: () -> Unit = {},
) {
    private val checked = MutableStateFlow<StorageCheck?>(null)

    /** What the last check of the place found; null before the first, or where checks are off. */
    val storage: StateFlow<StorageCheck?> = checked.asStateFlow()

    /** Check the place now. A restore writes only a claim and a confirmation, so the room asked for is the least there is. */
    suspend fun checkStorage(): StorageCheck? {
        if (!storageChecks || place == null) return null
        return StorageCheckModel.check(place, 1L, random).also { checked.value = it }
    }

    private val state = MutableStateFlow<RestoreStep>(if (place == null) RestoreStep.NoPlace else RestoreStep.Looking)
    val step: StateFlow<RestoreStep> = state.asStateFlow()

    /** Read the header of the backup on the place. Called once when the screen opens, and again by [retry]. */
    suspend fun look() {
        val place = place ?: return
        state.value = RestoreStep.Looking
        state.value = when (val r = inspectBundle(place, keys, random)) {
            is Inspected.Found -> RestoreStep.EnterSecret(r.info, null)
            is Inspected.Failed -> RestoreStep.Failed(r.reason)
        }
    }

    suspend fun retry() = look()

    /** Whether the refusal on screen is a claim marker the person may release: only after the secret opened the backup (SWR-MG-07). */
    val releasable: Boolean
        get() = (state.value as? RestoreStep.Failed)?.reason.let { it == "claimed" || it == "claim_unauthentic" }

    /** The marker on screen was made by a phone that holds the backup's key, so releasing it may let a second phone restore. */
    val claimIsGenuine: Boolean
        get() = (state.value as? RestoreStep.Failed)?.reason == "claimed"

    /**
     * The person's explicit release of the claim marker (SWR-MG-07), the only way a claim goes. It is offered only with the
     * refusal, which the core makes after the secret has opened the backup, so a release needs both the secret and the person's
     * act. A release that fails ends on [RestoreStep.Failed] with `route_unavailable`; one that works goes back to asking for the
     * secret, so the next restore takes its own claim and the confirmation, and only then is anything applied.
     */
    suspend fun releaseClaim() {
        val place = place ?: return
        if (!releasable) return
        val ok = try {
            place.store.delete(MigrationFlow.objectNames()["claim"]!!.jsonPrimitive.content)
            true
        } catch (e: kotlin.coroutines.cancellation.CancellationException) {
            throw e
        } catch (e: Exception) {
            false
        }
        if (ok) look() else state.value = RestoreStep.Failed("route_unavailable")
    }

    /**
     * The recovery code or passphrase the person typed. A secret the core refuses as mistyped, and one that does not open the
     * backup, both leave the person on the same step with the reason: a wrong secret leaves no claim behind, so they may try
     * again (SWR-MG-07).
     */
    suspend fun submitSecret(text: String) {
        val s = state.value as? RestoreStep.EnterSecret ?: return
        val method = s.info.method ?: return
        val parsed = when (method) {
            BundleKeyMethod.RECOVERY_CODE -> BundleKeyDerivation.recoveryCodeSecret(text)
            BundleKeyMethod.PASSPHRASE -> BundleKeyDerivation.passphraseSecret(text)
        }
        when (parsed) {
            is BundleSecretResult.Rejected -> state.value = RestoreStep.EnterSecret(s.info, SecretProblem(parsed.reason, parsed.minChars))
            is BundleSecretResult.Ok -> restore(s.info, parsed.secret)
        }
    }

    private suspend fun restore(info: BundleInfo, secret: BundleSecret) {
        val place = place ?: return
        state.value = RestoreStep.Running
        // A migration takes a claim and writes a confirmation on the place, so a place that cannot do that is refused before the claim
        // is taken, and the backup stays where it is for another try. A health-data backup is only read, so it is not held to the check.
        if (storageChecks && info.kind == BackupKind.MIGRATE) {
            val c = checkStorage()
            if (c != null && !c.canMigrate) {
                secret.destroy()
                state.value = RestoreStep.Failed(if (c.canBackUp) "route_not_offered" else "route_unavailable")
                return
            }
        }
        val host = StandardMigrationHost(items)
        val params = buildJsonObject {
            put("route", place.route.toJson())
            put("hostItems", JsonArray(host.hostItems.map { JsonPrimitive(it) }))
        }
        var recordings: WaveformRestoreResult? = null
        val done = try {
            MigrationFlow.run("restore", params, host, secret, keys, place.store, random = random).also { r ->
                // The recordings are restored under the same secret, only from a health-data backup, and only after the rest has opened.
                if (r["ok"]!!.jsonPrimitive.boolean && restoreReportOf(r).kind == BackupKind.UHDR) recordings = if (place.carriesRecordings) waveforms?.restore(place, secret) else null
            }
        } catch (cutShort: CancellationException) {
            onRestored()
            throw cutShort
        } catch (ignored: Exception) {
            null // The key-value store itself failed (a full disk), as for a clear.
        } finally {
            secret.destroy()
        }
        if (done != null && done["ok"]!!.jsonPrimitive.boolean) {
            // The restore wrote its keys straight to the store, under every cache that read them at launch.
            onRestored()
            state.value = RestoreStep.Done(restoreReportOf(done).withWaveforms(recordings))
        } else {
            val reason = done?.get("reason")?.jsonPrimitive?.content ?: "step_failed"
            // Every other reason comes before anything is written, and an app that reads its store again forgets what is in memory only
            // (REQ-SW03-13).
            if (reason in ONCE_IT_WRITES) onRestored()
            // A secret that does not open the backup is the person's to retry; every other reason ends the restore.
            state.value = if (reason == "authentication_failed") {
                RestoreStep.EnterSecret(info, SecretProblem(reason, null, MessageGroup.REASONS))
            } else {
                RestoreStep.Failed(reason)
            }
        }
    }

    private companion object {
        /** The core's reasons for a restore that ended once it could write. */
        val ONCE_IT_WRITES = setOf("step_failed", "verify_failed")
    }
}

/** What a finished restore says, as the screen shows it. Shared by the restore from a backup and from another phone. */
internal fun restoreReportOf(done: kotlinx.serialization.json.JsonObject): RestoreReport {
    fun list(key: String) = (done[key] as? JsonElement)?.jsonArray?.map { it.jsonPrimitive.content } ?: emptyList()
    return RestoreReport(
        kind = BackupKind.entries.firstOrNull { it.wire == done["kind"]?.jsonPrimitive?.content },
        bundleHash = done["bundleHash"]!!.jsonPrimitive.content,
        restored = list("restored"),
        missing = list("missing"),
        omitted = list("omitted"),
        notApplied = list("notApplied"),
        consentNotRestored = done["tellConsentNotRestored"]?.jsonPrimitive?.boolean == true,
        confirmed = done["confirmed"]?.jsonPrimitive?.boolean == true,
    )
}

private fun RestoreReport.withWaveforms(result: WaveformRestoreResult?): RestoreReport =
    RestoreReport(kind, bundleHash, restored, missing, omitted, notApplied, consentNotRestored, confirmed, result)
