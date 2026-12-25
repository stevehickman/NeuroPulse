package life.neurone.shared

import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.semantics.SemanticsProperties
import androidx.compose.ui.test.ComposeUiTest
import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.assertIsEnabled
import androidx.compose.ui.test.assertIsNotEnabled
import androidx.compose.ui.test.onAllNodesWithTag
import androidx.compose.ui.test.onNodeWithContentDescription
import androidx.compose.ui.test.onNodeWithTag
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.runBlocking
import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import life.neurone.core.analytics.GeneralConsentPromptKind
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.GatedSecretKeyStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.ProtectedStorage
import life.neurone.core.common.SecretKeyStore
import life.neurone.core.common.SecretKeyUnavailableException
import life.neurone.core.common.UUID
import life.neurone.core.data.BundleKey
import life.neurone.core.data.BundleKeyDerivation
import life.neurone.core.data.BundleSecretResult
import life.neurone.core.data.KeptKeySealer
import life.neurone.core.data.RecordingArchive
import life.neurone.core.data.SystemRandomSource
import life.neurone.core.protocol.GattSizes
import life.neurone.core.protocol.GattUuidStrings
import life.neurone.core.protocol.PersistedKeys
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.shared.ble.UnavailableBleCentral
import life.neurone.shared.migration.OwnerCodeStep
import life.neurone.shared.migration.OwnerRecoveryCode
import life.neurone.shared.resources.*
import life.neurone.shared.ui.RECOVERY_CODE_TAG
import life.neurone.shared.ui.WarrantyOwnerScreen
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertIs
import kotlin.test.assertNotEquals
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * The warranty owner's recovery code (`REQ-SHDR-10` (q)): made for the owner's own bundle and shown once. The code is never kept; the key
 * made from it is, sealed under the owner's own key and closed until the owner logs in.
 */
@OptIn(ExperimentalTestApi::class)
class OwnerRecoveryCodeTest {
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

    private val host = InMemoryKeyValueStore()

    /** Every name the app has written a text value under, so a test can look through all of them. */
    private val written = mutableSetOf<String>()
    private val recording = object : KeyValueStore by host {
        override fun putString(key: String, value: String) { written += key; host.putString(key, value) }
    }

    private fun services(
        users: SecretKeyStore? = InMemorySecretKeyStore(),
        owner: SecretKeyStore? = InMemorySecretKeyStore(),
        gated: GatedSecretKeyStore? = null,
        blocker: ScreenCaptureBlocker? = null,
    ) = AppServices(
        platform = object : PlatformServices {
            override val keyValueStore = recording
            override val secretKeyStore = users
            override val ownerKeyStore = owner
            override val gatedKeyStore = gated
            override val screenCaptureBlocker = blocker
            override val bleCentral = UnavailableBleCentral()
            override val protocolSigner = Ed25519ProtocolSigner()
            override val analyticsBackend = NoOpAnalyticsBackend()
            @androidx.compose.runtime.Composable
            override fun rememberBleConnectAction(): () -> Unit = {}
        },
        scope = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined),
    )

    private fun OwnerRecoveryCode.shown(): String = assertIs<OwnerCodeStep.ShowCode>(step.value).code
    private fun OwnerRecoveryCode.makeAndSave(): String { make(); return shown().also { runBlocking { confirmSaved() } } }
    private fun sealerOf(app: AppServices): KeptKeySealer? =
        (AppServices::class.java.getDeclaredField("protectedStorage").also { it.isAccessible = true }.get(app) as ProtectedStorage).ownerSealer
    private fun kept(): String? = host.getString(EncryptedKeyValueStore.OWNER_BACKUP_KEY)

    /** The key a person gets by typing [code] on a new phone, from the derivation kept beside the key (a bundle carries it in its header). */
    private fun typed(code: String, kdf: JsonObject): BundleKey {
        val secret = assertIs<BundleSecretResult.Ok>(BundleKeyDerivation.recoveryCodeSecret(code)).secret
        return try { BundleKeyDerivation.deriveKey(secret, kdf) } finally { secret.destroy() }
    }

    /** Whether what [sealing] seals opens with [opening]: two handles to one key. */
    private fun sameKey(sealing: BundleKey, opening: BundleKey): Boolean {
        val plain = "owner".encodeToByteArray()
        val archive = RecordingArchive.seal(plain, sealing, "object", SystemRandomSource)
        return runCatching { RecordingArchive.open(archive, opening, "object") }.getOrNull()
            .let { it is life.neurone.core.data.ArchiveOpened.Ok && it.data.contentEquals(plain) }
    }

    // @verifies REQ-SHDR-10#q
    @Test
    fun theCodeTheOwnerWroteDownMakesTheKeyThatWasKept() {
        val model = services().ownerRecoveryCode
        assertTrue(model.isAvailable)
        assertFalse(model.isMade)
        val code = model.makeAndSave()
        assertEquals(OwnerCodeStep.Idle, model.step.value)
        assertTrue(model.isMade)
        val key = assertNotNull(model.openKey())
        val fromCode = typed(code, key.kdf)
        assertTrue(sameKey(key.key, fromCode), "a bundle sealed with the kept key opens with the code")
        listOf(key.key, fromCode).forEach { it.destroy() }
    }

    // @verifies REQ-SHDR-10#q
    @Test
    fun neitherTheCodeNorItsKeyIsInTheClearAndTheCodeIsInNoStoreAtAll() {
        val app = services()
        val code = app.ownerRecoveryCode.makeAndSave()
        assertTrue(assertNotNull(kept()).startsWith(EncryptedKeyValueStore.PREFIX), "the host holds the record sealed")
        val plainCode = code.filter { it.isLetterOrDigit() }
        fun holdsCode(v: String?) = v.orEmpty().filter { it.isLetterOrDigit() }.contains(plainCode, ignoreCase = true)
        assertNotNull(app.keyValueStore.getString(EncryptedKeyValueStore.OWNER_BACKUP_KEY))
        assertTrue(EncryptedKeyValueStore.OWNER_BACKUP_KEY in written)
        for (name in written) {
            assertFalse(holdsCode(host.getString(name)), "$name as the host holds it")
            assertFalse(holdsCode(app.keyValueStore.getString(name)), "$name as the app opens it")
        }
    }

    // @verifies REQ-SHDR-10#q
    @Test
    fun aCodeNotYetSavedKeepsNothingAndLeavingLeavesAnEarlierCodeStanding() {
        val model = services().ownerRecoveryCode
        model.make()
        assertNull(kept(), "a code only shown is not kept")
        model.discard()
        assertEquals(OwnerCodeStep.Idle, model.step.value)
        runBlocking { model.confirmSaved() }
        assertNull(kept(), "a code that was left cannot be confirmed afterwards")

        model.makeAndSave()
        val first = assertNotNull(kept())
        model.make()
        model.discard()
        assertEquals(first, kept())
    }

    // @verifies REQ-SHDR-10#q
    @Test
    fun aNewCodeReplacesTheKeyOfTheEarlierOne() {
        val model = services().ownerRecoveryCode
        val first = model.makeAndSave()
        val second = model.makeAndSave()
        assertNotEquals(first, second)
        val key = assertNotNull(model.openKey())
        val old = typed(first, key.kdf)
        val new = typed(second, key.kdf)
        assertTrue(sameKey(key.key, new))
        assertFalse(sameKey(key.key, old))
        listOf(key.key, old, new).forEach { it.destroy() }
    }

    // @verifies REQ-SHDR-10#q
    @Test
    fun aRunThatCannotSealOffersNoCodeAndKeepsNone() {
        val model = services(users = null, owner = null).ownerRecoveryCode
        assertFalse(model.isAvailable)
        model.make()
        assertEquals(OwnerCodeStep.Idle, model.step.value)
        assertNull(kept())
    }

    // @verifies REQ-SHDR-10#i
    // @verifies REQ-SHDR-10#q
    @Test
    fun theKeptKeyIsClosedUntilTheOwnerLogsIn() {
        val gated = Gated()
        val users = InMemorySecretKeyStore()
        val owner = InMemorySecretKeyStore()
        val app = services(users, owner, gated)
        val lock = assertNotNull(app.presenceLock)
        check(runBlocking { lock.unlock("Unlock") })
        val model = app.ownerRecoveryCode
        model.makeAndSave()
        val before = assertNotNull(kept())
        val sealedPart = Json.parseToJsonElement(app.keyValueStore.getString(EncryptedKeyValueStore.OWNER_BACKUP_KEY)!!).jsonObject["key"]?.jsonPrimitive?.content

        lock.lock()
        assertFalse(model.isMade)
        assertNull(model.openKey())
        // The store alone would answer absent, so the sealer is asked for itself: it neither opens nor seals while locked.
        val sealer = assertNotNull(sealerOf(app))
        val record = assertNotNull(sealedPart)
        assertNull(sealer.openKept(EncryptedKeyValueStore.OWNER_BACKUP_KEY, record))
        model.make()
        runBlocking { model.confirmSaved() }
        assertEquals(OwnerCodeStep.Failed, model.step.value, "a locked run says the code was not set up")
        assertEquals(before, kept(), "and leaves the earlier key as it was")

        check(runBlocking { lock.unlock("Unlock") })
        assertNotNull(model.openKey()).key.destroy()
    }

    // The app can lock behind a page that is not drawn again until the person returns, so the lock itself ends the code.
    // @verifies REQ-SHDR-10#q
    @Test
    fun aCodeOnShowWhenTheAppLocksIsDestroyedAndTheOwnerIsToldItOpensNothing() {
        val app = services(gated = Gated())
        val lock = assertNotNull(app.presenceLock)
        check(runBlocking { lock.unlock("Unlock") })
        val model = app.ownerRecoveryCode
        model.makeAndSave()
        val earlier = kept()
        model.make()
        lock.lock()
        assertEquals(OwnerCodeStep.Failed, model.step.value)
        check(runBlocking { lock.unlock("Unlock") })
        runBlocking { model.confirmSaved() }
        assertEquals(earlier, kept(), "the abandoned code cannot be confirmed afterwards")
    }

    // The gated branch of the storage set-up once skipped the owner's tier, so with the gate on the owner's values were not sealed or closed.
    // @verifies REQ-SHDR-10#e
    // @verifies REQ-SHDR-10#i
    @Test
    fun withTheGateOnTheOwnersValuesAreSealedUnderTheOwnersKeyAndClosedWhileLocked() {
        val owner = InMemorySecretKeyStore()
        val app = services(InMemorySecretKeyStore(), owner, Gated())
        val lock = assertNotNull(app.presenceLock)
        check(runBlocking { lock.unlock("Unlock") })
        app.warrantyOwnerStore.setOffered("hub-a", "family", offered = false)
        val raw = EncryptedKeyValueStore.warrantyOwnerKeys().mapNotNull { host.getString(it) }
        assertTrue(raw.isNotEmpty())
        assertTrue(raw.all { it.startsWith(EncryptedKeyValueStore.PREFIX) }, "nothing of the owner's is in the clear")
        assertNotNull(owner.load(), "they are sealed under the owner's own key")
        assertEquals(setOf("family"), app.warrantyOwnerStore.withdrawnFamilies("hub-a"))
        lock.lock()
        assertTrue(app.warrantyOwnerStore.withdrawnFamilies("hub-a").isEmpty(), "closed until the owner logs in")
    }

    // The owner's enrolment is closed while locked, so a report that arrives then is applied when the owner logs in.
    // @verifies REQ-SHDR-12#a
    @Test
    fun aCharacterisationWindowThatEndsWhileLockedEndsTheEnrolmentAtTheUnlock() {
        val hub = "AA:BB:CC:00:00:01"
        val window = UUID.fromString(GattUuidStrings.CHAR_WINDOW_ID)
        val ended = byteArrayOf(PersistedKeys.CURRENT_PROGRAMME_ID.toByte(), 0, GattSizes.CHAR_WINDOW_ENDED.toByte())
        val app = services(gated = Gated())
        val lock = assertNotNull(app.presenceLock)
        check(runBlocking { lock.unlock("Unlock") })
        assertTrue(app.warrantyAnalyticsGate.grant(hub, 0))
        assertNotNull(app.characterisationEnrolmentGate.grant(hub))
        lock.lock()
        app.gattManager.onConnected(hub)
        app.gattManager.onCharacteristicsDiscovered(setOf(window))
        app.gattManager.onCharacteristicRead(window, ended)
        assertNull(app.generalShdrConsentPrompts.due(hub), "nothing of the owner's is read or changed while locked")
        check(runBlocking { lock.unlock("Unlock") })
        assertEquals(GeneralConsentPromptKind.WINDOW_ENDED, app.generalShdrConsentPrompts.due(hub)?.kind)
    }

    // @verifies SWR-IND-02
    @Test
    fun theOwnersStealthLockOnAHelmetThatConnectsWhileLockedIsAppliedAtTheUnlock() {
        val app = services(gated = Gated())
        val lock = assertNotNull(app.presenceLock)
        check(runBlocking { lock.unlock("Unlock") })
        app.setStealthForbidden("hub-a", true)
        lock.lock()
        app.gattManager.onConnected("hub-a")
        assertNull(app.gattManager.desiredStealth, "nothing of the owner's is read while locked")
        check(runBlocking { lock.unlock("Unlock") })
        assertEquals(false, app.gattManager.desiredStealth, "the lights are asked for")
    }

    // @verifies REQ-SHDR-10#e
    @Test
    fun aValueAGatedRunOnceLeftInTheClearIsSealedAtTheNextStart() {
        val users = InMemorySecretKeyStore()
        val owner = InMemorySecretKeyStore()
        val first = services(users, owner)
        first.warrantyOwnerStore.setOffered("hub-a", "family", offered = false)
        val keys = EncryptedKeyValueStore.warrantyOwnerKeys()
        for (k in keys) first.keyValueStore.getString(k)?.let { host.putString(k, it) }
        assertTrue(keys.mapNotNull { host.getString(it) }.any { !it.startsWith(EncryptedKeyValueStore.PREFIX) })

        val next = services(users, owner, Gated())
        assertTrue(keys.mapNotNull { host.getString(it) }.all { it.startsWith(EncryptedKeyValueStore.PREFIX) })
        check(runBlocking { assertNotNull(next.presenceLock).unlock("Unlock") })
        assertEquals(setOf("family"), next.warrantyOwnerStore.withdrawnFamilies("hub-a"), "and it is not lost")
    }

    private val used = listOf(
        Res.string.warranty_owner_code_title, Res.string.warranty_owner_code_make, Res.string.warranty_owner_code_make_new,
        Res.string.warranty_owner_code_made, Res.string.warranty_owner_code_failed, Res.string.warranty_owner_code_body, Res.string.migration_backup_code_saved,
        Res.string.migration_backup_continue, Res.string.warranty_owner_backup_body,
    )
    private var strings: Map<StringResource, String> = emptyMap()
    private fun text(r: StringResource) = strings.getValue(r)

    private fun ComposeUiTest.click(r: StringResource) { onNodeWithText(text(r)).performScrollTo().performClick(); waitForIdle() }

    // @verifies REQ-SHDR-10#q
    @Test
    fun theOwnerPageShowsTheCodeOnceAndGoesOnOnlyWhenItIsSaved() = runComposeUiTest {
        val app = services()
        setContent { strings = used.associateWith { stringResource(it) }; WarrantyOwnerScreen(app, onDone = {}) }
        waitForIdle()
        click(Res.string.warranty_owner_code_make)
        val code = app.ownerRecoveryCode.shown()
        val shown = onNodeWithTag(RECOVERY_CODE_TAG).fetchSemanticsNode().config[SemanticsProperties.Text].single().text
        assertEquals(code, shown)
        onNodeWithText(text(Res.string.migration_backup_continue)).assertIsNotEnabled()
        onNodeWithContentDescription(text(Res.string.migration_backup_code_saved)).performScrollTo().performClick()
        waitForIdle()
        onNodeWithText(text(Res.string.migration_backup_continue)).assertIsEnabled()
        click(Res.string.migration_backup_continue)
        waitUntil(timeoutMillis = 30_000) { app.ownerRecoveryCode.isMade && app.ownerRecoveryCode.step.value == OwnerCodeStep.Idle }
        waitForIdle()
        onNodeWithText(text(Res.string.warranty_owner_code_made)).assertExists()
        onNodeWithText(text(Res.string.warranty_owner_code_make_new)).assertExists()
        assertTrue(onAllNodesWithTag(RECOVERY_CODE_TAG).fetchSemanticsNodes().isEmpty(), "the code is not on the page any more")
    }

    // The code alone saves nothing, so the page goes on saying that no backup of the owner's choices exists.
    // @verifies REQ-SHDR-10#m
    @Test
    fun thePageStillSaysThatNoBackupExistsOnceACodeIsMade() = runComposeUiTest {
        val app = services()
        app.ownerRecoveryCode.makeAndSave()
        setContent { strings = used.associateWith { stringResource(it) }; WarrantyOwnerScreen(app, onDone = {}) }
        waitForIdle()
        onNodeWithText(text(Res.string.warranty_owner_backup_body)).assertExists()
        onNodeWithText(text(Res.string.warranty_owner_code_body)).assertExists()
    }

    // @verifies REQ-SHDR-10#q
    @Test
    fun aRunThatCannotSealDoesNotShowTheSection() = runComposeUiTest {
        val app = services(users = null, owner = null)
        setContent { strings = used.associateWith { stringResource(it) }; WarrantyOwnerScreen(app, onDone = {}) }
        waitForIdle()
        onNodeWithText(text(Res.string.warranty_owner_code_title)).assertDoesNotExist()
    }

    // @verifies REQ-SW03-36#b
    @Test
    fun theWindowIsKeptOutOfCaptureWhileTheOwnersCodeIsOnShowAndLeavingThePageDestroysIt() = runComposeUiTest {
        val calls = mutableListOf<Boolean>()
        val app = services()
        val guard = ScreenCaptureGuard { calls += it }
        var open by mutableStateOf(true)
        setContent {
            strings = used.associateWith { stringResource(it) }
            androidx.compose.runtime.CompositionLocalProvider(LocalScreenCaptureGuard provides guard) {
                if (open) WarrantyOwnerScreen(app, onDone = {})
            }
        }
        waitForIdle()
        assertTrue(calls.isEmpty(), "the owner page itself is not kept out of capture")
        click(Res.string.warranty_owner_code_make)
        assertEquals(listOf(true), calls)
        open = false
        waitForIdle()
        assertEquals(listOf(true, false), calls)
        assertEquals(OwnerCodeStep.Failed, app.ownerRecoveryCode.step.value, "a code written down and then lost is not taken for a good one")
        assertNull(kept())
        open = true
        waitForIdle()
        onNodeWithText(text(Res.string.warranty_owner_code_failed)).assertExists()
    }
}
