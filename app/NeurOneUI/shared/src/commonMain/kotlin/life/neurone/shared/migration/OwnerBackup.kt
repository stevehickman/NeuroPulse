package life.neurone.shared.migration

import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.sync.withLock
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.JsonObjectBuilder
import kotlinx.serialization.json.boolean
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.analytics.OwnerRoleRecord
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.data.BundleKey
import life.neurone.core.data.BundleKeyDerivation
import life.neurone.core.data.BundleKeyMethod
import life.neurone.core.data.BundleSecretResult
import life.neurone.core.data.RandomSource
import life.neurone.core.data.SystemRandomSource
import life.neurone.core.migration.MigrationFlow
import life.neurone.core.migration.ObjectStore
import life.neurone.core.migration.StandardMigrationHost
import life.neurone.core.migration.toJson
import life.neurone.core.platform.toHex
import life.neurone.shared.MigrationPlace

/** How a run over the warranty owner's bundle ended. */
sealed interface OwnerBundleResult {
    /** [empty] when a restore found a new holder's empty first backup and no other its code opens: nothing of any helmet's was restored. */
    class Done(val bundleHash: String, val empty: Boolean = false) : OwnerBundleResult

    /** The owner is not logged in, or was logged out before the run ended. */
    data object NotLoggedIn : OwnerBundleResult

    /** This run cannot keep the owner's values sealed on the device ([OwnerRecoveryCode.isAvailable]), so what a restore brought would not last. */
    data object CannotKeep : OwnerBundleResult

    /** No recovery code has been made here, so there is no key to seal a bundle under ([OwnerRecoveryCode]). */
    data object NoCode : OwnerBundleResult

    /** The recovery code typed is mistyped, or does not open the bundle. Nothing was changed, and the owner may try again. */
    class CodeRefused(val problem: SecretProblem) : OwnerBundleResult

    /** The core's reason code; [messageKey] words it. */
    class Failed(val reason: String) : OwnerBundleResult
}

/**
 * The warranty owner's own backup and restore (`REQ-SHDR-10` (p), (s)): the owner's records for every helmet, and nothing of any user's.
 *
 * It is a run of its own. [MigrationBackupModel] and [ScheduledBackup] cannot ask for this kind ([BackupKind] does not name it), and this
 * asks for no other. The place may be one a user's backup is also on, or another owner's: the bundle is an object of its own there, named
 * for this owner's random id, and the core counts it apart from a user's, refuses each kind where the other is asked for, and never
 * restores over an owner's record that is already here. The id is in the bundle, so a device that restored it goes on under the same name.
 *
 * What is written is sealed under the key kept for the owner's recovery code, so a backup asks the owner for nothing, which is what lets
 * [OwnerBackupSchedule] make one; a restore asks for
 * the code itself, since the device it runs on may hold no key.
 */
class OwnerBackup(
    /** The app's view of the store, which reads the owner's keys as absent, and refuses to write them, until the owner logs in. */
    private val keys: KeyValueStore,
    private val code: OwnerRecoveryCode,
    private val loggedIn: () -> Boolean,
    private val random: RandomSource = SystemRandomSource,
    /** The restore wrote the owner's records under everything that has read them. */
    private val onRestored: () -> Unit = {},
) {
    private val oneAtATime = Mutex()

    /** Whether this device holds no owner's record, for any helmet. The core refuses a restore over one, so none is offered once it does. */
    val canRestore: Boolean get() = keys.getString(EncryptedKeyValueStore.OWNER_RECORDS_KEY) == null

    /**
     * Seal the owner's records and write them to [place], over the bundle this device wrote or restored there. One that another device
     * wrote may hold helmets this device has never met, so it ends the run with [OTHER_DEVICES] unless the owner has said to
     * replace it ([replaceOther]). With no helmet on record the run ends with `nothing_to_back_up`, unless this is the first backup of a new
     * holder of the role ([evenIfEmpty], `REQ-SW03-48` (f)) and nothing stands under its name.
     */
    suspend fun backUp(place: MigrationPlace, replaceOther: Boolean = false, evenIfEmpty: Boolean = false): OwnerBundleResult = whileLoggedIn {
        val kdf = code.openKey()?.let { it.key.destroy(); it.kdf } ?: return@whileLoggedIn OwnerBundleResult.NoCode
        val done = MigrationFlow.run(
            "backup",
            params(place, ownName()) {
                put("method", BundleKeyMethod.RECOVERY_CODE.wire); put("kdf", kdf); put("replaceOther", replaceOther); put("evenIfEmpty", evenIfEmpty)
            },
            StandardMigrationHost(), null, keys, Unmistaken(place.store), random = random, keyFor = ::keptKeyFor,
        )
        ended(done)
    }

    /**
     * Open the owner's bundle on [place] with the recovery code the owner typed, and put its records on this device, which must hold none.
     * The place may hold several owners' bundles, and nothing on the outside says whose each is, so the code is tried on each in turn. A new
     * holder's empty first backup ([backUp]) is taken only when the code opens no other.
     */
    suspend fun restore(place: MigrationPlace, typed: String): OwnerBundleResult = whileLoggedIn {
        when (val parsed = BundleKeyDerivation.recoveryCodeSecret(typed)) {
            is BundleSecretResult.Rejected -> return@whileLoggedIn OwnerBundleResult.CodeRefused(SecretProblem(parsed.reason, parsed.minChars))
            is BundleSecretResult.Ok -> parsed.secret.destroy()
        }
        val names = try {
            place.store.list(BUNDLES)
        } catch (e: CancellationException) {
            throw e
        } catch (_: Exception) {
            return@whileLoggedIn failed(UNREACHABLE)
        }
        var refused = NO_BUNDLE
        var empty: String? = null
        for (name in names) {
            val done = restoreOne(place, name, typed, skipEmpty = true)
            if ("empty" in done) empty = name
            // A header with a derivation this format never had has no text of its own: the file is damaged.
            val reason = done["reason"]?.jsonPrimitive?.content.let { if (it == "unsupported_kdf") "malformed" else it }
            if (reason !in NOT_THIS_ONE) return@whileLoggedIn ended(done).also { if (it is OwnerBundleResult.Done) onRestored() }
            // One that could not be fetched may be the one, so the owner is to try again. Another owner's bundle refuses the code too, so one
            // that is damaged or too new for this app says more than a refused code does.
            if (reason == UNREACHABLE || (reason != NO_BUNDLE && refused in SAYS_LESS)) refused = reason!!
        }
        // With one that could not be fetched or read, the empty one may not be all there is, so the owner hears of that one.
        if (empty == null || refused !in SAYS_LESS) return@whileLoggedIn failed(refused)
        val done = ended(restoreOne(place, empty, typed))
        if (done !is OwnerBundleResult.Done) return@whileLoggedIn done
        onRestored()
        OwnerBundleResult.Done(done.bundleHash, empty = true)
    }

    private suspend fun restoreOne(place: MigrationPlace, name: String, typed: String, skipEmpty: Boolean = false): JsonObject {
        val secret = (BundleKeyDerivation.recoveryCodeSecret(typed) as BundleSecretResult.Ok).secret
        return try {
            // The code is handed over only if the owner is still logged in once the bundle has come from the place, so none is opened after a lock.
            MigrationFlow.run(
                "restore", params(place, name) { put("skipEmpty", skipEmpty) }, StandardMigrationHost(), null, keys, Unmistaken(place.store), random = random,
                secretProvider = { secret.takeIf { loggedIn() } },
            )
        } finally {
            secret.destroy()
        }
    }

    /** The object this owner's bundle is: named at the first backup, and kept until the role changes hands ([OwnerRoleRecord]). */
    private fun ownName(): String {
        keys.getString(EncryptedKeyValueStore.OWNER_BUNDLE_ID_KEY)?.let(MigrationFlow::ownerBundleName)?.let { return it }
        val id = random.nextBytes(ID_BYTES).toHex()
        keys.putString(EncryptedKeyValueStore.OWNER_BUNDLE_ID_KEY, id)
        return MigrationFlow.ownerBundleName(id)!!
    }

    /** The kept key, for the derivation the run began with only: a code made while it runs has another, and would open nothing sealed under this one. */
    private fun keptKeyFor(kdf: JsonObject): BundleKey? = code.openKey()?.let { if (it.kdf == kdf) it.key else { it.key.destroy(); null } }

    private fun params(place: MigrationPlace, bundle: String, more: JsonObjectBuilder.() -> Unit = {}): JsonObject = buildJsonObject {
        put("kind", "owner")
        put("ownerBundle", bundle)
        put("route", place.route.toJson())
        more()
    }

    private fun ended(done: JsonObject): OwnerBundleResult {
        if (done["ok"]!!.jsonPrimitive.boolean) return OwnerBundleResult.Done(done["bundleHash"]!!.jsonPrimitive.content)
        return failed(done["reason"]!!.jsonPrimitive.content)
    }

    private fun failed(reason: String): OwnerBundleResult {
        // A record read as absent because the login ended during the run is not one there is nothing to say about.
        if (!loggedIn()) return OwnerBundleResult.NotLoggedIn
        return if (reason == CODE_REFUSED) OwnerBundleResult.CodeRefused(SecretProblem(reason, null, MessageGroup.REASONS)) else OwnerBundleResult.Failed(reason)
    }

    /** Do [change] with no run under way, and let none begin until it is done: the role changes hands so (`REQ-SW03-48` (h)). */
    internal suspend fun <T> betweenRuns(change: suspend () -> T): T = oneAtATime.withLock { change() }

    /** A run that stops part-way (the login ended, the key went, a write was refused) ends with a result and leaves what it had not reached as it was. */
    private suspend fun whileLoggedIn(run: suspend () -> OwnerBundleResult): OwnerBundleResult = oneAtATime.withLock {
        if (!loggedIn()) return OwnerBundleResult.NotLoggedIn
        if (!code.isAvailable) return OwnerBundleResult.CannotKeep
        try {
            run()
        } catch (e: CancellationException) {
            throw e
        } catch (e: Exception) {
            if (loggedIn()) OwnerBundleResult.Failed("step_failed") else OwnerBundleResult.NotLoggedIn
        }
    }

    companion object {
        /** The reason a backup ends with when the place holds this owner's bundle from another device ([backUp]). */
        internal const val OTHER_DEVICES = "owner_bundle_present"

        /** The reason a backup ends with when the owner's records hold no helmet, and no empty one may be written ([backUp]). */
        internal const val NOTHING_TO_BACK_UP = "nothing_to_back_up"

        private const val ID_BYTES = 16
        private const val NO_BUNDLE = "no_bundle"
        private const val CODE_REFUSED = "authentication_failed"
        private const val UNREACHABLE = "route_unavailable"
        private val SAYS_LESS = setOf(NO_BUNDLE, CODE_REFUSED)

        /** Every owner's bundle at a place has a name that starts so. */
        private val BUNDLES = MigrationFlow.objectNames()["ownerBundlePrefix"]!!.jsonPrimitive.content

        /** What says only that one bundle is not the one looked for, so the next is tried. Any other end is the run's own. */
        private val NOT_THIS_ONE = setOf(CODE_REFUSED, NO_BUNDLE, UNREACHABLE, "malformed", "newer_version", "older_bundle", "unknown_kind", "wrong_kind")
    }

    /**
     * The place, where a bundle that is there and cannot be read is not taken for absent: a store may answer null for both, and a backup
     * would then write over a bundle it never looked at.
     */
    private class Unmistaken(private val store: ObjectStore) : ObjectStore by store {
        override suspend fun get(name: String): ByteArray? = store.get(name) ?: null.also { check(name !in store.list(name)) { "could not read $name" } }
    }
}
