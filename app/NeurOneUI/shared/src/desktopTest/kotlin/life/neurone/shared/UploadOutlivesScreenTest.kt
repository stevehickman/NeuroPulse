package life.neurone.shared

import androidx.compose.runtime.getValue
import androidx.compose.runtime.key
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.SemanticsProperties
import androidx.compose.ui.semantics.getOrNull
import androidx.compose.ui.test.ComposeUiTest
import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.SemanticsMatcher
import androidx.compose.ui.test.hasScrollToNodeAction
import androidx.compose.ui.test.hasText
import androidx.compose.ui.test.onAllNodesWithText
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.test.performScrollToNode
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.ExperimentalCoroutinesApi
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.runBlocking
import kotlinx.coroutines.test.TestCoroutineScheduler
import kotlinx.coroutines.test.UnconfinedTestDispatcher
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.GatedSecretKeyStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.SecretKeyStore
import life.neurone.core.common.SecretKeyUnavailableException
import life.neurone.core.common.UUID
import life.neurone.core.models.HelmetRefusalCause
import life.neurone.core.models.UploadCheck
import life.neurone.core.profile.ProfileScopedKeyValueStore
import life.neurone.core.profile.Whose
import life.neurone.core.protocol.GattUuidStrings
import life.neurone.core.protocol.NPAudioEntrainmentParams
import life.neurone.core.protocol.NPCompositeLayer
import life.neurone.core.protocol.NPCompositeProtocol
import life.neurone.core.protocol.NPIndividualProfile
import life.neurone.core.protocol.NPModalityParams
import life.neurone.core.protocol.NPProtocolDefinition
import life.neurone.core.protocol.NPProtocolEntry
import life.neurone.core.protocol.NPProtocolModality
import life.neurone.core.protocol.NPTimingMode
import life.neurone.core.protocol.PersistedKeys
import life.neurone.core.protocol.SaveResult
import life.neurone.core.protocol.familyKey
import life.neurone.core.protocol.name
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.shared.ble.AdapterState
import life.neurone.shared.ble.BleCentral
import life.neurone.shared.ble.BleCentralListener
import life.neurone.shared.ble.ConnectionState
import life.neurone.shared.migration.EraseStep
import life.neurone.shared.resources.*
import life.neurone.shared.ui.AppTab
import life.neurone.shared.ui.NeurOneApp
import life.neurone.shared.ui.OnboardingKeys
import life.neurone.shared.ui.helmetRefusalMessages
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource
import org.junit.jupiter.api.Timeout
import java.util.concurrent.TimeUnit
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertIs
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * How an upload ended is recorded whatever becomes of the screen it was sent from (`SWR-UP-02`). The app waits up to ten seconds for the
 * helmet's verdict; before 2026-12-26 that wait was the Session tab's own, so another tab, a turned phone, another profile or a lock ended
 * it, and a protocol the helmet may hold was left to be edited in place. Until the verdict the protocol is kept as it was sent, and an app that
 * ends first marks it used when it is next opened (`OI-UI-KMP-14`).
 *
 * The whole app runs over a fake helmet that says nothing until the test has it decide. The clock is held from the send until the screen
 * has gone: the test library lets a screen settle by running its clock until nothing on it waits, which a wait of the screen's own would
 * run out before anything could happen in it.
 *
 * What a dropped link does to the wait is covered here too: only the helmet that was sent the protocol may answer for it.
 */
@OptIn(ExperimentalCoroutinesApi::class, ExperimentalTestApi::class)
@Timeout(value = 2, unit = TimeUnit.MINUTES)
class UploadOutlivesScreenTest {
    /** A helmet that publishes its report of the last upload (`UPLOAD_CHECK`). It takes every upload and has [report] to say of it. */
    private class FakeHelmet : BleCentral {
        override val adapterState = AdapterState.ON
        /** The bytes of each whole upload, as the helmet receives and hashes them. */
        val received = mutableListOf<ByteArray>()
        /** The report a read is answered with, or null while the helmet does not answer. */
        var report: ByteArray? = null
        /** How often the report was asked for and given. */
        var reportsGiven = 0
        /** What the app's next scan finds. */
        var inRange: () -> Unit = {}

        /** What a test has happen when the first byte of an upload arrives. */
        var onFirstByte: () -> Unit = {}
        private var stream = ByteArray(0)
        private var listener: BleCentralListener? = null
        override fun setListener(listener: BleCentralListener) { this.listener = listener }
        override fun startScan(serviceUuid: UUID) = inRange()
        override fun stopScan() {}
        override fun connect(deviceId: String) {}
        override fun disconnect() {}
        override fun discoverCharacteristics(serviceUuid: UUID, uuids: List<UUID>) {}
        override fun enableNotifications(uuid: UUID) {}
        override fun read(uuid: UUID) {
            when (uuid) {
                // The one-time upload challenge, which the upload waits for (REQ-FWHUB-97 (f)).
                id(GattUuidStrings.UPLOAD_CHALLENGE_ID) -> listener?.onCharacteristicRead(uuid, ByteArray(16) { (0xC3 + it).toByte() })
                id(GattUuidStrings.UPLOAD_CHECK_ID) -> report?.let { reportsGiven++; listener?.onCharacteristicRead(uuid, it) }
            }
        }
        // The upload is one stream: a 4-byte little-endian length, then the bytes (np_transport.c).
        override fun write(uuid: UUID, value: ByteArray) {
            if (uuid != id(GattUuidStrings.PROTOCOL_UPLOAD_ID)) return
            if (stream.isEmpty()) onFirstByte()
            stream += value
            if (stream.size < 4) return
            val end = 4 + (0 until 4).sumOf { (stream[it].toInt() and 0xFF) shl (8 * it) }
            if (stream.size < end) return
            received += stream.copyOfRange(4, end)
            stream = stream.copyOfRange(end, stream.size)
        }

        fun accepts() { report = frame(1, 0, received.last()) }
        fun refuses(reason: Int, upload: ByteArray = received.last()) { report = frame(2, reason, upload) }
        /** It accepted a protocol before this one, and has received nothing whole since. */
        fun holdsAnother() { report = frame(1, 0, ByteArray(64) { 5 }) }
        /** It has received nothing since it was switched on. */
        fun holdsNothing() { report = ByteArray(34) }

        private fun frame(status: Int, reason: Int, bytes: ByteArray): ByteArray {
            val hash = UploadCheck.hashOf(bytes)
            return byteArrayOf(status.toByte(), reason.toByte()) + ByteArray(32) { hash.substring(it * 2, it * 2 + 2).toInt(16).toByte() }
        }
    }

    /** The presence gate's key, which the system gives only while the person is present. */
    private class Gated : GatedSecretKeyStore {
        private val real = InMemorySecretKeyStore()
        var present = true
        override val isEnabled = true
        override var isUnlocked = false
            private set
        override suspend fun unlock(reason: String): Boolean { if (present) isUnlocked = true; return present }
        override fun lock() { isUnlocked = false }
        override suspend fun enable(reason: String): Boolean = true
        override fun load(): ByteArray? { if (!isUnlocked) throw SecretKeyUnavailableException("locked"); return real.load() }
        override fun store(key: ByteArray) { if (!isUnlocked) throw SecretKeyUnavailableException("locked"); real.store(key) }
        override fun destroy() = real.destroy()
    }

    /** How the upload ends: what the helmet says once it decides, and whether the family is then used (`SWR-UP-02`). */
    private enum class Outcome(val used: Boolean, val decide: FakeHelmet.() -> Unit) {
        CONFIRMED(true, { accepts() }),
        UNKNOWN(true, { }),
        CONFIRMED_FAILED(false, { refuses(TOO_MANY_COMMANDS) }),
    }

    private val clock = TestCoroutineScheduler()
    private var strings: Map<StringResource, String> = emptyMap()
    private var refusals: Map<HelmetRefusalCause, String> = emptyMap()
    private fun text(r: StringResource) = strings.getValue(r)
    private val read = listOf(
        Res.string.common_back, Res.string.session_choose_protocol_button, Res.string.protocol_menu_protocol_sent_to_hub,
        Res.string.setup_protocol_stored_message, Res.string.presence_unlock_title, Res.string.presence_unlock_button,
        AppTab.SESSION.label, AppTab.HISTORY.label,
    )

    /** Counted up to build every screen again over the same services, as Android does when the phone is turned. */
    private var built by mutableStateOf(0)

    private val mine = NPProtocolEntry.Single(own("Evening audio"))
    private val other = NPProtocolEntry.Single(own("Morning audio"))
    private fun own(name: String) = NPProtocolDefinition(
        name = name,
        timingMode = NPTimingMode.Duration(20 * 60),
        modalities = listOf(NPProtocolModality(params = NPModalityParams.AudioEntrainment(NPAudioEntrainmentParams(eegAdaptive = false, boneConductionPacer = false)))),
    )

    private fun KeyValueStore.beenThroughSetup() {
        putBoolean(PersistedKeys.AGE_CONFIRMED_KEY, true)
        putBoolean(OnboardingKeys.BIPA_ACCEPTED, true)
        putBoolean(OnboardingKeys.CONSENT_SHOWN, true)
    }

    /** One run of the app, without its screens, over what [host] holds from the run before. */
    private fun run(helmet: FakeHelmet, host: KeyValueStore, gate: Gated? = null): AppServices {
        val device = InMemorySecretKeyStore()
        return AppServices(
            platform = object : PlatformServices {
                override val keyValueStore = host
                override val secretKeyStore: SecretKeyStore? = device.takeIf { gate != null }
                override val gatedKeyStore: GatedSecretKeyStore? = gate
                override val bleCentral = helmet
                override val protocolSigner = Ed25519ProtocolSigner()
                override val analyticsBackend = NoOpAnalyticsBackend()
                /** A computer, where the person closes the app after an erase. */
                override val endRunAfterErase: () -> Unit = {}
                @androidx.compose.runtime.Composable
                override fun rememberBleConnectAction(): () -> Unit = {}
            },
            scope = CoroutineScope(SupervisorJob() + UnconfinedTestDispatcher(clock)),
        )
    }

    /**
     * The whole app over [helmet], linked, for a person who has been through setup, consented to treatment and made two protocols of their
     * own. With [gate], behind the presence gate, unlocked.
     */
    private fun ComposeUiTest.start(helmet: FakeHelmet, gate: Gated? = null, host: KeyValueStore = InMemoryKeyValueStore()): AppServices {
        host.putBoolean(PersistedKeys.FIRST_SETUP_KEY, true)
        val services = run(helmet, host, gate)
        setContent {
            strings = read.associateWith { stringResource(it) }
            refusals = helmetRefusalMessages()
            key(built) { NeurOneApp(services) }
        }
        settle()
        services.keyValueStore.beenThroughSetup()
        assertTrue(services.treatmentConsentStore.record(all = true, modalities = emptySet()))
        listOf(mine, other).forEach { assertEquals(SaveResult.Saved, services.protocolLibrary.save(it)) }
        services.join(SERIAL)
        turnThePhone()
        return services
    }

    /** Links the app to the helmet with [serial]. */
    private fun AppServices.join(serial: ByteArray) = gattManager.run {
        onDeviceFound("helmet")
        onConnected("helmet")
        onCharacteristicsDiscovered(setOf(id(GattUuidStrings.UPLOAD_CHECK_ID)))
        // The helmet has answered its encrypted-only serial read on this link, which an upload waits for (REQ-SW03-31).
        onCharacteristicRead(id(GattUuidStrings.DEVICE_SERIAL_ID), serial)
    }

    /** The link drops, and the app joins the first helmet its next scan finds: the one with [serial], which has [report] to say of the last upload it took. */
    private fun ComposeUiTest.dropAndJoin(services: AppServices, helmet: FakeHelmet, serial: ByteArray, report: FakeHelmet.() -> Unit) {
        helmet.inRange = {
            helmet.report()
            services.join(serial)
        }
        services.gattManager.onDisconnected("helmet")
        assertEquals(ConnectionState.DISCONNECTED, services.gattManager.connectionState.value)
        pass(3_000)
        assertEquals(ConnectionState.CONNECTED, services.gattManager.connectionState.value)
    }

    /** Moves the app's clock and the screens' on together, by about [millis]. */
    private fun ComposeUiTest.pass(millis: Long) {
        repeat((millis / FRAME).toInt()) {
            clock.advanceTimeBy(FRAME)
            clock.runCurrent()
            mainClock.advanceTimeByFrame()
        }
        waitForIdle()
    }

    /** Lets the screens take what was just done: a few frames while the clock is held, and as long as they need while it is not. */
    private fun ComposeUiTest.settle() = if (mainClock.autoAdvance) waitForIdle() else pass(SETTLE)

    private fun ComposeUiTest.hold() { mainClock.autoAdvance = false }

    /** Lets the clock go once the screen that sent the protocol has been told to go: it goes before the clock moves. */
    private fun ComposeUiTest.release() {
        mainClock.autoAdvance = true
        waitForIdle()
    }

    private fun ComposeUiTest.press(words: String, which: Int = 0) {
        onAllNodesWithText(words)[which].performScrollTo().performClick()
        settle()
    }

    /** The warranty owner's page comes first, for each person, while the helmet's owner was never asked. Leaving it answers nothing. */
    private fun ComposeUiTest.leaveTheOwnersPage() = press(text(Res.string.common_back))

    /** Every screen is built again over the same services. */
    private fun ComposeUiTest.turnThePhone() {
        built++
        release()
        leaveTheOwnersPage()
    }

    private fun ComposeUiTest.open(tab: AppTab) {
        onNode(hasText(text(tab.label)) and SemanticsMatcher.expectValue(SemanticsProperties.Role, Role.Tab)).performClick()
        settle()
    }

    /** Someone else on the install, who has been through setup too. */
    private fun someoneElse(services: AppServices): String {
        val next = NPIndividualProfile(name = "Bo")
        assertTrue(services.limitsStore.saveProfile(next))
        ProfileScopedKeyValueStore(services.platform.keyValueStore, EncryptedKeyValueStore.perPersonKeys()) { Whose.Profile(next.id) }.beenThroughSetup()
        return next.id
    }

    /** Someone else opens their profile. */
    private fun ComposeUiTest.handOver(services: AppServices) {
        services.limitsStore.setActiveProfile(someoneElse(services))
        release()
        leaveTheOwnersPage()
    }

    /** The presence gate locks, and the person is not there to unlock it. */
    private fun ComposeUiTest.lock(services: AppServices, gate: Gated) {
        gate.present = false
        services.presenceLock!!.lock()
        settle()
        onNodeWithText(text(Res.string.presence_unlock_title)).assertExists()
    }

    /** Sends [protocol] from the menu, for use without a phone if [autonomous], and holds the clock from there. */
    private fun ComposeUiTest.send(protocol: NPProtocolEntry, autonomous: Boolean = false) {
        // The Session screen's own button, then the Autonomous card's below it, which has the same words.
        press(text(Res.string.session_choose_protocol_button), which = if (autonomous) 1 else 0)
        onNode(hasScrollToNodeAction()).performScrollToNode(hasText(protocol.name))
        settle()
        hold()
        onNodeWithText(protocol.name).performClick()
        settle()
    }

    /** Whether any of [words] comes on the screen within [millis]. */
    private fun ComposeUiTest.says(vararg words: String, millis: Long = 20_000): Boolean {
        val said = SemanticsMatcher("says any of the words") { node -> node.config.getOrNull(SemanticsProperties.Text).orEmpty().any { it.text in words } }
        repeat((millis / SETTLE).toInt()) {
            if (onAllNodes(said).fetchSemanticsNodes().isNotEmpty()) return true
            pass(SETTLE)
        }
        return false
    }

    /** Whether the app says, before the wait is over and for a while after, that the upload failed, whatever the reason it gives. */
    private fun ComposeUiTest.saysItFailed() = says(*refusals.values.toTypedArray())

    private fun AppServices.used(protocol: NPProtocolEntry) = protocolLibrary.isUsed(protocol)

    /** Has the person save a change to the protocol they sent, in place. */
    private fun AppServices.edit() = protocolLibrary.save(NPProtocolEntry.Single(mine.protocol.copy(name = "Evening audio, changed")))

    /**
     * Sends the person's own protocol, has [meanwhile] happen before the helmet has decided, has it decide [outcome], and lets the wait end.
     * Until then an edit of the protocol in place is refused. After it the family is used or not as [outcome] says, and the edit is refused or
     * taken to match.
     */
    private fun afterSending(outcome: Outcome, meanwhile: ComposeUiTest.(AppServices) -> Unit) = runComposeUiTest {
        val helmet = FakeHelmet()
        val services = start(helmet)
        send(mine)
        assertEquals(1, helmet.received.size, "the helmet has the whole protocol")
        pass(1_000)

        meanwhile(services)
        assertFalse(services.used(mine), "not used before the outcome is known: the flag is never cleared, so a failure could not be undone")
        assertIs<SaveResult.RefusedFamilyUsed>(services.edit(), "and kept as it was sent, because the helmet may hold it")

        outcome.decide(helmet)
        pass(30_000)
        assertEquals(outcome.used, services.used(mine), "$outcome")
        if (outcome != Outcome.UNKNOWN) assertTrue(helmet.reportsGiven > 0, "the app was still asking when the helmet decided")
        val edited = services.edit()
        if (outcome.used) assertIs<SaveResult.RefusedFamilyUsed>(edited) else assertEquals(SaveResult.Saved, edited)
        assertFalse(services.used(other), "only the family that was sent")
    }

    // The screen stays: what the app did all along.

    // @verifies SWR-UP-02
    @Test fun staying_on_the_tab_a_confirmed_upload_is_used() = afterSending(Outcome.CONFIRMED) {}

    // @verifies SWR-UP-02
    @Test fun staying_on_the_tab_an_unknown_upload_is_used() = afterSending(Outcome.UNKNOWN) {}

    // @verifies SWR-UP-02
    @Test fun staying_on_the_tab_a_failed_upload_is_not_used() = afterSending(Outcome.CONFIRMED_FAILED) {}

    // Another tab is opened.

    // @verifies SWR-UP-02
    @Test fun leaving_the_tab_a_confirmed_upload_is_used() = afterSending(Outcome.CONFIRMED) { open(AppTab.HISTORY) }

    // @verifies SWR-UP-02
    @Test fun leaving_the_tab_an_unknown_upload_is_used() = afterSending(Outcome.UNKNOWN) { open(AppTab.HISTORY) }

    // @verifies SWR-UP-02
    @Test fun leaving_the_tab_a_failed_upload_is_not_used() = afterSending(Outcome.CONFIRMED_FAILED) { open(AppTab.HISTORY) }

    // Every screen is built again.

    // @verifies SWR-UP-02
    @Test fun turning_the_phone_a_confirmed_upload_is_used() = afterSending(Outcome.CONFIRMED) { turnThePhone() }

    // @verifies SWR-UP-02
    @Test fun turning_the_phone_an_unknown_upload_is_used() = afterSending(Outcome.UNKNOWN) { turnThePhone() }

    // @verifies SWR-UP-02
    @Test fun turning_the_phone_a_failed_upload_is_not_used() = afterSending(Outcome.CONFIRMED_FAILED) { turnThePhone() }

    // Another person opens their profile. The protocols and the used flag are the install's, and the flag names nobody, so it is set whoever is open.

    // @verifies SWR-UP-02 SWR-WO-02
    @Test fun switching_profile_a_confirmed_upload_is_used() = afterSending(Outcome.CONFIRMED) { handOver(it) }

    // @verifies SWR-UP-02 SWR-WO-02
    @Test fun switching_profile_an_unknown_upload_is_used() = afterSending(Outcome.UNKNOWN) { handOver(it) }

    // @verifies SWR-UP-02 SWR-WO-02
    @Test fun switching_profile_a_failed_upload_is_not_used() = afterSending(Outcome.CONFIRMED_FAILED) { handOver(it) }

    // The presence gate locks. The library cannot be read or written until the unlock, and the use is not lost.

    /** As [afterSending], with the app locked from before the helmet decides until after the wait has ended. */
    private fun lockedDuringTheWait(outcome: Outcome) = runComposeUiTest {
        val helmet = FakeHelmet()
        val gate = Gated()
        val services = start(helmet, gate)
        send(mine, autonomous = true)
        assertEquals(1, helmet.received.size)
        pass(1_000)

        lock(services, gate)
        outcome.decide(helmet)
        pass(30_000)
        assertNull(services.uploadRecorder.notice.value, "what the person would be told is not held while locked")

        gate.present = true
        onNodeWithText(text(Res.string.presence_unlock_button)).performClick()
        settle()
        assertTrue(services.presenceLock!!.isUnlocked)
        assertEquals(outcome.used, services.used(mine), "$outcome")
        assertFalse(services.used(other))
    }

    // @verifies SWR-UP-02 REQ-PRES-01#b REQ-PRES-01#d
    @Test fun locked_during_the_wait_a_confirmed_upload_is_used_at_the_unlock() = lockedDuringTheWait(Outcome.CONFIRMED)

    // @verifies SWR-UP-02 REQ-PRES-01#b REQ-PRES-01#d
    @Test fun locked_during_the_wait_an_unknown_upload_is_used_at_the_unlock() = lockedDuringTheWait(Outcome.UNKNOWN)

    // @verifies SWR-UP-02 REQ-PRES-01#d
    @Test fun locked_during_the_wait_a_failed_upload_is_not_used_after_the_unlock() = lockedDuringTheWait(Outcome.CONFIRMED_FAILED)

    // The app ends: the system ends it, it crashes, or the person closes a computer's window.

    // @verifies SWR-UP-02
    @Test fun an_upload_is_recorded_before_its_first_byte_goes_out_and_until_the_helmet_answers() = runComposeUiTest {
        val helmet = FakeHelmet()
        val host = InMemoryKeyValueStore()
        val services = start(helmet, host = host)
        var atTheFirstByte: String? = null
        helmet.onFirstByte = { atTheFirstByte = host.getString(PENDING) }
        assertNull(host.getString(PENDING))
        send(mine)
        assertEquals("""[{"familyId":"${mine.familyKey()}"}]""", atTheFirstByte, "the family's ID and nothing else")
        assertEquals(atTheFirstByte, host.getString(PENDING))

        helmet.refuses(TOO_MANY_COMMANDS)
        pass(1_000)
        assertNull(host.getString(PENDING), "the outcome is known")
        assertFalse(services.used(mine))
    }

    // A composite is sent as one protocol and has a family of its own.
    // @verifies SWR-UP-02
    @Test fun a_composite_is_recorded_under_its_own_family() = runComposeUiTest {
        val helmet = FakeHelmet()
        val host = InMemoryKeyValueStore()
        val services = start(helmet, host = host)
        val both = NPProtocolEntry.Composite(NPCompositeProtocol(name = "Evening and morning", layers = listOf(NPCompositeLayer(mine.name))))
        assertEquals(SaveResult.Saved, services.protocolLibrary.save(both))
        send(both)
        assertEquals("""[{"familyId":"${both.familyKey()}"}]""", host.getString(PENDING))
        helmet.accepts()
        pass(1_000)
        assertNull(host.getString(PENDING))
        assertTrue(services.used(both))
    }

    // @verifies SWR-UP-02
    @Test fun an_app_that_ends_during_the_wait_has_the_family_used_when_it_is_next_opened() = runComposeUiTest {
        val host = InMemoryKeyValueStore()
        start(FakeHelmet(), host = host)
        send(mine)
        pass(1_000)

        val next = run(FakeHelmet(), host)
        assertTrue(next.used(mine), "the helmet may hold it")
        assertFalse(next.used(other), "only the family that was sent")
        assertIs<SaveResult.RefusedFamilyUsed>(next.edit())
        assertNull(host.getString(PENDING), "settled")
    }

    // The helmet does not hold what never went out, or went out in part.

    private fun cutShort(end: (AppServices) -> Unit) = runComposeUiTest {
        val helmet = FakeHelmet()
        val host = InMemoryKeyValueStore()
        val services = start(helmet, host = host)
        var recorded: String? = null
        helmet.onFirstByte = { recorded = host.getString(PENDING); end(services) }
        send(mine)
        assertNotNull(recorded, "control: it was recorded, and its first byte went out")
        assertTrue(helmet.received.isEmpty(), "control: the rest did not")
        assertNull(host.getString(PENDING))
        assertEquals(SaveResult.Saved, services.edit())
        pass(30_000)
        assertFalse(services.used(mine), "nor once the time for an answer has passed")
        assertFalse(run(FakeHelmet(), host).used(mine), "nor after a restart")
    }

    // @verifies SWR-UP-02
    @Test fun an_upload_cut_short_by_the_link_leaves_the_protocol_free() = cutShort { it.gattManager.onDisconnected("helmet") }

    // @verifies SWR-UP-02
    @Test fun an_upload_cut_short_by_an_error_leaves_the_protocol_free() = cutShort { throw IllegalStateException("the radio failed") }

    // @verifies SWR-UP-02
    @Test fun nothing_goes_out_if_the_upload_cannot_be_recorded() = runComposeUiTest {
        val helmet = FakeHelmet()
        val kept = InMemoryKeyValueStore()
        val full = "the disk is full"
        val services = start(helmet, host = object : KeyValueStore by kept {
            // The desktop's file: what it could not write stays in memory and goes out with the next write.
            override fun putString(key: String, value: String) {
                kept.putString(key, value)
                if (key == PENDING) throw IllegalStateException(full)
            }
        })
        var begun = false
        helmet.onFirstByte = { begun = true }
        send(mine)
        assertTrue(says(full), "the send came as far as the record, and the person is told")
        assertFalse(begun)
        assertEquals(SaveResult.Saved, services.edit())
        assertFalse(run(FakeHelmet(), kept).used(mine), "nor after a restart")
    }

    // The person erases a computer. Its run goes on until they close the app, and the wait for the helmet goes on with it.

    // @verifies SWR-UP-02 SWR-MG-17#c
    @Test fun an_erase_during_the_wait_is_not_followed_by_a_record_in_the_emptied_store() = runComposeUiTest {
        val helmet = FakeHelmet()
        val services = start(helmet)
        send(mine)
        pass(1_000)
        open(AppTab.HISTORY)
        assertNotNull(services.platform.keyValueStore.getString(PENDING), "there is a record to erase")

        runBlocking { services.eraseDevice!!.erase() }
        assertIs<EraseStep.Done>(services.eraseDevice!!.step.value)
        // As after a lock and an unlock: the library has read the emptied store, so it no longer knows the family is marked and would write it.
        services.protocolLibrary.reloadFromStorage()
        helmet.accepts()
        pass(30_000)
        listOf(PENDING, "np.used-families", "np.archived-families", "np.clone-sources").forEach { assertNull(services.platform.keyValueStore.getString(it), it) }
    }

    // An erase settles the upload before it asks the analytics relay. The app can be closed while it waits for the relay, with nothing deleted yet.
    // @verifies SWR-UP-02
    @Test fun an_erase_that_got_no_further_leaves_the_upload_used_whatever_the_helmet_then_says() = runComposeUiTest {
        val helmet = FakeHelmet()
        val services = start(helmet)
        send(mine)
        services.uploadRecorder.settle()
        assertTrue(services.used(mine), "not known to have failed")
        helmet.refuses(TOO_MANY_COMMANDS)
        assertTrue(says(refused()))
        assertTrue(services.used(mine), "the flag is never cleared")
    }

    // @verifies SWR-UP-02 REQ-SW03-31#a
    @Test fun an_erase_given_up_after_a_refused_write_leaves_the_upload_not_used() = runComposeUiTest {
        val services = start(FakeHelmet())
        send(mine)
        services.gattManager.onCharacteristicWriteFailed(id(GattUuidStrings.PROTOCOL_UPLOAD_ID))
        services.uploadRecorder.settle()
        assertTrue(says(refusals.getValue(HelmetRefusalCause.OTHER)))
        assertFalse(services.used(mine), "the person is told the helmet does not have it")
        assertEquals(SaveResult.Saved, services.edit(), "and it can be changed again")
    }

    // Another protocol is sent before the first is answered. The helmet keeps one report, of the last bytes it received.

    /** Sends both protocols, one after the other, and has the helmet [decide] while the app waits for both. */
    private fun afterSendingBoth(decide: FakeHelmet.() -> Unit, then: ComposeUiTest.(AppServices) -> Unit) = runComposeUiTest {
        val helmet = FakeHelmet()
        val services = start(helmet)
        send(mine)
        pass(1_000)
        release()
        send(other)
        assertEquals(2, helmet.received.size)
        assertFalse(services.used(mine), "the first is still waited for")
        helmet.decide()
        then(services)
    }

    // The helmet refuses the second because it runs the first. That is no answer to the first, which it may hold.
    // @verifies SWR-UP-02
    @Test fun the_answer_to_a_second_upload_does_not_decide_the_first() = afterSendingBoth({ refuses(SESSION_ACTIVE) }) {
        assertTrue(says(refusals.getValue(HelmetRefusalCause.SESSION_ACTIVE)), "of the second")
        pass(30_000)
        assertTrue(it.used(mine), "unknown, so used")
        assertFalse(it.used(other), "refused")
    }

    // The message names no protocol, so the person would take it for the one they sent last.
    // @verifies SWR-UP-02
    @Test fun the_first_uploads_own_answer_still_decides_it_and_is_not_said() = afterSendingBoth({ refuses(TOO_MANY_COMMANDS, upload = received.first()) }) {
        assertFalse(says(refused()))
        assertFalse(it.used(mine), "refused")
    }

    // The link drops after the send, and the app joins the first helmet it finds. Only the helmet that was sent the protocol may answer for it.

    /** Sends the person's own protocol, and drops the link before the helmet has decided. The app joins the helmet with [serial], which has [report] to say. */
    private fun afterTheLinkDrops(serial: ByteArray, report: FakeHelmet.() -> Unit, then: ComposeUiTest.(AppServices) -> Unit) = runComposeUiTest {
        val helmet = FakeHelmet()
        val services = start(helmet)
        send(mine)
        assertEquals(1, helmet.received.size)
        pass(1_000)
        dropAndJoin(services, helmet, serial, report)
        then(services)
        assertTrue(helmet.reportsGiven > 0, "the app asked the helmet it joined")
    }

    // @verifies SWR-UP-02
    @Test fun another_helmet_does_not_answer_for_the_one_that_was_sent_the_protocol() = afterTheLinkDrops(ANOTHER_SERIAL, { holdsAnother() }) {
        val toldItFailed = saysItFailed()
        assertTrue(it.used(mine), "the helmet that was sent the protocol may hold it")
        assertFalse(toldItFailed, "that helmet has not answered")
    }

    // @verifies SWR-UP-02
    @Test fun the_same_helmet_back_with_the_sent_hash_confirms_the_upload() = afterTheLinkDrops(SERIAL, { accepts() }) {
        assertFalse(saysItFailed())
        assertTrue(it.used(mine))
    }

    // The upload was cut short, so the helmet still reports the protocol it took before.
    // @verifies SWR-UP-02
    @Test fun the_same_helmet_back_with_another_hash_is_a_failed_upload() = afterTheLinkDrops(SERIAL, { holdsAnother() }) {
        assertTrue(says(refusals.getValue(HelmetRefusalCause.UNMATCHED)))
        assertFalse(it.used(mine))
        assertEquals(SaveResult.Saved, it.edit(), "and it can be changed again")
    }

    // @verifies SWR-UP-02
    @Test fun the_same_helmet_back_with_nothing_received_is_no_answer() = afterTheLinkDrops(SERIAL, { holdsNothing() }) {
        assertFalse(saysItFailed())
        assertTrue(it.used(mine), "it may have run the protocol before it was switched off")
    }

    // Bluetooth refused a write of the upload, and the helmet has nothing to report.
    // @verifies SWR-UP-02 REQ-SW03-31#a
    @Test fun an_upload_the_link_refused_is_said_to_have_failed_and_is_not_used() = runComposeUiTest {
        val host = InMemoryKeyValueStore()
        val services = start(FakeHelmet(), host = host)
        send(mine)
        services.gattManager.onCharacteristicWriteFailed(id(GattUuidStrings.PROTOCOL_UPLOAD_ID))
        assertTrue(says(refusals.getValue(HelmetRefusalCause.OTHER)))
        assertFalse(services.used(mine), "the person is told the helmet does not have it")
        assertEquals(SaveResult.Saved, services.edit(), "and it can be changed again")
        assertNull(host.getString(PENDING), "nor is it used after a restart")
    }

    /** Sends both protocols, one after the other, to a helmet that answers neither. Bluetooth refuses a write of the first or of the second. */
    private fun afterSendingBothWithOneRefused(refuseFirst: Boolean) = runComposeUiTest {
        val services = start(FakeHelmet())
        val refuse = { services.gattManager.onCharacteristicWriteFailed(id(GattUuidStrings.PROTOCOL_UPLOAD_ID)) }
        send(mine)
        if (refuseFirst) refuse()
        pass(1_000)
        release()
        send(other)
        if (!refuseFirst) refuse()
        pass(30_000)
        assertEquals(!refuseFirst, services.used(mine))
        assertEquals(refuseFirst, services.used(other))
    }

    // @verifies SWR-UP-02 REQ-SW03-31#a
    @Test fun a_refused_write_of_the_first_upload_does_not_fail_the_second() = afterSendingBothWithOneRefused(refuseFirst = true)

    // @verifies SWR-UP-02 REQ-SW03-31#a
    @Test fun a_refused_write_of_the_second_upload_does_not_fail_the_first() = afterSendingBothWithOneRefused(refuseFirst = false)

    // What the helmet decided is said on the Session tab.

    /** Sends the person's own protocol, has [meanwhile] happen, has the helmet decide, and looks for [words] on the Session tab [back] brings up. */
    private fun told(
        words: () -> String,
        decide: FakeHelmet.() -> Unit,
        autonomous: Boolean = false,
        meanwhile: ComposeUiTest.() -> Unit = {},
        back: ComposeUiTest.() -> Unit = {},
    ) = runComposeUiTest {
        val helmet = FakeHelmet()
        start(helmet)
        send(mine, autonomous)
        assertEquals(1, helmet.received.size)
        pass(1_000)
        meanwhile()
        // The message is on the screen for four seconds, which a clock let go would run out.
        hold()
        helmet.decide()
        pass(1_000)
        back()
        assertTrue(says(words()), "said on the Session tab: ${words()}")
    }

    private fun refused() = refusals.getValue(HelmetRefusalCause.TOO_MANY_COMMANDS)
    private fun stored() = text(Res.string.setup_protocol_stored_message)
    private val refuses: FakeHelmet.() -> Unit = { refuses(TOO_MANY_COMMANDS) }
    private val accepts: FakeHelmet.() -> Unit = { accepts() }

    // @verifies SWR-UP-02 SWR-HV-08
    @Test fun a_refusal_is_said_on_the_tab() = told({ refusals.getValue(HelmetRefusalCause.HARDWARE_VERSION) }, { refuses(ANOTHER_HARDWARE_VERSION) })

    // @verifies SWR-UP-02
    @Test fun a_refusal_is_said_after_the_phone_is_turned() = told(::refused, refuses, meanwhile = { turnThePhone() })

    // @verifies SWR-UP-02
    @Test fun a_refusal_is_said_on_coming_back_to_the_tab() =
        told(::refused, refuses, meanwhile = { open(AppTab.HISTORY) }, back = { open(AppTab.SESSION) })

    // @verifies SWR-UP-02
    @Test fun an_autonomous_program_is_said_to_be_stored_on_the_tab() = told(::stored, accepts, autonomous = true)

    // @verifies SWR-UP-02
    @Test fun an_autonomous_program_is_said_to_be_stored_after_the_phone_is_turned() =
        told(::stored, accepts, autonomous = true, meanwhile = { turnThePhone() })

    // @verifies SWR-UP-02
    @Test fun an_autonomous_program_is_said_to_be_stored_on_coming_back_to_the_tab() =
        told(::stored, accepts, autonomous = true, meanwhile = { open(AppTab.HISTORY) }, back = { open(AppTab.SESSION) })

    // @verifies SWR-UP-02
    @Test fun an_upload_for_use_with_the_phone_is_not_said_to_be_stored() = runComposeUiTest {
        val helmet = FakeHelmet()
        start(helmet)
        send(mine)
        helmet.accepts()
        assertFalse(says(stored()))
        assertTrue(helmet.reportsGiven > 0)
    }

    // @verifies SWR-UP-02 REQ-SW03-31#a
    @Test fun an_autonomous_program_the_link_refused_is_not_said_to_be_stored() = runComposeUiTest {
        val services = start(FakeHelmet())
        send(mine, autonomous = true)
        services.gattManager.onCharacteristicWriteFailed(id(GattUuidStrings.PROTOCOL_UPLOAD_ID))
        assertTrue(says(refusals.getValue(HelmetRefusalCause.OTHER)), "no answer, and the helmet never had it")
        assertFalse(says(stored()))
    }

    // It is told once, in full: again if the screen went before the message had its time, and not again after that.

    // @verifies SWR-UP-02
    @Test fun a_refusal_cut_short_is_said_again_and_one_said_in_full_is_not() = runComposeUiTest {
        val helmet = FakeHelmet()
        val services = start(helmet)
        send(mine)
        helmet.refuses(TOO_MANY_COMMANDS)
        assertTrue(says(refused()))

        open(AppTab.HISTORY)
        assertFalse(says(refused(), millis = 1_000))
        open(AppTab.SESSION)
        assertTrue(says(refused()), "the message was cut short")

        pass(10_000)
        assertNull(services.uploadRecorder.notice.value, "it had its time")
    }

    // It is told to the person who sent the protocol and to nobody else, and is not held while locked.

    /** Sends the person's own protocol, opens another tab, and has the helmet refuse it: the person is still to be told. */
    private fun ComposeUiTest.refusedOnAnotherTab(helmet: FakeHelmet, services: AppServices) {
        send(mine)
        open(AppTab.HISTORY)
        helmet.refuses(TOO_MANY_COMMANDS)
        pass(2_000)
        assertNotNull(services.uploadRecorder.notice.value)
    }

    // @verifies SWR-UP-02 REQ-SW03-47#a
    @Test fun the_next_person_is_not_told_what_was_waiting_to_be_said() = runComposeUiTest {
        val helmet = FakeHelmet()
        val services = start(helmet)
        refusedOnAnotherTab(helmet, services)
        services.limitsStore.setActiveProfile(someoneElse(services))
        assertNull(services.uploadRecorder.notice.value)
    }

    // @verifies SWR-UP-02 REQ-SW03-47#a
    @Test fun the_next_person_is_not_told_what_the_helmet_then_decided() = runComposeUiTest {
        val helmet = FakeHelmet()
        val services = start(helmet)
        send(mine)
        pass(1_000)
        handOver(services)
        helmet.refuses(TOO_MANY_COMMANDS)
        open(AppTab.SESSION)
        hold()
        assertFalse(says(refused()))
        assertTrue(helmet.reportsGiven > 0, "the app was still asking when the helmet decided")
    }

    // The profile can change while the app reads the helmet's upload challenge, before the bytes are sent.
    // @verifies SWR-UP-02 REQ-SW03-47#a
    @Test fun the_next_person_is_not_told_of_an_upload_that_was_under_way() = runComposeUiTest {
        val helmet = FakeHelmet()
        val services = start(helmet)
        val sender = services.openProfile.id
        handOver(services)
        open(AppTab.SESSION)
        hold()
        services.uploadRecorder.follow(mine, sentHash = "0".repeat(64), services.gattManager.beginProtocolUpload(), autonomous = true, sender)
        assertFalse(says(stored()))
        assertTrue(services.used(mine), "no answer, so used all the same")
    }

    // @verifies SWR-UP-02 REQ-PRES-01#d
    @Test fun what_was_waiting_to_be_said_is_not_held_while_locked() = runComposeUiTest {
        val helmet = FakeHelmet()
        val gate = Gated()
        val services = start(helmet, gate)
        refusedOnAnotherTab(helmet, services)
        lock(services, gate)
        assertNull(services.uploadRecorder.notice.value)
    }

    // @verifies SWR-UP-02
    @Test fun what_was_waiting_to_be_said_goes_when_another_protocol_is_sent() = runComposeUiTest {
        val helmet = FakeHelmet()
        val services = start(helmet)
        refusedOnAnotherTab(helmet, services)
        services.uploadRecorder.follow(other, sentHash = "0".repeat(64), services.gattManager.beginProtocolUpload(), autonomous = false, services.openProfile.id)
        assertNull(services.uploadRecorder.notice.value)
    }

    private companion object {
        /** The uploads the helmet has not answered for. */
        const val PENDING = "np.pending-uploads"

        /** One frame of the screens' clock, in milliseconds. */
        const val FRAME = 16L

        /** Long enough for a screen to change, and short beside the ten seconds the app waits. */
        const val SETTLE = 160L

        /** `NP_HUB_ERR_CMD_TOO_MANY`, a refusal the person can act on. */
        const val TOO_MANY_COMMANDS = 8

        /** `NP_HUB_ERR_SESSION_ACTIVE`: a protocol is loaded or running, so another is refused. */
        const val SESSION_ACTIVE = 13

        /** `NP_HUB_ERR_HW_VERSION_MISMATCH`: the protocol was compiled for another hardware version. */
        const val ANOTHER_HARDWARE_VERSION = 27

        /** The device serial of the helmet the protocol is sent to, and of another one. */
        val SERIAL = ByteArray(32) { 7 }
        val ANOTHER_SERIAL = ByteArray(32) { 9 }

        fun id(uuid: String): UUID = UUID.fromString(uuid)
    }
}
