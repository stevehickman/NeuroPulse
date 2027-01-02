package life.neurone.shared

import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.size
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.SemanticsProperties
import androidx.compose.ui.test.ComposeUiTest
import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.SemanticsMatcher
import androidx.compose.ui.test.assertIsDisplayed
import androidx.compose.ui.test.getBoundsInRoot
import androidx.compose.ui.test.hasClickAction
import androidx.compose.ui.test.hasContentDescription
import androidx.compose.ui.test.hasText
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.test.runComposeUiTest
import androidx.compose.ui.unit.Density
import androidx.compose.ui.unit.DpRect
import androidx.compose.ui.unit.DpSize
import androidx.compose.ui.unit.dp
import kotlinx.coroutines.CompletableDeferred
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.awaitCancellation
import kotlinx.coroutines.cancel
import kotlinx.coroutines.launch
import kotlinx.coroutines.runBlocking
import kotlinx.serialization.json.jsonPrimitive
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.UUID
import life.neurone.core.migration.LINK_ROUTE
import life.neurone.core.migration.LinkSendSession
import life.neurone.core.migration.LinkSendState
import life.neurone.core.migration.MemoryObjectStore
import life.neurone.core.migration.MigrationFlow
import life.neurone.core.migration.ObjectStore
import life.neurone.core.migration.ObjectStoreRoute
import life.neurone.core.models.SessionStatus
import life.neurone.core.protocol.GattUuidStrings
import life.neurone.core.protocol.NPPBMChannelElement
import life.neurone.core.protocol.NPValidationText
import life.neurone.core.protocol.PersistedKeys
import life.neurone.shared.migration.BackupKind
import life.neurone.shared.migration.BackupStep
import life.neurone.shared.migration.MigrationBackupModel
import life.neurone.shared.migration.WaveformBackup
import life.neurone.shared.resources.*
import life.neurone.shared.session.UhdrFolder
import life.neurone.shared.ui.AppTab
import life.neurone.shared.ui.NeurOneApp
import life.neurone.shared.ui.OnboardingKeys
import org.jetbrains.compose.resources.StringResource
import org.junit.jupiter.api.Timeout
import java.util.concurrent.TimeUnit
import kotlin.test.AfterTest
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertTrue

/** What the app is shown in, and how large the person has the text. */
private data class Window(val size: DpSize, val text: Float = 1f)

/** A small phone, the same with its text at twice the size, and a window that is wide and low: a phone on its side, or a computer's. */
private val WINDOWS = listOf(Window(DpSize(360.dp, 560.dp)), Window(DpSize(360.dp, 560.dp), text = 2f), Window(DpSize(1000.dp, 330.dp)))

/**
 * The phone that receives a direct move goes on running with what it was sent (`SWR-MG-10`), and says what that was (`SWR-MG-03`), as
 * the restore from a backup does. The whole app, from the button in Settings, with the other phone in the same process.
 *
 * Each test ends after two minutes, as [PerProfileWiringTest]'s do and for its reason.
 */
@OptIn(ExperimentalTestApi::class)
@Timeout(value = 2, unit = TimeUnit.MINUTES)
class DirectMoveReceiveTest {
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Default)

    @AfterTest fun stop() = scope.cancel()

    private val words = Words(
        AppTab.SETTINGS.label, AppTab.HISTORY.label, Res.string.settings_link_receive_button, Res.string.settings_restore_button,
        Res.string.migration_link_code_label, Res.string.migration_link_find_button, Res.string.migration_backup_passphrase_label,
        Res.string.migration_restore_button, Res.string.migration_restore_done_title, Res.string.migration_restore_confirmed,
        Res.string.migration_restore_not_confirmed, Res.string.common_ok, Res.string.age_gate_declaration, Res.string.age_gate_under_minimum,
        Res.string.setup_continue_button, Res.string.age_your_brainwave_data, Res.string.bipa_step4_decline_button,
        Res.string.consent_research_participation, Res.string.consent_skip_button, Res.string.profile_open_required,
        Res.string.panic_button_description, Res.string.panic_stop,
    )

    private var window by mutableStateOf(Window(DpSize(1000.dp, 700.dp)))

    private fun app(host: TestHost) = AppServices(host, CoroutineScope(SupervisorJob() + Dispatchers.Unconfined))

    /** What Ann's phone held when it was backed up, and what a phone Ann moves to is to hold. */
    private val annsData = Held(setOf("Ann"), setOf("Ann's protocol"), setOf("Ann's session"), setOf(NPPBMChannelElement.LED_808))
    private val annsDataAndMore = Held(
        setOf("Ann", "Bo"), setOf("Ann's protocol", "A later protocol"), setOf("Ann's session", "A later session"),
        setOf(NPPBMChannelElement.LED_808, NPPBMChannelElement.LED_660),
    )

    /** Ann's old phone, backed up for a move onto [place]. */
    private fun oldPhone(place: MigrationPlace) = runBlocking {
        val old = app(TestHost(InMemoryKeyValueStore()))
        old.belongsToAnn()
        old.backUpForAMove(place)
        assertEquals(annsData, old.held(), "the old phone holds what the move is to carry")
    }

    /** A new phone past its own setup and onboarding, with nothing on it, showing the whole app. */
    private fun ComposeUiTest.newPhone(host: TestHost): AppServices {
        // What an earlier test read is forgotten, so the words on the screen are the ones the app reads for itself.
        NPValidationText.use(null)
        host.keyValueStore.putBoolean(PersistedKeys.FIRST_SETUP_KEY, true)
        val services = app(host)
        services.keyValueStore.putBoolean(PersistedKeys.AGE_CONFIRMED_KEY, true)
        services.keyValueStore.putBoolean(OnboardingKeys.BIPA_ACCEPTED, true)
        services.keyValueStore.putBoolean(OnboardingKeys.CONSENT_SHOWN, true)
        setContent {
            words.Read()
            CompositionLocalProvider(LocalDensity provides Density(LocalDensity.current.density, window.text)) {
                Box(Modifier.size(window.size)) { NeurOneApp(services) }
            }
        }
        waitForIdle()
        return services
    }

    private fun ComposeUiTest.inSettings(button: StringResource) {
        tab(words, AppTab.SETTINGS).performClick()
        waitForIdle()
        press(words[button])
    }

    /** The old phone serves [held] over [link] and shows its code; the new one is given the code and the passphrase. Returns what serves it. */
    private fun ComposeUiTest.receive(held: ObjectStore, link: LoopbackTransport): Job {
        val sending = LinkSendSession(held, link)
        val oldPhone = scope.launch { sending.run() }
        waitFor("the code") { sending.step.value is LinkSendState.Waiting }
        inSettings(Res.string.settings_link_receive_button)
        type(words[Res.string.migration_link_code_label], (sending.step.value as LinkSendState.Waiting).display)
        press(words[Res.string.migration_link_find_button])
        unlock()
        return oldPhone
    }

    /** The passphrase, once the screen asks for it. */
    private fun ComposeUiTest.unlock() {
        waitFor(words[Res.string.migration_backup_passphrase_label])
        type(words[Res.string.migration_backup_passphrase_label], MOVE_PASSPHRASE)
        press(words[Res.string.migration_restore_button])
    }

    private fun ComposeUiTest.receiveFrom(place: MigrationPlace, link: LoopbackTransport) {
        receive(place.store, link)
        waitFor(words[Res.string.migration_restore_done_title])
    }

    /** What a run started now would read. */
    private fun atTheNextLaunch(store: KeyValueStore) = app(TestHost(store)).held()

    // The stores read their keys at launch and write them whole, so what a move put under them is theirs to lose at the next save.
    // @verifies SWR-MG-10
    @Test fun a_phone_that_received_a_move_shows_what_it_was_sent_and_its_next_saves_keep_it() = runComposeUiTest {
        val place = MigrationPlace("the old phone", MemoryObjectStore(), LINK_ROUTE)
        oldPhone(place)
        val link = LoopbackTransport()
        val store = InMemoryKeyValueStore()
        val new = newPhone(TestHost(store, linkTransport = link))

        receiveFrom(place, link)

        assertEquals(annsData, atTheNextLaunch(store), "the move put Ann's data in the new phone's store")
        assertEquals(annsData, new.held(), "the app that is running shows it, with no restart")
        assertEquals("Ann", new.limitsStore.activeProfile?.name, "and the profile that is open is the one that was moved")

        new.saveOneMoreOfEach()
        assertEquals(annsDataAndMore, new.held())
        assertEquals(annsDataAndMore, atTheNextLaunch(store), "the next save of each kept what was moved")
    }

    /** An old phone's store that takes the object [name], says so in [taken], and never answers for it. */
    private class SilentAfter(private val inner: ObjectStore, private val name: String, private val taken: CompletableDeferred<Unit>) : ObjectStore by inner {
        override suspend fun put(name: String, bytes: ByteArray) {
            inner.put(name, bytes)
            if (name == this.name) { taken.complete(Unit); awaitCancellation() }
        }
    }

    // The old phone has the confirmation and may be cleared, and nobody told this one so: the Wi-Fi dropped, or the app there was closed.
    // @verifies SWR-MG-08
    // @verifies SWR-MG-10
    @Test fun a_move_whose_last_answer_is_lost_is_shown_and_kept_and_says_that_the_old_phone_may_not_have_been_told() = runComposeUiTest {
        val place = MigrationPlace("the old phone", MemoryObjectStore(), LINK_ROUTE)
        oldPhone(place)
        val confirmed = CompletableDeferred<Unit>()
        val confirmation = MigrationFlow.objectNames()["confirmation"]!!.jsonPrimitive.content
        val link = LoopbackTransport()
        val store = InMemoryKeyValueStore()
        val new = newPhone(TestHost(store, linkTransport = link))

        val oldPhone = receive(SilentAfter(place.store, confirmation, confirmed), link)
        waitFor("the confirmation") { confirmed.isCompleted }
        oldPhone.cancel()
        waitFor(words[Res.string.migration_restore_done_title])

        onNodeWithText(words[Res.string.migration_restore_not_confirmed]).assertExists()
        assertEquals(annsData, new.held())
        new.saveOneMoreOfEach()
        assertEquals(annsDataAndMore, atTheNextLaunch(store))
    }

    /** The session that ends on the phone while a move or a restore is still at its last steps, and Ann's data with it. */
    private val endedMeanwhile = "A session that ended meanwhile"
    private val annsDataAndThatSession = annsData.copy(sessions = annsData.sessions + endedMeanwhile)

    // The old phone is told that everything is here, and may be cleared, while this one still waits for its answer. A helmet's session that
    // ends in that time is the next save of the history, and the new phone may hold the only copy.
    // @verifies SWR-MG-10
    @Test fun a_session_that_ends_while_the_new_phone_waits_for_the_last_answer_joins_the_history_that_was_moved() = runComposeUiTest {
        val place = MigrationPlace("the old phone", MemoryObjectStore(), LINK_ROUTE)
        oldPhone(place)
        val confirmed = CompletableDeferred<Unit>()
        val confirmation = MigrationFlow.objectNames()["confirmation"]!!.jsonPrimitive.content
        val link = LoopbackTransport()
        val store = InMemoryKeyValueStore()
        val new = newPhone(TestHost(store, linkTransport = link))

        val oldPhone = receive(SilentAfter(place.store, confirmation, confirmed), link)
        waitFor("the confirmation") { confirmed.isCompleted }
        new.sessionHistoryStore.record(sessionOf(endedMeanwhile).copy(edfSessionId = 1001))
        oldPhone.cancel()
        waitFor(words[Res.string.migration_restore_done_title])

        assertEquals(annsDataAndThatSession, new.held())
        assertEquals(listOf(1001L), new.sessionHistoryStore.records.mapNotNull { it.edfSessionId }, "its recording can still be fetched from the helmet")
        assertEquals(annsDataAndThatSession, atTheNextLaunch(store), "the session was added to what was moved, and replaced none of it")
    }

    /** A folder whose recordings take until [go] to read; [reached] once the restore has come to them. */
    private class SlowRecordings(private val inner: ObjectStore, private val reached: CompletableDeferred<Unit>, private val go: CompletableDeferred<Unit>) : ObjectStore by inner {
        override suspend fun get(name: String): ByteArray? {
            if (name == WaveformBackup.INDEX_NAME) { reached.complete(Unit); go.await() }
            return inner.get(name)
        }
    }

    private class Recordings : UhdrFolder {
        override val store: ObjectStore = MemoryObjectStore()
        override fun protect(name: String) {}
    }

    // A health-data backup brings the recordings after everything else, which takes as long as they are large. It carries no profile, so it
    // goes back on the phone it is of: here one whose history was deleted since.
    // @verifies SWR-MG-10
    @Test fun a_session_that_ends_while_the_recordings_are_still_copied_back_joins_the_history_that_was_restored() = runComposeUiTest {
        val folder = MemoryObjectStore()
        val reached = CompletableDeferred<Unit>()
        val go = CompletableDeferred<Unit>()
        val place = MigrationPlace("a folder", SlowRecordings(folder, reached, go), ObjectStoreRoute("test", atomicClaim = true))
        val store = InMemoryKeyValueStore()
        val onThePhone = Recordings()
        val phone = newPhone(object : TestHost(store, migrationPlace = place) {
            override val uhdrFolder: UhdrFolder = onThePhone
        })
        phone.belongsToAnn()
        runBlocking {
            val recordings = Recordings().also { it.store.put("session_1.edf", ByteArray(64)) }
            val backup = MigrationBackupModel(MigrationPlace("a folder", folder, place.route), phone.installStore, phone.migrationItems, waveforms = WaveformBackup(recordings))
            backup.chooseKind(BackupKind.UHDR)
            backup.continueToMethod()
            backup.usePassphrase()
            backup.submitPassphrase(MOVE_PASSPHRASE)
            assertTrue(backup.step.value is BackupStep.Done, "the backup was not made: ${backup.step.value}")
        }
        phone.sessionHistoryStore.clearHistory()
        assertEquals(annsData.copy(sessions = emptySet()), phone.held())

        inSettings(Res.string.settings_restore_button)
        unlock()
        waitFor("the recordings") { reached.isCompleted }
        phone.sessionHistoryStore.record(sessionOf(endedMeanwhile))
        go.complete(Unit)
        waitFor(words[Res.string.migration_restore_done_title])

        assertEquals(annsDataAndThatSession, phone.held())
        assertEquals(annsDataAndThatSession, atTheNextLaunch(store), "the session was added to what was restored, and replaced none of it")
        assertEquals(listOf("session_1.edf"), runBlocking { onThePhone.store.list("") }, "and the recordings came back")
    }

    // The person who was moved has not been through onboarding on this phone, so the age question is next. What the move did is said
    // before it, because nothing says it afterwards.
    // @verifies SWR-MG-03
    // @verifies SWR-MG-10
    @Test fun what_a_direct_move_restored_is_said_and_stays_until_it_is_read_although_another_person_is_open_now() = runComposeUiTest {
        val place = MigrationPlace("the old phone", MemoryObjectStore(), LINK_ROUTE)
        oldPhone(place)
        val link = LoopbackTransport()
        val new = newPhone(TestHost(InMemoryKeyValueStore(), linkTransport = link))

        receiveFrom(place, link)
        waitForIdle()

        assertEquals("Ann", new.limitsStore.activeProfile?.name)
        onNodeWithText(words[Res.string.migration_restore_done_title]).assertExists()
        onNodeWithText(words[Res.string.migration_restore_confirmed]).assertExists()
        onNodeWithText(words[Res.string.age_gate_declaration]).assertDoesNotExist()

        press(words[Res.string.common_ok])
        onNodeWithText(words[Res.string.migration_restore_done_title]).assertDoesNotExist()
        onNodeWithText(words[Res.string.age_gate_declaration]).assertExists()
    }

    /**
     * Where the panic control is, in each window. Pressed there, it asks its question, and the button at the [foot] of the page, once it
     * is scrolled to, is clear of it.
     */
    private fun ComposeUiTest.panicControl(foot: StringResource? = null): List<DpRect> {
        val before = window
        return WINDOWS.map {
            window = it
            waitForIdle()
            val control = onNode(hasContentDescription(words[Res.string.panic_button_description])).assertIsDisplayed()
            val place = control.getBoundsInRoot()
            if (foot != null) {
                val button = onNode(hasText(words[foot]) and hasClickAction()).performScrollTo().getBoundsInRoot()
                assertTrue(button.bottom <= place.top, "in $it \"${words[foot]}\" ends at ${button.bottom}, and the control starts at ${place.top}")
            }
            control.performClick()
            onNodeWithText(words[Res.string.panic_stop]).performClick()
            waitForIdle()
            place
        }.also {
            window = before
            waitForIdle()
        }
    }

    // The session goes on whoever's profile is open. The person who was moved has their own first pages to go through, and leaving a
    // profile leads to the choice of one.
    // @verifies SWR-SS-09
    @Test fun a_session_that_runs_during_a_move_can_be_halted_from_every_page_that_follows_and_in_the_same_place() = runComposeUiTest {
        val place = MigrationPlace("the old phone", MemoryObjectStore(), LINK_ROUTE)
        oldPhone(place)
        val link = LoopbackTransport()
        val new = newPhone(TestHost(InMemoryKeyValueStore(), InMemorySecretKeyStore(), link))
        new.gattManager.onCharacteristicChanged(UUID.fromString(GattUuidStrings.SESSION_STATUS_ID), byteArrayOf(1, SessionStatus.RUNNING.rawValue.toByte()))
        val inTheApp = panicControl()

        receiveFrom(place, link)
        assertEquals(inTheApp, panicControl(Res.string.common_ok), "over the report of the move")
        press(words[Res.string.common_ok])

        onNodeWithText(words[Res.string.age_gate_declaration]).assertExists()
        // Ticked first: what the person has done on a page stays when the window changes under it.
        onNode(SemanticsMatcher.expectValue(SemanticsProperties.Role, Role.Checkbox)).performScrollTo().performClick()
        assertEquals(inTheApp, panicControl(Res.string.age_gate_under_minimum), "over the age declaration")
        press(words[Res.string.setup_continue_button])

        onNodeWithText(words[Res.string.age_your_brainwave_data]).assertExists()
        assertEquals(inTheApp, panicControl(Res.string.bipa_step4_decline_button), "over the biometric release")
        press(words[Res.string.bipa_step4_decline_button])

        onNodeWithText(words[Res.string.consent_research_participation]).assertExists()
        assertEquals(inTheApp, panicControl(Res.string.consent_skip_button), "over the research consent")

        new.limitsStore.setActiveProfile(null)
        waitForIdle()
        onNodeWithText(words[Res.string.profile_open_required]).assertExists()
        assertEquals(inTheApp, panicControl(), "over the choice of a profile")
    }

    // @verifies SWR-MG-03
    @Test fun what_a_restore_from_a_backup_restored_is_said_and_stays_until_it_is_read_although_another_person_is_open_now() = runComposeUiTest {
        val place = MigrationPlace("a folder", MemoryObjectStore(), ObjectStoreRoute("test", atomicClaim = true))
        oldPhone(place)
        val new = newPhone(TestHost(InMemoryKeyValueStore(), migrationPlace = place))

        inSettings(Res.string.settings_restore_button)
        unlock()
        waitFor("Ann's data") { new.held() == annsData }
        waitForIdle()

        onNodeWithText(words[Res.string.migration_restore_done_title]).assertExists()
        onNodeWithText(words[Res.string.age_gate_declaration]).assertDoesNotExist()
        press(words[Res.string.common_ok])
        onNodeWithText(words[Res.string.age_gate_declaration]).assertExists()
    }
}
