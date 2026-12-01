package life.neurone.shared

import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.hasSetTextAction
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performTextInput
import androidx.compose.ui.test.performTextReplacement
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.runBlocking
import life.neurone.core.common.GatedSecretKeyStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.PassphraseGatedSecretKeyStore
import life.neurone.core.common.PassphraseResult
import life.neurone.core.common.GatedSecretKeyStore as GatedKey
import life.neurone.core.common.PresenceState
import life.neurone.core.common.SecretKeyStore
import life.neurone.core.common.SecretKeyUnavailableException
import life.neurone.core.common.StorageProtection
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.shared.ble.UnavailableBleCentral
import life.neurone.shared.migration.ScheduledBackup
import life.neurone.shared.resources.*
import life.neurone.shared.ui.NeurOneApp
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertTrue

/** The unlock screen, the lifecycle feed and the backup-first rule for the UHDR presence gate (`NP-APP-PRESENCE-001`, increment 2). */
@OptIn(ExperimentalTestApi::class)
class PresenceGateTest {
    private class Gated(var allow: Boolean = true, override var isEnabled: Boolean = true, var canChange: Boolean = true) : GatedSecretKeyStore {
        private val real = InMemorySecretKeyStore()
        override var isUnlocked = false
            private set
        var prompts = 0
        override suspend fun unlock(reason: String): Boolean { prompts++; if (allow) isUnlocked = true; return allow }
        override fun lock() { isUnlocked = false }
        override suspend fun enable(reason: String): Boolean { if (canChange) isEnabled = true; return canChange }
        override fun load(): ByteArray? { if (!isUnlocked) throw SecretKeyUnavailableException("locked"); return real.load() }
        override fun store(key: ByteArray) { if (!isUnlocked) throw SecretKeyUnavailableException("locked"); real.store(key) }
        override fun destroy() = real.destroy()
    }

    private val foreground = MutableStateFlow(true)
    private var clock = 0L
    private val used = listOf(
        Res.string.presence_unlock_title, Res.string.presence_unlock_failed, Res.string.presence_unlock_button, Res.string.setup_title_welcome,
    )
    private var strings: Map<StringResource, String> = emptyMap()
    private fun text(r: StringResource) = strings.getValue(r)

    private fun services(gated: GatedKey?, host: InMemoryKeyValueStore = InMemoryKeyValueStore(), device: InMemorySecretKeyStore = InMemorySecretKeyStore()) = AppServices(
        platform = object : PlatformServices {
            override val keyValueStore = host
            override val bleCentral = UnavailableBleCentral()
            override val protocolSigner = Ed25519ProtocolSigner()
            override val analyticsBackend = NoOpAnalyticsBackend()
            override val secretKeyStore = device
            override val gatedKeyStore = gated
            override val appInForeground: StateFlow<Boolean> = foreground
            @androidx.compose.runtime.Composable
            override fun rememberBleConnectAction(): () -> Unit = {}
        },
        scope = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined),
        nowMs = { clock },
    )

    // @verifies REQ-PRES-03
    @Test
    fun aColdStartAsksBeforeAnythingIsShown() = runComposeUiTest {
        val gated = Gated()
        val app = services(gated)
        assertEquals(PresenceState.LOCKED, app.presenceLock!!.state.value)
        setContent {
            strings = used.associateWith { stringResource(it) }
            NeurOneApp(app)
        }
        waitForIdle()
        assertEquals(1, gated.prompts, "asked once, at show")
        assertEquals(PresenceState.UNLOCKED, app.presenceLock!!.state.value)
        onNodeWithText(text(Res.string.setup_title_welcome)).assertExists()
    }

    // @verifies REQ-PRES-12#c
    @Test
    fun theUnlockScreenAlwaysSaysThatWhatIsRecordedLockedIsLostIfTheAppCloses() = runComposeUiTest {
        val app = services(Gated(allow = false))
        setContent {
            strings = (used + Res.string.presence_unlock_held_notice).associateWith { stringResource(it) }
            NeurOneApp(app)
        }
        waitForIdle()
        // Nothing is held on this run: the notice is shown anyway, so its presence says nothing about what happened while locked.
        onNodeWithText(text(Res.string.presence_unlock_held_notice)).assertExists()
        onNodeWithText(text(Res.string.setup_title_welcome)).assertDoesNotExist()
    }

    // @verifies REQ-PRES-12#c
    @Test
    fun aPassphraseHostShowsTheSameNotice() = runComposeUiTest {
        val app = passphraseApp()
        setContent {
            strings = (used + Res.string.presence_unlock_held_notice).associateWith { stringResource(it) }
            NeurOneApp(app)
        }
        waitForIdle()
        onNodeWithText(text(Res.string.presence_unlock_held_notice)).assertExists()
    }

    // @verifies REQ-PRES-01#a
    @Test
    fun aRefusedPromptShowsNothingBehindItAndTheButtonAsksAgain() = runComposeUiTest {
        val gated = Gated(allow = false)
        val app = services(gated)
        setContent {
            strings = used.associateWith { stringResource(it) }
            NeurOneApp(app)
        }
        waitForIdle()
        onNodeWithText(text(Res.string.presence_unlock_failed)).assertExists()
        onNodeWithText(text(Res.string.setup_title_welcome)).assertDoesNotExist()

        gated.allow = true
        onNodeWithText(text(Res.string.presence_unlock_button)).performClick()
        waitForIdle()
        assertEquals(2, gated.prompts)
        onNodeWithText(text(Res.string.setup_title_welcome)).assertExists()
    }

    // @verifies REQ-PRES-03
    @Test
    fun theBackgroundTimeoutLocksAgainAndAShortAbsenceDoesNot() = runComposeUiTest {
        val gated = Gated()
        val app = services(gated)
        setContent {
            strings = used.associateWith { stringResource(it) }
            NeurOneApp(app)
        }
        waitForIdle()
        assertTrue(app.presenceLock!!.isUnlocked)

        foreground.value = false
        waitForIdle()
        clock += app.presenceLock!!.backgroundTimeoutMs - 1
        foreground.value = true
        waitForIdle()
        assertTrue(app.presenceLock!!.isUnlocked, "back inside the timeout")

        foreground.value = false
        waitForIdle()
        clock += app.presenceLock!!.backgroundTimeoutMs
        foreground.value = true
        waitForIdle()
        assertEquals(2, gated.prompts, "asked again after the timeout")
    }

    // @verifies REQ-PRES-08
    @Test
    fun theGateIsNotTurnedOnUntilABackupExists() {
        val host = InMemoryKeyValueStore()
        val gated = Gated(isEnabled = false)
        val app = services(gated, host)
        assertFalse(app.presenceEnabled)
        assertEquals(AppServices.PresenceChange.BACKUP_REQUIRED, runBlocking { app.turnOnPresenceGate() })
        assertFalse(gated.isEnabled, "nothing was changed")

        app.keyValueStore.putString(ScheduledBackup.LAST_KEY, "1")
        assertEquals(AppServices.PresenceChange.CHANGED, runBlocking { app.turnOnPresenceGate() })
        assertTrue(app.presenceEnabled)
    }

    // @verifies REQ-PRES-08
    @Test
    fun aHostThatCannotTurnItOnLeavesTheGateOffAndSaysSo() {
        val host = InMemoryKeyValueStore()
        val gated = Gated(isEnabled = false, canChange = false)
        val app = services(gated, host)
        app.keyValueStore.putString(ScheduledBackup.LAST_KEY, "1")
        assertEquals(AppServices.PresenceChange.REFUSED, runBlocking { app.turnOnPresenceGate() })
        assertFalse(gated.isEnabled)
    }

    // @verifies REQ-PRES-01#a
    @Test
    fun withoutAHostKeyThereIsNoGateAndNothingChanges() = runComposeUiTest {
        val app = services(null)
        assertEquals(null, app.presenceLock)
        assertFalse(app.presenceAvailable)
        setContent {
            strings = used.associateWith { stringResource(it) }
            NeurOneApp(app)
        }
        waitForIdle()
        onNodeWithText(text(Res.string.setup_title_welcome)).assertExists()
    }

    private val longPassphrase = "correct horse battery staple"

    /** A passphrase host whose gate was set up on an earlier run, so this run starts locked. */
    private fun passphraseApp(): AppServices {
        val host = InMemoryKeyValueStore()
        val device = InMemorySecretKeyStore()
        runBlocking { PassphraseGatedSecretKeyStore(host, { device }).setPassphrase(longPassphrase) }
        return services(PassphraseGatedSecretKeyStore(host, { device }), host, device)
    }

    // @verifies REQ-PRES-06
    @Test
    fun aPassphraseHostAsksForThePassphraseSaysWhyAndOpensWithIt() = runComposeUiTest {
        val app = passphraseApp()
        setContent {
            strings = (used + Res.string.presence_passphrase_notice + Res.string.presence_passphrase_wrong).associateWith { stringResource(it) }
            NeurOneApp(app)
        }
        waitForIdle()
        onNodeWithText(text(Res.string.presence_passphrase_notice)).assertExists()
        onNodeWithText(text(Res.string.setup_title_welcome)).assertDoesNotExist()

        onNode(hasSetTextAction()).performTextInput("not the passphrase at all")
        onNodeWithText(text(Res.string.presence_unlock_button)).performClick()
        waitUntil(timeoutMillis = 30_000) { runCatching { onNodeWithText(text(Res.string.presence_passphrase_wrong)).assertExists() }.isSuccess }
        onNodeWithText(text(Res.string.setup_title_welcome)).assertDoesNotExist()

        onNode(hasSetTextAction()).performTextReplacement(longPassphrase)
        onNodeWithText(text(Res.string.presence_unlock_button)).performClick()
        waitUntil(timeoutMillis = 30_000) { runCatching { onNodeWithText(text(Res.string.setup_title_welcome)).assertExists() }.isSuccess }
    }

    // @verifies REQ-PRES-08
    @Test
    fun aPassphraseIsNotAcceptedUntilABackupExistsAndAShortOneIsRefused() {
        val host = InMemoryKeyValueStore()
        val device = InMemorySecretKeyStore()
        val app = services(PassphraseGatedSecretKeyStore(host, { device }), host, device)
        assertEquals(AppServices.PresenceChange.BACKUP_REQUIRED, runBlocking { app.turnOnPresenceGate(longPassphrase) })
        assertFalse(host.getString(PassphraseGatedSecretKeyStore.WRAP_KEY) != null)

        app.keyValueStore.putString(ScheduledBackup.LAST_KEY, "1")
        assertEquals(AppServices.PresenceChange.PASSPHRASE_TOO_SHORT, runBlocking { app.turnOnPresenceGate("short") })
        assertEquals(AppServices.PresenceChange.CHANGED, runBlocking { app.turnOnPresenceGate(longPassphrase) })
        assertTrue(app.presenceEnabled)
        assertEquals(PassphraseResult.OK, runBlocking { app.presencePassphraseKey!!.changePassphrase(longPassphrase, "another long passphrase") })
    }

    // @verifies REQ-PRES-11#b
    @Test
    fun aLostGateFlagStillOpensStorageGatedOverValuesSealedUnderTheGatedKey() {
        val host = InMemoryKeyValueStore()
        val device = InMemorySecretKeyStore()
        val gated = Gated()
        val first = services(gated, host, device)
        assertTrue(runBlocking { first.presenceLock!!.unlock("Unlock") })
        first.keyValueStore.putString("np.session.history", "ten sessions")
        val sealed = host.getString("np.session.history")

        // The next run: the host's flag was lost or misread, the key behind it was not.
        gated.lock()
        gated.isEnabled = false
        val second = services(gated, host, device)
        val lock = kotlin.test.assertNotNull(second.presenceLock, "the sealed values say the gate is on")
        assertEquals(StorageProtection.SEALED, second.storageProtection)
        assertEquals(sealed, host.getString("np.session.history"), "nothing was sealed again under the device key")
        assertTrue(runBlocking { lock.unlock("Unlock") })
        assertEquals("ten sessions", second.keyValueStore.getString("np.session.history"))
    }
}
