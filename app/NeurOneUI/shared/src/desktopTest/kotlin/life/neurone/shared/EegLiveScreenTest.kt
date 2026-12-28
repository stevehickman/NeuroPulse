package life.neurone.shared

import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.size
import androidx.compose.material3.MaterialTheme
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.asSkiaBitmap
import androidx.compose.ui.graphics.toPixelMap
import androidx.compose.ui.input.key.Key
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.test.ComposeUiTest
import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.assertTextEquals
import androidx.compose.ui.test.captureToImage
import androidx.compose.ui.test.onAllNodesWithTag
import androidx.compose.ui.test.onAllNodesWithText
import androidx.compose.ui.test.onNodeWithTag
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.onRoot
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performKeyInput
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.test.pressKey
import androidx.compose.ui.test.runComposeUiTest
import androidx.compose.ui.unit.dp
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.shared.eeg.EegFrame
import life.neurone.shared.eeg.EegKitKeys
import life.neurone.shared.eeg.EegLabel
import life.neurone.shared.eeg.EegLiveModel
import life.neurone.shared.eeg.EegProblem
import life.neurone.shared.resources.*
import life.neurone.shared.ui.EEG_LIVE_BAND_TAG
import life.neurone.shared.ui.EEG_LIVE_PICTURE_TAG
import life.neurone.shared.ui.EEG_RECORDING_MARK_TAG
import life.neurone.shared.ui.EegLiveScreen
import life.neurone.shared.ui.EegPicture
import life.neurone.shared.ui.OnboardingKeys
import life.neurone.shared.ui.SettingsScreen
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource
import org.jetbrains.skia.EncodedImageFormat
import org.jetbrains.skia.Image
import java.io.File
import kotlin.test.AfterTest
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertNotEquals
import kotlin.test.assertNull
import kotlin.test.assertTrue

/** The live EEG screen in each of its states, over the pretend kit (`REQ-SW03-88`, `REQ-SW03-90`). */
@OptIn(ExperimentalTestApi::class)
class EegLiveScreenTest {
    private val kit = PretendEegKit()
    private var consent = true
    private val store = InMemoryKeyValueStore()
    private val model = EegLiveModel(kit, EegKitKeys(store, null), { consent }, { true }, { kit.now })

    // The resources can be read only inside a composition where there is no display, as in CI.
    private val used = listOf(
        Res.string.eeg_live_live, Res.string.eeg_live_simulated, Res.string.eeg_live_test_signal, Res.string.eeg_live_contact_check, Res.string.eeg_live_recorded,
        Res.string.eeg_live_no_signal, Res.string.eeg_live_contact_poor, Res.string.eeg_live_contact_usable, Res.string.eeg_live_contact_off, Res.string.eeg_live_contact_not_checked, Res.string.eeg_live_battery_low, Res.string.eeg_kit_check_contact,
        Res.string.eeg_kit_show_test_signal, Res.string.eeg_kit_show_electrodes, Res.string.eeg_kit_zeros_button, Res.string.eeg_kit_zeros_body, Res.string.eeg_kit_zeros_confirm, Res.string.eeg_kit_stopped_resistor, Res.string.eeg_live_blanked,
        Res.string.eeg_live_blank, Res.string.eeg_live_scale, Res.string.eeg_kit_stop, Res.string.eeg_kit_problem_consent_withdrawn, Res.string.dashboard_revoke_button,
        Res.string.eeg_live_microvolts, Res.string.eeg_live_time, Res.string.eeg_live_lost, Res.string.eeg_live_reference,
        Res.string.eeg_live_band, Res.string.eeg_kit_band_wide, Res.string.eeg_live_band_wide, Res.string.eeg_live_enough, Res.string.eeg_kit_retest_button, Res.string.eeg_kit_retest_body, Res.string.eeg_kit_retest_confirm, Res.string.eeg_kit_retest_passed, Res.string.eeg_kit_start,
        Res.string.eeg_live_filter, Res.string.eeg_live_filter_no_hum, Res.string.eeg_live_cut, Res.string.eeg_rec_start, Res.string.eeg_rec_stop, Res.string.eeg_rec_mark,
        Res.string.eeg_rec_not_possible, Res.string.eeg_rec_play, Res.string.edf_export_button, Res.string.edf_export_confirm, Res.string.eeg_rec_export_body, Res.string.eeg_rec_problem_link_lost,
    )
    private var strings: Map<StringResource, String> = emptyMap()

    @Composable
    private fun ReadStrings() { strings = used.associateWith { stringResource(it) } }

    private fun text(r: StringResource, with: Any = "", second: Any = 60) = strings.getValue(r).replace(Regex("%1\\$[sd]|\\{0\\}"), with.toString()).replace(Regex("%2\\$[sd]|\\{1\\}"), second.toString())

    private var others = mutableListOf<EegLiveModel>()

    @AfterTest
    fun done() {
        (others + model).forEach { it.stop() }
        kit.close()
    }

    private fun start() {
        kit.pressPairing()
        model.pair(PretendEegKit.CODE)
        kit.deliver()
        model.start()
        kit.deliver()
        assertEquals(EegLiveModel.Step.RUNNING, model.step.value, "${model.problem.value} ${kit.refused}")
    }

    private fun ComposeUiTest.show() {
        setContent { ReadStrings(); MaterialTheme { Box(Modifier.size(1000.dp, 720.dp).testTag("window")) { EegLiveScreen(model) {} } } }
        settle()
    }

    /** The screen asks for a new frame on its own clock. */
    private fun ComposeUiTest.settle() {
        mainClock.advanceTimeBy(100)
        waitForIdle()
    }

    private fun ComposeUiTest.bands(): List<String> = onAllNodesWithTag(EEG_LIVE_BAND_TAG).fetchSemanticsNodes()
        .map { it.config[androidx.compose.ui.semantics.SemanticsProperties.Text].joinToString("") }

    /** A picture for a person to look at, when the run was asked for them. */
    private fun ComposeUiTest.picture(name: String) {
        val folder = System.getProperty("life.neurone.eegScreenshots") ?: return
        val image = Image.makeFromBitmap(onNodeWithTag("window").captureToImage().asSkiaBitmap())
        File(folder).mkdirs()
        File(folder, "$name.png").writeBytes(image.encodeToData(EncodedImageFormat.PNG)!!.bytes)
    }

    // @verifies REQ-SW03-88#b
    // @verifies REQ-SW03-88#c
    // @verifies REQ-SW03-88#d
    // @verifies REQ-SW03-90#a
    // @verifies REQ-SW03-90#b
    @Test
    fun the_screen_says_what_it_shows_in_every_state() = runComposeUiTest {
        mainClock.autoAdvance = false
        show()
        picture("1-pairing")
        start()
        kit.signal(9.0)
        settle()
        assertEquals(listOf(text(Res.string.eeg_live_simulated)), bands())
        onNodeWithTag(EEG_LIVE_PICTURE_TAG).assertExists()
        picture("2-simulated-signal")

        kit.lose(600)
        kit.signal(2.5)
        settle()
        onNodeWithText(text(Res.string.eeg_live_lost, "600")).assertExists()
        picture("3-gap")

        kit.resistance(3, 60)
        kit.resistance(5, 300)
        kit.resistance(8, 28_000)
        kit.checkContact()
        kit.signal(6.0)
        settle()
        onNodeWithText(text(Res.string.eeg_live_contact_usable)).assertExists()
        onNodeWithText(text(Res.string.eeg_live_contact_poor)).assertExists()
        onNodeWithText(text(Res.string.eeg_live_contact_off)).assertExists()
        onNodeWithText(text(Res.string.eeg_live_enough, 40)).assertExists()
        picture("4-contact-poor-and-off")

        onRoot().performKeyInput { pressKey(Key.B) }
        settle()
        onNodeWithTag(EEG_LIVE_PICTURE_TAG).assertDoesNotExist()
        onNodeWithText(text(Res.string.eeg_live_blanked)).assertExists()
        assertEquals(listOf(text(Res.string.eeg_live_simulated)), bands(), "the label stays")
        picture("5-hidden")
        onRoot().performKeyInput { pressKey(Key.B) }
        kit.signal(3.0)
        settle()
        onNodeWithTag(EEG_LIVE_PICTURE_TAG).assertExists()

        kit.now += 1500
        settle()
        assertEquals(listOf(text(Res.string.eeg_live_simulated), text(Res.string.eeg_live_no_signal)), bands())
        picture("6-signal-stopped")

        consent = false
        model.consentWithdrawn()
        settle()
        onNodeWithTag(EEG_LIVE_PICTURE_TAG).assertDoesNotExist()
        onNodeWithText(text(Res.string.eeg_kit_problem_consent_withdrawn)).assertExists()
        picture("7-consent-withdrawn")
    }

    // @verifies REQ-SW03-88#a
    // @verifies REQ-SW03-88#b
    @Test
    fun each_kind_of_signal_has_its_own_band_across_the_picture() = runComposeUiTest {
        val words = mapOf(
            EegLabel.LIVE to Res.string.eeg_live_live, EegLabel.SIMULATED to Res.string.eeg_live_simulated,
            EegLabel.TEST_SIGNAL to Res.string.eeg_live_test_signal, EegLabel.CONTACT_CHECK to Res.string.eeg_live_contact_check,
            EegLabel.RECORDED to Res.string.eeg_live_recorded, EegLabel.NO_SIGNAL to Res.string.eeg_live_no_signal,
        )
        var label by androidx.compose.runtime.mutableStateOf(EegLabel.LIVE)
        setContent { ReadStrings(); MaterialTheme { Box(Modifier.size(600.dp, 400.dp)) { EegPicture(EegFrame(label, arriving = label != EegLabel.NO_SIGNAL, blanked = false), 100) } } }
        for (each in EegLabel.entries) {
            label = each
            waitForIdle()
            onNodeWithTag(EEG_LIVE_BAND_TAG).assertTextEquals(text(words.getValue(each)))
            assertEquals(600.dp, with(density) { onNodeWithTag(EEG_LIVE_BAND_TAG).fetchSemanticsNode().size.width.toDp() }, "the whole width")
        }
    }

    /** The picture's pixels that are the colour of a cut peak, by the row they are in. */
    private fun ComposeUiTest.cutRows(): Set<Int> {
        val image = onNodeWithTag(EEG_LIVE_PICTURE_TAG).captureToImage()
        val pixels = image.toPixelMap()
        return (0 until image.height).filter { y -> (0 until image.width).any { x -> pixels[x, y].let { it.red > 0.8f && it.green in 0.25f..0.45f && it.blue < 0.2f } } }.toSet()
    }

    // @verifies REQ-SW03-88#f
    @Test
    fun a_peak_taller_than_its_strip_is_cut_and_marked_there_and_leaves_the_others_alone() = runComposeUiTest {
        mainClock.autoAdvance = false
        val trace = life.neurone.shared.eeg.EegTrace(9, 500)
        // Every channel still, but the first and the fifth, whose peaks are far past their strips.
        for (n in 0L until 4000) trace.put(n, FloatArray(9) { c -> if ((c == 0 || c == 4) && n in 2000..2020) 900f else 0f }, unsettled = false)
        var microvolts by androidx.compose.runtime.mutableStateOf(100)
        val frame = EegFrame(EegLabel.LIVE, arriving = true, blanked = false, trace = trace, edge = 4000, channels = List(9) { "C$it" }, contacts = List(9) { life.neurone.shared.eeg.EegContact.NOT_CHECKED })
        setContent { ReadStrings(); MaterialTheme { Box(Modifier.size(1000.dp, 720.dp).testTag("window")) { EegPicture(frame, microvolts) } } }
        settle()
        val rows = cutRows().toList()
        val apart = rows.zipWithNext().count { (a, b) -> b - a > 1 } + 1
        assertEquals(2, apart, "one mark for each cut trace, the top one's inside the picture: $rows")
        picture("8-tall-peaks-cut-and-marked")
        microvolts = 2000
        settle()
        assertTrue(cutRows().isEmpty(), "none where the peak has room")
    }

    // @verifies REQ-SW03-88#g
    @Test
    fun the_filters_of_the_picture_are_always_named() = runComposeUiTest {
        mainClock.autoAdvance = false
        show()
        start()
        kit.signal(1.0)
        settle()
        onNodeWithText(text(Res.string.eeg_live_filter, text(Res.string.eeg_live_band, "1", 30))).assertExists()
        model.stop()
        model.mainsHz.value = null
        model.start()
        kit.deliver()
        kit.signal(1.0)
        settle()
        onNodeWithText(text(Res.string.eeg_live_filter_no_hum, text(Res.string.eeg_live_band, "1", 30))).assertExists()
    }

    // @verifies REQ-SW03-91#a
    // @verifies REQ-SW03-91#g
    // @verifies REQ-SW03-92#a
    @Test
    fun recording_shows_its_mark_and_the_recording_plays_under_the_recorded_band() = runComposeUiTest {
        mainClock.autoAdvance = false
        val scope = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined)
        val sealing = life.neurone.core.common.EncryptedKeyValueStore(store, life.neurone.core.common.InMemorySecretKeyStore(), setOf(life.neurone.shared.session.RecordingKey.KEY))
        val folder = life.neurone.shared.session.SealedUhdrFolder(EegRecordingTest.Host(), life.neurone.shared.session.RecordingKey(sealing, sealing))
        val recordings = life.neurone.shared.eeg.EegRecordings(folder, sealing, { "ann" }, scope)
        val live = EegLiveModel(kit, EegKitKeys(store, null), { consent }, { true }, { kit.now }, recordings = recordings, scope = scope, today = { 20_815 }).also { others += it }
        val player = life.neurone.shared.eeg.EegPlayback(recordings, { kit.now }, scope)
        var saved: ByteArray? = null
        val transfer = object : life.neurone.shared.migration.FileTransfer {
            override suspend fun save(name: String, bytes: ByteArray) = true.also { saved = bytes.copyOf() }
            override suspend fun open(): ByteArray? = null
        }
        fun soon(what: String, done: () -> Boolean) {
            repeat(300) { settle(); if (done()) return else Thread.sleep(10) }
            error("never: $what")
        }
        setContent { ReadStrings(); MaterialTheme { Box(Modifier.size(1000.dp, 720.dp).testTag("window")) { EegLiveScreen(live, player, transfer) {} } } }
        settle()
        kit.pressPairing()
        live.pair(PretendEegKit.CODE)
        kit.deliver()
        live.start()
        kit.deliver()
        kit.checkContact()
        kit.signal(6.0)
        settle()
        onNodeWithTag(EEG_RECORDING_MARK_TAG).assertDoesNotExist()
        onNodeWithText(text(Res.string.eeg_rec_start)).performClick()
        soon("recording") { live.recording.value != null }
        kit.signal(12.0)
        settle()
        onNodeWithText(text(Res.string.eeg_rec_mark, "00:12")).assertExists()
        picture("9-recording")
        live.blank(true)
        settle()
        onNodeWithTag(EEG_RECORDING_MARK_TAG).assertExists()
        live.blank(false)
        onNodeWithText(text(Res.string.eeg_rec_stop)).performClick()
        settle()
        onNodeWithTag(EEG_RECORDING_MARK_TAG).assertDoesNotExist()
        onNodeWithText(text(Res.string.eeg_kit_stop)).performClick()
        soon("listed") { onAllNodesWithText(text(Res.string.eeg_rec_play)).fetchSemanticsNodes().size == 1 }
        picture("10-list")

        // The warning comes first, and nothing leaves before the person has answered it.
        onNodeWithText(text(Res.string.edf_export_button)).performScrollTo().performClick()
        settle()
        onNodeWithText(text(Res.string.eeg_rec_export_body)).assertExists()
        assertNull(saved)
        onNodeWithText(text(Res.string.edf_export_confirm)).performClick()
        soon("exported") { saved != null }

        onNodeWithText(text(Res.string.eeg_rec_play)).performScrollTo().performClick()
        kit.now += 10
        soon("open") { kit.now += 10; player.frame().trace != null }
        kit.now += 9_000
        settle()
        assertEquals(listOf(text(Res.string.eeg_live_recorded), text(Res.string.eeg_live_simulated)), bands())
        assertEquals(1000.dp, with(density) { onAllNodesWithTag(EEG_LIVE_BAND_TAG).fetchSemanticsNodes().first().size.width.toDp() }, "the whole width")
        picture("11-playback")
        onNodeWithText(text(Res.string.eeg_kit_stop)).performClick()
        settle()
        assertNull(player.playing.value)
    }

    // @verifies REQ-SW03-88#h
    @Test
    fun the_screen_asks_the_kit_and_shows_its_battery_and_why_it_stopped() = runComposeUiTest {
        mainClock.autoAdvance = false
        show()
        start()
        kit.signal(4.0)
        settle()
        onNodeWithText(text(Res.string.eeg_kit_show_test_signal)).performClick()
        kit.signal(0.5, PretendEegKit.ASKED)
        settle()
        onNodeWithText(text(Res.string.eeg_kit_show_electrodes)).performClick()
        kit.signal(6.0, PretendEegKit.ASKED)
        settle()
        onNodeWithText(text(Res.string.eeg_kit_check_contact)).performClick()
        kit.deliver(5)
        settle()
        picture("12-contact-check")
        kit.deliver()
        kit.signal(6.0)
        kit.batteryLow()
        settle()
        assertEquals(listOf("TestSignal", "Electrodes", "CheckContact"), kit.asked)
        onNodeWithText(text(Res.string.eeg_live_battery_low)).assertExists()
        picture("13-battery-low")
        kit.stops(9)
        settle()
        onNodeWithText(text(Res.string.eeg_kit_stopped_resistor)).assertExists()
        onNodeWithText(text(Res.string.eeg_kit_start)).assertDoesNotExist()
        picture("14-stopped")

        // The live view comes back only by the bench check, and that only after the person has said what the app cannot see.
        onNodeWithText(text(Res.string.eeg_kit_retest_button)).performScrollTo().performClick()
        settle()
        onNodeWithText(text(Res.string.eeg_kit_retest_body)).assertExists()
        picture("15-retest")
        onNodeWithText(text(Res.string.eeg_kit_retest_confirm)).performClick()
        kit.deliver()
        settle()
        onNodeWithTag(EEG_LIVE_PICTURE_TAG).assertDoesNotExist()
        kit.checkContact()
        kit.signal(0.2)
        settle()
        onNodeWithText(text(Res.string.eeg_kit_retest_passed)).assertExists()
        onNodeWithText(text(Res.string.eeg_kit_start)).assertExists()
        onNodeWithText(text(Res.string.eeg_kit_band_wide)).performScrollTo().performClick()
        settle()
        picture("16-passed")
        onNodeWithText(text(Res.string.eeg_kit_start)).performScrollTo().performClick()
        kit.deliver()
        kit.signal(3.0)
        settle()
        onNodeWithText(text(Res.string.eeg_live_filter, text(Res.string.eeg_live_band_wide, "0.5"))).assertExists()
        onNodeWithText(text(Res.string.eeg_kit_stop)).performClick()
        settle()

        // The zeros are measured only once the person has read what that is for.
        onNodeWithText(text(Res.string.eeg_kit_zeros_button)).performScrollTo().performClick()
        settle()
        onNodeWithText(text(Res.string.eeg_kit_zeros_body)).assertExists()
        assertEquals(EegLiveModel.Step.IDLE, model.step.value)
        onNodeWithText(text(Res.string.eeg_kit_zeros_confirm)).performClick()
        kit.deliver()
        kit.command('t')
        kit.deliver()
        assertEquals("StoreZeros", kit.asked.last())
    }

    // @verifies REQ-SW03-91#b
    @Test
    fun a_run_that_cannot_seal_offers_no_recording_and_says_why() = runComposeUiTest {
        mainClock.autoAdvance = false
        val scope = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined)
        val none = life.neurone.shared.eeg.EegRecordings(null, store, { "ann" }, scope)
        val live = EegLiveModel(kit, EegKitKeys(store, null), { consent }, { true }, { kit.now }, recordings = none, scope = scope).also { others += it }
        setContent { ReadStrings(); MaterialTheme { Box(Modifier.size(1000.dp, 720.dp)) { EegLiveScreen(live) {} } } }
        settle()
        onNodeWithText(text(Res.string.eeg_rec_not_possible)).assertExists()
        kit.pressPairing()
        live.pair(PretendEegKit.CODE)
        kit.deliver()
        live.start()
        kit.deliver()
        kit.signal(1.0)
        settle()
        onNodeWithText(text(Res.string.eeg_kit_stop)).assertExists()
        onNodeWithText(text(Res.string.eeg_rec_start)).assertDoesNotExist()
    }

    // @verifies REQ-SW03-88#e
    @Test
    fun the_live_screen_has_no_words_but_its_own() = runComposeUiTest {
        mainClock.autoAdvance = false
        show()
        start()
        kit.signal(1.0)
        settle()
        val own = listOf(
            Res.string.eeg_live_simulated, Res.string.eeg_live_contact_not_checked, Res.string.eeg_live_blank, Res.string.eeg_kit_stop, Res.string.eeg_live_scale, Res.string.eeg_live_cut, Res.string.eeg_kit_check_contact, Res.string.eeg_kit_show_test_signal,
        ).map { text(it) } + listOf(20, 50, 100, 200).map { text(Res.string.eeg_live_microvolts, it) } +
            listOf("Fp1", "Fp2", "F3", "F4", "C3", "C4", "P3", "P4", "Oz") +
            listOf(text(Res.string.eeg_live_time, "00:01"), text(Res.string.eeg_live_lost, "0"), text(Res.string.eeg_live_reference, "FCz"), text(Res.string.eeg_live_filter, text(Res.string.eeg_live_band, "1", 30)))
        val shown = onAllNodes(androidx.compose.ui.test.SemanticsMatcher.keyIsDefined(androidx.compose.ui.semantics.SemanticsProperties.Text), useUnmergedTree = true)
            .fetchSemanticsNodes().flatMap { it.config[androidx.compose.ui.semantics.SemanticsProperties.Text] }.map { it.text }.toSet()
        // Any other word here would be a name, a score or a reading of the signal.
        assertEquals(own.toSet(), shown)
    }

    // @verifies REQ-SW03-90#b
    // @verifies REQ-SW03-36#b
    @Test
    fun leaving_the_screen_ends_the_session_and_it_is_kept_out_of_captures() = runComposeUiTest {
        mainClock.autoAdvance = false
        val guard = ScreenCaptureGuard(null)
        var shown by androidx.compose.runtime.mutableStateOf(true)
        setContent {
            androidx.compose.runtime.CompositionLocalProvider(LocalScreenCaptureGuard provides guard) { if (shown) EegLiveScreen(model) {} }
        }
        settle()
        assertTrue(guard.blocked)
        start()
        kit.signal(0.5)
        settle()
        shown = false
        settle()
        assertEquals(EegLiveModel.Step.IDLE, model.step.value)
        assertNull(model.frame().trace)
        assertEquals(false, guard.blocked)
    }

    // @verifies REQ-SW03-89#a
    // @verifies REQ-SW03-90#a
    @Test
    fun over_the_apps_own_bluetooth_the_kit_is_shown_and_revoking_the_consent_in_settings_stops_it() = runComposeUiTest {
        val central = KitCentral(kit)
        val app = AppServices(
            platform = object : PlatformServices {
                override val keyValueStore = InMemoryKeyValueStore()
                override val bleCentral = central
                override val protocolSigner = Ed25519ProtocolSigner()
                override val analyticsBackend = NoOpAnalyticsBackend()
                @Composable
                override fun rememberBleConnectAction(): () -> Unit = {}
            },
            scope = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined),
            nowMs = { kit.now },
        )
        app.setEegConsent(true)
        central.app.onDeviceFound("kit")
        val live = app.eegLive.also { others += it }
        assertTrue(live.linked.value)
        assertTrue(KitCentral.NOTIFY in central.notified)
        kit.pressPairing()
        live.pair(PretendEegKit.CODE)
        kit.deliver()
        live.start()
        kit.deliver()
        kit.command('s', byteArrayOf(1, 0, 70))
        kit.deliver()
        assertEquals(EegLabel.LIVE, live.frame().label, "${live.problem.value} ${kit.refused}")

        setContent { ReadStrings(); MaterialTheme { SettingsScreen(app) } }
        waitForIdle()
        onNodeWithText(text(Res.string.dashboard_revoke_button)).performScrollTo().performClick()
        waitForIdle()
        assertEquals(EegProblem.CONSENT_WITHDRAWN, live.problem.value)
        assertNull(live.frame().trace)
        assertNotEquals(EegLabel.LIVE, live.frame().label)

        // Another person's profile: the view stops, though the consent is asked of them anew.
        app.setEegConsent(true)
        live.start()
        kit.deliver()
        assertEquals(EegLiveModel.Step.RUNNING, live.step.value)
        app.openProfile.select(null)
        assertEquals(EegLiveModel.Step.IDLE, live.step.value)

        central.app.onDisconnected("kit")
        assertEquals(false, live.linked.value)
        assertEquals(true, app.keyValueStore.getBoolean(OnboardingKeys.BIPA_ACCEPTED).not(), "no profile open, so no consent is read")
    }
}
