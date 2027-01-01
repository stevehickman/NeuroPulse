package life.neurone.shared

import androidx.compose.runtime.getValue
import androidx.compose.runtime.key
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.SemanticsProperties
import androidx.compose.ui.test.ComposeUiTest
import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.SemanticsMatcher
import androidx.compose.ui.test.onNodeWithTag
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.CompletableDeferred
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import kotlinx.coroutines.runBlocking
import life.neurone.core.analytics.AnalyticsConfig
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.UUID
import life.neurone.core.data.BundleKeyDerivation
import life.neurone.core.data.BundleSecretResult
import life.neurone.core.migration.FileStore
import life.neurone.core.migration.LinkReceiveSession
import life.neurone.core.migration.LinkTransport
import life.neurone.core.migration.MemoryObjectStore
import life.neurone.core.migration.ObjectStore
import life.neurone.core.migration.ObjectStoreRoute
import life.neurone.core.protocol.NPPBMChannelElement
import life.neurone.core.protocol.NPValidationText
import life.neurone.shared.ble.AdapterState
import life.neurone.shared.ble.BleCentral
import life.neurone.shared.ble.BleCentralListener
import life.neurone.shared.ble.UnavailableBleCentral
import life.neurone.shared.resources.*
import life.neurone.shared.ui.AppTab
import life.neurone.shared.ui.NeurOneApp
import life.neurone.shared.ui.RECOVERY_CODE_TAG
import org.jetbrains.compose.resources.StringResource
import org.junit.jupiter.api.Timeout
import java.io.IOException
import java.util.concurrent.TimeUnit
import kotlin.test.AfterTest
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotNull
import kotlin.test.assertNotSame
import kotlin.test.assertNull
import kotlin.test.assertSame
import kotlin.test.assertTrue

/**
 * The old phone once it has been cleared after a move (`SWR-MG-06`): the run that held the last person's data ends, as it does after an
 * erase (`SWR-MG-17` (c), (d)). The whole app, from the button in Settings.
 *
 * Each test ends after two minutes, as [PerProfileWiringTest]'s do and for its reason.
 */
@OptIn(ExperimentalTestApi::class)
@Timeout(value = 2, unit = TimeUnit.MINUTES)
class RestartAfterClearTest {
    private val parent = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined)
    private val otherPhone = CoroutineScope(SupervisorJob() + Dispatchers.Default)

    @AfterTest fun stop() {
        parent.cancel()
        otherPhone.cancel()
    }

    private val words = Words(
        *AppTab.entries.map { it.label }.toTypedArray(), Res.string.settings_clear_button, Res.string.settings_link_send_button,
        Res.string.migration_clear_confirm, Res.string.migration_clear_button, Res.string.migration_clear_running,
        Res.string.migration_clear_done_title, Res.string.migration_clear_bond_notice, Res.string.migration_clear_failed_title,
        Res.string.migration_restore_try_again, Res.string.migration_backup_continue, Res.string.migration_backup_method_passphrase,
        Res.string.migration_backup_passphrase_label, Res.string.migration_link_show_code, Res.string.migration_link_sent_title,
        Res.string.migration_link_clear_button, Res.string.settings_erase_device_close, Res.string.age_gate_declaration,
        Res.string.common_back, Res.string.common_ok,
    )

    /** A store on a disk that can fail when something is to be removed from it, or have no room for what is written. */
    private class Disk(private val kept: KeyValueStore) : KeyValueStore by kept {
        var broken = false
        var isFull = false
        override fun remove(key: String) {
            check(!broken) { "the disk is broken" }
            kept.remove(key)
        }
        override fun sync() = check(!isFull) { "the disk is full" }
    }

    /** The host's own store, which outlives every run. What the app keeps in it is sealed, so there is a key for a clear to destroy. */
    private val stored = WatchedStore()
    private val raw = Disk(stored)
    private val secrets = InMemorySecretKeyStore()
    private val ownersKey = InMemorySecretKeyStore()

    /** A drive with the backup on it, which can be taken out: every call to it fails then. It can take time to answer, as a cloud account does. */
    private class Drive(private val kept: ObjectStore) : ObjectStore {
        var isOut = false
        var answer = CompletableDeferred(Unit)
        private fun there() = if (isOut) throw IOException("the drive is not there") else kept
        override suspend fun get(name: String): ByteArray? {
            answer.await()
            return there().get(name)
        }
        override suspend fun put(name: String, bytes: ByteArray) = there().put(name, bytes)
        override suspend fun createIfAbsent(name: String, bytes: ByteArray) = there().createIfAbsent(name, bytes)
        override suspend fun delete(name: String) = there().delete(name)
        override suspend fun list(prefix: String) = there().list(prefix)
        override suspend fun freeSpace() = there().freeSpace()
    }

    /** Where the backup for the move is kept, and where the new phone says it has restored it. */
    private val drive = Drive(MemoryObjectStore())
    private val place = MigrationPlace("a folder", drive, ObjectStoreRoute("test", atomicClaim = true))

    private val nothing = Held(setOf(""), emptySet(), emptySet(), emptySet())

    /** The host's switch for the phone's screen, as the app left it. */
    private var keptOn = false
    private val keeper = ScreenKeeper { keptOn = it }

    private fun host(
        relay: Relay? = null,
        helmet: BleCentral = UnavailableBleCentral(),
        link: LinkTransport? = null,
        endRun: (() -> Unit)? = null,
        restart: Boolean = false,
        files: FileStore? = null,
        gate: Gate? = null,
    ) = TestHost(
        raw, secrets, link, place, helmet, relay, relay?.let { AnalyticsConfig("analytics.example.org", null) },
        screenKeeper = keeper,
        endRunAfterErase = endRun,
        restartAfterErase = if (restart) ({ done -> holder.restart(done) }) else null,
        migrationFiles = files,
        ownerKeyStore = ownersKey,
        gatedKeyStore = gate,
    )

    private fun AppServices.belongsToAnnAndIsBackedUp() {
        belongsToAnn()
        showCompileWarnings(openProfile.id, listOf("Layer 1 runs for 10m."))
        runBlocking { backUpForAMove(place) }
    }

    /** The app on a phone, which starts afresh in place. */
    private lateinit var holder: RestartableAppServices
    private val current get() = holder.current.value!!

    /** Ann's old phone, with a backup of it made for a move. */
    private fun annsPhone(
        relay: Relay? = null,
        helmet: BleCentral = UnavailableBleCentral(),
        link: LinkTransport? = null,
        files: FileStore? = null,
        gate: Gate? = null,
    ) {
        val host = host(relay, helmet, link, restart = true, files = files, gate = gate)
        holder = RestartableAppServices(parent, host)
        runBlocking { current.presenceLock?.unlock("to open your data") }
        current.belongsToAnnAndIsBackedUp()
    }

    private fun theNewPhoneHasIt() = runBlocking { aNewPhoneRestoresFrom(place) }

    /** What a run started now would read. */
    private fun atTheNextLaunch() = AppServices(host(), CoroutineScope(SupervisorJob() + Dispatchers.Unconfined)).held()

    /** Counted up to build every screen again over the same services, as Android does when the phone is turned. */
    private var built by mutableStateOf(0)

    private fun ComposeUiTest.show(app: @androidx.compose.runtime.Composable () -> Unit) {
        // What an earlier test read is forgotten, so the words on the screen are the ones the app reads for itself.
        NPValidationText.use(null)
        setContent {
            words.Read()
            key(built) { app() }
        }
        waitForIdle()
    }

    private fun ComposeUiTest.showThePhone() = show { NeurOneApp(holder) }

    private fun ComposeUiTest.shown(string: StringResource) = onNodeWithText(words[string]).assertExists()
    private fun ComposeUiTest.notShown(string: StringResource) = onNodeWithText(words[string]).assertDoesNotExist()

    private fun ComposeUiTest.clearFromSettings() {
        tab(words, AppTab.SETTINGS).performClick()
        waitForIdle()
        press(words[Res.string.settings_clear_button])
        confirmTheClear()
    }

    /** The clear's page: the person says they understand, and clears. */
    private fun ComposeUiTest.confirmTheClear() {
        waitFor(words[Res.string.migration_clear_confirm])
        onNode(SemanticsMatcher.expectValue(SemanticsProperties.Role, Role.Checkbox)).performScrollTo().performClick()
        waitForIdle()
        press(words[Res.string.migration_clear_button])
    }

    // @verifies SWR-MG-06
    @Test fun a_cleared_phone_starts_afresh_with_nothing_of_the_last_persons_and_writes_none_of_it_back() = runComposeUiTest {
        annsPhone()
        val old = current
        theNewPhoneHasIt()
        showThePhone()

        clearFromSettings()
        waitFor(words[Res.string.migration_clear_done_title])

        assertNotSame(old, current, "the run that made the clear is dropped")
        assertFalse(old.scope.isActive, "with every coroutine it had")
        assertEquals(nothing, current.held(), "the app that is running holds nobody's data")
        assertTrue(current.compileWarnings.value.isEmpty(), "nor what the last person sent a helmet")

        current.saveOneMoreOfEach()
        assertEquals(
            Held(setOf("", "Bo"), setOf("A later protocol"), setOf("A later session"), setOf(NPPBMChannelElement.LED_660)),
            atTheNextLaunch(), "the next save of each wrote only what is new",
        )
    }

    // @verifies SWR-MG-06
    @Test fun the_fresh_run_says_the_phone_was_cleared_and_to_remove_the_helmets_pairing_until_that_is_read() = runComposeUiTest {
        annsPhone()
        val old = current
        theNewPhoneHasIt()
        showThePhone()

        clearFromSettings()
        waitFor(words[Res.string.migration_clear_done_title])

        assertNotSame(old, current)
        shown(Res.string.migration_clear_bond_notice)
        shown(Res.string.age_gate_declaration)
        onNodeWithText(words[Res.string.common_ok]).performClick()
        waitForIdle()
        notShown(Res.string.migration_clear_done_title)
        notShown(Res.string.migration_clear_bond_notice)
        shown(Res.string.age_gate_declaration)
    }

    /** Nothing of what [run] saves is written, and no key is made for it. */
    private fun keepsNothing(run: AppServices) {
        assertEquals(emptyList(), stored.writtenBy(run))
        run.installStore.putString(EncryptedKeyValueStore.OWNER_ROLE_KEY, "{}")
        assertNull(secrets.load(), "a key for the person's data")
        assertNull(ownersKey.load(), "a key for the warranty owner's")
    }

    // The app goes on beside the overwrite and holds the last person's data in memory. The key is gone by then, so a save would make a new
    // one, which nothing destroys. On Android the file a new key is kept in is overwritten with the others, and the fresh run would go on
    // using it: whatever the phone's next owner saves could then not be read once the app has ended.
    // @verifies SWR-MG-06
    // @verifies SWR-MG-08
    @Test fun nothing_the_run_saves_while_its_files_are_overwritten_is_written_and_no_key_is_made_for_it() = runComposeUiTest {
        val recording = OneRecording()
        annsPhone(files = recording)
        val old = current
        theNewPhoneHasIt()
        showThePhone()

        clearFromSettings()
        waitFor("the recording to be overwritten") { recording.isBeingOverwritten }
        keepsNothing(old)

        recording.ends(well = false)
        waitFor(words[Res.string.migration_clear_failed_title])
        keepsNothing(old)

        press(words[Res.string.migration_restore_try_again])
        confirmTheClear()
        waitFor("the recording to be overwritten") { recording.isBeingOverwritten }
        recording.ends(well = true)
        waitFor(words[Res.string.migration_clear_done_title])
        assertNotSame(old, current)
        assertEquals(nothing, current.held())
    }

    // @verifies SWR-MG-06
    @Test fun no_key_is_made_either_on_a_phone_that_asks_for_its_persons_presence() = runBlocking<Unit> {
        val gate = Gate()
        val app = AppServices(TestHost(raw, secrets, migrationFiles = OneRecording(), gatedKeyStore = gate), parent)
        assertTrue(app.presenceLock!!.unlock("to open your data"))
        app.belongsToAnn()
        assertNotNull(gate.load(), "Ann's data is sealed under the gate's key")

        assertTrue(app.clearActions!!.run("destroyEncryptionKey"))
        app.ownFiles!!.list()
        assertEquals(emptyList(), stored.writtenBy(app))
        assertNull(gate.load())
        assertNull(secrets.load())
    }

    private fun annsPhoneWithAnAnalyticsId(relay: Relay, helmet: BleCentral = UnavailableBleCentral(), files: FileStore? = null) {
        annsPhone(relay, helmet, files = files)
        current.analyticsErasureQueue.enqueue("0b1c2d3e4f5061728394a5b6c7d8e9f0")
    }

    // The wipe is done and the run is still there, because the vendor is asked by it: no page of the last person's may be used meanwhile.
    // @verifies SWR-MG-06
    // @verifies REQ-SW03-19#e
    @Test fun the_old_run_ends_only_once_the_vendor_has_answered_and_until_then_shows_nothing_but_the_clear() = runComposeUiTest {
        val relay = Relay()
        annsPhoneWithAnAnalyticsId(relay)
        val old = current
        theNewPhoneHasIt()
        showThePhone()

        clearFromSettings()
        waitFor("the question to the vendor") { relay.asked.isCompleted }
        assertTrue(old.scope.isActive, "the run that is asking the vendor is not cancelled")
        for (tab in AppTab.entries) {
            tab(words, tab).performClick()
            waitForIdle()
            shown(Res.string.migration_clear_running)
        }

        relay.answer.complete(Unit)
        waitFor(words[Res.string.migration_clear_done_title])
        assertNotSame(old, current)
        assertFalse(old.scope.isActive)
        assertEquals(nothing, atTheNextLaunch())
    }

    // A sign-in being renewed or a backup being made while the phone is cleared ends after the wipe, with the last person's data in hand.
    // @verifies SWR-MG-06
    @Test fun what_the_cleared_run_still_has_in_flight_puts_nothing_back_while_the_vendor_is_asked() = runComposeUiTest {
        val relay = Relay()
        annsPhoneWithAnAnalyticsId(relay)
        val old = current
        theNewPhoneHasIt()
        showThePhone()

        clearFromSettings()
        waitFor("the question to the vendor") { relay.asked.isCompleted }
        old.saveOneMoreOfEach()
        assertEquals(nothing, atTheNextLaunch())

        relay.answer.complete(Unit)
        waitFor(words[Res.string.migration_clear_done_title])
        assertEquals(nothing, current.held())
    }

    // Android builds every screen again when the phone is turned, and what the first screens read is gone from the store by now.
    // @verifies SWR-MG-06
    @Test fun turning_the_phone_while_it_is_cleared_neither_stops_it_nor_opens_another_page() = runComposeUiTest {
        val relay = Relay()
        annsPhoneWithAnAnalyticsId(relay)
        val old = current
        theNewPhoneHasIt()
        showThePhone()

        clearFromSettings()
        waitFor("the question to the vendor") { relay.asked.isCompleted }
        built++
        waitForIdle()
        shown(Res.string.migration_clear_running)
        notShown(Res.string.age_gate_declaration)

        relay.answer.complete(Unit)
        waitFor(words[Res.string.migration_clear_done_title])
        assertNotSame(old, current)
        assertEquals(nothing, current.held())
    }

    /** A helmet in range, which whoever listens to the central is told of. */
    private class HelmetInRange : BleCentral {
        override val adapterState = AdapterState.ON
        private var listening: BleCentralListener? = null
        val connected = mutableListOf<String>()
        fun isFound() = listening!!.onDeviceFound("hub-1")
        override fun setListener(listener: BleCentralListener) { listening = listener }
        override fun startScan(serviceUuid: UUID) {}
        override fun stopScan() {}
        override fun connect(deviceId: String) { connected += deviceId }
        override fun disconnect() {}
        override fun discoverCharacteristics(serviceUuid: UUID, uuids: List<UUID>) {}
        override fun enableNotifications(uuid: UUID) {}
        override fun read(uuid: UUID) {}
        override fun write(uuid: UUID, value: ByteArray) {}
    }

    // The clear forgets the helmet. The run it was made in would take the next one found and keep its ID, its sessions and its name.
    // @verifies SWR-MG-06
    // @verifies SWR-MG-09
    @Test fun the_run_that_was_cleared_takes_no_helmet_and_the_fresh_one_does() = runComposeUiTest {
        val relay = Relay()
        val helmet = HelmetInRange()
        annsPhoneWithAnAnalyticsId(relay, helmet)
        theNewPhoneHasIt()
        showThePhone()

        clearFromSettings()
        waitFor("the question to the vendor") { relay.asked.isCompleted }
        helmet.isFound()
        assertEquals(emptyList(), helmet.connected)

        relay.answer.complete(Unit)
        waitFor(words[Res.string.migration_clear_done_title])
        helmet.isFound()
        assertEquals(listOf("hub-1"), helmet.connected, "the phone's next owner can use a helmet with it")
    }

    // @verifies SWR-MG-06
    // @verifies SWR-MG-08
    @Test fun a_clear_that_was_refused_restarts_nothing_and_can_be_tried_again() = runComposeUiTest {
        annsPhone()
        val old = current
        val annsData = old.held()
        showThePhone()

        // The new phone has not said that it has the backup.
        clearFromSettings()
        waitFor(words[Res.string.migration_clear_failed_title])
        assertSame(old, current)
        assertTrue(old.scope.isActive)
        assertEquals(annsData, old.held(), "nothing was cleared")

        press(words[Res.string.common_back])
        shown(Res.string.settings_clear_button)
        clearFromSettings()
        waitFor(words[Res.string.migration_clear_failed_title])

        theNewPhoneHasIt()
        press(words[Res.string.migration_restore_try_again])
        confirmTheClear()
        waitFor(words[Res.string.migration_clear_done_title])
        assertNotSame(old, current)
        assertEquals(nothing, current.held())
    }

    // That a clear has begun is written down before its first step, so that the next launch can finish it (SWR-MG-08).
    // @verifies SWR-MG-06
    // @verifies SWR-MG-08
    @Test fun a_clear_whose_beginning_cannot_be_written_down_destroys_nothing_and_leaves_a_way_back() = runComposeUiTest {
        annsPhone()
        val annsData = current.held()
        theNewPhoneHasIt()
        showThePhone()

        raw.isFull = true
        clearFromSettings()
        waitFor(words[Res.string.migration_clear_failed_title])
        press(words[Res.string.common_back])
        shown(Res.string.settings_clear_button)
        assertEquals(annsData, current.held())
        assertEquals(annsData, atTheNextLaunch())

        raw.isFull = false
        clearFromSettings()
        waitFor(words[Res.string.migration_clear_done_title])
        assertEquals(nothing, current.held())
    }

    // The key goes first. What the run still holds is then the last there is of the person's data, and its next save would write it back.
    // To finish, the clear needs nothing of the backup, which may be on a drive that is no longer there.
    // @verifies SWR-MG-06
    // @verifies SWR-MG-08
    @Test fun a_clear_that_stopped_part_way_has_no_way_back_and_is_finished_by_trying_again_even_without_the_backup() = runComposeUiTest {
        annsPhone()
        val old = current
        theNewPhoneHasIt()
        showThePhone()

        raw.broken = true
        clearFromSettings()
        waitFor(words[Res.string.migration_clear_failed_title])
        assertSame(old, current)
        notShown(Res.string.common_back)
        old.clearing.leave()
        for (tab in AppTab.entries) {
            tab(words, tab).performClick()
            waitForIdle()
            shown(Res.string.migration_clear_failed_title)
        }

        raw.broken = false
        drive.isOut = true
        press(words[Res.string.migration_restore_try_again])
        waitFor(words[Res.string.migration_clear_confirm])
        notShown(Res.string.common_back)
        confirmTheClear()
        waitFor(words[Res.string.migration_clear_done_title])
        assertNotSame(old, current)
        assertEquals(nothing, current.held())
        assertEquals(nothing, atTheNextLaunch())
    }

    // The first try reads the IDs, and then destroys the key they are sealed under.
    // @verifies REQ-SW03-19#e
    @Test fun the_vendor_is_asked_about_the_last_persons_ids_also_when_the_clear_took_two_tries() = runComposeUiTest {
        val relay = Relay()
        annsPhoneWithAnAnalyticsId(relay)
        theNewPhoneHasIt()
        showThePhone()

        raw.broken = true
        clearFromSettings()
        waitFor(words[Res.string.migration_clear_failed_title])
        assertFalse(relay.asked.isCompleted, "not before the phone is cleared")

        raw.broken = false
        press(words[Res.string.migration_restore_try_again])
        confirmTheClear()
        waitFor("the question to the vendor") { relay.asked.isCompleted }
        relay.answer.complete(Unit)
        waitFor(words[Res.string.migration_clear_done_title])
    }

    // @verifies SWR-MG-06
    @Test fun a_computer_that_was_cleared_says_so_and_offers_only_to_close_the_app() = runComposeUiTest {
        var ended = 0
        val helmet = HelmetInRange()
        val app = AppServices(host(helmet = helmet, endRun = { ended++ }), CoroutineScope(parent.coroutineContext + SupervisorJob()))
        app.belongsToAnnAndIsBackedUp()
        theNewPhoneHasIt()
        show { NeurOneApp(app) }

        clearFromSettings()
        waitFor(words[Res.string.migration_clear_done_title])
        shown(Res.string.migration_clear_bond_notice)
        notShown(Res.string.common_back)
        assertFalse(app.scope.isActive, "what the run had going is stopped")
        helmet.isFound()
        assertEquals(emptyList(), helmet.connected)
        for (tab in AppTab.entries) {
            tab(words, tab).performClick()
            waitForIdle()
            shown(Res.string.migration_clear_done_title)
        }
        built++
        waitForIdle()
        shown(Res.string.migration_clear_done_title)
        app.saveOneMoreOfEach()
        assertEquals(nothing, atTheNextLaunch(), "nor does the run write anything until it is closed")

        assertEquals(0, ended, "the app is not ended until the person closes it")
        press(words[Res.string.settings_erase_device_close])
        assertEquals(1, ended)
    }

    // The person closes the window meanwhile: an app that ended then would leave files behind with their key gone.
    // @verifies SWR-MG-06
    @Test fun a_computers_app_can_be_closed_except_while_its_files_are_overwritten() = runComposeUiTest {
        val recording = OneRecording()
        val relay = Relay()
        val app = AppServices(host(relay, endRun = {}, files = recording), CoroutineScope(parent.coroutineContext + SupervisorJob()))
        app.belongsToAnnAndIsBackedUp()
        app.analyticsErasureQueue.enqueue("0b1c2d3e4f5061728394a5b6c7d8e9f0")
        theNewPhoneHasIt()
        show { NeurOneApp(app) }
        assertFalse(app.isWiping)

        clearFromSettings()
        waitFor("the recording to be overwritten") { recording.isBeingOverwritten }
        assertTrue(app.isWiping)
        recording.ends(well = true)
        waitFor("the question to the vendor") { relay.asked.isCompleted }
        assertFalse(app.isWiping, "everything is gone, and an answer may never come")
        relay.answer.complete(Unit)
        waitFor(words[Res.string.migration_clear_done_title])
        assertFalse(app.isWiping)
    }

    // No host that ships is like this. The person closes the app themselves; until then it is the page that says what was done.
    // @verifies SWR-MG-06
    @Test fun a_host_that_can_neither_start_afresh_nor_end_its_run_goes_no_further_than_saying_it_was_cleared() = runComposeUiTest {
        val app = AppServices(host(), CoroutineScope(parent.coroutineContext + SupervisorJob()))
        app.belongsToAnnAndIsBackedUp()
        theNewPhoneHasIt()
        show { NeurOneApp(app) }

        clearFromSettings()
        waitFor(words[Res.string.migration_clear_done_title])
        shown(Res.string.migration_clear_bond_notice)
        notShown(Res.string.common_back)
        notShown(Res.string.settings_erase_device_close)
        assertFalse(app.scope.isActive)
        tab(words, AppTab.SETTINGS).performClick()
        waitForIdle()
        shown(Res.string.migration_clear_done_title)
        assertEquals(nothing, atTheNextLaunch())
    }

    /** Ann's phone, once she has moved everything straight to a new one beside it: the page it is on leads to the clear. */
    private fun ComposeUiTest.moveDirectly(files: FileStore? = null) {
        val link = LoopbackTransport()
        annsPhone(link = link, files = files)
        showThePhone()

        tab(words, AppTab.SETTINGS).performClick()
        waitForIdle()
        press(words[Res.string.settings_link_send_button])
        press(words[Res.string.migration_backup_continue])
        press(words[Res.string.migration_backup_method_passphrase])
        type(words[Res.string.migration_backup_passphrase_label], MOVE_PASSPHRASE)
        press(words[Res.string.migration_backup_continue])
        waitFor(words[Res.string.migration_link_show_code])
        press(words[Res.string.migration_link_show_code])
        val code = onNodeWithTag(RECOVERY_CODE_TAG).fetchSemanticsNode().config[SemanticsProperties.Text].single().text
        otherPhone.launch {
            LinkReceiveSession(link, InMemoryKeyValueStore()).run(code) {
                (BundleKeyDerivation.passphraseSecret(MOVE_PASSPHRASE) as BundleSecretResult.Ok).secret
            }
        }
        waitFor(words[Res.string.migration_link_sent_title])
    }

    // @verifies SWR-MG-06
    // @verifies SWR-MG-10
    @Test fun a_phone_cleared_at_the_end_of_a_direct_move_starts_afresh_too() = runComposeUiTest {
        moveDirectly()
        val old = current
        press(words[Res.string.migration_link_clear_button])
        confirmTheClear()
        waitFor(words[Res.string.migration_clear_done_title])

        assertNotSame(old, current)
        assertEquals(nothing, current.held())
        shown(Res.string.migration_clear_bond_notice)
    }

    // The run holds the move too, and its page would ask for the clear once more. A window that is closed for good, and a gate that locks,
    // leave the move meanwhile.
    // @verifies SWR-MG-06
    // @verifies SWR-MG-08
    // @verifies SWR-MG-10
    @Test fun at_the_end_of_a_direct_move_too_the_clear_is_the_only_page_and_nothing_is_saved_while_files_are_overwritten() = runComposeUiTest {
        fun theOnlyPageSays(what: StringResource) {
            for (tab in AppTab.entries) {
                tab(words, tab).performClick()
                waitForIdle()
                shown(what)
            }
            built++
            waitForIdle()
            shown(what)
        }

        val recording = OneRecording()
        moveDirectly(recording)
        val old = current
        press(words[Res.string.migration_link_clear_button])
        confirmTheClear()
        waitFor("the recording to be overwritten") { recording.isBeingOverwritten }
        theOnlyPageSays(Res.string.migration_clear_running)
        press(words[Res.string.common_back])
        shown(Res.string.migration_clear_running)
        old.sending.leave()
        theOnlyPageSays(Res.string.migration_clear_running)
        keepsNothing(old)

        recording.ends(well = false)
        waitFor(words[Res.string.migration_clear_failed_title])
        theOnlyPageSays(Res.string.migration_clear_failed_title)
        keepsNothing(old)

        press(words[Res.string.migration_restore_try_again])
        confirmTheClear()
        waitFor("the recording to be overwritten") { recording.isBeingOverwritten }
        recording.ends(well = true)
        waitFor(words[Res.string.migration_clear_done_title])
        assertNotSame(old, current)
        assertEquals(nothing, current.held())
    }

    /** Whether the phone's screen is kept on now, and still is, or is not, once the phone is turned. */
    private fun ComposeUiTest.assertKeptOn(on: Boolean, why: String) {
        waitForIdle()
        assertEquals(on, keptOn, why)
        built++
        waitForIdle()
        assertEquals(on, keptOn, "$why, and the phone is turned")
    }

    // A phone that nobody touches locks itself. The system then suspends the app, and what is left of the files stays with the key gone.
    // @verifies SWR-MG-06
    @Test fun the_phones_screen_is_kept_on_from_the_moment_the_clear_is_confirmed_until_it_has_ended() = runComposeUiTest {
        val recording = OneRecording()
        val relay = Relay()
        annsPhoneWithAnAnalyticsId(relay, files = recording)
        theNewPhoneHasIt()
        showThePhone()
        tab(words, AppTab.SETTINGS).performClick()
        waitForIdle()
        press(words[Res.string.settings_clear_button])
        waitFor(words[Res.string.migration_clear_confirm])
        assertFalse(keptOn, "nothing is under way while the person decides")

        drive.answer = CompletableDeferred()
        confirmTheClear()
        assertKeptOn(true, "the new phone's confirmation is read")
        assertFalse(recording.isBeingOverwritten)
        drive.answer.complete(Unit)
        waitFor("the recording to be overwritten") { recording.isBeingOverwritten }
        assertKeptOn(true, "the recording is overwritten")
        recording.ends(well = true)
        waitFor("the question to the vendor") { relay.asked.isCompleted }
        assertKeptOn(true, "the IDs to ask about are only in memory now")
        relay.answer.complete(Unit)
        waitFor(words[Res.string.migration_clear_done_title])
        assertKeptOn(false, "the phone is cleared")
    }

    // @verifies SWR-MG-06
    // @verifies SWR-MG-10
    @Test fun after_a_direct_move_the_screen_is_kept_on_at_each_try_to_clear_the_phone_and_not_between_them() = runComposeUiTest {
        val recording = OneRecording()
        moveDirectly(recording)
        press(words[Res.string.migration_link_clear_button])
        waitFor(words[Res.string.migration_clear_confirm])
        assertFalse(keptOn, "the move is over and the clear is not confirmed")

        confirmTheClear()
        waitFor("the recording to be overwritten") { recording.isBeingOverwritten }
        assertKeptOn(true, "the first try")
        recording.ends(well = false)
        waitFor(words[Res.string.migration_clear_failed_title])
        assertKeptOn(false, "it failed")

        press(words[Res.string.migration_restore_try_again])
        waitFor(words[Res.string.migration_clear_confirm])
        assertFalse(keptOn)
        confirmTheClear()
        waitFor("the recording to be overwritten") { recording.isBeingOverwritten }
        assertKeptOn(true, "the second try")
        recording.ends(well = true)
        waitFor(words[Res.string.migration_clear_done_title])
        assertKeptOn(false, "the phone is cleared")
    }

    // The person was away for longer than the lock allows. It takes the clear's page away and not the clear, and cannot be opened: its key went
    // first.
    // @verifies SWR-MG-06
    @Test fun the_screen_is_kept_on_also_when_the_presence_lock_closes_over_the_clear() = runComposeUiTest {
        val recording = OneRecording()
        val gate = Gate()
        annsPhone(files = recording, gate = gate)
        theNewPhoneHasIt()
        showThePhone()
        clearFromSettings()
        waitFor("the recording to be overwritten") { recording.isBeingOverwritten }

        gate.personIsThere = false
        current.presenceLock!!.lock()
        waitForIdle()
        notShown(Res.string.migration_clear_running)
        assertKeptOn(true, "the clear goes on behind the lock")
        recording.ends(well = true)
        waitFor(words[Res.string.migration_clear_done_title])
        assertKeptOn(false, "the phone is cleared")
    }
}
