package life.neurone.shared

import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.size
import androidx.compose.material3.MaterialTheme
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.asSkiaBitmap
import androidx.compose.ui.input.key.Key
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.test.ComposeUiTest
import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.assertTextEquals
import androidx.compose.ui.test.captureToImage
import androidx.compose.ui.test.onAllNodesWithTag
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
import life.neurone.core.common.UUID
import life.neurone.core.protocol.GattUuidStrings
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.shared.ble.AdapterState
import life.neurone.shared.ble.BleCentral
import life.neurone.shared.ble.BleCentralListener
import life.neurone.shared.eeg.ContactSettings
import life.neurone.shared.eeg.EegFrame
import life.neurone.shared.eeg.EegKitKeys
import life.neurone.shared.eeg.EegLabel
import life.neurone.shared.eeg.EegLiveModel
import life.neurone.shared.eeg.EegProblem
import life.neurone.shared.resources.*
import life.neurone.shared.ui.EEG_LIVE_BAND_TAG
import life.neurone.shared.ui.EEG_LIVE_PICTURE_TAG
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
    private val model = EegLiveModel(kit, EegKitKeys(store, null), { consent }, { true }, { kit.now }, ContactSettings(16, 100.0, 6.0, 0.01))

    // The resources can be read only inside a composition where there is no display, as in CI.
    private val used = listOf(
        Res.string.eeg_live_live, Res.string.eeg_live_simulated, Res.string.eeg_live_test_signal, Res.string.eeg_live_contact_check, Res.string.eeg_live_recorded,
        Res.string.eeg_live_no_signal, Res.string.eeg_live_contact_poor, Res.string.eeg_live_contact_off, Res.string.eeg_live_contact_not_checked, Res.string.eeg_live_blanked,
        Res.string.eeg_live_blank, Res.string.eeg_live_scale, Res.string.eeg_kit_stop, Res.string.eeg_kit_problem_consent_withdrawn, Res.string.dashboard_revoke_button,
        Res.string.eeg_live_microvolts, Res.string.eeg_live_time, Res.string.eeg_live_lost, Res.string.eeg_live_reference,
    )
    private var strings: Map<StringResource, String> = emptyMap()

    @Composable
    private fun ReadStrings() { strings = used.associateWith { stringResource(it) } }

    private fun text(r: StringResource, with: Any = "") = strings.getValue(r).replace(Regex("%1\\$[sd]|\\{0\\}"), with.toString())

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

        kit.resistance(3, 40)
        kit.resistance(8, 5000)
        kit.signal(1.2, PretendEegKit.CONTACT_CHECK)
        kit.signal(6.0)
        settle()
        onNodeWithText(text(Res.string.eeg_live_contact_poor)).assertExists()
        onNodeWithText(text(Res.string.eeg_live_contact_off)).assertExists()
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

    // @verifies REQ-SW03-88#e
    @Test
    fun the_live_screen_has_no_words_but_its_own() = runComposeUiTest {
        mainClock.autoAdvance = false
        show()
        start()
        kit.signal(1.0)
        settle()
        val own = listOf(
            Res.string.eeg_live_simulated, Res.string.eeg_live_contact_not_checked, Res.string.eeg_live_blank, Res.string.eeg_kit_stop, Res.string.eeg_live_scale,
        ).map { text(it) } + listOf(20, 50, 100, 200).map { text(Res.string.eeg_live_microvolts, it) } +
            listOf("Fp1", "Fp2", "F3", "F4", "C3", "C4", "P3", "P4", "Oz") +
            listOf(text(Res.string.eeg_live_time, "00:01"), text(Res.string.eeg_live_lost, "0"), text(Res.string.eeg_live_reference, "FCz"))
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

    /** A central whose peripheral is the pretend kit. */
    private class KitCentral(private val kit: PretendEegKit) : BleCentral {
        lateinit var app: BleCentralListener
        val notified = mutableListOf<UUID>()
        override val adapterState = AdapterState.ON
        override val writeLength = 244
        override fun setListener(listener: BleCentralListener) { app = listener }
        override fun startScan(serviceUuid: UUID) {}
        override fun stopScan() {}
        override fun connect(deviceId: String) = app.onConnected(deviceId)
        override fun disconnect() {}
        override fun discoverCharacteristics(serviceUuid: UUID, uuids: List<UUID>) =
            app.onCharacteristicsDiscovered(uuids.filter { it == WRITE || it == NOTIFY }.toSet())
        override fun enableNotifications(uuid: UUID) { notified += uuid }
        override fun read(uuid: UUID) {}
        override fun write(uuid: UUID, value: ByteArray) { if (uuid == WRITE) kit.send(value) }
        fun deliver() { while (kit.waiting.isNotEmpty()) app.onCharacteristicChanged(NOTIFY, kit.waiting.removeFirst()) }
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
        assertTrue(NOTIFY in central.notified)
        kit.pressPairing()
        live.pair(PretendEegKit.CODE)
        central.deliver()
        live.start()
        central.deliver()
        kit.command('s', byteArrayOf(1, 0, 70))
        central.deliver()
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
        central.deliver()
        assertEquals(EegLiveModel.Step.RUNNING, live.step.value)
        app.openProfile.select(null)
        assertEquals(EegLiveModel.Step.IDLE, live.step.value)

        central.app.onDisconnected("kit")
        assertEquals(false, live.linked.value)
        assertEquals(true, app.keyValueStore.getBoolean(OnboardingKeys.BIPA_ACCEPTED).not(), "no profile open, so no consent is read")
    }

    private companion object {
        val WRITE: UUID = UUID.fromString(GattUuidStrings.EEG_KIT_WRITE_ID)
        val NOTIFY: UUID = UUID.fromString(GattUuidStrings.EEG_KIT_NOTIFY_ID)
    }
}
