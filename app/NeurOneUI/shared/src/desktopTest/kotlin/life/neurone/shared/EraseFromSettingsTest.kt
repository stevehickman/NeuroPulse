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
import androidx.compose.ui.test.hasContentDescription
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.runBlocking
import life.neurone.core.analytics.AnalyticsConfig
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.UUID
import life.neurone.core.models.SessionStatus
import life.neurone.core.protocol.GattUuidStrings
import life.neurone.core.protocol.NPValidationText
import life.neurone.shared.ble.BleCentral
import life.neurone.shared.ble.UnavailableBleCentral
import life.neurone.shared.resources.*
import life.neurone.shared.ui.AppTab
import life.neurone.shared.ui.NeurOneApp
import org.jetbrains.compose.resources.StringResource
import org.junit.jupiter.api.Timeout
import java.util.concurrent.TimeUnit
import kotlin.test.AfterTest
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotSame
import kotlin.test.assertSame
import kotlin.test.assertTrue

/**
 * The whole app while the data on this device is erased (`SWR-MG-17`), from the button in Settings. The app goes on while its files are
 * overwritten, which takes a while on a phone with many recordings: nothing the person does meanwhile may stop it, or use or put back what is
 * being erased.
 *
 * Each test ends after two minutes, as [PerProfileWiringTest]'s do and for its reason.
 */
@OptIn(ExperimentalTestApi::class)
@Timeout(value = 2, unit = TimeUnit.MINUTES)
class EraseFromSettingsTest {
    private val parent = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined)

    @AfterTest fun stop() = parent.cancel()

    private val words = Words(
        *AppTab.entries.map { it.label }.toTypedArray(), Res.string.settings_erase_phone_button, Res.string.settings_erase_device_button,
        Res.string.settings_erase_device_running, Res.string.settings_erase_phone_failed, Res.string.settings_erase_phone_done_title,
        Res.string.settings_erase_device_failed, Res.string.settings_erase_device_done, Res.string.settings_erase_device_close, Res.string.age_gate_declaration,
        Res.string.panic_button_description, Res.string.panic_dialog_title_waiting,
    )

    /** What the helmet is told. */
    private class Helmet : BleCentral by UnavailableBleCentral() {
        val told = mutableListOf<Pair<UUID, List<Byte>>>()
        override fun write(uuid: UUID, value: ByteArray) { told += uuid to value.toList() }
    }

    private val stored = WatchedStore()
    private val recording = OneRecording()
    private val helmet = Helmet()

    /** The host's switch for the phone's screen, as the app left it. */
    private var keptOn = false
    private val keeper = ScreenKeeper { keptOn = it }

    private fun host(endRun: (() -> Unit)? = null, relay: Relay? = null, gate: Gate? = null) = TestHost(
        stored, InMemorySecretKeyStore(), bleCentral = helmet,
        httpTransport = relay, analyticsConfig = relay?.let { AnalyticsConfig("analytics.example.org", null) }, screenKeeper = keeper,
        endRunAfterErase = endRun, restartAfterErase = { done -> holder.restart(done) }, migrationFiles = recording, gatedKeyStore = gate,
    )

    private lateinit var holder: RestartableAppServices
    private val current get() = holder.current.value!!

    /** Counted up to build every screen again over the same services, as Android does when the phone is turned. */
    private var built by mutableStateOf(0)

    private fun ComposeUiTest.showAnnsApp(host: TestHost) {
        // What an earlier test read is forgotten, so the words on the screen are the ones the app reads for itself.
        NPValidationText.use(null)
        holder = RestartableAppServices(parent, host)
        runBlocking { current.presenceLock?.unlock("to open your data") }
        current.belongsToAnn()
        setContent {
            words.Read()
            key(built) { NeurOneApp(holder) }
        }
        waitForIdle()
    }

    private fun ComposeUiTest.shown(string: StringResource) = onNodeWithText(words[string]).assertExists()

    private fun ComposeUiTest.askForTheErase(button: StringResource) {
        tab(words, AppTab.SETTINGS).performClick()
        waitForIdle()
        onNode(SemanticsMatcher.expectValue(SemanticsProperties.Role, Role.Checkbox)).performScrollTo().performClick()
        waitForIdle()
        press(words[button])
    }

    private fun ComposeUiTest.eraseFromSettings(button: StringResource) {
        askForTheErase(button)
        waitFor("the recording to be overwritten") { recording.isBeingOverwritten }
    }

    private fun ComposeUiTest.noTabLeadsAwayFrom(page: StringResource) {
        for (tab in AppTab.entries) {
            tab(words, tab).performClick()
            waitForIdle()
            shown(page)
        }
    }

    // Android builds every screen again when the phone is turned.
    // @verifies SWR-MG-17#d,e
    @Test fun an_erase_goes_on_when_the_phone_is_turned_and_is_the_only_page_until_the_phone_starts_afresh() = runComposeUiTest {
        showAnnsApp(host())
        val old = current

        eraseFromSettings(Res.string.settings_erase_phone_button)
        noTabLeadsAwayFrom(Res.string.settings_erase_device_running)
        built++
        waitForIdle()
        shown(Res.string.settings_erase_device_running)
        assertSame(old, current)

        recording.ends(well = true)
        waitFor(words[Res.string.settings_erase_phone_done_title])
        assertNotSame(old, current)
        assertEquals(Held(setOf(""), emptySet(), emptySet(), emptySet()), current.held(), "the app that is running holds nobody's data")
        shown(Res.string.age_gate_declaration)
    }

    // @verifies SWR-SS-09
    // @verifies SWR-MG-17#e
    @Test fun a_session_that_runs_can_be_halted_while_a_file_is_overwritten() = runComposeUiTest {
        showAnnsApp(host())
        current.gattManager.onCharacteristicChanged(UUID.fromString(GattUuidStrings.SESSION_STATUS_ID), byteArrayOf(1, SessionStatus.RUNNING.rawValue.toByte()))
        waitForIdle()

        eraseFromSettings(Res.string.settings_erase_phone_button)
        assertEquals(emptyList(), helmet.told)
        onNode(hasContentDescription(words[Res.string.panic_button_description])).performClick()
        waitForIdle()
        shown(Res.string.panic_dialog_title_waiting)
        assertEquals(1, helmet.told.size, "the helmet is told at once")
    }

    // The key goes first, so what the run still holds is the last there is of the person's data, and a save would write it back.
    // @verifies SWR-MG-08
    // @verifies SWR-MG-17#e
    @Test fun an_erase_that_failed_has_no_way_back_writes_nothing_and_is_tried_again_without_saying_twice_that_it_is_understood() = runComposeUiTest {
        showAnnsApp(host())
        val old = current

        eraseFromSettings(Res.string.settings_erase_phone_button)
        assertEquals(emptyList(), stored.writtenBy(old))
        recording.ends(well = false)
        waitFor(words[Res.string.settings_erase_phone_failed])
        noTabLeadsAwayFrom(Res.string.settings_erase_phone_failed)
        assertEquals(emptyList(), stored.writtenBy(old))
        assertSame(old, current, "a failed erase restarts nothing")

        press(words[Res.string.settings_erase_phone_button])
        waitFor("the recording to be overwritten") { recording.isBeingOverwritten }
        recording.ends(well = true)
        waitFor(words[Res.string.settings_erase_phone_done_title])
        assertNotSame(old, current)
    }

    // The person closes the window meanwhile: an app that ended then would leave files behind with their key gone.
    // @verifies SWR-MG-17#e
    @Test fun a_computers_app_can_be_closed_except_while_its_files_are_erased() = runComposeUiTest {
        val relay = Relay()
        showAnnsApp(host(endRun = {}, relay = relay))
        current.analyticsErasureQueue.enqueue("0b1c2d3e4f5061728394a5b6c7d8e9f0")
        assertFalse(current.isWiping)

        askForTheErase(Res.string.settings_erase_device_button)
        waitFor("the question to the vendor") { relay.asked.isCompleted }
        assertFalse(current.isWiping, "nothing is deleted yet, and an answer may never come")
        relay.answer.complete(Unit)
        waitFor("the recording to be overwritten") { recording.isBeingOverwritten }
        assertTrue(current.isWiping)
        recording.ends(well = false)
        waitFor(words[Res.string.settings_erase_device_failed])
        assertFalse(current.isWiping, "the page says to close the app if it keeps failing")

        press(words[Res.string.settings_erase_device_button])
        waitFor("the recording to be overwritten") { recording.isBeingOverwritten }
        assertTrue(current.isWiping)
        recording.ends(well = true)
        waitFor(words[Res.string.settings_erase_device_done])
        assertFalse(current.isWiping)
    }

    // The run still holds the old state in memory.
    // @verifies SWR-MG-17#c,e
    @Test fun a_computer_that_was_erased_offers_only_to_close_the_app_and_writes_nothing_until_then() = runComposeUiTest {
        var ended = 0
        showAnnsApp(host(endRun = { ended++ }))

        eraseFromSettings(Res.string.settings_erase_device_button)
        recording.ends(well = true)
        waitFor(words[Res.string.settings_erase_device_done])
        noTabLeadsAwayFrom(Res.string.settings_erase_device_done)
        assertEquals(emptyList(), stored.writtenBy(current))
        assertEquals(0, ended)
        press(words[Res.string.settings_erase_device_close])
        assertEquals(1, ended)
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
    // @verifies SWR-MG-17#f
    @Test fun the_phones_screen_is_kept_on_from_the_moment_the_erase_is_asked_for_until_it_has_ended() = runComposeUiTest {
        val relay = Relay()
        showAnnsApp(host(relay = relay))
        current.analyticsErasureQueue.enqueue("0b1c2d3e4f5061728394a5b6c7d8e9f0")
        tab(words, AppTab.SETTINGS).performClick()
        waitForIdle()
        assertFalse(keptOn, "nothing is asked for yet")

        askForTheErase(Res.string.settings_erase_phone_button)
        waitFor("the question to the vendor") { relay.asked.isCompleted }
        assertKeptOn(true, "the files are overwritten next")
        relay.answer.complete(Unit)
        waitFor("the recording to be overwritten") { recording.isBeingOverwritten }
        assertKeptOn(true, "the recording is overwritten")
        recording.ends(well = true)
        waitFor(words[Res.string.settings_erase_phone_done_title])
        assertKeptOn(false, "the phone is erased")
    }

    // @verifies SWR-MG-17#f
    @Test fun the_screen_is_kept_on_at_each_try_to_erase_the_phone_and_not_between_them() = runComposeUiTest {
        showAnnsApp(host())
        eraseFromSettings(Res.string.settings_erase_phone_button)
        assertKeptOn(true, "the first try")
        recording.ends(well = false)
        waitFor(words[Res.string.settings_erase_phone_failed])
        assertKeptOn(false, "it failed")

        press(words[Res.string.settings_erase_phone_button])
        waitFor("the recording to be overwritten") { recording.isBeingOverwritten }
        assertKeptOn(true, "the second try")
        recording.ends(well = true)
        waitFor(words[Res.string.settings_erase_phone_done_title])
        assertKeptOn(false, "the phone is erased")
    }

    // The person was away for longer than the lock allows. It takes the erase's page away and not the erase, and cannot be opened: its key went
    // first.
    // @verifies SWR-MG-17#f
    @Test fun the_screen_is_kept_on_also_when_the_presence_lock_closes_over_the_erase() = runComposeUiTest {
        val gate = Gate()
        showAnnsApp(host(gate = gate))
        eraseFromSettings(Res.string.settings_erase_phone_button)

        gate.personIsThere = false
        current.presenceLock!!.lock()
        waitForIdle()
        onNodeWithText(words[Res.string.settings_erase_device_running]).assertDoesNotExist()
        assertKeptOn(true, "the erase goes on behind the lock")
        recording.ends(well = true)
        waitFor(words[Res.string.settings_erase_phone_done_title])
        assertKeptOn(false, "the phone is erased")
    }
}
