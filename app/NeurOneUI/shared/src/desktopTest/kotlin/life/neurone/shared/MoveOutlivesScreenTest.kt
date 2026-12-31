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
import androidx.compose.ui.test.onAllNodesWithTag
import androidx.compose.ui.test.onNodeWithTag
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.CompletableDeferred
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Deferred
import kotlinx.coroutines.ExperimentalCoroutinesApi
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.async
import kotlinx.coroutines.awaitCancellation
import kotlinx.coroutines.cancel
import kotlinx.coroutines.launch
import kotlinx.coroutines.runBlocking
import kotlinx.coroutines.test.TestCoroutineScheduler
import kotlinx.coroutines.test.UnconfinedTestDispatcher
import kotlinx.datetime.LocalDate
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.jsonPrimitive
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.UUID
import life.neurone.core.data.BundleKeyDerivation
import life.neurone.core.data.BundleSecretResult
import life.neurone.core.migration.LINK_ROUTE
import life.neurone.core.migration.Link
import life.neurone.core.migration.LinkReceiveSession
import life.neurone.core.migration.LinkSendSession
import life.neurone.core.migration.LinkSendState
import life.neurone.core.migration.LinkTransport
import life.neurone.core.migration.MemoryObjectStore
import life.neurone.core.migration.MigrationFlow
import life.neurone.core.migration.ObjectStore
import life.neurone.core.migration.ObjectStoreRoute
import life.neurone.core.protocol.GattUuidStrings
import life.neurone.core.protocol.NPPBMChannelElement
import life.neurone.core.protocol.NPValidationText
import life.neurone.core.protocol.PersistedKeys
import life.neurone.core.session.HistoryRetention
import life.neurone.shared.migration.MigrationRestoreModel
import life.neurone.shared.migration.RestoreStep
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
import kotlin.test.assertFalse
import kotlin.test.assertIs
import kotlin.test.assertNotEquals
import kotlin.test.assertTrue
import kotlin.time.Duration
import kotlin.time.Duration.Companion.hours
import kotlin.time.Duration.Companion.minutes

/**
 * A direct move between two phones, and the clear that follows it, go on whatever becomes of the screen they are shown on, and a move whose
 * other phone has gone silent ends with a message and a way on (`SWR-MG-10`).
 *
 * The whole app on one phone, from the button in Settings, with the other phone in the same process. Both run on [clock], so a time limit
 * passes when a test says so and everything else happens at once, on the test's own thread.
 */
@OptIn(ExperimentalCoroutinesApi::class, ExperimentalTestApi::class)
@Timeout(value = 2, unit = TimeUnit.MINUTES)
class MoveOutlivesScreenTest {
    private val clock = TestCoroutineScheduler()
    private val scopes = mutableListOf<CoroutineScope>()
    private fun run() = CoroutineScope(SupervisorJob() + UnconfinedTestDispatcher(clock)).also { scopes += it }

    /** What the phone beside this one does. */
    private val otherPhone = run()

    @AfterTest fun stop() = scopes.forEach { it.cancel() }

    private val words = Words(
        *AppTab.entries.map { it.label }.toTypedArray(), Res.string.settings_link_send_button, Res.string.settings_link_receive_button,
        Res.string.settings_clear_button, Res.string.common_ok, Res.string.common_back, Res.string.migration_link_receive_title,
        Res.string.migration_link_code_label, Res.string.migration_link_find_button, Res.string.migration_backup_passphrase_label,
        Res.string.migration_restore_button, Res.string.migration_restore_done_title, Res.string.migration_restore_confirmed,
        Res.string.migration_restore_not_confirmed, Res.string.migration_restore_try_again, Res.string.migration_link_failed_title,
        Res.string.migration_reason_link_failed, Res.string.migration_reason_no_confirmation, Res.string.migration_reason_step_failed,
        Res.string.migration_backup_continue, Res.string.migration_backup_failed_title,
        Res.string.migration_backup_method_code, Res.string.migration_backup_method_passphrase, Res.string.migration_link_show_code,
        Res.string.migration_link_waiting, Res.string.migration_link_unavailable, Res.string.migration_link_spent_title, Res.string.migration_link_new_code,
        Res.string.migration_link_sent_title, Res.string.migration_link_clear_button, Res.string.migration_clear_confirm,
        Res.string.migration_clear_button, Res.string.migration_clear_done_title, Res.string.migration_clear_failed_title,
        Res.string.warranty_owner_first_intro,
    )

    // ── The app, and what happens to its screen ──

    /** Counted up to build every screen again over the same services, as Android does when the phone is turned. */
    private var built by mutableStateOf(0)

    /** The host's switch on the phone that is on show, as the app left it. */
    private var keptOn = false
    private val keeper = ScreenKeeper { keptOn = it }

    private fun ComposeUiTest.show(app: AppServices) {
        // What an earlier test read is forgotten, so the words on the screen are the ones the app reads for itself.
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

    /** [time] goes by for both phones. */
    private fun ComposeUiTest.pass(time: Duration) {
        clock.advanceTimeBy(time.inWholeMilliseconds)
        clock.runCurrent()
        waitForIdle()
    }

    private fun ComposeUiTest.inSettings(button: StringResource) {
        tab(words, AppTab.SETTINGS).performClick()
        waitForIdle()
        press(words[button])
    }

    private fun ComposeUiTest.shown(string: StringResource) = onNodeWithText(words[string]).assertExists()
    private fun ComposeUiTest.notShown(string: StringResource) = onNodeWithText(words[string]).assertDoesNotExist()

    // ── The new phone, and an old one beside it ──

    private val annsData = Held(setOf("Ann"), setOf("Ann's protocol"), setOf("Ann's session"), setOf(NPPBMChannelElement.LED_808))

    private companion object {
        val CLAIM = MigrationFlow.objectNames()["claim"]!!.jsonPrimitive.content
        val CONFIRMATION = MigrationFlow.objectNames()["confirmation"]!!.jsonPrimitive.content

        /** The backup Ann's old phone has made for a move. Made once, because its key is slow to derive on purpose. */
        val annsBackup: Map<String, ByteArray> by lazy { backupOf { belongsToAnn() } }

        /** What an old phone that holds [has] has made for a move. */
        fun backupOf(has: AppServices.() -> Unit): Map<String, ByteArray> = runBlocking {
            val place = MigrationPlace("the old phone", MemoryObjectStore(), LINK_ROUTE)
            val scope = CoroutineScope(SupervisorJob() + UnconfinedTestDispatcher())
            AppServices(TestHost(InMemoryKeyValueStore()), scope).run { has(); backUpForAMove(place) }
            scope.cancel()
            place.store.list("").associateWith { place.store.get(it)!! }
        }
    }

    private fun holding(backup: Map<String, ByteArray>) = MemoryObjectStore().also { store -> runBlocking { backup.forEach { (name, bytes) -> store.put(name, bytes) } } }
    private fun backupOfAnns() = holding(annsBackup)

    /** Ann's old phone, which serves [store] and shows its code. */
    private fun oldPhone(link: LinkTransport, store: ObjectStore = backupOfAnns()) = LinkSendSession(store, link).also { otherPhone.launch { it.run() } }

    private val LinkSendSession.code get() = (step.value as LinkSendState.Waiting).display

    /** An old phone's [kept] that never answers for [asked], which it has done. */
    private class SilentAt(private val kept: ObjectStore, private val asked: String) : ObjectStore by kept {
        override suspend fun put(name: String, bytes: ByteArray) = kept.put(name, bytes).also { answer(name) }
        override suspend fun createIfAbsent(name: String, bytes: ByteArray) = kept.createIfAbsent(name, bytes).also { answer(name) }
        private suspend fun answer(name: String) { if (name == asked) awaitCancellation() }
    }

    /** An old phone's [kept] that answers for the claim when the test lets it. */
    private class SlowToClaim(private val kept: ObjectStore) : ObjectStore by kept {
        val goOn = CompletableDeferred<Unit>()
        override suspend fun createIfAbsent(name: String, bytes: ByteArray): Boolean {
            goOn.await()
            return kept.createIfAbsent(name, bytes)
        }
    }

    private fun AppServices.beenThroughOnboarding() {
        keyValueStore.putBoolean(PersistedKeys.AGE_CONFIRMED_KEY, true)
        keyValueStore.putBoolean(OnboardingKeys.BIPA_ACCEPTED, true)
        keyValueStore.putBoolean(OnboardingKeys.CONSENT_SHOWN, true)
    }

    /** A new phone past its own setup and onboarding, with nothing on it. */
    private fun ComposeUiTest.newPhone(link: LinkTransport, store: KeyValueStore = InMemoryKeyValueStore()): AppServices {
        store.putBoolean(PersistedKeys.FIRST_SETUP_KEY, true)
        return AppServices(TestHost(store, linkTransport = link, screenKeeper = keeper), run()).also { it.beenThroughOnboarding(); show(it) }
    }

    private fun ComposeUiTest.find(code: String) {
        type(words[Res.string.migration_link_code_label], code)
        press(words[Res.string.migration_link_find_button])
    }

    private fun ComposeUiTest.receive(code: String) {
        inSettings(Res.string.settings_link_receive_button)
        find(code)
    }

    private fun ComposeUiTest.unlock() {
        waitFor(words[Res.string.migration_backup_passphrase_label])
        type(words[Res.string.migration_backup_passphrase_label], MOVE_PASSPHRASE)
        press(words[Res.string.migration_restore_button])
    }

    /** What a run started now would read. */
    private fun atTheNextLaunch(store: KeyValueStore) = AppServices(TestHost(store), run()).held()

    private fun whileThePassphraseIsAskedFor(happens: ComposeUiTest.() -> Unit) = runComposeUiTest {
        val link = LoopbackTransport()
        val old = oldPhone(link)
        val new = newPhone(link)
        receive(old.code)
        waitFor(words[Res.string.migration_backup_passphrase_label])

        happens()

        shown(Res.string.migration_backup_passphrase_label)
        assertTrue(new.screenCaptureGuard.blocked, "the page is still kept out of screenshots")
        unlock()
        waitFor(words[Res.string.migration_restore_done_title])
        shown(Res.string.migration_restore_confirmed)
        assertEquals(annsData, new.held())
        assertEquals(LinkSendState.Sent, old.step.value)
    }

    // @verifies SWR-MG-10
    // @verifies REQ-SW03-36#b
    @Test fun turning_the_new_phone_while_it_asks_for_the_passphrase_does_not_end_the_move() = whileThePassphraseIsAskedFor { turnThePhone() }

    // @verifies SWR-MG-10
    // @verifies REQ-SW03-36#b
    @Test fun a_tab_pressed_on_the_new_phone_while_it_asks_for_the_passphrase_does_not_end_the_move() = whileThePassphraseIsAskedFor { pressEveryTab() }

    private fun whileItIsRestored(happens: ComposeUiTest.(new: AppServices) -> Unit) = runComposeUiTest {
        val link = LoopbackTransport()
        val store = SlowToClaim(backupOfAnns())
        val old = oldPhone(link, store)
        val new = newPhone(link)
        receive(old.code)
        unlock()

        happens(new)

        shown(Res.string.migration_link_receive_title)
        store.goOn.complete(Unit)
        waitFor(words[Res.string.migration_restore_done_title])
        assertEquals(annsData, new.held())
        assertEquals(LinkSendState.Sent, old.step.value)
    }

    // The bundle is claimed by then: a restore cut off here cannot be had again from the same backup by another phone.
    // @verifies SWR-MG-10
    @Test fun turning_the_new_phone_while_it_restores_does_not_end_the_move() = whileItIsRestored { turnThePhone() }

    // @verifies SWR-MG-10
    @Test fun a_tab_pressed_on_the_new_phone_while_it_restores_does_not_end_the_move() = whileItIsRestored { pressEveryTab() }

    // Nor does closing the app's window, which leaves the page as Back does.
    // @verifies SWR-MG-10
    @Test fun the_new_phone_cannot_be_left_while_it_restores() = whileItIsRestored { new ->
        notShown(Res.string.common_back)
        new.receiving.leave()
    }

    // The page is the only one that says what was moved, and the person who is open may be the one who was open before.
    // @verifies SWR-MG-03
    // @verifies SWR-MG-10
    @Test fun what_a_second_move_of_the_same_person_restored_is_said_until_it_is_read_also_when_the_phone_is_turned() = runComposeUiTest {
        val link = LoopbackTransport()
        val new = newPhone(link)
        receive(oldPhone(link).code)
        unlock()
        waitFor(words[Res.string.migration_restore_done_title])
        press(words[Res.string.common_ok])
        assertEquals("Ann", new.limitsStore.activeProfile?.name)
        new.beenThroughOnboarding()
        turnThePhone()

        receive(oldPhone(link).code)
        unlock()
        waitFor(words[Res.string.migration_restore_done_title])
        turnThePhone()
        shown(Res.string.migration_restore_done_title)
        press(words[Res.string.common_ok])
        notShown(Res.string.migration_restore_done_title)
        inSettings(Res.string.settings_link_receive_button)
        shown(Res.string.migration_link_code_label)
    }

    // @verifies SWR-MG-10
    // @verifies REQ-SHDR-10#o
    @Test fun the_helmet_owners_page_waits_for_the_end_of_a_move_on_the_new_phone() = runComposeUiTest {
        val link = LoopbackTransport()
        val old = oldPhone(link)
        val new = newPhone(link)
        inSettings(Res.string.settings_link_receive_button)
        aHelmetConnectsTo(new)
        notShown(Res.string.warranty_owner_first_intro)
        find(old.code)
        waitFor(words[Res.string.migration_backup_passphrase_label])
        notShown(Res.string.warranty_owner_first_intro)

        press(words[Res.string.common_back])
        shown(Res.string.warranty_owner_first_intro)
    }

    /** The old phone said nothing more: the new one says so, has taken nothing over, and is ready for the next try. */
    private fun ComposeUiTest.saysTheLinkWasLost(new: AppServices, before: Held) {
        shown(Res.string.migration_link_failed_title)
        shown(Res.string.migration_reason_link_failed)
        assertEquals(before, new.held())
        press(words[Res.string.migration_restore_try_again])
        shown(Res.string.migration_link_code_label)
    }

    // The phone that answered is switched off, or leaves the Wi-Fi, and does not hang up.
    // @verifies SWR-MG-10
    @Test fun a_new_phone_whose_old_one_never_answers_says_that_the_link_was_lost_and_can_try_again() = runComposeUiTest {
        val link = LoopbackTransport()
        val new = newPhone(link)
        val before = new.held()
        receive("1234 5678")
        pass(1.minutes)
        saysTheLinkWasLost(new, before)
        otherPhone.launch { link.accept() } // The link that led nowhere.

        find(oldPhone(link).code)
        unlock()
        waitFor(words[Res.string.migration_restore_done_title])
        assertEquals(annsData, new.held())
    }

    // @verifies SWR-MG-08
    // @verifies SWR-MG-10
    @Test fun a_new_phone_whose_old_one_goes_silent_at_the_claim_says_that_the_link_was_lost_and_has_changed_nothing() = runComposeUiTest {
        val link = LoopbackTransport()
        val old = oldPhone(link, SilentAt(backupOfAnns(), CLAIM))
        val new = newPhone(link)
        val before = new.held()
        receive(old.code)
        unlock()
        pass(1.minutes)
        saysTheLinkWasLost(new, before)
    }

    // The confirmation is the last thing written, and from then on the old phone may be cleared: this one may hold the only copy.
    // @verifies SWR-MG-08
    // @verifies SWR-MG-10
    @Test fun a_new_phone_whose_old_one_goes_silent_at_the_last_message_has_everything_and_says_the_old_one_may_not_know() = runComposeUiTest {
        val link = LoopbackTransport()
        val old = oldPhone(link, SilentAt(backupOfAnns(), CONFIRMATION))
        val store = InMemoryKeyValueStore()
        val new = newPhone(link, store)
        receive(old.code)
        unlock()
        turnThePhone()
        pass(1.minutes)

        shown(Res.string.migration_restore_done_title)
        shown(Res.string.migration_restore_not_confirmed)
        assertEquals(annsData, new.held())
        new.saveOneMoreOfEach()
        assertEquals(
            Held(
                setOf("Ann", "Bo"), setOf("Ann's protocol", "A later protocol"), setOf("Ann's session", "A later session"),
                setOf(NPPBMChannelElement.LED_808, NPPBMChannelElement.LED_660),
            ),
            atTheNextLaunch(store),
        )
    }

    // @verifies SWR-MG-10
    @Test fun the_new_phone_can_be_left_while_it_looks_for_the_other_one() = runComposeUiTest {
        newPhone(LoopbackTransport())
        receive("1234 5678")
        press(words[Res.string.common_back])
        shown(Res.string.settings_link_receive_button)
    }

    // The old phone goes on with a fresh code, because the person will start again.
    // @verifies SWR-MG-10
    @Test fun leaving_the_new_phone_while_it_asks_for_the_passphrase_hangs_up() = runComposeUiTest {
        val link = LoopbackTransport()
        val old = oldPhone(link)
        val code = old.code
        newPhone(link)
        receive(code)
        waitFor(words[Res.string.migration_backup_passphrase_label])
        press(words[Res.string.common_back])
        shown(Res.string.settings_link_receive_button)
        assertNotEquals(code, old.code)
    }

    // Nothing has been written before the secret is typed. What the helmet calls a session is in memory only, so a history that is read
    // again has lost it, and the session's recording cannot be fetched from the helmet any more.
    // @verifies SWR-MG-10
    // @verifies REQ-SW03-13
    @Test fun a_mistyped_code_does_not_cost_the_new_phone_the_recording_of_a_session_it_has_just_seen() = runComposeUiTest {
        val link = LoopbackTransport()
        val new = newPhone(link)
        new.sessionHistoryStore.record(sessionOf("This morning's").copy(edfSessionId = 7))
        val old = oldPhone(link)
        receive(if (old.code == "1234 5678") "8765 4321" else "1234 5678")
        shown(Res.string.migration_link_failed_title)
        assertEquals(7, new.sessionHistoryStore.records.single().edfSessionId)
    }

    /** A phone's storage that is full: what is written to one of its keys is lost, or [says] so. */
    private class Full(private val kept: KeyValueStore, private val key: String, private val says: () -> Unit = {}) : KeyValueStore by kept {
        override fun putString(key: String, value: String) = if (this.key in key) says() else kept.putString(key, value)
    }

    // What was written before the failure is in the store, under every store that read it when the app started.
    // @verifies SWR-MG-10
    @Test fun a_move_that_fails_part_way_leaves_the_app_showing_what_its_storage_holds() = runComposeUiTest {
        val link = LoopbackTransport()
        val kept = InMemoryKeyValueStore()
        val new = newPhone(link, Full(kept, "wavelength"))
        val before = new.held()
        receive(oldPhone(link).code)
        unlock()
        shown(Res.string.migration_link_failed_title)

        val stored = atTheNextLaunch(kept)
        assertNotEquals(before, stored, "something of Ann's was written before the failure")
        assertEquals(stored, new.held())
    }

    // @verifies SWR-MG-10
    @Test fun a_move_that_the_phones_storage_refuses_to_take_says_that_it_did_not_finish_and_can_be_tried_again() = runComposeUiTest {
        val link = LoopbackTransport()
        val old = oldPhone(link)
        newPhone(link, Full(InMemoryKeyValueStore(), "wavelength") { error("no space left on the device") })
        receive(old.code)
        unlock()
        shown(Res.string.migration_link_failed_title)
        shown(Res.string.migration_reason_step_failed)
        assertNotEquals<LinkSendState>(LinkSendState.Sent, old.step.value)
        press(words[Res.string.migration_restore_try_again])
        shown(Res.string.migration_link_code_label)
    }

    /** A phone's storage, until it is [full]. */
    private class FillsUp(private val kept: KeyValueStore) : KeyValueStore by kept {
        var full = false
        override fun putString(key: String, value: String) = if (full) error("no space left on the device") else kept.putString(key, value)
    }

    // A session that has become older than Ann keeps them goes from the store when the history is read, which is a write. By then the old
    // phone has been told that this one has everything, and may be cleared.
    // @verifies SWR-MG-08
    // @verifies SWR-MG-10
    @Test fun a_new_phone_that_is_full_when_everything_is_moved_shows_and_keeps_what_was_moved() = runComposeUiTest {
        val backup = holding(backupOf {
            belongsToAnn()
            sessionHistoryStore.record(sessionOf("An old session").copy(completedAt = LocalDate(2020, 1, 1)))
            keyValueStore.putString(PersistedKeys.SESSION_HISTORY_RETENTION_KEY, HistoryRetention.DAYS_30.name)
        })
        val link = LoopbackTransport()
        val store = FillsUp(InMemoryKeyValueStore())
        val old = oldPhone(link, object : ObjectStore by backup {
            override suspend fun put(name: String, bytes: ByteArray) = backup.put(name, bytes).also { store.full = true } // The confirmation.
        })
        val new = newPhone(link, store)
        receive(old.code)
        unlock()
        waitFor(words[Res.string.migration_restore_done_title])
        shown(Res.string.migration_restore_confirmed)

        store.full = false
        new.saveOneMoreOfEach()
        val held = atTheNextLaunch(store)
        assertEquals(setOf("Ann", "Bo"), held.people)
        assertEquals(setOf("Ann's protocol", "A later protocol"), held.protocols)
        assertEquals(setOf(NPPBMChannelElement.LED_808, NPPBMChannelElement.LED_660), held.rules)
        assertFalse("An old session" in held.sessions)
    }

    // ── The old phone, and a new one beside it ──

    /** Ann's old phone. A computer, where the person closes the app after the clear. */
    private fun ComposeUiTest.annsPhone(link: LinkTransport, folder: MigrationPlace? = null, store: KeyValueStore = InMemoryKeyValueStore()): AppServices =
        AppServices(TestHost(store, InMemorySecretKeyStore(), link, folder, endRunAfterErase = {}, screenKeeper = keeper), run())
            .also { it.belongsToAnn(); show(it) }

    private fun ComposeUiTest.askForTheBackup() {
        press(words[Res.string.migration_backup_continue])
        press(words[Res.string.migration_backup_method_passphrase])
        type(words[Res.string.migration_backup_passphrase_label], MOVE_PASSPHRASE)
        press(words[Res.string.migration_backup_continue])
    }

    private fun ComposeUiTest.makeTheBackup() {
        askForTheBackup()
        waitFor(words[Res.string.migration_link_show_code])
    }

    private fun ComposeUiTest.codeOnShow() = onNodeWithTag(RECOVERY_CODE_TAG).fetchSemanticsNode().config[SemanticsProperties.Text].single().text
    private fun ComposeUiTest.noCodeOnShow() = assertEquals(0, onAllNodesWithTag(RECOVERY_CODE_TAG).fetchSemanticsNodes().size, "no code is on show")

    /** From the button in Settings to the code, which is returned. */
    private fun ComposeUiTest.showTheCode(): String {
        inSettings(Res.string.settings_link_send_button)
        makeTheBackup()
        press(words[Res.string.migration_link_show_code])
        return codeOnShow()
    }

    /** The new phone is given [code], and the passphrase once [typing] has returned. */
    private fun ComposeUiTest.newPhoneReceives(link: LinkTransport, code: String, typing: suspend () -> Unit = {}): Deferred<JsonObject> =
        otherPhone.async {
            LinkReceiveSession(link, InMemoryKeyValueStore()).run(code) {
                typing()
                (BundleKeyDerivation.passphraseSecret(MOVE_PASSPHRASE) as BundleSecretResult.Ok).secret
            }
        }.also { waitForIdle() }

    /** The clear's page: the person says they understand, and clears. */
    private fun ComposeUiTest.confirmTheClear() {
        waitFor(words[Res.string.migration_clear_confirm])
        onNode(SemanticsMatcher.expectValue(SemanticsProperties.Role, Role.Checkbox)).performScrollTo().performClick()
        waitForIdle()
        press(words[Res.string.migration_clear_button])
    }

    private fun whileTheCodeIsOnShow(happens: ComposeUiTest.() -> Unit) = runComposeUiTest {
        val link = LoopbackTransport()
        val old = annsPhone(link)
        val code = showTheCode()

        happens()

        assertEquals(code, codeOnShow(), "the code the person may have typed on the new phone by now")
        assertTrue(old.screenCaptureGuard.blocked, "the page is still kept out of screenshots")
        newPhoneReceives(link, code)
        waitFor(words[Res.string.migration_link_sent_title])
    }

    // @verifies SWR-MG-10
    // @verifies REQ-SW03-36#b
    @Test fun turning_the_old_phone_while_it_shows_its_code_does_not_end_the_move() = whileTheCodeIsOnShow { turnThePhone() }

    // @verifies SWR-MG-10
    // @verifies REQ-SW03-36#b
    @Test fun a_tab_pressed_on_the_old_phone_while_it_shows_its_code_does_not_end_the_move() = whileTheCodeIsOnShow { pressEveryTab() }

    // @verifies SWR-MG-10
    @Test fun turning_the_old_phone_once_its_backup_is_made_leads_on_to_the_code() = runComposeUiTest {
        annsPhone(LoopbackTransport())
        inSettings(Res.string.settings_link_send_button)
        makeTheBackup()
        turnThePhone()
        press(words[Res.string.migration_link_show_code])
        codeOnShow()
    }

    // This phone writes down which backup it may be cleared against before it makes the backup, and its disk is full.
    // @verifies SWR-MG-10
    @Test fun an_old_phone_whose_storage_refuses_the_backup_says_that_none_was_made_and_can_be_left() = runComposeUiTest {
        annsPhone(LoopbackTransport(), store = Full(InMemoryKeyValueStore(), "pending-clear") { error("no space left on the device") })
        inSettings(Res.string.settings_link_send_button)
        askForTheBackup()
        waitFor(words[Res.string.migration_backup_failed_title])
        shown(Res.string.migration_reason_step_failed)

        press(words[Res.string.common_back]) // To what can be backed up, and from there to the app.
        press(words[Res.string.common_back])
        shown(Res.string.settings_link_send_button)
    }

    // The words open all of the person's data together with the backup, so nothing but the page they are on has them (REQ-SW03-36).
    // @verifies SWR-MG-10
    @Test fun the_recovery_code_goes_with_the_page_it_is_on_and_the_next_one_is_another() = runComposeUiTest {
        annsPhone(LoopbackTransport())
        inSettings(Res.string.settings_link_send_button)
        press(words[Res.string.migration_backup_continue])
        press(words[Res.string.migration_backup_method_code])
        val first = codeOnShow()
        turnThePhone()
        noCodeOnShow()
        press(words[Res.string.migration_backup_method_code])
        assertNotEquals(first, codeOnShow())
    }

    // The code has done what it was for once the new phone has proved that it knows it.
    // @verifies SWR-MG-10
    @Test fun the_old_phone_shows_no_code_while_the_person_types_the_passphrase_on_the_new_one() = runComposeUiTest {
        val link = LoopbackTransport()
        annsPhone(link)
        val typed = CompletableDeferred<Unit>()
        newPhoneReceives(link, showTheCode()) { typed.await() }
        noCodeOnShow()
        shown(Res.string.migration_link_waiting)

        pass(20.minutes) // Slow to type, or to look the passphrase up. Nothing is wrong.
        shown(Res.string.migration_link_waiting)
        typed.complete(Unit)
        waitFor(words[Res.string.migration_link_sent_title])
    }

    private fun onceEverythingIsSent(then: ComposeUiTest.(old: AppServices) -> Unit) = runComposeUiTest {
        val link = LoopbackTransport()
        val folder = MigrationPlace("a folder", MemoryObjectStore(), ObjectStoreRoute("test", atomicClaim = true))
        val old = annsPhone(link, folder)
        // An earlier move, by way of the folder, that came to nothing.
        runBlocking { old.backUpForAMove(folder) }
        newPhoneReceives(link, showTheCode())
        waitFor(words[Res.string.migration_link_sent_title])
        then(old)
    }

    // @verifies SWR-MG-06
    // @verifies SWR-MG-10
    @Test fun turning_the_old_phone_once_everything_is_sent_leaves_the_way_to_the_clear() = onceEverythingIsSent {
        turnThePhone()
        shown(Res.string.migration_link_sent_title)
        pressEveryTab()
        shown(Res.string.migration_link_sent_title)
        press(words[Res.string.migration_link_clear_button])
        waitFor(words[Res.string.migration_clear_confirm])
        turnThePhone()
        pressEveryTab()
        confirmTheClear()
        waitFor(words[Res.string.migration_clear_done_title])
    }

    // The new phone said that it has everything to this phone and to no folder.
    // @verifies SWR-MG-06
    // @verifies SWR-MG-10
    @Test fun the_clear_in_settings_goes_by_a_direct_move_that_was_the_last_one_made() = onceEverythingIsSent { old ->
        press(words[Res.string.common_back])
        inSettings(Res.string.settings_clear_button)
        confirmTheClear()
        waitFor(words[Res.string.migration_clear_done_title])
        assertEquals(Held(setOf(""), emptySet(), emptySet(), emptySet()), AppServices(old.platform, run()).held())
    }

    // @verifies SWR-MG-06
    // @verifies SWR-MG-08
    @Test fun the_clear_in_settings_goes_by_the_folder_again_once_a_later_move_was_made_through_it() = onceEverythingIsSent { old ->
        press(words[Res.string.common_back])
        val folder = old.backupPlace.value!!
        runBlocking { old.backUpForAMove(folder) }
        inSettings(Res.string.settings_clear_button)
        confirmTheClear()
        waitFor(words[Res.string.migration_clear_failed_title])
        shown(Res.string.migration_reason_no_confirmation)

        runBlocking {
            val restore = MigrationRestoreModel(folder, InMemoryKeyValueStore())
            restore.look()
            restore.submitSecret(MOVE_PASSPHRASE)
            assertTrue(assertIs<RestoreStep.Done>(restore.step.value).report.confirmed)
        }
        press(words[Res.string.migration_restore_try_again])
        confirmTheClear()
        waitFor(words[Res.string.migration_clear_done_title])
    }

    // @verifies SWR-MG-10
    // @verifies REQ-SHDR-10#o
    @Test fun the_helmet_owners_page_waits_for_the_end_of_a_move_on_the_old_phone() = runComposeUiTest {
        val link = LoopbackTransport()
        val old = annsPhone(link)
        inSettings(Res.string.settings_link_send_button)
        aHelmetConnectsTo(old)
        notShown(Res.string.warranty_owner_first_intro)
        makeTheBackup()
        press(words[Res.string.migration_link_show_code])
        newPhoneReceives(link, codeOnShow())
        waitFor(words[Res.string.migration_link_sent_title])

        press(words[Res.string.common_back])
        shown(Res.string.warranty_owner_first_intro)
    }

    // The new phone is switched off while its person looks for the passphrase. It took nothing, so the same backup can be sent again.
    // @verifies SWR-MG-10
    @Test fun an_old_phone_whose_new_one_goes_silent_says_that_the_link_was_lost_and_offers_a_new_code() = runComposeUiTest {
        val link = LoopbackTransport()
        annsPhone(link)
        val code = showTheCode()
        newPhoneReceives(link, code) { awaitCancellation() }
        pass(1.hours)
        noCodeOnShow()
        shown(Res.string.migration_link_spent_title)
        shown(Res.string.migration_reason_link_failed)

        press(words[Res.string.migration_link_new_code])
        assertNotEquals(code, codeOnShow())
        newPhoneReceives(link, codeOnShow())
        waitFor(words[Res.string.migration_link_sent_title])
    }

    // Nothing tells this phone that the other one is gone but a silence that can also be a person typing, and its own person knows better.
    // @verifies SWR-MG-10
    @Test fun an_old_phone_that_waits_for_the_new_ones_person_makes_a_new_code_when_it_is_asked_to() = runComposeUiTest {
        val link = LoopbackTransport()
        annsPhone(link)
        val code = showTheCode()
        newPhoneReceives(link, code) { awaitCancellation() }
        noCodeOnShow()

        press(words[Res.string.migration_link_new_code])
        assertNotEquals(code, codeOnShow())
        newPhoneReceives(link, codeOnShow())
        waitFor(words[Res.string.migration_link_sent_title])
    }

    // @verifies SWR-MG-10
    @Test fun the_code_is_good_for_nothing_once_its_page_is_left() = runComposeUiTest {
        val link = LoopbackTransport()
        annsPhone(link)
        val code = showTheCode()
        press(words[Res.string.common_back])
        shown(Res.string.settings_link_send_button)

        val moved = newPhoneReceives(link, code)
        pass(1.minutes)
        assertEquals("link_failed", moved.getCompleted()["reason"]!!.jsonPrimitive.content)
    }

    // The new phone hears it at once: no time goes by.
    // @verifies SWR-MG-10
    @Test fun leaving_the_old_phone_once_the_new_one_has_paired_hangs_up() = runComposeUiTest {
        val link = LoopbackTransport()
        annsPhone(link)
        val typed = CompletableDeferred<Unit>()
        val moved = newPhoneReceives(link, showTheCode()) { typed.await() }
        press(words[Res.string.common_back])
        shown(Res.string.settings_link_send_button)

        typed.complete(Unit)
        waitFor("the end of the move on the new phone") { moved.isCompleted }
        assertEquals("link_failed", moved.getCompleted()["reason"]!!.jsonPrimitive.content)
    }

    /** The phone that connects through this says no more than [messages] things, and then neither speaks nor hangs up. */
    private class Vanishing(private val there: LinkTransport, private var messages: Int) : LinkTransport by there {
        override suspend fun connect(): Link? = there.connect()?.let { link ->
            object : Link by link {
                override suspend fun send(bytes: ByteArray) { if (messages-- > 0) link.send(bytes) }
                override suspend fun close() {}
            }
        }
    }

    // It has claimed the backup and may have everything or not: this phone is not cleared, and what is moved next is a new backup.
    // @verifies SWR-MG-08
    // @verifies SWR-MG-10
    @Test fun an_old_phone_whose_new_one_never_confirms_says_so_and_can_move_everything_again() = runComposeUiTest {
        val link = LoopbackTransport()
        annsPhone(link)
        // Hello, the proof of the code, the backup, the claim there is, a claim of its own, and that claim again.
        newPhoneReceives(Vanishing(link, messages = 6), showTheCode())
        pass(1.hours)
        notShown(Res.string.migration_link_sent_title)
        shown(Res.string.migration_link_failed_title)
        shown(Res.string.migration_reason_no_confirmation)

        press(words[Res.string.migration_restore_try_again])
        makeTheBackup()
        press(words[Res.string.migration_link_show_code])
        val done = newPhoneReceives(link, codeOnShow())
        waitFor(words[Res.string.migration_link_sent_title])
        assertFalse(done.isActive)
    }

    // ── The screen, which nobody touches for minutes ──

    // @verifies SWR-MG-10
    @Test fun the_new_phones_screen_is_kept_on_from_the_code_to_the_end_of_the_move() = runComposeUiTest {
        val link = LoopbackTransport()
        val store = SlowToClaim(backupOfAnns())
        val old = oldPhone(link, store)
        newPhone(link)
        inSettings(Res.string.settings_link_receive_button)
        assertFalse(keptOn, "nothing is lost yet while the person types the code")

        find(old.code)
        waitFor(words[Res.string.migration_backup_passphrase_label])
        assertTrue(keptOn, "the person looks the passphrase up")
        turnThePhone()
        assertTrue(keptOn, "and turns the phone")

        unlock()
        assertTrue(keptOn, "it restores")
        turnThePhone()
        assertTrue(keptOn, "and is turned")

        store.goOn.complete(Unit)
        waitFor(words[Res.string.migration_restore_done_title])
        assertFalse(keptOn, "everything is here")
        turnThePhone()
        assertFalse(keptOn)
    }

    // @verifies SWR-MG-10
    @Test fun the_new_phones_screen_is_kept_on_while_it_looks_for_the_other_one_and_not_once_it_has_given_up() = runComposeUiTest {
        newPhone(LoopbackTransport())
        receive("1234 5678")
        assertTrue(keptOn)
        pass(1.minutes)
        shown(Res.string.migration_link_failed_title)
        assertFalse(keptOn)
    }

    // The old phone hangs up after half an hour. A new one that went on asking would stay lit until its battery is empty.
    // @verifies SWR-MG-10
    @Test fun a_new_phone_on_which_nobody_types_the_passphrase_says_that_the_link_was_lost_and_goes_dark() = runComposeUiTest {
        val link = LoopbackTransport()
        val old = oldPhone(link)
        val new = newPhone(link)
        val before = new.held()
        receive(old.code)
        waitFor(words[Res.string.migration_backup_passphrase_label])
        pass(29.minutes)
        shown(Res.string.migration_backup_passphrase_label)
        assertTrue(keptOn)

        pass(2.minutes)
        assertIs<LinkSendState.Spent>(old.step.value)
        assertFalse(keptOn)
        saysTheLinkWasLost(new, before)
    }

    // @verifies SWR-MG-10
    @Test fun leaving_a_move_on_the_new_phone_lets_its_screen_go_dark() = runComposeUiTest {
        val link = LoopbackTransport()
        newPhone(link)
        receive(oldPhone(link).code)
        waitFor(words[Res.string.migration_backup_passphrase_label])
        assertTrue(keptOn)
        press(words[Res.string.common_back])
        assertFalse(keptOn)
    }

    // @verifies SWR-MG-10
    @Test fun the_old_phones_screen_is_kept_on_from_the_code_until_the_new_one_has_everything() = runComposeUiTest {
        val link = LoopbackTransport()
        annsPhone(link)
        val code = showTheCode()
        assertTrue(keptOn, "the new phone's person types the code")
        turnThePhone()
        assertTrue(keptOn, "and this phone is turned")

        val typed = CompletableDeferred<Unit>()
        newPhoneReceives(link, code) { typed.await() }
        noCodeOnShow()
        pass(20.minutes)
        assertTrue(keptOn, "and looks the passphrase up")
        turnThePhone()
        assertTrue(keptOn)

        typed.complete(Unit)
        waitFor(words[Res.string.migration_link_sent_title])
        assertFalse(keptOn)
        turnThePhone()
        assertFalse(keptOn)
    }

    // The words open all of the person's data together with the backup, so a phone left lying with them on show goes dark.
    // @verifies SWR-MG-10
    @Test fun the_page_with_the_recovery_code_does_not_keep_the_screen_on() = runComposeUiTest {
        annsPhone(LoopbackTransport())
        inSettings(Res.string.settings_link_send_button)
        press(words[Res.string.migration_backup_continue])
        press(words[Res.string.migration_backup_method_code])
        codeOnShow()
        assertFalse(keptOn)

        onNode(SemanticsMatcher.expectValue(SemanticsProperties.Role, Role.Checkbox)).performScrollTo().performClick()
        press(words[Res.string.migration_backup_continue])
        waitFor(words[Res.string.migration_link_show_code])
        assertFalse(keptOn)
        press(words[Res.string.migration_link_show_code])
        assertTrue(keptOn, "and the next page does")
    }

    // @verifies SWR-MG-10
    @Test fun the_old_phones_screen_goes_dark_once_its_code_has_run_out_or_is_left() = runComposeUiTest {
        annsPhone(LoopbackTransport())
        showTheCode()
        assertTrue(keptOn)
        pass(3.minutes)
        shown(Res.string.migration_link_spent_title)
        assertFalse(keptOn)

        press(words[Res.string.migration_link_new_code])
        assertTrue(keptOn)
        press(words[Res.string.common_back])
        assertFalse(keptOn)
    }

    // @verifies SWR-MG-10
    @Test fun the_old_phones_screen_goes_dark_once_a_move_was_never_confirmed() = runComposeUiTest {
        val link = LoopbackTransport()
        annsPhone(link)
        newPhoneReceives(Vanishing(link, messages = 6), showTheCode())
        assertTrue(keptOn)
        pass(1.hours)
        shown(Res.string.migration_reason_no_confirmation)
        assertFalse(keptOn)
    }

    // @verifies SWR-MG-10
    @Test fun an_old_phone_that_cannot_wait_for_another_one_goes_dark() = runComposeUiTest {
        val there = CompletableDeferred<Unit>()
        annsPhone(object : LinkTransport by LoopbackTransport() {
            override suspend fun accept(): Link? { there.await(); error("the port is in use") }
        })
        showTheCode()
        assertTrue(keptOn)
        there.complete(Unit)
        waitFor(words[Res.string.migration_link_unavailable])
        assertFalse(keptOn)
    }
}
