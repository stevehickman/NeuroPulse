package life.neurone.shared

import androidx.compose.runtime.Composable
import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.onNodeWithTag
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.runBlocking
import kotlinx.datetime.LocalDate
import life.neurone.core.common.GatedSecretKeyStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.SecretKeyUnavailableException
import life.neurone.core.protocol.NPLimitsStore
import life.neurone.core.protocol.PersistedKeys
import life.neurone.core.session.CompletedSessionSummary
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.core.session.SessionHistoryStore
import life.neurone.shared.ble.UnavailableBleCentral
import life.neurone.shared.resources.*
import life.neurone.shared.ui.HistoryScreen
import life.neurone.shared.ui.KEPT_APART_CARD_TAG
import life.neurone.shared.ui.NeurOneApp
import life.neurone.shared.ui.OnboardingKeys
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource
import org.junit.jupiter.api.Timeout
import java.util.concurrent.TimeUnit
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * An install that holds several people, wired as the app runs it (`NP-SW-001` `REQ-SW03-47`; the user, 2026-12-09, `OI-PRIV-59`): whose
 * profile is open decides whose state every screen shows and every store keeps, and with none open the app asks for one.
 *
 * Each test ends after two minutes: Compose Multiplatform 1.7's `waitForIdle` has no timeout, so a screen that never settled would hold
 * CI to its six-hour job limit.
 */
@OptIn(ExperimentalTestApi::class)
@Timeout(value = 2, unit = TimeUnit.MINUTES)
class PerProfileWiringTest {
    private val ann = "6f1d3c2a-0b7e-4d52-9a18-2c4e5f607a81"
    private val bo = "0c9e8d7f-1a2b-4c3d-8e5f-6a7b8c9d0e1f"

    private val used = listOf(
        Res.string.profile_open_required, Res.string.setup_title_welcome, Res.string.tab_consumables,
        Res.string.history_kept_apart_title, Res.string.history_kept_apart_adopt,
    )
    private var strings: Map<StringResource, String> = emptyMap()
    private fun text(resource: StringResource): String = strings.getValue(resource)

    private fun services(kv: KeyValueStore, gated: GatedSecretKeyStore? = null) = AppServices(
        platform = object : PlatformServices {
            override val keyValueStore = kv
            override val gatedKeyStore: GatedSecretKeyStore? = gated
            override val secretKeyStore = if (gated != null) InMemorySecretKeyStore() else null
            override val bleCentral = UnavailableBleCentral()
            override val protocolSigner = Ed25519ProtocolSigner()
            override val analyticsBackend = NoOpAnalyticsBackend()
            @Composable
            override fun rememberBleConnectAction(): () -> Unit = {}
        },
        scope = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined),
    )

    /** An install that holds Ann and Bo, with [active] open, or none. */
    private fun twoPeople(active: String?) = InMemoryKeyValueStore().apply {
        putBoolean(PersistedKeys.FIRST_SETUP_KEY, true)
        putString(NPLimitsStore.PROFILES_KEY, """[{"id":"$ann","name":"Ann"},{"id":"$bo","name":"Bo"}]""")
        active?.let { putString(NPLimitsStore.ACTIVE_PROFILE_KEY, it) }
    }

    private fun onboarded(): KeyValueStore.() -> Unit = {
        putBoolean(PersistedKeys.AGE_CONFIRMED_KEY, true)
        putBoolean(OnboardingKeys.BIPA_ACCEPTED, true)
        putBoolean(OnboardingKeys.CONSENT_SHOWN, true)
    }

    private fun summary() = CompletedSessionSummary(
        protocolName = "Alpha", completedAt = LocalDate(2026, 11, 2), durationSeconds = 600,
        averageCoherenceScore = null, rmssdMilliseconds = null, impedancePassCount = 8,
    )

    // @verifies REQ-SW03-47#b
    @Test
    fun withNoProfileOpenTheAppAsksForOneAndChoosingItOpensThatPersonsOwnOnboarding() = runComposeUiTest {
        val app = services(twoPeople(active = null))
        assertNull(app.openProfile.id)
        assertFalse(app.keyValueStore.getBoolean(PersistedKeys.AGE_CONFIRMED_KEY))
        app.keyValueStore.putBoolean(PersistedKeys.AGE_CONFIRMED_KEY, true)
        setContent {
            strings = used.associateWith { stringResource(it) }
            NeurOneApp(app)
        }
        onNodeWithText(text(Res.string.profile_open_required)).assertExists()
        onNodeWithText(text(Res.string.setup_title_welcome)).assertDoesNotExist()
        app.limitsStore.setActiveProfile(bo)
        waitForIdle()
        onNodeWithText(text(Res.string.setup_title_welcome)).assertExists()
        assertFalse(app.keyValueStore.getBoolean(PersistedKeys.AGE_CONFIRMED_KEY), "what was written with no one open is no one's")
    }

    // @verifies REQ-SW03-47#a
    @Test
    fun choosingAnotherProfileShowsThatPersonsOwnStateAndAsksThemAfresh() = runComposeUiTest {
        val kv = twoPeople(active = ann).forThePerson(onboarded())
        val app = services(kv)
        setContent {
            strings = used.associateWith { stringResource(it) }
            NeurOneApp(app)
        }
        onNodeWithText(text(Res.string.tab_consumables)).assertExists()
        app.limitsStore.setActiveProfile(bo)
        waitForIdle()
        onNodeWithText(text(Res.string.setup_title_welcome)).assertExists()
        onNodeWithText(text(Res.string.tab_consumables)).assertDoesNotExist()
        app.limitsStore.setActiveProfile(ann)
        waitForIdle()
        onNodeWithText(text(Res.string.tab_consumables)).assertExists()
    }

    // @verifies REQ-SW03-47#a
    @Test
    fun removingAProfileErasesThatPersonsStateAndTheLastGoneGivesTheInstallAFreshOne() {
        val kv = twoPeople(active = ann).forThePerson(onboarded())
        val app = services(kv)
        app.sessionHistoryStore.record(summary())
        assertTrue(app.removeProfile(ann))
        assertNull(app.openProfile.id)
        app.limitsStore.setActiveProfile(bo)
        assertTrue(app.removeProfile(bo))
        val fresh = app.openProfile.id
        assertNotNull(fresh, "an install is never left with no profile")
        assertEquals(listOf(fresh), app.limitsStore.profiles.map { it.id })
        assertEquals("", app.limitsStore.profiles.single().name, "unnamed until its person names it")
        assertFalse(app.keyValueStore.getBoolean(PersistedKeys.AGE_CONFIRMED_KEY), "its person starts at the age declaration")
        assertTrue(app.sessionHistoryStore.records.isEmpty())
        assertNull(kv.getString(PersistedKeys.SESSION_HISTORY_KEY), "nothing of Ann's is left on the install")
    }

    // @verifies REQ-SW03-47#f
    @Test
    fun theHistoryScreenOffersSessionsFromBeforeProfilesToTheOpenPerson() = runComposeUiTest {
        val kv = InMemoryKeyValueStore()
        SessionHistoryStore(kv).record(summary())
        kv.putString(NPLimitsStore.PROFILES_KEY, """[{"id":"$ann","name":"Ann"},{"id":"$bo","name":"Bo"}]""")
        kv.putString(NPLimitsStore.ACTIVE_PROFILE_KEY, ann)
        val app = services(kv)
        assertTrue(app.sessionHistoryStore.records.isEmpty(), "two profiles held at the upgrade: the history is no one's")
        setContent {
            strings = used.associateWith { stringResource(it) }
            HistoryScreen(app.sessionHistoryStore)
        }
        onNodeWithTag(KEPT_APART_CARD_TAG).assertExists()
        onNodeWithText(text(Res.string.history_kept_apart_adopt)).performClick()
        waitForIdle()
        assertEquals(1, app.sessionHistoryStore.records.size)
        onNodeWithTag(KEPT_APART_CARD_TAG).assertDoesNotExist()
    }

    // A restore writes the profiles under the stores and opens whoever it names, without the change every other switch announces.
    // @verifies REQ-SW03-47#a REQ-NPPS-71#e
    @Test
    fun aRestoreKeepsWhatTheCompilerWarnedOfOnlyForThePersonWhoSentTheProtocol() {
        val kv = twoPeople(active = ann)
        val app = services(kv)
        app.showCompileWarnings(ann, listOf("Ann's"))

        app.reloadAfterRestore()
        assertEquals(ann, app.openProfile.id)
        assertEquals(listOf("Ann's"), app.compileWarnings.value, "her own backup: she is still the one who sent it")

        // A backup that holds no profile: the install is given a first one, and it is opened.
        kv.putString(NPLimitsStore.PROFILES_KEY, "[]")
        kv.remove(NPLimitsStore.ACTIVE_PROFILE_KEY)
        app.reloadAfterRestore()
        assertNotNull(app.openProfile.id)
        assertFalse(app.openProfile.id == ann)
        assertEquals(emptyList(), app.compileWarnings.value)
    }

    /** A gated key that opens when asked. */
    private class Gated : GatedSecretKeyStore {
        private val real = InMemorySecretKeyStore()
        override var isEnabled = true
        override var isUnlocked = false
            private set
        override suspend fun unlock(reason: String): Boolean { isUnlocked = true; return true }
        override fun lock() { isUnlocked = false }
        override suspend fun enable(reason: String): Boolean = true
        override fun load(): ByteArray? { if (!isUnlocked) throw SecretKeyUnavailableException("locked"); return real.load() }
        override fun store(key: ByteArray) { if (!isUnlocked) throw SecretKeyUnavailableException("locked"); real.store(key) }
        override fun destroy() = real.destroy()
    }

    // @verifies REQ-SW03-47#b
    // @verifies REQ-PRES-12#a
    @Test
    fun aSessionThatEndsWhileLockedOnAnInstallWithNoProfileIsKeptForItsFirstProfile() {
        val gated = Gated()
        val app = services(InMemoryKeyValueStore(), gated)
        assertNull(app.openProfile.id, "whose profile is open is not known while locked")
        app.sessionHistoryStore.record(summary())
        runBlocking { check(app.presenceLock!!.unlock("Unlock your health data")) }
        assertNotNull(app.openProfile.id, "the install's first profile is made and opened at the unlock")
        assertEquals(1, app.sessionHistoryStore.records.size, "the session that waited is kept for that profile, not dropped")
    }

    // The gate can close on a restore under way, which cuts it short: what it wrote cannot be read until the person is back.
    // @verifies REQ-SW03-47#b
    @Test
    fun aRestoreTheGateClosedOnIsReadAtTheUnlockWithNoOtherProfileMadeMeanwhile() {
        val app = services(InMemoryKeyValueStore(), Gated())
        val lock = app.presenceLock!!
        runBlocking { check(lock.unlock("Unlock your health data")) }
        // Straight to the store, under every store of the app that is running, as a restore writes.
        app.installStore.putString(NPLimitsStore.PROFILES_KEY, """[{"id":"$ann","name":"Ann"}]""")
        app.installStore.putString(NPLimitsStore.ACTIVE_PROFILE_KEY, ann)
        lock.lock()
        app.reloadAfterRestore()
        runBlocking { check(lock.unlock("Unlock your health data")) }
        assertEquals(ann, app.openProfile.id)
        assertEquals(listOf("Ann"), app.limitsStore.profiles.map { it.name })
    }
}
