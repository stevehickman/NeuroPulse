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
import androidx.compose.ui.test.assertIsDisplayed
import androidx.compose.ui.test.hasContentDescription
import androidx.compose.ui.test.hasScrollToNodeAction
import androidx.compose.ui.test.hasText
import androidx.compose.ui.test.isDialog
import androidx.compose.ui.test.onAllNodesWithText
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.test.performScrollToNode
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.ExperimentalCoroutinesApi
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.test.TestScope
import kotlinx.coroutines.test.runTest
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.UUID
import life.neurone.core.models.SessionStatus
import life.neurone.core.profile.ProfileScopedKeyValueStore
import life.neurone.core.profile.Whose
import life.neurone.core.protocol.GattUuidStrings
import life.neurone.core.protocol.NPAudioEntrainmentParams
import life.neurone.core.protocol.NPCompositeLayer
import life.neurone.core.protocol.NPCompositeProtocol
import life.neurone.core.protocol.NPIndividualProfile
import life.neurone.core.protocol.NPModalityParams
import life.neurone.core.protocol.NPProtocolDefinition
import life.neurone.core.protocol.NPProtocolModality
import life.neurone.core.protocol.NPTimingMode
import life.neurone.core.protocol.NPValidationText
import life.neurone.core.protocol.PersistedKeys
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.shared.ble.AdapterState
import life.neurone.shared.ble.BleCentral
import life.neurone.shared.ble.BleCentralListener
import life.neurone.shared.ble.NeurOneGattManager
import life.neurone.shared.resources.*
import life.neurone.shared.session.ProtocolUploader
import life.neurone.shared.ui.AppTab
import life.neurone.shared.ui.NeurOneApp
import life.neurone.shared.ui.OnboardingKeys
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertIs
import kotlin.test.assertTrue

/**
 * What the compiler warned of is shown once the protocol has been sent, and nothing waits for it (`REQ-NPPS-71` (e); the
 * principal, 2026-12-14, `OI-NPPS-COMP-03`). The hub is a fake: it answers the reads an upload waits for and keeps what was
 * written.
 */
@OptIn(ExperimentalCoroutinesApi::class, ExperimentalTestApi::class)
class UploadWarningsTest {
    private class FakeHub : BleCentral {
        override val adapterState = AdapterState.ON
        val writes = mutableListOf<Pair<UUID, List<Byte>>>()
        val uploads get() = writes.filter { it.first == id(GattUuidStrings.PROTOCOL_UPLOAD_ID) }
        /** False once the hub refuses to issue a challenge, so the next upload sends nothing. */
        var issuesChallenge = true
        private var listener: BleCentralListener? = null
        override fun setListener(listener: BleCentralListener) { this.listener = listener }
        override fun startScan(serviceUuid: UUID) {}
        override fun stopScan() {}
        override fun connect(deviceId: String) {}
        override fun disconnect() {}
        override fun discoverCharacteristics(serviceUuid: UUID, uuids: List<UUID>) {}
        override fun enableNotifications(uuid: UUID) {}
        // The one-time upload challenge, which the upload waits for (REQ-FWHUB-97 (f)).
        override fun read(uuid: UUID) {
            if (uuid != id(GattUuidStrings.UPLOAD_CHALLENGE_ID)) return
            if (issuesChallenge) listener?.onCharacteristicRead(uuid, ByteArray(16) { (0xC3 + it).toByte() }) else listener?.onCharacteristicReadFailed(uuid)
        }
        override fun write(uuid: UUID, value: ByteArray) { writes += uuid to value.toList() }
    }

    private fun NeurOneGattManager.link() {
        onDeviceFound(HUB)
        onConnected(HUB)
        // The hub has answered its encrypted-only serial read on this link, which the upload waits for (REQ-SW03-31).
        onCharacteristicRead(id(GattUuidStrings.DEVICE_SERIAL_ID), ByteArray(32))
    }

    private fun audio(name: String, minutes: Int) = NPProtocolDefinition(
        name = name,
        timingMode = NPTimingMode.Duration(minutes * 60),
        modalities = listOf(NPProtocolModality(params = NPModalityParams.AudioEntrainment(NPAudioEntrainmentParams(eegAdaptive = false, boneConductionPacer = false)))),
    )

    private val members = listOf(audio("Long", 20), audio("Short", 10))

    private suspend fun TestScope.send(hub: FakeHub, composite: NPCompositeProtocol): ProtocolUploader.Result.Success {
        installCoreMessageText()
        val manager = NeurOneGattManager(hub, TestScope(testScheduler))
        manager.link()
        val uploader = ProtocolUploader(manager, treatmentConsentMissing = { emptyList() }, signer = Ed25519ProtocolSigner())
        return assertIs<ProtocolUploader.Result.Success>(uploader.uploadComposite(composite, members))
    }

    // @verifies REQ-NPPS-71#e
    @Test fun an_upload_reports_the_compilers_warnings_in_words_and_is_sent_all_the_same() = runTest {
        val hub = FakeHub()
        val shorter = send(hub, NPCompositeProtocol(name = "C", layers = listOf(NPCompositeLayer("Long", durationSeconds = 900))))
        assertEquals(
            listOf(
                "Layer 1 ('Long') runs for 15m, and its protocol for 20m. The layer's length takes precedence over its protocol's, so the " +
                    "protocol runs as if it lasted 15m: a block still running at the layer's end stops there, and a block that would start after it does not run.",
            ),
            shorter.warnings,
        )
        assertTrue(hub.uploads.isNotEmpty(), "a warning does not hold the upload")

        // Nothing differs, so there is nothing to say.
        assertEquals(emptyList(), send(FakeHub(), NPCompositeProtocol(name = "C", layers = listOf(NPCompositeLayer("Long")))).warnings)
    }

    // @verifies REQ-NPPS-71#e
    @Test fun a_warning_that_names_a_modality_reads_its_name_and_not_its_key() = runTest {
        val takenOver = NPCompositeProtocol(
            name = "C",
            layers = listOf(NPCompositeLayer("Long"), NPCompositeLayer("Short", startOffsetSeconds = 600)),
            conflictResolution = NPCompositeProtocol.ConflictResolution.OVERRIDE,
        )
        assertEquals(
            listOf(
                "Layer 2 ('Short') takes Audio Entrainment over at 10m, while block 1 of layer 1 ('Long') runs to 20m. Under override the later " +
                    "layer takes precedence, so the block stops at 10m.",
            ),
            send(FakeHub(), takenOver).warnings,
        )
    }

    private var strings: Map<StringResource, String> = emptyMap()
    private fun text(r: StringResource) = strings.getValue(r)
    private val used = listOf(
        Res.string.upload_compile_warnings_title, Res.string.upload_compile_warnings_body, Res.string.common_ok,
        Res.string.session_choose_protocol_button, Res.string.session_end_button, Res.string.panic_button_description, Res.string.panic_stop,
        Res.string.common_back, AppTab.SESSION.label, AppTab.HISTORY.label,
    )

    /** Counted up to build every screen again over the same services, as Android does when the phone is turned. */
    private var built by mutableStateOf(0)

    private fun KeyValueStore.beenThroughSetup() {
        putBoolean(PersistedKeys.AGE_CONFIRMED_KEY, true)
        putBoolean(OnboardingKeys.BIPA_ACCEPTED, true)
        putBoolean(OnboardingKeys.CONSENT_SHOWN, true)
    }

    /** The whole app over [hub], linked, for a person who has been through setup and consented to treatment. */
    private fun ComposeUiTest.start(hub: FakeHub): AppServices {
        // What an earlier test read is forgotten, so the words on the screen are the ones the app reads for itself.
        NPValidationText.use(null)
        val kv = InMemoryKeyValueStore().apply { putBoolean(PersistedKeys.FIRST_SETUP_KEY, true) }.forThePerson { beenThroughSetup() }
        val services = AppServices(
            platform = object : PlatformServices {
                override val keyValueStore = kv
                override val bleCentral = hub
                override val protocolSigner = Ed25519ProtocolSigner()
                override val analyticsBackend = NoOpAnalyticsBackend()
                @androidx.compose.runtime.Composable
                override fun rememberBleConnectAction(): () -> Unit = {}
            },
            scope = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined),
        )
        assertTrue(services.treatmentConsentStore.record(all = true, modalities = emptySet()))
        services.gattManager.link()
        setContent {
            strings = used.associateWith { stringResource(it) }
            key(built) { NeurOneApp(services) }
        }
        waitForIdle()
        leaveTheOwnersPage()
        return services
    }

    /** The warranty owner's page comes first, for each person, while the helmet's owner was never asked. Leaving it answers nothing. */
    private fun ComposeUiTest.leaveTheOwnersPage() {
        onNodeWithText(text(Res.string.common_back)).performScrollTo().performClick()
        waitForIdle()
    }

    private fun ComposeUiTest.choose(protocol: String) {
        // The Session screen's own button; the Autonomous card's, below it, has the same words.
        onAllNodesWithText(text(Res.string.session_choose_protocol_button))[0].performScrollTo().performClick()
        onNode(hasScrollToNodeAction()).performScrollToNode(hasText(protocol))
        onNodeWithText(protocol).performClick()
        waitForIdle()
    }

    private fun ComposeUiTest.open(tab: AppTab) {
        onNode(hasText(text(tab.label)) and SemanticsMatcher.expectValue(SemanticsProperties.Role, Role.Tab)).performClick()
        waitForIdle()
    }

    // @verifies REQ-NPPS-71#e
    @Test fun the_session_screen_shows_them_once_the_protocol_is_sent_and_the_panic_control_works_beside_them() = runComposeUiTest {
        val hub = FakeHub()
        val services = start(hub)
        onNodeWithText(text(Res.string.upload_compile_warnings_title)).assertDoesNotExist()

        // A shipped composite that runs Alpha Calm for 10 of its 20 minutes.
        choose("Sleep Wind-Down")
        assertTrue(hub.uploads.isNotEmpty(), "sent, with nothing asked first")
        onNodeWithText(text(Res.string.upload_compile_warnings_title)).assertIsDisplayed()
        onNodeWithText(text(Res.string.upload_compile_warnings_body)).assertIsDisplayed()
        onNodeWithText("Layer 1 ('Alpha Calm') runs for 10m, and its protocol for 20m.", substring = true).assertIsDisplayed()

        // The upload started the session. The notice stays, and it is no dialog: the panic control is pressed with it up (SWR-SS-09).
        services.gattManager.onCharacteristicChanged(id(GattUuidStrings.SESSION_STATUS_ID), byteArrayOf(1, SessionStatus.RUNNING.rawValue.toByte()))
        waitForIdle()
        onNodeWithText(text(Res.string.upload_compile_warnings_title)).assertIsDisplayed()
        onNode(isDialog()).assertDoesNotExist()
        onNode(hasContentDescription(text(Res.string.panic_button_description))).assertIsDisplayed().performClick()
        assertEquals(id(GattUuidStrings.SESSION_PAUSE_ID) to listOf<Byte>(0x03), hub.writes.last(), "the panic reached the hub")
        onNodeWithText(text(Res.string.panic_stop)).performClick()
        onNodeWithText(text(Res.string.session_end_button)).performScrollTo().assertIsDisplayed()

        // It goes when the person dismisses it, and not before.
        onNodeWithText(text(Res.string.common_ok)).performScrollTo().performClick()
        waitForIdle()
        onNodeWithText(text(Res.string.upload_compile_warnings_title)).assertDoesNotExist()
    }

    // @verifies REQ-NPPS-71#e
    @Test fun a_protocol_sent_with_nothing_to_warn_of_shows_no_notice_and_takes_the_last_ones_down() = runComposeUiTest {
        val hub = FakeHub()
        start(hub)
        choose("Sleep Wind-Down")
        onNodeWithText(text(Res.string.upload_compile_warnings_title)).assertExists()
        val sent = hub.uploads.size

        choose("Deep Sleep")
        assertTrue(hub.uploads.size > sent, "the second protocol was sent")
        onNodeWithText(text(Res.string.upload_compile_warnings_title)).assertDoesNotExist()
    }

    // @verifies REQ-NPPS-71#e
    @Test fun they_are_still_there_after_a_visit_to_another_tab() = runComposeUiTest {
        start(FakeHub())
        choose("Sleep Wind-Down")
        open(AppTab.HISTORY)
        onNodeWithText(text(Res.string.upload_compile_warnings_title)).assertDoesNotExist()
        open(AppTab.SESSION)
        onNodeWithText(text(Res.string.upload_compile_warnings_title)).assertIsDisplayed()
    }

    // @verifies REQ-NPPS-71#e
    @Test fun turning_the_phone_does_not_lose_them() = runComposeUiTest {
        start(FakeHub())
        choose("Sleep Wind-Down")
        built++
        waitForIdle()
        leaveTheOwnersPage()
        onNodeWithText(text(Res.string.upload_compile_warnings_title)).assertIsDisplayed()
    }

    // @verifies REQ-NPPS-71#e
    @Test fun they_stay_when_the_link_drops() = runComposeUiTest {
        val services = start(FakeHub())
        choose("Sleep Wind-Down")
        services.gattManager.onDisconnected(HUB)
        waitForIdle()
        onNodeWithText(text(Res.string.session_end_button)).assertDoesNotExist()
        onNodeWithText(text(Res.string.upload_compile_warnings_title)).assertIsDisplayed()
    }

    // @verifies REQ-NPPS-71#e
    @Test fun an_upload_that_sends_nothing_leaves_the_last_ones_up() = runComposeUiTest {
        val hub = FakeHub()
        start(hub)
        choose("Sleep Wind-Down")
        val sent = hub.uploads.size
        hub.issuesChallenge = false

        choose("Deep Sleep")
        assertEquals(sent, hub.uploads.size, "nothing more was sent")
        onNodeWithText(text(Res.string.upload_compile_warnings_title)).assertExists()
    }

    // @verifies REQ-NPPS-71#e REQ-SW03-47#a
    @Test fun the_next_person_to_open_the_app_does_not_see_them() = runComposeUiTest {
        val services = start(FakeHub())
        val sender = services.openProfile.id
        val next = NPIndividualProfile(name = "Bo")
        assertTrue(services.limitsStore.saveProfile(next))
        // They have been through setup too, so the Session screen is the first they see.
        ProfileScopedKeyValueStore(services.platform.keyValueStore, EncryptedKeyValueStore.perPersonKeys()) { Whose.Profile(next.id) }.beenThroughSetup()
        choose("Sleep Wind-Down")
        onNodeWithText(text(Res.string.upload_compile_warnings_title)).assertIsDisplayed()

        services.limitsStore.setActiveProfile(next.id)
        waitForIdle()
        leaveTheOwnersPage()
        onAllNodesWithText(text(Res.string.session_choose_protocol_button))[0].assertExists()
        onNodeWithText(text(Res.string.upload_compile_warnings_title)).assertDoesNotExist()

        // Nor when the upload was still waiting for the hub at the switch, so its warnings come after it.
        services.showCompileWarnings(sender, listOf("The first person's"))
        waitForIdle()
        onNodeWithText(text(Res.string.upload_compile_warnings_title)).assertDoesNotExist()
    }

    private companion object {
        const val HUB = "hub"
        fun id(uuid: String): UUID = UUID.fromString(uuid)
    }
}
