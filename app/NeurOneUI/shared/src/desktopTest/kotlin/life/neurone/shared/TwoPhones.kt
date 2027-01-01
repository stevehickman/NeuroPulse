package life.neurone.shared

import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.SemanticsProperties
import androidx.compose.ui.test.ComposeUiTest
import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.SemanticsMatcher
import androidx.compose.ui.test.hasClickAction
import androidx.compose.ui.test.hasSetTextAction
import androidx.compose.ui.test.hasText
import androidx.compose.ui.test.onAllNodesWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.test.performTextInput
import kotlinx.coroutines.CompletableDeferred
import kotlinx.coroutines.channels.Channel
import kotlinx.datetime.LocalDate
import life.neurone.core.analytics.AnalyticsConfig
import life.neurone.core.common.GatedSecretKeyStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.SecretKeyStore
import life.neurone.core.migration.FileStore
import life.neurone.core.migration.Link
import life.neurone.core.migration.LinkTransport
import life.neurone.core.migration.StoredFile
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpResponse
import life.neurone.core.net.HttpTransport
import life.neurone.core.protocol.NPAudioEntrainmentParams
import life.neurone.core.protocol.NPIndividualProfile
import life.neurone.core.protocol.NPModalityParams
import life.neurone.core.protocol.NPPBMChannelElement
import life.neurone.core.protocol.NPProtocolDefinition
import life.neurone.core.protocol.NPProtocolEntry
import life.neurone.core.protocol.NPProtocolModality
import life.neurone.core.protocol.NPTimingMode
import life.neurone.core.protocol.NPWavelengthChannelRule
import life.neurone.core.protocol.name
import life.neurone.core.protocol.PersistedKeys
import life.neurone.core.protocol.SaveResult
import life.neurone.core.session.CompletedSessionSummary
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.shared.ble.BleCentral
import life.neurone.shared.ble.UnavailableBleCentral
import life.neurone.shared.migration.BackupKind
import life.neurone.shared.migration.BackupStep
import life.neurone.shared.migration.FileTransfer
import life.neurone.shared.migration.MigrationBackupModel
import life.neurone.shared.migration.MigrationRestoreModel
import life.neurone.shared.migration.RestoreStep
import life.neurone.shared.migration.Wiped
import life.neurone.shared.ui.AppTab
import life.neurone.shared.ui.MigrationBackupScreen
import life.neurone.shared.ui.MigrationRestoreScreen
import life.neurone.shared.ui.OnboardingKeys
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource
import kotlin.test.assertEquals
import kotlin.test.assertTrue
import kotlin.time.Duration.Companion.seconds
import kotlin.time.TimeSource

// What the tests of a move between two phones share: a host, a way from one phone to the other, a person with something of every kind a
// move carries, and the hands that work the app's screens.

/** A host with only what a test gives it. */
internal open class TestHost(
    override val keyValueStore: KeyValueStore,
    override val secretKeyStore: SecretKeyStore? = null,
    override val linkTransport: LinkTransport? = null,
    override val migrationPlace: MigrationPlace? = null,
    override val bleCentral: BleCentral = UnavailableBleCentral(),
    override val httpTransport: HttpTransport? = null,
    override val analyticsConfig: AnalyticsConfig? = null,
    override val screenKeeper: ScreenKeeper? = null,
    override val endRunAfterErase: (() -> Unit)? = null,
    override val restartAfterErase: ((Wiped) -> Unit)? = null,
    override val migrationFiles: FileStore? = null,
    override val ownerKeyStore: SecretKeyStore? = null,
    override val gatedKeyStore: GatedSecretKeyStore? = null,
    private val fileTransfer: FileTransfer? = null,
) : PlatformServices {
    override val protocolSigner = Ed25519ProtocolSigner()
    override val analyticsBackend = NoOpAnalyticsBackend()

    @Composable
    override fun rememberBleConnectAction(): () -> Unit = {}

    @Composable
    override fun rememberFileTransfer(): FileTransfer? = fileTransfer
}

/** A host's store that can tell what reaches it. */
internal class WatchedStore(private val kept: KeyValueStore = InMemoryKeyValueStore()) : KeyValueStore by kept {
    private val written = mutableListOf<String>()

    /** The keys that are written when [app] saves one more of each thing it keeps. */
    fun writtenBy(app: AppServices): List<String> {
        written.clear()
        app.saveOneMoreOfEach()
        return written.toList()
    }

    override fun putString(key: String, value: String) { written += key; kept.putString(key, value) }
    override fun putInt(key: String, value: Int) { written += key; kept.putInt(key, value) }
    override fun putBoolean(key: String, value: Boolean) { written += key; kept.putBoolean(key, value) }
}

/** The key of a phone that asks for its person's presence before it opens their data. */
internal class Gate(private val kept: SecretKeyStore = InMemorySecretKeyStore()) : GatedSecretKeyStore, SecretKeyStore by kept {
    var personIsThere = true
    override val isUnlocked get() = personIsThere
    override val isEnabled = true
    override suspend fun unlock(reason: String) = personIsThere
    override suspend fun enable(reason: String) = true
    override fun lock() {}
}

/** The relay that has an analytics ID erased at the vendor. It answers when the test lets it. */
internal class Relay : HttpTransport {
    val asked = CompletableDeferred<Unit>()
    val answer = CompletableDeferred<Unit>()
    override suspend fun post(request: HttpRequest): HttpResponse {
        asked.complete(Unit)
        answer.await()
        return HttpResponse(200, emptyMap(), ByteArray(0))
    }
}

/** The app's own files on a phone: one recording. Overwriting it takes until the test says how that ends. */
internal class OneRecording : FileStore {
    private var files = listOf(StoredFile("UHDR/session.edf", 10))
    private var write = CompletableDeferred<Boolean>()
    var isBeingOverwritten = false
        private set

    fun ends(well: Boolean) {
        val ending = write
        write = CompletableDeferred()
        isBeingOverwritten = false
        ending.complete(well)
    }

    /** The recording of a session since. */
    fun isThereAgain() { files = listOf(StoredFile("UHDR/session.edf", 10)) }

    override suspend fun list() = files
    override suspend fun write(path: String, offset: Long, bytes: ByteArray) {
        isBeingOverwritten = true
        check(write.await()) { "the disk is broken" }
    }
    override suspend fun sync(path: String) {}
    override suspend fun delete(path: String) { files = emptyList() }
}

/** Two phones that find each other inside one process (`SWR-MG-10`). The sockets themselves are [LanLinkTransportTest]'s. */
internal class LoopbackTransport : LinkTransport {
    private val arrivals = Channel<Link>(Channel.UNLIMITED)

    override suspend fun accept(): Link = arrivals.receive()

    override suspend fun connect(): Link {
        val there = Channel<ByteArray>(Channel.UNLIMITED)
        val back = Channel<ByteArray>(Channel.UNLIMITED)
        arrivals.send(End(back, there))
        return End(there, back)
    }

    private class End(private val out: Channel<ByteArray>, private val inbox: Channel<ByteArray>) : Link {
        override suspend fun send(bytes: ByteArray) = out.send(bytes)
        override suspend fun receive(): ByteArray? = inbox.receiveCatching().getOrNull()
        override suspend fun close() { out.close() }
    }
}

internal const val MOVE_PASSPHRASE = "a long enough passphrase"

internal fun protocolNamed(name: String) = NPProtocolEntry.Single(
    NPProtocolDefinition(
        name = name,
        timingMode = NPTimingMode.Duration(1_200),
        modalities = listOf(NPProtocolModality(params = NPModalityParams.AudioEntrainment(NPAudioEntrainmentParams(eegAdaptive = false, boneConductionPacer = false)))),
    ),
)

internal fun sessionOf(protocol: String) = CompletedSessionSummary(
    protocolName = protocol, completedAt = LocalDate(2026, 12, 20), durationSeconds = 600,
    averageCoherenceScore = null, rmssdMilliseconds = null, impedancePassCount = 8,
)

internal fun ruleFor(element: NPPBMChannelElement, nm: Double) = NPWavelengthChannelRule(element, nominalNm = nm, minNm = nm - 10, maxNm = nm + 10)

/**
 * The person whose profile is open is Ann, who has been through setup and has a protocol, a session and a wavelength rule: one thing in
 * each item a move carries (`SWR-MG-01`). Written through the app's own stores, so it is sealed where the host seals.
 */
internal fun AppServices.belongsToAnn() {
    keyValueStore.putBoolean(PersistedKeys.FIRST_SETUP_KEY, true)
    keyValueStore.putBoolean(PersistedKeys.AGE_CONFIRMED_KEY, true)
    keyValueStore.putBoolean(OnboardingKeys.BIPA_ACCEPTED, true)
    keyValueStore.putBoolean(OnboardingKeys.CONSENT_SHOWN, true)
    assertTrue(limitsStore.saveProfile(limitsStore.activeProfile!!.copy(name = "Ann")))
    assertEquals(SaveResult.Saved, protocolLibrary.save(protocolNamed("Ann's protocol")))
    sessionHistoryStore.record(sessionOf("Ann's session"))
    assertEquals(emptyList(), wavelengthRulesStore.setChannel(ruleFor(NPPBMChannelElement.LED_808, 815.0)))
}

/** What the running app holds of the four things [belongsToAnn] gives a person, as its screens read them. */
internal data class Held(val people: Set<String>, val protocols: Set<String>, val sessions: Set<String>, val rules: Set<NPPBMChannelElement>)

internal fun AppServices.held() = Held(
    limitsStore.profiles.map { it.name }.toSet(),
    protocolLibrary.userProtocols.map { it.name }.toSet(),
    sessionHistoryStore.records.map { it.protocolName }.toSet(),
    wavelengthRulesStore.editedChannels,
)

/** The next save of each store: a profile, a protocol, a session and a rule more. */
internal fun AppServices.saveOneMoreOfEach() {
    assertTrue(limitsStore.saveProfile(NPIndividualProfile(name = "Bo")))
    assertEquals(SaveResult.Saved, protocolLibrary.save(protocolNamed("A later protocol")))
    sessionHistoryStore.record(sessionOf("A later session"))
    assertEquals(emptyList(), wavelengthRulesStore.setChannel(ruleFor(NPPBMChannelElement.LED_660, 655.0)))
}

/** Back everything of this install's up on [place] for a move to another phone, under [MOVE_PASSPHRASE]. */
internal suspend fun AppServices.backUpForAMove(place: MigrationPlace) {
    val backup = MigrationBackupModel(place, installStore, migrationItems)
    backup.chooseKind(BackupKind.MIGRATE)
    backup.continueToMethod()
    backup.usePassphrase()
    backup.submitPassphrase(MOVE_PASSPHRASE)
    assertTrue(backup.step.value is BackupStep.Done, "the backup was not made: ${backup.step.value}")
}

/** A new phone restores that backup from [place], and says so there, where the old one looks for it. */
internal suspend fun aNewPhoneRestoresFrom(place: MigrationPlace) {
    val restore = MigrationRestoreModel(place, InMemoryKeyValueStore())
    restore.look()
    restore.submitSecret(MOVE_PASSPHRASE)
    assertTrue((restore.step.value as RestoreStep.Done).report.confirmed)
}

/** The app's own words for the strings a test looks for, read inside its composition. */
internal class Words(private vararg val used: StringResource) {
    private var read: Map<StringResource, String> = emptyMap()

    @Composable
    fun Read() { read = used.associateWith { stringResource(it) } }

    operator fun get(string: StringResource) = read.getValue(string)
}

@OptIn(ExperimentalTestApi::class)
internal fun ComposeUiTest.tab(words: Words, tab: AppTab) =
    onNode(hasText(words[tab.label]) and SemanticsMatcher.expectValue(SemanticsProperties.Role, Role.Tab))

@OptIn(ExperimentalTestApi::class)
internal fun ComposeUiTest.press(button: String) {
    onNode(hasText(button) and hasClickAction()).performScrollTo().performClick()
    waitForIdle()
}

@OptIn(ExperimentalTestApi::class)
internal fun ComposeUiTest.type(label: String, text: String) = onNode(hasText(label) and hasSetTextAction()).performTextInput(text)

/**
 * A bundle's key is slow to derive on purpose, and the other phone works beside this one, so what a move leads to is waited for: by the
 * clock on the wall, because `waitUntil` counts frames of the test's clock, and a page takes many times longer to draw than a frame lasts.
 */
@OptIn(ExperimentalTestApi::class)
internal fun ComposeUiTest.waitFor(what: String, met: () -> Boolean) {
    val started = TimeSource.Monotonic.markNow()
    while (!met()) {
        if (started.elapsedNow() > 30.seconds) {
            val shown = onAllNodes(SemanticsMatcher.keyIsDefined(SemanticsProperties.Text)).fetchSemanticsNodes()
                .joinToString(" | ") { node -> node.config[SemanticsProperties.Text].joinToString(" ") { it.text } }
            throw AssertionError("not within 30 s: $what. The screen says: $shown")
        }
        waitForIdle()
        Thread.sleep(5)
    }
}

@OptIn(ExperimentalTestApi::class)
internal fun ComposeUiTest.waitFor(text: String) = waitFor("\"$text\"") { onAllNodesWithText(text).fetchSemanticsNodes().isNotEmpty() }

/** The page of a backup, or of a restore, as the app shows it once it has been asked for in Settings. */
@Composable
internal fun BackupPage(app: AppServices) {
    app.backingUp.begin(null)
    app.backingUp.page.collectAsState().value?.let { MigrationBackupScreen(app, it.model, app.backingUp::leave, held = it) }
}

@Composable
internal fun RestorePage(app: AppServices) {
    app.restoring.begin(null)
    app.restoring.page.collectAsState().value?.let { MigrationRestoreScreen(app, it) }
}
