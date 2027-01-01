package life.neurone.shared

import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.onNodeWithTag
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.runBlocking
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.GatedSecretKeyStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.SecretKeyUnavailableException
import life.neurone.core.consent.ConsentStore
import life.neurone.core.consent.HeldWithdrawalAlerts
import life.neurone.core.profile.ProfileScopedKeyValueStore
import life.neurone.core.profile.Whose
import life.neurone.core.protocol.NPLimitsStore
import life.neurone.core.protocol.PersistedKeys
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.shared.ble.UnavailableBleCentral
import life.neurone.shared.resources.*
import life.neurone.shared.ui.HELD_WITHDRAWALS_QUESTION_TAG
import life.neurone.shared.ui.HeldWithdrawalsQuestion
import life.neurone.shared.ui.heldWithdrawalsPersonTag
import org.jetbrains.compose.resources.ExperimentalResourceApi
import org.jetbrains.compose.resources.ResourceEnvironment
import org.jetbrains.compose.resources.getString
import org.jetbrains.compose.resources.rememberResourceEnvironment
import org.junit.jupiter.api.Timeout
import java.util.concurrent.TimeUnit
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue
import kotlin.test.fail

/**
 * The app's side of `REQ-SW03-47` (g): a withdrawal made while locked posts the host's reminder in generic words for a week before its
 * erasure window ends; at the unlock the question shows every profile; an answer naming another person keeps the withdrawal for them
 * and the reminder posted; and opening their profile makes it and withdraws the reminder.
 *
 * The words are read in the composition's resource environment: on a runner with no display the system's cannot be read. Each test
 * ends after two minutes, and [awaitTrue] after ten seconds, because Compose Multiplatform 1.7's own waits never give up: `waitUntil`
 * builds its timeout message and waits on, and `waitForIdle` has no timeout, so a regression would hold CI to its six-hour job limit.
 */
@OptIn(ExperimentalTestApi::class, ExperimentalResourceApi::class)
@Timeout(value = 2, unit = TimeUnit.MINUTES)
class HeldWithdrawalsQuestionTest {
    private val ann = "6f1d3c2a-0b7e-4d52-9a18-2c4e5f607a81"
    private val bo = "0c9e8d7f-1a2b-4c3d-8e5f-6a7b8c9d0e1f"

    /** The host's notifications. */
    private class Notifier : ReminderNotifier {
        class Posted(val id: String, val title: String, val subtitle: String, val body: String, val afterSeconds: Long)
        val posted = mutableListOf<Posted>()
        val withdrawn = mutableListOf<String>()
        override fun requestPermission() {}
        override fun show(id: String, title: String, subtitle: String, body: String) {}
        @Synchronized override fun schedule(id: String, title: String, subtitle: String, body: String, afterSeconds: Long) {
            posted += Posted(id, title, subtitle, body, afterSeconds)
        }
        @Synchronized override fun cancel(id: String) { withdrawn += id }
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

    private fun services(notifier: Notifier, environment: ResourceEnvironment) = AppServices(
        platform = object : PlatformServices {
            override val keyValueStore = InMemoryKeyValueStore().apply {
                putBoolean(PersistedKeys.FIRST_SETUP_KEY, true)
                putString(NPLimitsStore.PROFILES_KEY, """[{"id":"$ann","name":"Ann"},{"id":"$bo","name":"Bo"}]""")
                putString(NPLimitsStore.ACTIVE_PROFILE_KEY, ann)
            }
            override val gatedKeyStore: GatedSecretKeyStore = Gated()
            override val secretKeyStore = InMemorySecretKeyStore()
            override val bleCentral = UnavailableBleCentral()
            override val protocolSigner = Ed25519ProtocolSigner()
            override val analyticsBackend = NoOpAnalyticsBackend()
            override val reminderNotifier: ReminderNotifier = notifier
            @Composable
            override fun rememberBleConnectAction(): () -> Unit = {}
        },
        scope = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined),
        textReader = { getString(environment, it) },
    )

    /** Waits for [condition], failing once [seconds] have passed (see the class note on why not `waitUntil`). */
    private fun awaitTrue(what: String, seconds: Long = 10, condition: () -> Boolean) {
        val deadline = System.nanoTime() + seconds * 1_000_000_000L
        while (!condition()) {
            if (System.nanoTime() > deadline) fail("$what: still not so after $seconds s")
            Thread.sleep(10)
        }
    }

    private fun AppServices.heldFor(id: String) =
        ProfileScopedKeyValueStore(installStore, EncryptedKeyValueStore.perPersonKeys()) { Whose.Profile(id) }
            .getString(ConsentStore.HELD_WITHDRAWALS_KEY)

    // @verifies REQ-SW03-47#g
    @Test
    fun aWithdrawalMadeWhileLockedIsPutToWhoeverUnlocksAndOneNamedAsAnothersWaitsForThemWithItsReminder() = runComposeUiTest {
        var environment: ResourceEnvironment? = null
        var asking by mutableStateOf(false)
        lateinit var app: AppServices
        setContent {
            environment = rememberResourceEnvironment()
            if (asking) HeldWithdrawalsQuestion(app)
        }
        val words = checkNotNull(environment) { "the composition gives the environment the words are read in" }
        val notifier = Notifier()
        app = services(notifier, words)
        app.consentStore.revokeResearchAnalytics()
        awaitTrue("the reminder is posted") { synchronized(notifier) { notifier.posted.isNotEmpty() } }
        val posted = synchronized(notifier) { notifier.posted.single() }
        assertEquals(HeldWithdrawalAlerts.AFTER_DAYS * 86_400L, posted.afterSeconds, "a week before the erasure window ends")
        // Generic words only: the app's name, that action is needed, and that a request made while locked waits for an unlock.
        val expected = runBlocking {
            listOf(Res.string.ui_app_title, Res.string.notify_action_required, Res.string.held_request_notify).map { getString(words, it) }
        }
        assertEquals(expected, listOf(posted.title, posted.subtitle, posted.body))

        runBlocking { check(app.presenceLock!!.unlock("Unlock your health data")) }
        runOnIdle { asking = true }
        onNodeWithTag(HELD_WITHDRAWALS_QUESTION_TAG).assertExists()
        onNodeWithText("Ann").assertExists()
        onNodeWithTag(heldWithdrawalsPersonTag(bo)).performClick()
        onNodeWithTag(HELD_WITHDRAWALS_QUESTION_TAG).assertDoesNotExist()

        assertNotNull(app.heldFor(bo), "named as Bo's, it waits in Bo's own state")
        assertNull(app.heldFor(ann))
        assertTrue(synchronized(notifier) { notifier.withdrawn.isEmpty() }, "the reminder stays until the withdrawal is made")

        app.limitsStore.setActiveProfile(bo)
        awaitTrue("the reminder is withdrawn") { synchronized(notifier) { notifier.withdrawn.isNotEmpty() } }
        assertEquals(listOf(posted.id), synchronized(notifier) { notifier.withdrawn.toList() }, "opening Bo's profile makes it")
        assertNull(app.heldFor(bo), "made once, then gone")
        assertTrue(!app.consentStore.askWhoseWithdrawals.value)
    }
}
