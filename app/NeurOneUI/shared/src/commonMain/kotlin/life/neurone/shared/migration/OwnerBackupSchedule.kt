package life.neurone.shared.migration

import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.sync.Mutex
import kotlinx.serialization.encodeToString
import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonPrimitive
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.contentOrNull
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.longOrNull
import kotlinx.serialization.json.put
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.platform.epochSeconds
import life.neurone.shared.MigrationPlace

/**
 * The warranty owner's automatic backup (`REQ-SHDR-10` (u)): once the owner has turned it on, [OwnerBackup]'s run is made again without
 * asking, into the place it was turned on for. It is the owner's own schedule. [ScheduledBackup], a person's, neither starts it nor is
 * started by it, and turning either on or off leaves the other as it was.
 *
 * It runs **only while the owner is logged in and [mayRun] says the open profile is the owner's**. The key that seals the bundle opens
 * only then, so nothing can run overnight or on a locked device, and the host is not asked to wake the app for it.
 *
 * It asks nothing, so it decides nothing the owner has not: another device's backup is not replaced ([OwnerBackup.OTHER_DEVICES]), no file
 * dialog is opened, and it does not follow the install's backup place to another one. That place is a person's choice too, and
 * theirs may be an account the owner has never seen. What stopped a run is kept, for the owner's page to say.
 */
class OwnerBackupSchedule(
    /** The app's view of the store, which reads the owner's keys as absent until the owner logs in. */
    private val keys: KeyValueStore,
    private val code: OwnerRecoveryCode,
    private val runs: OwnerBackup,
    /** The place the install's backups are kept now, or null when there is none, or none can be read yet. */
    private val place: () -> MigrationPlace?,
    private val mayRun: () -> Boolean,
    private val nowSeconds: () -> Long = { epochSeconds() },
) {
    /** What the owner turned on: [placeId] is the place it was turned on for ([MigrationPlace.id]), and [failure] why the last run made none. */
    data class Status(val placeId: String, val lastMadeSeconds: Long? = null, val failure: String? = null)

    sealed interface Outcome {
        data object Off : Outcome

        /** Not now: the owner is not logged in, another person's profile is open, or a run is under way. Nothing is recorded. */
        data object NotNow : Outcome

        /** The install's backups are kept nowhere, or somewhere other than where the owner turned this on. */
        data object OtherPlace : Outcome
        data object NotDue : Outcome
        data class Made(val atSeconds: Long) : Outcome
        data class Failed(val reason: String) : Outcome
    }

    private val running = Mutex()
    private val changes = MutableStateFlow(0)

    /** Goes up each time [status] changes, so a page on show reads it again. */
    val revision: StateFlow<Int> = changes.asStateFlow()

    /** Null while it is off, and while the owner is not logged in. A value that cannot be read is off: the owner turns it on again. */
    val status: Status? get() = if (code.isAvailable) keys.getString(KEY)?.let(::decode) else null

    /** Back up from now on into the place the install's backups are kept. False, with nothing kept, with no such place or no recovery code. */
    fun turnOn(): Boolean {
        val to = place() ?: return false
        if (!code.isAvailable || !code.isMade || !mayRun()) return false
        save(Status(to.id))
        return true
    }

    fun turnOff() {
        keys.remove(KEY)
        changes.value++
    }

    /** The owner made a backup by hand into [at]: the next automatic one follows it, and what stopped the last one no longer stands. */
    fun noteMade(at: MigrationPlace) = update(at.id) { it.copy(lastMadeSeconds = nowSeconds(), failure = null) }

    /** Make the backup if it is on, may run now, and the last one is over [ScheduledBackup.INTERVAL_SECONDS] old. */
    suspend fun runIfDue(): Outcome {
        if (!running.tryLock()) return Outcome.NotNow
        try {
            val on = status ?: return Outcome.Off
            if (!mayRun()) return Outcome.NotNow
            val to = place()?.takeIf { it.id == on.placeId } ?: return Outcome.OtherPlace
            val now = nowSeconds()
            if (on.lastMadeSeconds != null && now - on.lastMadeSeconds in 0 until ScheduledBackup.INTERVAL_SECONDS) return Outcome.NotDue
            return when (val ended = runs.backUp(to)) {
                is OwnerBundleResult.Done -> { update(to.id) { it.copy(lastMadeSeconds = now, failure = null) }; Outcome.Made(now) }
                OwnerBundleResult.NotLoggedIn, OwnerBundleResult.CannotKeep -> Outcome.NotNow
                OwnerBundleResult.NoCode -> failed(to, NO_CODE)
                is OwnerBundleResult.CodeRefused -> failed(to, ended.problem.reason)
                is OwnerBundleResult.Failed -> failed(to, ended.reason)
            }
        } finally {
            running.unlock()
        }
    }

    private fun failed(at: MigrationPlace, reason: String): Outcome {
        update(at.id) { it.copy(failure = reason) }
        return Outcome.Failed(reason)
    }

    /**
     * Change what is kept, only while it is still on for [placeId]. A run takes a while: the owner may have turned this off meanwhile, or
     * the role may have changed hands, and writing then would turn it on again, for someone who never asked.
     */
    private fun update(placeId: String, by: (Status) -> Status) {
        val on = status?.takeIf { it.placeId == placeId } ?: return
        try { save(by(on)) } catch (e: CancellationException) { throw e } catch (_: Exception) { } // the app locked: the next login runs it again
    }

    private fun save(status: Status) {
        keys.putString(KEY, Json.encodeToString(buildJsonObject {
            put("place", status.placeId)
            status.lastMadeSeconds?.let { put("last", it) }
            status.failure?.let { put("failure", it) }
        }))
        changes.value++
    }

    private fun decode(stored: String): Status? = runCatching {
        val o = Json.parseToJsonElement(stored).jsonObject
        Status(o["place"]!!.jsonPrimitive.content, o["last"]?.jsonPrimitive?.longOrNull, (o["failure"] as? JsonPrimitive)?.contentOrNull)
    }.getOrNull()

    companion object {
        private const val KEY = EncryptedKeyValueStore.OWNER_SCHEDULE_KEY

        /** The failure when there is no key to seal with; not one of the core's reasons, so the page words it itself. */
        const val NO_CODE = "no_code"
    }
}
