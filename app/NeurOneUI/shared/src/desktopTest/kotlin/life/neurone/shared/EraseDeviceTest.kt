package life.neurone.shared

import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.SemanticsProperties
import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.SemanticsMatcher
import androidx.compose.ui.test.assertIsEnabled
import androidx.compose.ui.test.assertIsNotEnabled
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.test.runTest
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.GatedSecretKeyStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.SecretKeyStore
import life.neurone.core.migration.DirectoryFileStore
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.shared.ble.NeurOneGattManager
import life.neurone.shared.ble.UnavailableBleCentral
import life.neurone.shared.migration.EraseDeviceModel
import life.neurone.shared.migration.EraseStep
import life.neurone.shared.migration.Wiped
import life.neurone.shared.resources.*
import life.neurone.shared.ui.SettingsScreen
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource
import java.nio.file.Files
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNull
import kotlin.test.assertTrue

/** The person's "erase this device" (desktop audit of the privacy review, item 5, SWR-MG-17): the model, then the Settings section. */
@OptIn(ExperimentalTestApi::class)
class EraseDeviceTest {
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined)

    /** A keystore that holds a key and cannot remove it. */
    private class StuckKeystore(private val real: SecretKeyStore) : SecretKeyStore {
        override fun load(): ByteArray? = real.load()
        override fun store(key: ByteArray) = real.store(key)
        override fun destroy() = throw IllegalStateException("the credential tool timed out")
    }

    private fun gatt(kv: KeyValueStore) = NeurOneGattManager(UnavailableBleCentral(), scope, kv)

    // @verifies SWR-MG-30#d
    @Test fun an_erase_ends_the_cloud_sign_ins_first_and_says_when_a_providers_access_may_remain() = runTest {
        for ((answer, expected) in listOf<Pair<suspend () -> Boolean, Boolean>>(
            suspend { false } to false,
            suspend { true } to true,
            suspend { throw IllegalStateException("no network") } to true,
        )) {
            val kv = InMemoryKeyValueStore().also { it.putString("np.cloud.accounts", "sealed credentials") }
            var asked = 0
            var storedWhenAsked: String? = null
            val model = EraseDeviceModel(kv, null, InMemorySecretKeyStore(), gatt(kv), endCloudAccess = {
                asked++
                storedWhenAsked = kv.getString("np.cloud.accounts")
                answer()
            })
            model.erase()
            val done = model.step.value as EraseStep.Done
            assertEquals(1, asked)
            assertEquals("sealed credentials", storedWhenAsked, "the providers are asked while the credentials can still be read")
            assertEquals(expected, done.cloudAccessMayRemain)
            assertNull(kv.getString("np.cloud.accounts"), "the credentials are erased whatever the providers answered")
        }
        val kv = InMemoryKeyValueStore()
        val plain = EraseDeviceModel(kv, null, InMemorySecretKeyStore(), gatt(kv))
        plain.erase()
        assertFalse((plain.step.value as EraseStep.Done).cloudAccessMayRemain, "a host with no cloud sign-in has nothing to say")
    }

    // @verifies SWR-MG-17#b
    @Test fun an_erase_destroys_the_key_overwrites_and_deletes_the_files_and_forgets_every_stored_key() = runTest {
        val dir = Files.createTempDirectory("np-erase").toFile()
        dir.resolve("np-app.properties").writeBytes(ByteArray(2_000) { 7 })
        val kv = InMemoryKeyValueStore().also {
            it.putString("np.session.history", "history of the person")
            it.putString("ble.last-hub-id", "hub-1")
        }
        val secrets = InMemorySecretKeyStore().also { it.store(ByteArray(32) { 1 }) }

        val model = EraseDeviceModel(kv, DirectoryFileStore(dir.toPath()), secrets, gatt(kv))
        model.erase()

        val done = model.step.value as EraseStep.Done
        assertFalse(done.keyKept)
        assertNull(secrets.load(), "the key is destroyed")
        assertFalse(dir.resolve("np-app.properties").exists(), "the file is overwritten and deleted")
        assertNull(kv.getString("np.session.history"))
        assertNull(kv.getString("ble.last-hub-id"))
    }

    /** A presence-gate key that holds a key and a flag, and drops both on [destroy], as the platform stores do. */
    private class GatedFake(private val failDestroy: Boolean = false) : GatedSecretKeyStore {
        var key: ByteArray? = ByteArray(32) { 2 }
        override var isEnabled = true
            private set
        override var isUnlocked = false
            private set
        override suspend fun unlock(reason: String): Boolean { isUnlocked = true; return true }
        override fun lock() { isUnlocked = false }
        override suspend fun enable(reason: String): Boolean { isEnabled = true; return true }
        override fun load(): ByteArray? = key
        override fun store(key: ByteArray) { this.key = key }
        override fun destroy() {
            if (failDestroy) throw IllegalStateException("the keychain is locked")
            key = null
            isEnabled = false
            lock()
        }
    }

    // @verifies SWR-MG-17#b
    @Test fun an_erase_destroys_the_presence_gates_key_and_leaves_the_gate_off() = runTest {
        val kv = InMemoryKeyValueStore().also { it.putString("np.session.history", "history of the person") }
        val secrets = InMemorySecretKeyStore().also { it.store(ByteArray(32) { 1 }) }
        val gated = GatedFake()

        val model = EraseDeviceModel(kv, null, secrets, gatt(kv), gated = gated)
        model.erase()

        assertFalse((model.step.value as EraseStep.Done).keyKept)
        assertNull(secrets.load(), "the data key is destroyed")
        assertNull(gated.key, "the gate's key is destroyed with it")
        assertFalse(gated.isEnabled, "and the device is back to factory state, gate included (OI-PRES-10)")
    }

    // @verifies SWR-MG-17#b
    @Test fun an_erase_whose_gate_key_cannot_be_removed_still_finishes_destroys_the_data_key_and_says_so() = runTest {
        val kv = InMemoryKeyValueStore().also { it.putString("np.session.history", "history of the person") }
        val secrets = InMemorySecretKeyStore().also { it.store(ByteArray(32) { 1 }) }

        val model = EraseDeviceModel(kv, null, secrets, gatt(kv), gated = GatedFake(failDestroy = true))
        model.erase()

        assertTrue((model.step.value as EraseStep.Done).keyKept, "the person is told a key stayed")
        assertNull(secrets.load(), "the other key is not left behind because this one stuck")
        assertNull(kv.getString("np.session.history"))
    }

    // @verifies SWR-MG-06
    @Test fun a_device_replacement_clear_also_destroys_the_presence_gates_key() = runTest {
        val kv = InMemoryKeyValueStore()
        val secrets = InMemorySecretKeyStore().also { it.store(ByteArray(32) { 1 }) }
        val data = life.neurone.core.common.EncryptedKeyValueStore(kv, secrets, emptySet())
        val gated = GatedFake()

        val ok = life.neurone.shared.migration.SharedClearActions(data::destroyKey, gatt(kv)::forgetHub, gated).run("destroyEncryptionKey")

        assertTrue(ok)
        assertNull(secrets.load())
        assertNull(gated.key)
        assertFalse(gated.isEnabled)
    }

    // @verifies SWR-MG-17#b
    @Test fun an_erase_still_finishes_when_the_keystore_cannot_remove_the_key_and_says_so() = runTest {
        val dir = Files.createTempDirectory("np-erase").toFile()
        dir.resolve("np-app.properties").writeBytes(ByteArray(100) { 7 })
        val kv = InMemoryKeyValueStore().also { it.putString("np.session.history", "np-enc:1:sealed") }
        val real = InMemorySecretKeyStore().also { it.store(ByteArray(32) { 1 }) }

        val model = EraseDeviceModel(kv, DirectoryFileStore(dir.toPath()), StuckKeystore(real), gatt(kv))
        model.erase()

        assertTrue((model.step.value as EraseStep.Done).keyKept, "the person is told the key stayed")
        assertFalse(dir.resolve("np-app.properties").exists(), "the data the key opened is gone")
        assertNull(kv.getString("np.session.history"), "and so are the stored keys")
    }

    // @verifies SWR-MG-17#b
    @Test fun an_erase_works_on_a_host_with_no_keystore() = runTest {
        val kv = InMemoryKeyValueStore().also { it.putString("np.session.history", "history of the person") }
        val model = EraseDeviceModel(kv, null, null, gatt(kv))
        model.erase()
        assertFalse((model.step.value as EraseStep.Done).keyKept, "nothing was ever sealed here, so there is no key")
        assertNull(kv.getString("np.session.history"))
    }

    // A computer's credential store can be out of reach for a whole run, whose data is then locked (`SWR-MG-13`). Its keys are still in it.
    // @verifies SWR-MG-17#b
    @Test fun an_erase_that_cannot_reach_a_key_store_says_that_a_key_was_kept_if_anything_is_sealed_under_it() = runTest {
        val history = "np.session.history"
        val owners = EncryptedKeyValueStore.OWNER_ROLE_KEY
        for ((sealed, unreachable, kept) in listOf(
            Triple(history, "the person's", true), Triple(history, "the owner's", false),
            Triple(owners, "the owner's", true), Triple(owners, "the person's", false),
        )) {
            val kv = InMemoryKeyValueStore().also { it.putString(sealed, "np-enc:1:sealed") }
            fun store(whose: String) = InMemorySecretKeyStore().takeIf { whose != unreachable }
            val model = EraseDeviceModel(kv, null, store("the person's"), gatt(kv), owner = store("the owner's"))
            model.erase()
            assertEquals(kept, (model.step.value as EraseStep.Done).keyKept, "$sealed, without $unreachable key store")
            assertNull(kv.getString(sealed))
        }
    }

    // The first try has asked everybody and forgotten everything by the time it fails, so the second finds nothing left to report.
    // @verifies SWR-MG-17#b
    // @verifies SWR-MG-30#d
    @Test fun an_erase_that_took_two_tries_says_what_either_of_them_could_not_do() = runTest {
        val stored = InMemoryKeyValueStore().also { it.putString("np.session.history", "np-enc:1:sealed") }
        var tries = 0
        val full = object : KeyValueStore by stored {
            override fun putString(key: String, value: String) {
                check(tries > 1 || key != EncryptedKeyValueStore.clearedMarkerKey()) { "the disk is full" }
                stored.putString(key, value)
            }
        }
        val model = EraseDeviceModel(full, null, null, gatt(full), beforeWipe = { if (++tries == 1) 2 else 0 }, endCloudAccess = { tries == 1 })
        model.erase()
        assertTrue(model.step.value is EraseStep.Failed)
        assertNull(stored.getString("np.session.history"))

        model.erase()
        val done = model.step.value as EraseStep.Done
        assertEquals(Triple(true, 2, true), Triple(done.keyKept, done.analyticsIdsNotErased, done.cloudAccessMayRemain))
    }

    private class Relay(private val status: Int?, private val kv: InMemoryKeyValueStore) : life.neurone.core.net.HttpTransport {
        val bodies = mutableListOf<String>()
        var dataWasStillThere = false
        override suspend fun post(request: life.neurone.core.net.HttpRequest): life.neurone.core.net.HttpResponse? {
            bodies += request.body.decodeToString()
            dataWasStillThere = kv.getString("np.session.history") != null
            return status?.let { life.neurone.core.net.HttpResponse(it, emptyMap(), ByteArray(0)) }
        }
    }

    private class IdBackend(private var id: String?) : life.neurone.core.analytics.AnalyticsBackend {
        override val distinctId: String? get() = id
        override fun configure() {}
        override fun reset() { id = null }
        override fun track(event: String, properties: Map<String, String>) {}
    }

    private val analyticsId = "0b1c2d3e4f5061728394a5b6c7d8e9f0"

    private fun gate(kv: InMemoryKeyValueStore, relay: Relay) = life.neurone.core.analytics.ResearchAnalyticsGate(
        kv, IdBackend(analyticsId),
        life.neurone.core.analytics.AnalyticsErasureQueue(kv, relay) { "https://analytics.example.org" },
    )

    // OI-PRIV-08 (1): the wipe deletes the only copy of the analytics ID, so the vendor is asked to erase it first.
    // @verifies REQ-SW03-19#d
    @Test fun an_erase_asks_the_vendor_to_erase_the_analytics_id_before_it_wipes_the_only_copy() = runTest {
        val kv = InMemoryKeyValueStore().also {
            it.putString("np.session.history", "history of the person")
            it.putBoolean(life.neurone.core.protocol.PersistedKeys.RESEARCH_ANALYTICS_KEY, true)
        }
        val relay = Relay(200, kv)
        val gate = gate(kv, relay)
        val model = EraseDeviceModel(kv, null, null, gatt(kv), beforeWipe = { gate.resetForErase() })
        model.erase()

        assertTrue(relay.bodies.single().contains(analyticsId), "the relay was asked about this install's ID")
        assertTrue(relay.dataWasStillThere, "and it was asked before the wipe, not after")
        assertEquals(0, (model.step.value as EraseStep.Done).analyticsIdsNotErased)
        assertNull(kv.getString("np.session.history"))
        assertNull(kv.getString(life.neurone.core.analytics.AnalyticsErasureQueue.KEY), "nothing of the queue is written back after the wipe")
    }

    // @verifies REQ-SW03-19#d
    @Test fun an_erase_is_not_held_back_by_a_relay_that_does_not_take_the_id_and_says_how_many_were_left() = runTest {
        for (status in listOf(null, 404, 503)) {
            val kv = InMemoryKeyValueStore().also { it.putString("np.session.history", "history of the person") }
            val gate = gate(kv, Relay(status, kv))
            val model = EraseDeviceModel(kv, null, null, gatt(kv), beforeWipe = { gate.resetForErase() })
            model.erase()
            assertEquals(1, (model.step.value as EraseStep.Done).analyticsIdsNotErased, "status $status")
            assertNull(kv.getString("np.session.history"), "the person's erase still happens")
            assertNull(kv.getString(life.neurone.core.analytics.AnalyticsErasureQueue.KEY))
        }
    }

    // @verifies REQ-SW03-19#d
    @Test fun an_erase_still_finishes_when_the_step_before_the_wipe_throws() = runTest {
        val kv = InMemoryKeyValueStore().also { it.putString("np.session.history", "np-enc:1:sealed") }
        val model = EraseDeviceModel(kv, null, null, gatt(kv), beforeWipe = { throw IllegalStateException("the store is locked") })
        model.erase()
        assertEquals(1, (model.step.value as EraseStep.Done).analyticsIdsNotErased, "not known to be erased is reported as not erased")
        assertNull(kv.getString("np.session.history"))
    }

    // A locked run reads its sealed keys as absent, so the gate reports nothing left while the raw store still holds them.
    // @verifies REQ-SW03-19#d
    @Test fun a_locked_run_counts_the_sealed_analytics_values_it_could_not_read_and_any_other_run_counts_none() {
        val locked = life.neurone.core.common.StorageProtection.LOCKED
        val raw = InMemoryKeyValueStore()
        assertEquals(0, life.neurone.shared.migration.unreadableAnalyticsIds(locked, raw), "nothing stored, nothing unsent")
        raw.putString("np.analytics.distinct-id", "np-enc:1:sealed")
        assertEquals(1, life.neurone.shared.migration.unreadableAnalyticsIds(locked, raw))
        raw.putString("np.analytics.pending-erasures", "np-enc:1:sealed")
        assertEquals(2, life.neurone.shared.migration.unreadableAnalyticsIds(locked, raw))
        for (readable in life.neurone.core.common.StorageProtection.entries.filter { it != locked }) {
            assertEquals(0, life.neurone.shared.migration.unreadableAnalyticsIds(readable, raw), "$readable: the gate read them, so its own count stands")
        }
    }

    // OI-ANALYTICS-01 (5) (b): the warning is asked before the person confirms, and never throws.
    // @verifies REQ-SW03-19#f
    @Test fun a_locked_run_can_say_before_the_erase_that_it_holds_analytics_values_it_cannot_read() {
        val kv = InMemoryKeyValueStore()
        assertEquals(0, EraseDeviceModel(kv, null, null, gatt(kv)).analyticsUnreadable, "a host that does not ask has nothing to say")
        assertEquals(2, EraseDeviceModel(kv, null, null, gatt(kv), unreadableBeforeErase = { 2 }).analyticsUnreadable)
        assertEquals(0, EraseDeviceModel(kv, null, null, gatt(kv), unreadableBeforeErase = { 0 }).analyticsUnreadable, "a readable run says nothing")
        assertEquals(0, EraseDeviceModel(kv, null, null, gatt(kv), unreadableBeforeErase = { throw IllegalStateException("store") }).analyticsUnreadable, "a store that cannot answer does not block the screen")
    }

    private val used = listOf(
        Res.string.settings_erase_device_title, Res.string.settings_erase_device_confirm,
        Res.string.settings_erase_device_button, Res.string.settings_erase_device_close,
    )
    private var strings: Map<StringResource, String> = emptyMap()
    private fun text(r: StringResource) = strings.getValue(r)

    private val phoneUsed = listOf(
        Res.string.settings_erase_phone_title, Res.string.settings_erase_phone_button, Res.string.settings_erase_phone_failed,
    )

    private fun services(endRun: (() -> Unit)?, kv: InMemoryKeyValueStore, restart: ((Wiped) -> Unit)? = null) = AppServices(
        platform = object : PlatformServices {
            override val keyValueStore = kv
            override val bleCentral = UnavailableBleCentral()
            override val protocolSigner = Ed25519ProtocolSigner()
            override val analyticsBackend = NoOpAnalyticsBackend()
            override val endRunAfterErase = endRun
            override val restartAfterErase = restart
            @androidx.compose.runtime.Composable
            override fun rememberBleConnectAction(): () -> Unit = {}
        },
        scope = scope,
    )

    // @verifies SWR-MG-17#c
    @Test fun the_button_stays_disabled_until_the_acknowledgement_then_erases_and_offers_to_close_the_app() = runComposeUiTest {
        val kv = InMemoryKeyValueStore().also { it.putString("np.session.history", "history of the person") }
        var ended = 0
        val app = services({ ended++ }, kv)
        setContent {
            strings = used.associateWith { stringResource(it) }
            SettingsScreen(app)
        }
        onNodeWithText(text(Res.string.settings_erase_device_title)).assertExists()
        onNodeWithText(text(Res.string.settings_erase_device_button)).performScrollTo().assertIsNotEnabled()

        onNode(SemanticsMatcher.expectValue(SemanticsProperties.Role, Role.Checkbox)).performScrollTo().performClick()
        onNodeWithText(text(Res.string.settings_erase_device_button)).performScrollTo().assertIsEnabled()
        onNodeWithText(text(Res.string.settings_erase_device_button)).performClick()

        waitUntil { app.eraseDevice!!.step.value is EraseStep.Done }
        assertNull(kv.getString("np.session.history"), "what was stored is forgotten")
        assertEquals(0, ended, "the app is not ended until the person closes it")
        onNodeWithText(text(Res.string.settings_erase_device_close)).performScrollTo().performClick()
        assertEquals(1, ended)
    }

    // @verifies SWR-MG-17#c,d
    @Test fun a_host_that_can_neither_end_nor_restart_the_run_offers_no_erase() = runComposeUiTest {
        val app = services(null, InMemoryKeyValueStore())
        assertNull(app.eraseDevice)
        setContent {
            strings = (used + phoneUsed).associateWith { stringResource(it) }
            SettingsScreen(app)
        }
        onNodeWithText(text(Res.string.settings_erase_device_title)).assertDoesNotExist()
        onNodeWithText(text(Res.string.settings_erase_phone_title)).assertDoesNotExist()
    }

    // A computer keeps its own words and its close button when the phone's way exists too (SWR-MG-17 (c) unchanged).
    // @verifies SWR-MG-17#c
    @Test fun a_host_that_can_end_the_run_keeps_the_computers_section_even_with_a_restart() = runComposeUiTest {
        var restarted = 0
        val app = services({}, InMemoryKeyValueStore(), restart = { restarted++ })
        setContent {
            strings = (used + phoneUsed).associateWith { stringResource(it) }
            SettingsScreen(app)
        }
        onNodeWithText(text(Res.string.settings_erase_device_title)).assertExists()
        onNodeWithText(text(Res.string.settings_erase_phone_title)).assertDoesNotExist()
        onNode(SemanticsMatcher.expectValue(SemanticsProperties.Role, Role.Checkbox)).performScrollTo().performClick()
        onNodeWithText(text(Res.string.settings_erase_device_button)).performScrollTo().performClick()
        waitUntil { app.eraseDevice!!.step.value is EraseStep.Done }
        onNodeWithText(text(Res.string.settings_erase_device_close)).performScrollTo().assertExists()
        assertEquals(0, restarted, "a computer ends its run; it is not restarted in place")
    }

    // A phone: the phone's words, no close button, and the run is handed over for a restart the moment the erase is done.
    // @verifies SWR-MG-17#d
    @Test fun a_phone_offers_the_erase_and_restarts_in_place_as_soon_as_it_is_done() = runComposeUiTest {
        val kv = InMemoryKeyValueStore().also { it.putString("np.session.history", "history of the person") }
        val restarts = mutableListOf<EraseStep.Done>()
        var historyAtRestart: String? = "not asked"
        val app = services(null, kv, restart = { done -> historyAtRestart = kv.getString("np.session.history"); restarts += done as EraseStep.Done })
        setContent {
            strings = (used + phoneUsed).associateWith { stringResource(it) }
            SettingsScreen(app)
        }
        onNodeWithText(text(Res.string.settings_erase_phone_title)).assertExists()
        onNodeWithText(text(Res.string.settings_erase_device_title)).assertDoesNotExist()
        onNodeWithText(text(Res.string.settings_erase_phone_button)).performScrollTo().assertIsNotEnabled()

        onNode(SemanticsMatcher.expectValue(SemanticsProperties.Role, Role.Checkbox)).performScrollTo().performClick()
        onNodeWithText(text(Res.string.settings_erase_phone_button)).performScrollTo().assertIsEnabled()
        assertTrue(restarts.isEmpty(), "nothing restarts before the person erases")
        onNodeWithText(text(Res.string.settings_erase_phone_button)).performClick()

        waitUntil { restarts.isNotEmpty() }
        assertEquals(1, restarts.size)
        assertNull(historyAtRestart, "the restart comes after the wipe")
        assertFalse(restarts.single().keyKept)
        onNodeWithText(text(Res.string.settings_erase_device_close)).assertDoesNotExist()
    }

    // A failed erase is not followed by a restart: it stops at the step, and the person tries again (SWR-MG-08).
    // @verifies SWR-MG-17#d
    @Test fun a_phone_whose_erase_fails_does_not_restart() = runTest {
        val kv = InMemoryKeyValueStore()
        val failing = object : life.neurone.core.migration.FileStore {
            override suspend fun list(): List<life.neurone.core.migration.StoredFile> = throw IllegalStateException("the disk is gone")
            override suspend fun write(path: String, offset: Long, bytes: ByteArray) = throw IllegalStateException("the disk is gone")
            override suspend fun sync(path: String) = throw IllegalStateException("the disk is gone")
            override suspend fun delete(path: String) = throw IllegalStateException("the disk is gone")
        }
        var restarted = 0
        val model = EraseDeviceModel(kv, failing, InMemorySecretKeyStore(), gatt(kv))
        life.neurone.shared.ui.eraseThenRestart(model) { restarted++ }
        assertTrue(model.step.value is EraseStep.Failed, "the wipe could not list the files")
        assertEquals(0, restarted)

        val ok = EraseDeviceModel(kv, null, InMemorySecretKeyStore(), gatt(kv))
        life.neurone.shared.ui.eraseThenRestart(ok) { restarted++ }
        assertEquals(1, restarted, "a finished erase restarts once")
    }
}
