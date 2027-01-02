package life.neurone.shared

import androidx.compose.runtime.getValue
import androidx.compose.runtime.key
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.test.ComposeUiTest
import androidx.compose.ui.input.key.Key
import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performKeyInput
import androidx.compose.ui.test.pressKey
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.launch
import kotlinx.coroutines.runBlocking
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.SecretKeyStore
import life.neurone.core.migration.FileStore
import life.neurone.core.migration.MemoryObjectStore
import life.neurone.core.migration.ObjectStoreRoute
import life.neurone.core.migration.StoredFile
import life.neurone.core.protocol.NPValidationText
import life.neurone.shared.migration.MigrationClearModel
import life.neurone.shared.resources.*
import life.neurone.shared.ui.AppTab
import life.neurone.shared.ui.NeurOneApp
import org.jetbrains.compose.resources.StringResource
import org.junit.jupiter.api.Timeout
import java.util.concurrent.TimeUnit
import kotlin.test.AfterTest
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * A clear after a move, or an erase, that the app was ended in the middle of, and what the next launch makes of it (`SWR-MG-08`). The whole
 * app, started again over what the earlier run left on the device.
 *
 * Each test ends after two minutes, as [PerProfileWiringTest]'s do and for its reason.
 */
@OptIn(ExperimentalTestApi::class)
@Timeout(value = 2, unit = TimeUnit.MINUTES)
class StoppedClearLaunchTest {
    private val words = Words(
        *AppTab.entries.map { it.label }.toTypedArray(), Res.string.migration_clear_running, Res.string.migration_clear_failed_title,
        Res.string.migration_clear_done_title, Res.string.migration_clear_bond_notice, Res.string.migration_restore_try_again,
        Res.string.settings_erase_device_running, Res.string.settings_erase_phone_failed, Res.string.settings_erase_device_failed,
        Res.string.settings_erase_phone_done_title, Res.string.settings_erase_phone_done, Res.string.settings_erase_phone_key_kept,
        Res.string.settings_erase_device_key_kept, Res.string.settings_erase_device_key_still_kept,
        Res.string.settings_erase_device_done, Res.string.settings_erase_device_close,
        Res.string.age_gate_declaration, Res.string.common_back, Res.string.common_ok,
    )

    /** What outlives the app: its store, its two keys and its one file. */
    private val stored = InMemoryKeyValueStore()
    private val secrets = InMemorySecretKeyStore()
    private val ownersKey = InMemorySecretKeyStore()
    private val recording = OneRecording()

    private val place = MigrationPlace("a folder", MemoryObjectStore(), ObjectStoreRoute("test", atomicClaim = true))
    private val nothing = Held(setOf(""), emptySet(), emptySet(), emptySet())

    /** The app as it runs now, and everything it has going. */
    private var app by mutableStateOf<RestartableAppServices?>(null)
    private var process = CoroutineScope(SupervisorJob())
    private val holder get() = app!!
    private val run get() = holder.current.value!!

    /** How often a computer's app was closed from a page that offers it. */
    private var closed = 0

    /** Whether the key stores can be reached: a computer's credential store may be locked at one moment and not at the next. */
    private var keysCanBeReached = true

    /** The host's switch for the phone's screen, as the app left it. */
    private var keptOn = false
    private val keeper = ScreenKeeper { keptOn = it }

    /** Counted up to build every screen again over the same app, as Android does when the phone is turned. */
    private var built by mutableStateOf(0)

    private fun start(computer: Boolean = false, key: SecretKeyStore = secrets, files: FileStore = recording) {
        process = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined)
        val host = object : TestHost(
            stored, migrationPlace = place, migrationFiles = files, screenKeeper = keeper,
            endRunAfterErase = if (computer) ({ closed++ }) else null,
            restartAfterErase = if (computer) null else ({ done -> holder.restart(done) }),
        ) {
            override val secretKeyStore get() = key.takeIf { keysCanBeReached }
            override val ownerKeyStore get() = ownersKey.takeIf { keysCanBeReached }
        }
        app = RestartableAppServices(process, host)
    }

    /** The system ends the app, or the person does. */
    @AfterTest fun end() {
        process.cancel()
        recording.ends(well = false)
    }

    private fun annsApp(computer: Boolean = false) {
        start(computer)
        run.belongsToAnn()
        run.installStore.putString(EncryptedKeyValueStore.OWNER_ROLE_KEY, "{}")
    }

    /** Ann clears her old phone, once the new one has said that it has the backup. */
    private fun clear() = runBlocking {
        run.backUpForAMove(place)
        aNewPhoneRestoresFrom(place)
        val confirmed = MigrationClearModel(place, run.clearStore, run.clearActions, run.ownFiles)
        confirmed.look()
        run.clearing.start(confirmed)
    }

    private fun erase() { run.scope.launch { life.neurone.shared.ui.eraseThenRestart(run.eraseDevice!!, run.platform.restartAfterErase) } }

    /** The app was ended as it overwrote Ann's recording: the key her data was sealed under is gone, and little else. */
    private fun endedInTheMiddleOf(wipe: () -> Unit) {
        annsApp()
        wipe()
        assertTrue(recording.isBeingOverwritten)
        assertNull(secrets.load())
        end()
    }

    private fun ComposeUiTest.showTheApp() {
        // What an earlier test read is forgotten, so the words on the screen are the ones the app reads for itself.
        NPValidationText.use(null)
        setContent {
            words.Read()
            app?.let { key(it, built) { NeurOneApp(it) } }
        }
        waitForIdle()
    }

    private fun ComposeUiTest.shown(string: StringResource) = onNodeWithText(words[string]).assertExists()
    private fun ComposeUiTest.notShown(string: StringResource) = onNodeWithText(words[string]).assertDoesNotExist()

    private fun ComposeUiTest.readTheNotice() {
        onNodeWithText(words[Res.string.common_ok]).performClick()
        waitForIdle()
    }

    private fun ComposeUiTest.nothingLeadsAway() {
        notShown(Res.string.common_back)
        for (tab in AppTab.entries) tab(words, tab).assertDoesNotExist()
    }

    // The run that was ended could still save something once the key was gone, and made a key for it.
    // @verifies SWR-MG-06
    // @verifies SWR-MG-08
    // @verifies SWR-MG-09
    @Test fun a_launch_finishes_a_clear_the_app_was_ended_in_before_there_is_a_run_and_leaves_the_warranty_owners_data() = runComposeUiTest {
        endedInTheMiddleOf(::clear)
        secrets.store(ByteArray(32) { 3 })
        stored.putString("np.session.history", "saved as the app was ended")
        val owners = assertNotNull(ownersKey.load())

        start()
        showTheApp()
        assertNull(holder.current.value, "nothing else reads the store yet")
        assertTrue(recording.isBeingOverwritten)
        assertNull(secrets.load(), "the key goes before the files again")
        shown(Res.string.migration_clear_running)
        nothingLeadsAway()

        recording.ends(well = true)
        waitFor(words[Res.string.migration_clear_done_title])
        shown(Res.string.migration_clear_bond_notice)
        shown(Res.string.age_gate_declaration)
        assertEquals(nothing, run.held())
        assertNull(stored.getString("np.session.history"))
        assertContentEquals(owners, ownersKey.load())
        assertEquals("{}", run.installStore.getString(EncryptedKeyValueStore.OWNER_ROLE_KEY))
    }

    // @verifies SWR-MG-08
    // @verifies SWR-MG-17#a,d
    @Test fun a_launch_finishes_an_erase_as_an_erase_and_takes_the_warranty_owners_data_too() = runComposeUiTest {
        endedInTheMiddleOf(::erase)
        val owners = byteArrayOf(5) + ByteArray(31)
        ownersKey.store(owners)

        start()
        showTheApp()
        assertNull(holder.current.value)
        shown(Res.string.settings_erase_device_running)
        nothingLeadsAway()

        recording.ends(well = true)
        waitFor(words[Res.string.settings_erase_phone_done_title])
        shown(Res.string.settings_erase_phone_done)
        assertEquals(nothing, run.held())
        assertNull(stored.getString(EncryptedKeyValueStore.OWNER_ROLE_KEY))
        assertFalse(owners.contentEquals(ownersKey.load() ?: byteArrayOf()))
    }

    // @verifies SWR-MG-08
    @Test fun a_launch_that_cannot_finish_it_either_lets_nobody_into_the_app_and_offers_another_try() = runComposeUiTest {
        endedInTheMiddleOf(::clear)
        start()
        showTheApp()
        recording.ends(well = false)
        waitFor(words[Res.string.migration_clear_failed_title])
        assertNull(holder.current.value)
        nothingLeadsAway()

        press(words[Res.string.migration_restore_try_again])
        assertTrue(recording.isBeingOverwritten)
        shown(Res.string.migration_clear_running)
        recording.ends(well = true)
        waitFor(words[Res.string.migration_clear_done_title])
        assertEquals(nothing, run.held())
    }

    // @verifies SWR-MG-08
    // @verifies SWR-MG-17#b,c
    @Test fun a_computer_that_finishes_an_erase_at_its_launch_goes_on_with_the_app_and_says_what_was_done_in_its_own_words() = runComposeUiTest {
        endedInTheMiddleOf(::erase)
        val stuck = object : SecretKeyStore by secrets { override fun destroy() = error("the credential store is locked") }

        start(computer = true, key = stuck)
        showTheApp()
        assertTrue(holder.isWiping, "the app is not closed now")
        recording.ends(well = false)
        waitFor(words[Res.string.settings_erase_device_failed])
        assertFalse(holder.isWiping, "the page says to close the app if it keeps failing")

        press(words[Res.string.migration_restore_try_again])
        assertTrue(holder.isWiping)
        recording.ends(well = true)
        waitFor(words[Res.string.settings_erase_phone_done_title])
        assertFalse(holder.isWiping)
        shown(Res.string.settings_erase_device_key_still_kept)
        notShown(Res.string.settings_erase_device_key_kept) // It says how to delete the key, and the run that is there by now may use it.
        notShown(Res.string.settings_erase_phone_done)
        notShown(Res.string.settings_erase_device_done)
        shown(Res.string.age_gate_declaration)
    }

    /** A computer whose app was ended as an erase of Ann's data began, before its first step. */
    private fun endedAsAnEraseBegan() {
        annsApp(computer = true)
        stored.putString(EncryptedKeyValueStore.clearProgressKey(), "erase")
        end()
    }

    // The key still opens what an overwrite can miss.
    // @verifies SWR-MG-17#b
    @Test fun a_key_that_an_erase_had_to_leave_goes_at_the_next_launch_that_can_remove_it() = runComposeUiTest {
        showTheApp()
        for (read in listOf(true, false)) {
            recording.isThereAgain()
            endedAsAnEraseBegan()
            val anns = assertNotNull(secrets.load())

            keysCanBeReached = false
            start(computer = true)
            recording.ends(well = true)
            waitFor(words[Res.string.settings_erase_phone_done_title])
            shown(Res.string.settings_erase_device_key_still_kept)
            assertContentEquals(anns, secrets.load())
            if (read) readTheNotice()
            end()

            keysCanBeReached = true
            start(computer = true)
            waitForIdle()
            assertFalse(anns.contentEquals(secrets.load() ?: byteArrayOf()), "it is not the next person's key")
            if (read) notShown(Res.string.settings_erase_phone_done_title) else shown(Res.string.settings_erase_phone_done_title)
            notShown(Res.string.settings_erase_device_key_still_kept)
            end()
        }
    }

    // The erase of the run before destroyed them, and this launch cannot reach the credential store to see that.
    // @verifies SWR-MG-17#b
    @Test fun a_launch_that_cannot_reach_the_key_store_does_not_say_that_a_key_was_kept_which_the_erase_had_destroyed() = runComposeUiTest {
        endedInTheMiddleOf(::erase)
        keysCanBeReached = false
        start(computer = true)
        showTheApp()
        recording.ends(well = true)
        waitFor(words[Res.string.settings_erase_phone_done_title])
        notShown(Res.string.settings_erase_device_key_still_kept)
    }

    // The data it opened is gone by then, so only the record tells of it.
    // @verifies SWR-MG-17#b
    @Test fun a_launch_that_cannot_reach_the_key_store_says_that_a_key_was_kept_which_the_erase_had_to_leave() = runComposeUiTest {
        stored.putString(EncryptedKeyValueStore.clearProgressKey(), "erase,key,overwriteAndDeleteFiles,clearAppHeldState")
        keysCanBeReached = false
        start(computer = true)
        showTheApp()
        recording.ends(well = true)
        waitFor(words[Res.string.settings_erase_phone_done_title])
        shown(Res.string.settings_erase_device_key_still_kept)
    }

    // The last chance before the next person's data can be sealed under it.
    // @verifies SWR-MG-17#b,d
    @Test fun a_phone_tries_again_for_a_key_that_an_erase_had_to_leave_before_it_starts_afresh() = runComposeUiTest {
        var refusals = 1
        val reluctant = object : SecretKeyStore by secrets {
            override fun destroy() {
                check(refusals-- <= 0) { "the key store is busy" }
                secrets.destroy()
            }
        }
        start(key = reluctant)
        run.belongsToAnn()
        val anns = assertNotNull(secrets.load())
        erase()
        recording.ends(well = true)
        showTheApp()
        shown(Res.string.settings_erase_phone_done_title)
        notShown(Res.string.settings_erase_phone_key_kept)
        assertFalse(anns.contentEquals(secrets.load() ?: byteArrayOf()))
    }

    // @verifies SWR-MG-17#b
    @Test fun a_key_that_an_erase_had_to_leave_stays_once_what_the_next_person_saved_is_sealed_under_it() {
        val stuck = object : SecretKeyStore by secrets { override fun destroy() = error("the key store is locked") }
        start(key = stuck)
        run.belongsToAnn()
        erase()
        recording.ends(well = true)
        run.saveOneMoreOfEach()
        val saved = run.held()
        end()

        start()
        assertEquals(saved, run.held())
        end()
        start()
        assertEquals(saved, run.held())
    }

    // It comes up by itself, and says it only once.
    // @verifies SWR-MG-17#d
    @Test fun only_its_button_dismisses_what_an_erase_has_to_say() = runComposeUiTest {
        annsApp()
        erase()
        recording.ends(well = true)
        showTheApp()
        onNodeWithText(words[Res.string.settings_erase_phone_done_title]).performKeyInput { pressKey(Key.Escape) }
        waitForIdle()
        shown(Res.string.settings_erase_phone_done_title)
        readTheNotice()
        notShown(Res.string.settings_erase_phone_done_title)
    }

    // @verifies SWR-MG-06
    // @verifies SWR-MG-08
    @Test fun a_clear_is_not_finished_without_the_key_store_to_destroy_the_key_in_and_another_try_asks_for_it_again() = runComposeUiTest {
        endedInTheMiddleOf(::clear)

        keysCanBeReached = false
        start()
        showTheApp()
        shown(Res.string.migration_clear_failed_title)
        assertNull(holder.current.value)
        assertFalse(recording.isBeingOverwritten, "the key goes first")

        keysCanBeReached = true
        press(words[Res.string.migration_restore_try_again])
        recording.ends(well = true)
        waitFor(words[Res.string.migration_clear_done_title])
    }

    /** The app is opened again over what [wipe] left. Its page is there before a run of the app is, and so is the switch it needs. */
    private fun theScreenIsKeptOnWhileALaunchFinishes(wipe: () -> Unit, failed: StringResource, done: StringResource) = runComposeUiTest {
        fun assertKeptOn(on: Boolean, why: String) {
            waitForIdle()
            assertEquals(on, keptOn, why)
            built++
            waitForIdle()
            assertEquals(on, keptOn, "$why, and the phone is turned")
        }

        endedInTheMiddleOf(wipe)
        start()
        showTheApp()
        assertNull(holder.current.value)
        assertKeptOn(true, "the launch overwrites the recording")
        recording.ends(well = false)
        waitFor(words[failed])
        assertKeptOn(false, "it failed")

        press(words[Res.string.migration_restore_try_again])
        assertTrue(recording.isBeingOverwritten)
        assertKeptOn(true, "the second try")
        recording.ends(well = true)
        waitFor(words[done])
        assertKeptOn(false, "the app has started")
    }

    // @verifies SWR-MG-06
    // @verifies SWR-MG-08
    @Test fun the_phones_screen_is_kept_on_while_a_launch_finishes_a_clear_and_at_no_other_time() =
        theScreenIsKeptOnWhileALaunchFinishes(::clear, Res.string.migration_clear_failed_title, Res.string.migration_clear_done_title)

    // @verifies SWR-MG-08
    // @verifies SWR-MG-17#f
    @Test fun the_phones_screen_is_kept_on_while_a_launch_finishes_an_erase_and_at_no_other_time() =
        theScreenIsKeptOnWhileALaunchFinishes(::erase, Res.string.settings_erase_phone_failed, Res.string.settings_erase_phone_done_title)

    // With no window, for as long as the system gives it.
    // @verifies SWR-MG-08
    @Test fun a_launch_that_the_system_makes_for_the_backup_uses_its_time_to_finish_the_clear() {
        endedInTheMiddleOf(::clear)
        start()
        val wakeUp = process.launch { holder.runBackgroundBackup() }
        assertTrue(wakeUp.isActive, "the system is not told yet that it can stop the app")
        recording.ends(well = false)
        assertTrue(wakeUp.isCompleted)
        assertNull(holder.current.value, "so nothing is backed up")

        end()
        start()
        val next = process.launch { holder.runBackgroundBackup() }
        recording.ends(well = true)
        runBlocking { next.join() }
        assertEquals(nothing, run.held())
    }

    // It wrote the steps it had done and no more, and its app could go on being used.
    // @verifies SWR-MG-08
    @Test fun a_clear_an_earlier_version_of_the_app_left_is_finished_as_well() = runComposeUiTest {
        annsApp()
        stored.putString(EncryptedKeyValueStore.clearProgressKey(), "destroyEncryptionKey")
        end()

        start()
        showTheApp()
        assertNull(holder.current.value)
        recording.ends(well = true)
        waitFor(words[Res.string.migration_clear_done_title])
        assertEquals(nothing, run.held())
    }

    // The helmet is still in the phone's Bluetooth list, and the page that said so went with the app.
    // @verifies SWR-MG-06
    @Test fun what_a_clear_has_to_say_is_said_at_every_launch_until_it_has_been_read() = runComposeUiTest {
        annsApp()
        clear()
        recording.ends(well = true)
        showTheApp()
        repeat(2) {
            shown(Res.string.migration_clear_done_title)
            shown(Res.string.migration_clear_bond_notice)
            end()
            start()
            waitForIdle()
        }
        shown(Res.string.migration_clear_bond_notice)
        readTheNotice()
        notShown(Res.string.migration_clear_done_title)

        end()
        start()
        waitForIdle()
        notShown(Res.string.migration_clear_done_title)
        shown(Res.string.age_gate_declaration)
    }

    // @verifies SWR-MG-17#d
    @Test fun what_an_erase_has_to_say_is_said_at_every_launch_until_it_has_been_read() = runComposeUiTest {
        val stuck = object : SecretKeyStore by secrets { override fun destroy() = error("the key store is locked") }
        start(key = stuck)
        run.belongsToAnn()
        erase()
        recording.ends(well = true)
        end()

        start(key = stuck)
        showTheApp()
        shown(Res.string.settings_erase_phone_done_title)
        shown(Res.string.settings_erase_phone_key_kept)
        readTheNotice()

        end()
        start(key = stuck)
        waitForIdle()
        notShown(Res.string.settings_erase_phone_done_title)
    }

    // @verifies SWR-MG-06
    // @verifies SWR-MG-17#c
    @Test fun a_computer_says_it_again_at_the_next_launch_unless_the_app_was_closed_from_the_page_that_said_it() = runComposeUiTest {
        showTheApp()
        for ((wipe, title) in listOf(::clear to Res.string.migration_clear_done_title, ::erase to Res.string.settings_erase_phone_done_title)) {
            recording.isThereAgain()
            annsApp(computer = true)
            wipe()
            recording.ends(well = true)
            end()
            start(computer = true)
            waitForIdle()
            shown(title)
            readTheNotice()

            recording.isThereAgain()
            run.belongsToAnn()
            wipe()
            recording.ends(well = true)
            waitForIdle()
            press(words[Res.string.settings_erase_device_close])
            end()
            start(computer = true)
            waitForIdle()
            notShown(title)
            end()
        }
        assertEquals(2, closed)
    }

    // @verifies SWR-MG-06
    @Test fun a_marker_an_earlier_version_of_the_app_left_says_nothing() = runComposeUiTest {
        stored.putString(EncryptedKeyValueStore.clearedMarkerKey(), "true")
        start()
        showTheApp()
        notShown(Res.string.migration_clear_done_title)
        notShown(Res.string.settings_erase_phone_done_title)
        shown(Res.string.age_gate_declaration)
    }

    /**
     * How Android keeps a key: in a file of preferences, which the app reads once. From then on it answers from memory, whatever becomes of the
     * file, and it writes the file only when something is changed.
     */
    private class Preferences(private val file: KeyFile) : SecretKeyStore {
        private var inMemory = file.content
        override fun load() = inMemory?.copyOf()
        override fun store(key: ByteArray) { inMemory = key.copyOf(); file.content = key.copyOf() }
        override fun destroy() { inMemory = null; file.content = null }
    }

    /** The file such a key is in, which is one of the app's own. */
    private class KeyFile : FileStore {
        var content: ByteArray? = null
        override suspend fun list() = listOfNotNull(content?.let { StoredFile("shared_prefs/np-data-key.xml", it.size.toLong()) })
        override suspend fun write(path: String, offset: Long, bytes: ByteArray) {}
        override suspend fun sync(path: String) {}
        override suspend fun delete(path: String) { content = null }
    }

    // A key that was made after the clear had begun went with the other files, while the app went on sealing under what it had of it in memory.
    // Nothing it saved could be opened once it had been ended.
    // @verifies SWR-MG-08
    @Test fun what_the_phones_next_owner_saves_after_a_finished_clear_can_be_read_at_the_next_launch_on_android_too() {
        val file = KeyFile()
        fun start() = start(key = Preferences(file), files = file)
        start()
        run.belongsToAnn()
        stored.putString(EncryptedKeyValueStore.clearProgressKey(), "destroyEncryptionKey")
        end()

        start()
        assertEquals(nothing, run.held())
        run.saveOneMoreOfEach()
        val saved = run.held()
        end()

        start()
        assertEquals(saved, run.held())
    }
}
