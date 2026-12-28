package life.neurone.shared

import kotlinx.coroutines.CompletableDeferred
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.awaitCancellation
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.first
import kotlinx.coroutines.launch
import kotlinx.coroutines.runBlocking
import kotlinx.coroutines.withTimeout
import kotlinx.serialization.json.jsonPrimitive
import life.neurone.core.analytics.AnalyticsBackend
import life.neurone.core.common.GatedSecretKeyStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.SecretKeyUnavailableException
import life.neurone.core.data.BundleKeyDerivation
import life.neurone.core.data.BundleKeyMethod
import life.neurone.core.data.BundleSecretResult
import life.neurone.core.data.SystemRandomSource
import life.neurone.shared.migration.MemoryObjectStore
import life.neurone.core.migration.LINK_ROUTE
import life.neurone.core.migration.LinkLimits
import life.neurone.core.migration.LinkReceiveSession
import life.neurone.core.migration.LinkSendSession
import life.neurone.core.migration.LinkSendState
import life.neurone.core.migration.MigrationFlow
import life.neurone.core.migration.ObjectStore
import life.neurone.core.migration.ObjectStoreRoute
import life.neurone.core.protocol.NPPBMChannelElement
import life.neurone.core.protocol.PersistedKeys
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.shared.ble.UnavailableBleCentral
import life.neurone.shared.migration.BackgroundBackupScheduler
import life.neurone.shared.migration.BackupKind
import life.neurone.shared.migration.BackupStep
import life.neurone.shared.migration.LinkReceiveStep
import life.neurone.shared.migration.RestoreStep
import life.neurone.shared.migration.SendPhase
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertIs
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue
import kotlin.time.Duration.Companion.seconds

/**
 * What `AppServices` does when the presence gate opens (`REQ-PRES-01` (d), `OI-PRIV-19` (1)). With the gate on every launch starts
 * locked, and the sealed answers (is the automatic backup on, may research analytics start) read as absent until the person unlocks.
 * A launch must not take "absent" for "off", and the unlock must act on the real answer.
 */
class PresenceUnlockWiringTest {
    private class Gated : GatedSecretKeyStore {
        private val real = InMemorySecretKeyStore()
        override var isEnabled = true
        override var isUnlocked = false
            private set
        override suspend fun unlock(reason: String): Boolean { isUnlocked = true; return true }
        override fun lock() { isUnlocked = false }
        override suspend fun enable(reason: String): Boolean = true
        override fun load(): ByteArray? { if (!isUnlocked) throw SecretKeyUnavailableException("locked"); return real.load() }
        override fun store(key: ByteArray) { if (!isUnlocked) throw SecretKeyUnavailableException("locked"); real.store(key) }
        override fun destroy() = real.destroy()

        /** The system deletes the key, as when the screen lock or passcode is removed (#936). The gate stays on. */
        fun lose() = real.destroy()
    }

    private class Item(var on: Boolean = false) : LoginItem {
        override val isOn: Boolean get() = on
        override fun set(on: Boolean): Boolean { this.on = on; return true }
    }

    private class Recorder : BackgroundBackupScheduler {
        val calls = mutableListOf<String>()
        override fun request(afterSeconds: Long) { calls += "request" }
        override fun cancel() { calls += "cancel" }
    }

    private class Backend : AnalyticsBackend {
        var configured = 0
        override fun configure() { configured++ }
        override fun reset() {}
        override fun track(event: String, properties: Map<String, String>) {}
    }

    /** One install: the host's store, the device key and the gated key outlive each launch. */
    private val host = InMemoryKeyValueStore()
    private val device = InMemorySecretKeyStore()
    private val gated = Gated()
    private var place = MigrationPlace("test", MemoryObjectStore(), ObjectStoreRoute("test", atomicClaim = true))
    private val link = LoopbackTransport()

    private fun launch(item: Item, recorder: Recorder, backend: Backend = Backend()): AppServices {
        gated.lock()
        return AppServices(
            platform = object : PlatformServices {
                override val keyValueStore = host
                override val secretKeyStore = device
                override val gatedKeyStore: GatedSecretKeyStore = gated
                override val bleCentral = UnavailableBleCentral()
                override val protocolSigner = Ed25519ProtocolSigner()
                override val analyticsBackend: AnalyticsBackend = backend
                override val loginItem: LoginItem = item
                override val backgroundBackup: BackgroundBackupScheduler = recorder
                override val migrationPlace = this@PresenceUnlockWiringTest.place
                override val linkTransport = link
                override val appInForeground: StateFlow<Boolean> = MutableStateFlow(true)
                @androidx.compose.runtime.Composable
                override fun rememberBleConnectAction(): () -> Unit = {}
            },
            scope = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined),
        )
    }

    private fun AppServices.unlock() = runBlocking { check(presenceLock!!.unlock("Unlock your health data")) }

    /** An install whose sealed state has the automatic backup on, research analytics allowed, and start-at-sign-in chosen. */
    private fun installed(item: Item) {
        val first = launch(item, Recorder())
        first.unlock()
        first.scheduledBackup.turnOn(BundleKeyMethod.RECOVERY_CODE, BundleKeyDerivation.newRecoveryCode(SystemRandomSource).secret)
        first.keyValueStore.putBoolean(PersistedKeys.RESEARCH_ANALYTICS_KEY, true)
        item.on = true
        first.presenceLock!!.lock()
    }

    // The defect: a gated launch read the backup as off and turned the schedule and the start-at-sign-in item off every time.
    // @verifies REQ-PRES-01#d
    @Test fun a_locked_launch_leaves_the_schedule_and_the_login_item_alone_and_the_unlock_sets_them_from_the_sealed_answer() {
        val item = Item()
        installed(item)
        val recorder = Recorder()
        val app = launch(item, recorder)

        assertFalse("cancel" in recorder.calls, "locked, the backup is not known to be off, so the request is not withdrawn")
        assertTrue(item.isOn, "nor is the start-at-sign-in item turned off")

        app.unlock()

        assertEquals("request", recorder.calls.last(), "the unlock reads the backup as on and asks the system")
        assertTrue(item.isOn)
    }

    // Research analytics started locked never, and the sealed consent was not read again for the run.
    // @verifies REQ-PRES-01#d
    @Test fun research_analytics_start_at_the_unlock_and_not_before() {
        val item = Item()
        installed(item)
        val backend = Backend()
        val app = launch(item, Recorder(), backend)

        assertEquals(0, backend.configured, "locked, the consent reads as absent and nothing starts")

        app.unlock()

        assertEquals(1, backend.configured, "the unlock reads the sealed consent and starts it")
    }

    // They say what the person runs, and nothing holds them but memory, so they do not come back at the unlock.
    // @verifies REQ-PRES-01#d REQ-NPPS-71#e
    @Test fun what_the_compiler_warned_of_is_not_held_while_locked() {
        val app = launch(Item(), Recorder())
        app.unlock()
        app.showCompileWarnings(app.openProfile.id, listOf("Layer 1 runs for 10m"))
        assertEquals(listOf("Layer 1 runs for 10m"), app.compileWarnings.value)

        app.presenceLock!!.lock()
        assertEquals(emptyList(), app.compileWarnings.value)
        app.unlock()
        assertEquals(emptyList(), app.compileWarnings.value)
    }

    private val AppServices.codeOnShow get() = ((sending.phase.value as SendPhase.Code).session.step.value as LinkSendState.Waiting).display

    /** A phone that has [code] and [MOVE_PASSPHRASE], and gives up at once on one that does not answer. */
    private suspend fun moveWith(code: String) =
        LinkReceiveSession(link, InMemoryKeyValueStore(), limits = LinkLimits(answer = 1.seconds)).run(code) {
            (BundleKeyDerivation.passphraseSecret(MOVE_PASSPHRASE) as BundleSecretResult.Ok).secret
        }

    // Each of the two codes opens all of the person's data, one with the backup and one for it. The run holds the move, and the page they
    // were on is not drawn while locked.
    // @verifies REQ-PRES-01#d
    // @verifies SWR-MG-10
    @Test fun a_lock_ends_a_move_to_another_phone_and_its_codes_and_what_was_sent_before_it_can_still_be_cleared() = runBlocking<Unit> {
        val app = launch(Item(), Recorder())
        app.unlock()
        app.sending.begin()
        var backup = (app.sending.phase.value as SendPhase.Backup).model
        backup.continueToMethod()
        backup.useRecoveryCode()
        app.presenceLock!!.lock()
        assertIs<BackupStep.ChooseMethod>(backup.step.value)
        assertNull(app.sending.phase.value)

        app.unlock()
        app.sending.begin()
        backup = (app.sending.phase.value as SendPhase.Backup).model
        backup.continueToMethod()
        backup.usePassphrase()
        app.sending.make { submitPassphrase(MOVE_PASSPHRASE) }
        withTimeout(30.seconds) { backup.step.first { it is BackupStep.Done } }
        app.sending.showCode()
        val code = app.codeOnShow
        app.presenceLock!!.lock()
        assertNull(app.sending.phase.value)
        assertEquals("link_failed", moveWith(code)["reason"]!!.jsonPrimitive.content, "nobody waits for a phone that has the code")

        app.unlock()
        app.sending.showCode()
        assertEquals("true", moveWith(app.codeOnShow)["confirmed"].toString())
        app.presenceLock!!.lock()
        app.unlock()
        assertNotNull(app.sending.clearPlace)
    }

    // What it restores could not be written any more.
    // @verifies REQ-PRES-01#d
    // @verifies SWR-MG-10
    @Test fun a_lock_ends_a_move_from_another_phone() = runBlocking {
        val app = launch(Item(), Recorder())
        app.unlock()
        app.backUpForAMove(place)
        val old = LinkSendSession(place.store, link)
        val serving = launch(Dispatchers.Unconfined) { old.run() }
        val code = (old.step.value as LinkSendState.Waiting).display
        app.receiving.begin()
        app.receiving.find(code)
        withTimeout(30.seconds) { app.receiving.model.value!!.step.first { it is LinkReceiveStep.EnterSecret } }

        app.presenceLock!!.lock()
        assertNull(app.receiving.model.value)
        val next = withTimeout(30.seconds) { old.step.first { it is LinkSendState.Waiting && it.display != code } }
        assertIs<LinkSendState.Waiting>(next, "the old phone was hung up on, and has a fresh code")
        serving.cancel()
    }

    // The old phone may have been told by then that everything is here, and be cleared.
    // @verifies REQ-PRES-01#d
    // @verifies SWR-MG-08
    // @verifies SWR-MG-10
    @Test fun a_lock_at_the_last_message_of_a_move_from_another_phone_costs_nothing_of_what_was_moved() = runBlocking {
        val anns = MemoryObjectStore()
        AppServices(TestHost(InMemoryKeyValueStore()), CoroutineScope(SupervisorJob() + Dispatchers.Unconfined)).run {
            belongsToAnn()
            backUpForAMove(MigrationPlace("the old phone", anns, LINK_ROUTE))
        }
        val told = CompletableDeferred<Unit>()
        val old = LinkSendSession(
            object : ObjectStore by anns {
                override suspend fun put(name: String, bytes: ByteArray) { told.complete(Unit); awaitCancellation() }
            },
            link,
        )
        val serving = launch(Dispatchers.Unconfined) { old.run() }
        val app = launch(Item(), Recorder())
        app.unlock()
        app.receiving.begin()
        app.receiving.find((old.step.value as LinkSendState.Waiting).display)
        val move = app.receiving.model.value!!
        withTimeout(30.seconds) { move.step.first { it is LinkReceiveStep.EnterSecret } }
        move.submitSecret(MOVE_PASSPHRASE)
        withTimeout(30.seconds) { told.await() }

        app.presenceLock!!.lock()
        assertNull(app.receiving.model.value)
        app.unlock()
        assertEquals(Held(setOf("Ann"), setOf("Ann's protocol"), setOf("Ann's session"), setOf(NPPBMChannelElement.LED_808)), app.held())
        serving.cancel()
    }

    /** The place's store, which takes [name] when the test lets it. */
    private class SlowAt(private val kept: ObjectStore, private val name: String) : ObjectStore by kept {
        val goOn = CompletableDeferred<Unit>()
        override suspend fun put(name: String, bytes: ByteArray) { if (name == this.name) goOn.await(); kept.put(name, bytes) }
        override suspend fun createIfAbsent(name: String, bytes: ByteArray): Boolean { if (name == this.name) goOn.await(); return kept.createIfAbsent(name, bytes) }
    }

    private fun objectNamed(name: String) = MigrationFlow.objectNames()[name]!!.jsonPrimitive.content

    // The code opens all of the person's data, and the page it was on is not drawn while locked.
    // @verifies REQ-PRES-01#d
    // @verifies SWR-MG-02
    @Test fun a_lock_ends_a_backup_and_its_recovery_code() = runBlocking<Unit> {
        val slow = SlowAt(MemoryObjectStore(), objectNamed("bundle"))
        place = MigrationPlace("test", slow, ObjectStoreRoute("test", atomicClaim = true))
        val app = launch(Item(), Recorder())
        app.unlock()
        app.backingUp.begin(null)
        var backup = app.backingUp.page.value!!.model
        backup.chooseKind(BackupKind.MIGRATE)
        backup.continueToMethod()
        backup.useRecoveryCode()
        app.presenceLock!!.lock()
        assertIs<BackupStep.ChooseMethod>(backup.step.value)
        assertNull(app.backingUp.page.value)

        app.unlock()
        app.backingUp.begin(null)
        backup = app.backingUp.page.value!!.model
        backup.chooseKind(BackupKind.MIGRATE)
        backup.continueToMethod()
        backup.usePassphrase()
        app.backingUp.make { submitPassphrase(MOVE_PASSPHRASE) }
        assertIs<BackupStep.Running>(backup.step.value)
        app.presenceLock!!.lock()
        assertNull(app.backingUp.page.value)
        slow.goOn.complete(Unit)
        assertNull(slow.get(objectNamed("bundle")))
    }

    // What it restores could not be written any more.
    // @verifies REQ-PRES-01#d
    // @verifies SWR-MG-02
    @Test fun a_lock_ends_a_restore() = runBlocking<Unit> {
        val slow = SlowAt(MemoryObjectStore(), objectNamed("claim"))
        place = MigrationPlace("test", slow, ObjectStoreRoute("test", atomicClaim = true))
        val app = launch(Item(), Recorder())
        app.unlock()
        app.backUpForAMove(place)
        app.restoring.begin(null)
        val restore = app.restoring.page.value!!.model
        withTimeout(30.seconds) { restore.step.first { it is RestoreStep.EnterSecret } }
        app.restoring.submitSecret(MOVE_PASSPHRASE)
        assertIs<RestoreStep.Running>(restore.step.value)

        app.presenceLock!!.lock()
        assertNull(app.restoring.page.value)
        slow.goOn.complete(Unit)
        assertNull(slow.get(objectNamed("claim")))
        app.unlock()
        assertNull(app.restoreReport.value)
    }

    // #936: the key the system deleted leaves the person's data unreadable, and the app opened as if it had none, saying nothing.
    // @verifies REQ-PRES-09#d
    @Test fun data_left_unreadable_by_a_deleted_key_is_reported_after_the_unlock_until_the_person_dismisses_it() {
        val item = Item()
        installed(item)
        gated.lose()

        val app = launch(item, Recorder())
        assertFalse(app.unreadableHealthData.value, "locked: nothing is known, and nothing is said")
        app.unlock()
        assertTrue(app.unreadableHealthData.value, "the saved data opens under no key, and the person is told")

        app.acknowledgeUnreadableHealthData()
        assertFalse(app.unreadableHealthData.value)

        app.presenceLock!!.lock()
        val next = launch(item, Recorder())
        next.unlock()
        assertFalse(next.unreadableHealthData.value, "told once: the dismissal is kept, sealed under the new key")
    }

    // @verifies REQ-PRES-09#d
    @Test fun an_install_that_kept_its_key_shows_no_notice() {
        val item = Item()
        installed(item)
        val app = launch(item, Recorder())
        app.unlock()
        assertFalse(app.unreadableHealthData.value)
    }
}
