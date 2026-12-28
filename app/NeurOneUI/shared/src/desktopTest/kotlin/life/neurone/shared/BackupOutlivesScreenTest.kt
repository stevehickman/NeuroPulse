package life.neurone.shared

import androidx.compose.runtime.getValue
import androidx.compose.runtime.key
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.test.ComposeUiTest
import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.onAllNodesWithText
import androidx.compose.ui.test.onFirst
import androidx.compose.ui.test.onNodeWithTag
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.CompletableDeferred
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.ExperimentalCoroutinesApi
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.runBlocking
import kotlinx.coroutines.test.UnconfinedTestDispatcher
import kotlinx.serialization.json.jsonPrimitive
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.UUID
import life.neurone.core.migration.MigrationFlow
import life.neurone.core.migration.ObjectStore
import life.neurone.core.migration.ObjectStoreRoute
import life.neurone.core.protocol.GattUuidStrings
import life.neurone.core.protocol.NPPBMChannelElement
import life.neurone.core.protocol.NPValidationText
import life.neurone.core.protocol.PersistedKeys
import life.neurone.shared.migration.FileTransfer
import life.neurone.shared.migration.MemoryObjectStore
import life.neurone.shared.resources.*
import life.neurone.shared.ui.AppTab
import life.neurone.shared.ui.NeurOneApp
import life.neurone.shared.ui.OnboardingKeys
import life.neurone.shared.ui.RECOVERY_CODE_TAG
import org.jetbrains.compose.resources.StringResource
import org.junit.jupiter.api.Timeout
import java.util.concurrent.TimeUnit
import kotlin.test.AfterTest
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertNotEquals
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * A backup into a place or a file, and a restore from one, go on whatever becomes of the screen they are shown on (`SWR-MG-02`),
 * as a direct move does ([MoveOutlivesScreenTest]). The whole app, from the button in Settings.
 */
@OptIn(ExperimentalCoroutinesApi::class, ExperimentalTestApi::class)
@Timeout(value = 2, unit = TimeUnit.MINUTES)
class BackupOutlivesScreenTest {
    private val scopes = mutableListOf<CoroutineScope>()
    private fun run() = CoroutineScope(SupervisorJob() + UnconfinedTestDispatcher()).also { scopes += it }

    @AfterTest fun stop() = scopes.forEach { it.cancel() }

    private val words = Words(
        *AppTab.entries.map { it.label }.toTypedArray(), Res.string.settings_migration_button, Res.string.settings_restore_button,
        Res.string.common_back, Res.string.common_cancel, Res.string.common_ok, Res.string.warranty_owner_first_intro,
        Res.string.migration_backup_title, Res.string.migration_backup_continue, Res.string.migration_backup_method_title,
        Res.string.migration_backup_method_code, Res.string.migration_backup_method_passphrase, Res.string.migration_backup_passphrase_label,
        Res.string.migration_backup_running, Res.string.migration_backup_done_title,
        Res.string.migration_file_save, Res.string.migration_file_saved, Res.string.migration_file_open, Res.string.migration_file_not_opened,
        Res.string.migration_restore_title, Res.string.migration_restore_button, Res.string.migration_restore_running,
        Res.string.migration_restore_done_title, Res.string.migration_restore_failed_title, Res.string.migration_restore_try_again,
        Res.string.migration_reason_step_failed,
    )

    // ── The app, and what happens to its screen ──

    /** Counted up to build every screen again over the same services, as Android does when the phone is turned. */
    private var built by mutableStateOf(0)

    private fun ComposeUiTest.show(app: AppServices) {
        NPValidationText.use(null)
        setContent {
            words.Read()
            key(built) { NeurOneApp(app) }
        }
        waitForIdle()
    }

    private fun ComposeUiTest.turnThePhone() {
        built++
        waitForIdle()
    }

    private fun ComposeUiTest.pressEveryTab() = AppTab.entries.forEach {
        tab(words, it).performClick()
        waitForIdle()
    }

    /** A helmet connects whose owner was never asked anything, so the owner's page is due. */
    private fun ComposeUiTest.aHelmetConnectsTo(app: AppServices) {
        app.gattManager.run {
            onDeviceFound("helmet")
            onConnected("helmet")
            onCharacteristicsDiscovered(emptySet())
            onCharacteristicRead(UUID.fromString(GattUuidStrings.DEVICE_SERIAL_ID), ByteArray(32))
        }
        waitForIdle()
    }

    private fun ComposeUiTest.inSettings(button: StringResource) {
        tab(words, AppTab.SETTINGS).performClick()
        waitForIdle()
        press(words[button])
    }

    private fun ComposeUiTest.shown(string: StringResource) = onNodeWithText(words[string]).assertExists()
    private fun ComposeUiTest.notShown(string: StringResource) = onNodeWithText(words[string]).assertDoesNotExist()

    // ── The place, the file, and the phone ──

    /** A folder that takes [asked] when the test lets it. */
    private class SlowAt(private val kept: ObjectStore, private val asked: String) : ObjectStore by kept {
        val goOn = CompletableDeferred<Unit>()
        override suspend fun put(name: String, bytes: ByteArray) { waitFor(name); kept.put(name, bytes) }
        override suspend fun createIfAbsent(name: String, bytes: ByteArray): Boolean { waitFor(name); return kept.createIfAbsent(name, bytes) }
        private suspend fun waitFor(name: String) { if (name == asked) goOn.await() }
    }

    /** The system's two dialogs, each open until the test answers it. One for the whole run, as every host has. */
    private class Dialogs : FileTransfer {
        val saved = CompletableDeferred<Boolean>()
        val chosen = CompletableDeferred<ByteArray?>()
        var offered: ByteArray? = null
        override suspend fun save(name: String, bytes: ByteArray): Boolean { offered = bytes; return saved.await() }
        override suspend fun open(): ByteArray? = chosen.await()
    }

    private companion object {
        val BUNDLE = MigrationFlow.objectNames()["bundle"]!!.jsonPrimitive.content
        val CLAIM = MigrationFlow.objectNames()["claim"]!!.jsonPrimitive.content
    }

    private fun folder(store: ObjectStore) = MigrationPlace("a folder", store, ObjectStoreRoute("test", atomicClaim = true))

    /** Ann's phone, set up, with something of each kind on it. */
    private fun ComposeUiTest.annsPhone(store: ObjectStore? = null, files: FileTransfer? = null): AppServices =
        AppServices(TestHost(InMemoryKeyValueStore(), migrationPlace = store?.let(::folder), fileTransfer = files), run()).also { it.belongsToAnn(); show(it) }

    private val annsData = Held(setOf("Ann"), setOf("Ann's protocol"), setOf("Ann's session"), setOf(NPPBMChannelElement.LED_808))

    /** A folder with the backup Ann made for a move. */
    private fun annsFolder() = MemoryObjectStore().also { store ->
        runBlocking { AppServices(TestHost(InMemoryKeyValueStore()), run()).run { belongsToAnn(); backUpForAMove(folder(store)) } }
    }

    /** A new phone past its own setup and onboarding, with nothing on it. */
    private fun ComposeUiTest.newPhone(store: ObjectStore? = null, files: FileTransfer? = null, keys: KeyValueStore = InMemoryKeyValueStore()): AppServices {
        keys.putBoolean(PersistedKeys.FIRST_SETUP_KEY, true)
        return AppServices(TestHost(keys, migrationPlace = store?.let(::folder), fileTransfer = files), run()).also {
            it.pastOnboarding()
            show(it)
        }
    }

    private fun AppServices.pastOnboarding() {
        keyValueStore.putBoolean(PersistedKeys.AGE_CONFIRMED_KEY, true)
        keyValueStore.putBoolean(OnboardingKeys.BIPA_ACCEPTED, true)
        keyValueStore.putBoolean(OnboardingKeys.CONSENT_SHOWN, true)
    }

    // ── What the person does ──

    /** To the choice of what is to open the backup, of the first kind that is offered. */
    private fun ComposeUiTest.toTheMethod() {
        inSettings(Res.string.settings_migration_button)
        onAllNodesWithText(words[Res.string.migration_backup_continue]).onFirst().performScrollTo().performClick()
        waitForIdle()
        press(words[Res.string.migration_backup_continue])
    }

    private fun ComposeUiTest.backUp() {
        toTheMethod()
        press(words[Res.string.migration_backup_method_passphrase])
        type(words[Res.string.migration_backup_passphrase_label], MOVE_PASSPHRASE)
        press(words[Res.string.migration_backup_continue])
    }

    private fun ComposeUiTest.unlock() {
        waitFor(words[Res.string.migration_backup_passphrase_label])
        type(words[Res.string.migration_backup_passphrase_label], MOVE_PASSPHRASE)
        press(words[Res.string.migration_restore_button])
    }

    // ── A backup ──

    private fun whileItIsBackedUp(happens: ComposeUiTest.(AppServices) -> Unit) = runComposeUiTest {
        val kept = MemoryObjectStore()
        val store = SlowAt(kept, BUNDLE)
        val anns = annsPhone(store)
        backUp()
        shown(Res.string.migration_backup_running)

        happens(anns)

        shown(Res.string.migration_backup_running)
        store.goOn.complete(Unit)
        waitFor(words[Res.string.migration_backup_done_title])
        assertNotNull(runBlocking { kept.get(BUNDLE) })
        press(words[Res.string.common_back])
    }

    // @verifies SWR-MG-02
    @Test fun turning_the_phone_does_not_end_a_backup() = whileItIsBackedUp { turnThePhone() }

    // @verifies SWR-MG-02
    @Test fun a_tab_pressed_during_a_backup_does_not_end_it() = whileItIsBackedUp { pressEveryTab() }

    // @verifies SWR-MG-02
    // @verifies REQ-SHDR-10#o
    @Test fun the_helmet_owners_page_waits_for_the_end_of_a_backup() {
        whileItIsBackedUp { anns ->
            aHelmetConnectsTo(anns)
            notShown(Res.string.warranty_owner_first_intro)
        }
    }

    // No other page can be opened meanwhile, so a folder or an account that does not answer must not keep the person here.
    // @verifies SWR-MG-02
    @Test fun a_backup_that_takes_too_long_can_be_cancelled() = runComposeUiTest {
        val kept = MemoryObjectStore()
        val store = SlowAt(kept, BUNDLE)
        annsPhone(store)
        backUp()
        press(words[Res.string.common_cancel])
        shown(Res.string.settings_migration_button)
        store.goOn.complete(Unit)
        waitForIdle()
        assertNull(runBlocking { kept.get(BUNDLE) })
    }

    // The code opens everything in the backup, so it is on no page but the one it was shown on.
    // @verifies SWR-MG-02
    @Test fun the_recovery_code_goes_with_its_page_when_the_phone_is_turned() = runComposeUiTest {
        annsPhone(MemoryObjectStore())
        toTheMethod()
        press(words[Res.string.migration_backup_method_code])
        val code = onNodeWithTag(RECOVERY_CODE_TAG).fetchSemanticsNode().config.toString()
        turnThePhone()
        onNodeWithTag(RECOVERY_CODE_TAG).assertDoesNotExist()
        shown(Res.string.migration_backup_method_title)
        press(words[Res.string.migration_backup_method_code])
        assertNotEquals(code, onNodeWithTag(RECOVERY_CODE_TAG).fetchSemanticsNode().config.toString())
    }

    // The dialog is another app's page: the phone is often turned while it is open, and the file it names is empty until the app writes it.
    // @verifies SWR-MG-02
    @Test fun turning_the_phone_while_the_system_asks_where_to_save_the_backup_does_not_lose_it() = runComposeUiTest {
        val dialogs = Dialogs()
        annsPhone(files = dialogs)
        backUp()
        waitFor(words[Res.string.migration_backup_done_title])
        press(words[Res.string.migration_file_save])
        turnThePhone()
        shown(Res.string.migration_backup_done_title)
        dialogs.saved.complete(true)
        waitForIdle()
        shown(Res.string.migration_file_saved)
        turnThePhone()
        shown(Res.string.migration_file_saved)
    }

    // ── A restore ──

    private fun whileItIsRestored(happens: ComposeUiTest.(AppServices) -> Unit) = runComposeUiTest {
        val store = SlowAt(annsFolder(), CLAIM)
        val new = newPhone(store)
        inSettings(Res.string.settings_restore_button)
        unlock()
        shown(Res.string.migration_restore_running)

        happens(new)

        shown(Res.string.migration_restore_running)
        store.goOn.complete(Unit)
        waitFor(words[Res.string.migration_restore_done_title])
        assertEquals(annsData, new.held())
    }

    // Cut off here, the backup is claimed and a part of it may be on this phone.
    // @verifies SWR-MG-02
    @Test fun turning_the_phone_does_not_end_a_restore() = whileItIsRestored { turnThePhone() }

    // @verifies SWR-MG-02
    @Test fun a_tab_pressed_during_a_restore_does_not_end_it() = whileItIsRestored { pressEveryTab() }

    // @verifies SWR-MG-02
    // @verifies REQ-SHDR-10#o
    @Test fun the_helmet_owners_page_waits_for_the_end_of_a_restore() = whileItIsRestored { new ->
        aHelmetConnectsTo(new)
        notShown(Res.string.warranty_owner_first_intro)
    }

    // @verifies SWR-MG-02
    @Test fun a_restore_cannot_be_left_while_it_runs() = whileItIsRestored { notShown(Res.string.common_back) }

    // @verifies SWR-MG-02
    @Test fun turning_the_phone_while_it_asks_what_opens_the_backup_does_not_end_the_restore() = runComposeUiTest {
        val new = newPhone(annsFolder())
        inSettings(Res.string.settings_restore_button)
        waitFor(words[Res.string.migration_backup_passphrase_label])
        turnThePhone()
        unlock()
        waitFor(words[Res.string.migration_restore_done_title])
        assertEquals(annsData, new.held())
    }

    // Whoever is open afterwards: here it is the person who was open before.
    // @verifies SWR-MG-02
    // @verifies SWR-MG-03
    @Test fun what_a_restore_of_the_same_persons_backup_did_is_said_until_it_is_read_also_when_the_phone_is_turned() = runComposeUiTest {
        val dialogs = Dialogs()
        annsPhone(files = dialogs)
        backUp()
        waitFor(words[Res.string.migration_backup_done_title])
        press(words[Res.string.migration_file_save])
        dialogs.saved.complete(true)
        waitForIdle()
        press(words[Res.string.common_back])

        inSettings(Res.string.settings_restore_button)
        press(words[Res.string.migration_file_open])
        turnThePhone()
        shown(Res.string.migration_restore_title)
        dialogs.chosen.complete(dialogs.offered)
        unlock()
        waitFor(words[Res.string.migration_restore_done_title])
        turnThePhone()
        shown(Res.string.migration_restore_done_title)
        press(words[Res.string.common_ok])
        notShown(Res.string.migration_restore_done_title)
        inSettings(Res.string.settings_restore_button)
        shown(Res.string.migration_file_open)
    }

    // @verifies SWR-MG-02
    @Test fun a_file_that_was_not_chosen_is_said_and_the_restore_can_be_left() = runComposeUiTest {
        val dialogs = Dialogs()
        newPhone(files = dialogs)
        inSettings(Res.string.settings_restore_button)
        press(words[Res.string.migration_file_open])
        dialogs.chosen.complete(null)
        waitForIdle()
        shown(Res.string.migration_file_not_opened)
        press(words[Res.string.common_back])
        shown(Res.string.settings_restore_button)
    }

    /** A phone's storage that takes no wavelength rules: what is written there is lost, or [says] so. */
    private class Full(private val kept: KeyValueStore, private val says: () -> Unit) : KeyValueStore by kept {
        override fun putString(key: String, value: String) = if ("wavelength" in key) says() else kept.putString(key, value)
    }

    private fun aRestoreInto(storage: (KeyValueStore) -> KeyValueStore) = runComposeUiTest {
        val kept = InMemoryKeyValueStore()
        val new = newPhone(annsFolder(), keys = storage(kept))
        val before = new.held()
        inSettings(Res.string.settings_restore_button)
        unlock()
        shown(Res.string.migration_restore_failed_title)
        val stored = AppServices(TestHost(kept), run()).held()
        assertNotEquals(before, stored, "something of Ann's was written before the failure")
        assertEquals(stored, new.held())
        press(words[Res.string.migration_restore_try_again])
        waitFor(words[Res.string.migration_backup_passphrase_label])
    }

    // What was written before the failure is in the store, under every store that read it when the app started.
    // @verifies SWR-MG-10
    @Test fun a_restore_that_fails_part_way_leaves_the_app_showing_what_its_storage_holds() = aRestoreInto { Full(it) {} }

    // Nothing else can be opened while a restore runs, so one whose storage fails has to end.
    // @verifies SWR-MG-10
    @Test fun a_restore_that_the_phones_storage_refuses_to_take_says_that_it_did_not_finish_and_can_be_tried_again() =
        aRestoreInto { Full(it) { error("no space left on the device") } }
}
