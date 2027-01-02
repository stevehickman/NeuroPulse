package life.neurone.shared

import androidx.compose.ui.semantics.SemanticsProperties
import androidx.compose.ui.test.ComposeUiTest
import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.SemanticsMatcher
import androidx.compose.ui.test.assertIsOff
import androidx.compose.ui.test.assertIsOn
import androidx.compose.ui.test.hasContentDescription
import androidx.compose.ui.test.onAllNodesWithText
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.CompletableDeferred
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.async
import kotlinx.coroutines.runBlocking
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.GatedSecretKeyStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.SecretKeyUnavailableException
import life.neurone.core.migration.ObjectStore
import life.neurone.core.migration.ObjectStoreRoute
import life.neurone.core.protocol.NPLimitsStore
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.shared.ble.UnavailableBleCentral
import life.neurone.shared.migration.MemoryObjectStore
import life.neurone.shared.migration.OwnerBackupModel
import life.neurone.shared.migration.OwnerBackupSchedule
import life.neurone.shared.migration.OwnerBackupSchedule.Outcome
import life.neurone.shared.migration.OwnerBundleResult
import life.neurone.shared.migration.OwnerCodeStep
import life.neurone.shared.migration.ScheduledBackup
import life.neurone.shared.resources.*
import life.neurone.shared.ui.WarrantyOwnerScreen
import org.jetbrains.compose.resources.stringResource
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertIs
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/** The warranty owner's automatic backup (`REQ-SHDR-10` (u)). */
@OptIn(ExperimentalTestApi::class)
class OwnerBackupScheduleTest {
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

    private fun phone(place: MigrationPlace? = null, gated: GatedSecretKeyStore? = null, people: Boolean = false, kv: KeyValueStore = InMemoryKeyValueStore()): AppServices {
        if (people) {
            kv.putString(NPLimitsStore.PROFILES_KEY, """[{"id":"$ANN","name":"Ann"},{"id":"$BO","name":"Bo"}]""")
            kv.putString(NPLimitsStore.ACTIVE_PROFILE_KEY, ANN)
        }
        return AppServices(
            platform = object : PlatformServices {
                override val keyValueStore = kv
                override val secretKeyStore = InMemorySecretKeyStore()
                override val ownerKeyStore = InMemorySecretKeyStore()
                override val gatedKeyStore = gated
                override val bleCentral = UnavailableBleCentral()
                override val protocolSigner = Ed25519ProtocolSigner()
                override val analyticsBackend = NoOpAnalyticsBackend()
                override val migrationPlace = place
                @androidx.compose.runtime.Composable
                override fun rememberBleConnectAction(): () -> Unit = {}
            },
            scope = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined),
        )
    }

    private fun place(store: ObjectStore = MemoryObjectStore(), id: String = "the folder") =
        MigrationPlace("the folder", store, ObjectStoreRoute("folder", atomicClaim = false), id = id)
    private fun AppServices.code(): String {
        ownerRecoveryCode.make()
        return assertIs<OwnerCodeStep.ShowCode>(ownerRecoveryCode.step.value).code.also { runBlocking { ownerRecoveryCode.confirmSaved() } }
    }
    private fun AppServices.choose(hub: String = HUB, family: String = "calm") =
        warrantyOwnerStore.update(hub) { it.copy(fleetDecided = true, withdrawnFamilies = setOf(family)) }
    private fun ObjectStore.owners() = runBlocking { list("np-owner-bundle-") }
    private fun ObjectStore.owners(name: String) = runBlocking { get(name) }

    private var now = 1_000_000L
    private fun AppServices.schedule(mayRun: () -> Boolean = { true }, place: () -> MigrationPlace?) =
        OwnerBackupSchedule(keyValueStore, ownerRecoveryCode, ownerBackup, place, mayRun, nowSeconds = { now })

    // @verifies REQ-SHDR-10#u
    @Test
    fun onceTurnedOnItBacksUpWithoutAskingAndAgainWhenTheLastIsOld() = runBlocking {
        val store = MemoryObjectStore()
        val to = place(store)
        val app = phone()
        app.choose()
        val s = app.schedule { to }
        assertFalse(s.turnOn(), "with no recovery code there is nothing to lock a backup with")
        val code = app.code()
        assertEquals(Outcome.Off, s.runIfDue(), "off until the owner turns it on")
        assertEquals(emptyList(), store.owners())

        assertTrue(s.turnOn())
        assertEquals(Outcome.Made(now), s.runIfDue())
        assertEquals(now, s.status!!.lastMadeSeconds)
        app.choose(family = "focus")
        now += ScheduledBackup.INTERVAL_SECONDS - 1
        assertEquals(Outcome.NotDue, s.runIfDue())
        now += 1
        assertEquals(Outcome.Made(now), s.runIfDue())
        assertEquals(1, store.owners().size, "the newer one takes the older one's place")
        val new = phone()
        assertIs<OwnerBundleResult.Done>(new.ownerBackup.restore(to, code))
        assertEquals(setOf("focus"), new.warrantyOwnerStore.withdrawnFamilies(HUB))
        assertNull(new.keyValueStore.getString(EncryptedKeyValueStore.OWNER_SCHEDULE_KEY), "the schedule stays with the device it was turned on for")

        s.turnOff()
        now += ScheduledBackup.INTERVAL_SECONDS
        assertEquals(Outcome.Off, s.runIfDue())
    }

    // @verifies REQ-SHDR-10#u
    @Test
    fun itDoesNotFollowTheInstallsBackupsToAnotherPlace() = runBlocking {
        val other = MemoryObjectStore()
        var at: MigrationPlace? = place(id = "one")
        val app = phone()
        app.choose()
        app.code()
        val s = app.schedule { at }
        s.turnOn()
        at = place(other, id = "two")
        assertEquals(Outcome.OtherPlace, s.runIfDue())
        assertEquals(emptyList(), other.list(""))
        at = null
        assertEquals(Outcome.OtherPlace, s.runIfDue())
        assertEquals("one", s.status!!.placeId)
        assertFalse(s.turnOn())
        at = place(other, id = "two")
        s.turnOn()
        assertIs<Outcome.Made>(s.runIfDue(), "the owner turned it on for the new place")
        Unit
    }

    // @verifies REQ-SHDR-10#u
    @Test
    fun anotherDevicesBackupIsNotReplacedAndTheReasonStandsUntilTheOwnerDoesItByHand() = runBlocking {
        val store = MemoryObjectStore()
        val to = place(store)
        val first = phone()
        first.choose()
        val firstCode = first.code()
        first.ownerBackup.backUp(to)
        val second = phone()
        second.ownerBackup.restore(to, firstCode)
        second.code()
        second.ownerBackup.backUp(to)
        val theirs = store.owners(store.owners().single())

        val s = first.schedule { to }
        s.turnOn()
        assertEquals(Outcome.Failed("owner_bundle_present"), s.runIfDue())
        assertContentEquals(theirs, store.owners(store.owners().single()))
        assertEquals("owner_bundle_present", s.status!!.failure)

        val byHand = OwnerBackupModel(first.ownerBackup, to, null, onMade = { it?.let(s::noteMade) })
        byHand.toPlace()
        byHand.replace()
        assertNull(s.status!!.failure)
        assertEquals(now, s.status!!.lastMadeSeconds)
        assertEquals(Outcome.NotDue, s.runIfDue(), "the one made by hand counts")
        now += ScheduledBackup.INTERVAL_SECONDS
        assertIs<Outcome.Made>(s.runIfDue())
        Unit
    }

    // @verifies REQ-SHDR-10#u
    @Test
    fun aFailureIsKeptAndTriedAgainWithoutWaitingADay() = runBlocking {
        val real = MemoryObjectStore()
        var gone = true
        val flaky = object : ObjectStore by real {
            override suspend fun list(prefix: String): List<String> { check(!gone); return real.list(prefix) }
            override suspend fun get(name: String): ByteArray? { check(!gone); return real.get(name) }
        }
        val app = phone()
        app.choose()
        app.code()
        val s = app.schedule { place(flaky) }
        s.turnOn()
        val failed = assertIs<Outcome.Failed>(s.runIfDue())
        assertEquals(failed.reason, s.status!!.failure)
        assertNull(s.status!!.lastMadeSeconds)
        gone = false
        assertIs<Outcome.Made>(s.runIfDue())
        assertNull(s.status!!.failure)
    }

    // @verifies REQ-SHDR-10#u
    @Test
    fun aRunThatEndsAfterItWasTurnedOffDoesNotTurnItOnAgainAndTwoDoNotRunAtOnce() = runBlocking {
        val real = MemoryObjectStore()
        val reached = CompletableDeferred<Unit>()
        val goOn = CompletableDeferred<Unit>()
        val slow = object : ObjectStore by real {
            override suspend fun get(name: String): ByteArray? { reached.complete(Unit); goOn.await(); return real.get(name) }
        }
        val app = phone()
        app.choose()
        app.code()
        val s = app.schedule { place(slow) }
        s.turnOn()
        val run = async(Dispatchers.Unconfined) { s.runIfDue() }
        reached.await()
        assertEquals(Outcome.NotNow, s.runIfDue())
        s.turnOff()
        goOn.complete(Unit)
        assertIs<Outcome.Made>(run.await())
        assertNull(s.status)
        assertNull(app.keyValueStore.getString(EncryptedKeyValueStore.OWNER_SCHEDULE_KEY))
    }

    // @verifies REQ-SHDR-10#i
    // @verifies REQ-SHDR-10#u
    @Test
    fun theAppRunsItAtTheOwnersLoginAndNeverWhileLocked() = runBlocking {
        val store = MemoryObjectStore()
        val kv = InMemoryKeyValueStore()
        val app = phone(place(store), gated = Gated(), kv = kv)
        app.presenceLock!!.unlock("test")
        app.choose()
        app.code()
        assertTrue(app.ownerBackupSchedule.turnOn())
        assertFalse(app.scheduledBackup.isOn, "a user's automatic backup is another thing")
        app.presenceLock!!.lock()
        assertEquals(Outcome.Off, app.ownerBackupSchedule.runIfDue())
        assertNull(app.runBackgroundBackup(), "the system's wake-up reads and writes nothing")
        assertEquals(emptyList(), store.list(""))
        assertFalse(kv.getString(EncryptedKeyValueStore.OWNER_SCHEDULE_KEY)!!.contains("the folder"), "sealed, as the rest of the owner's")

        app.presenceLock!!.unlock("test")
        assertEquals(1, store.owners().size)
        assertEquals(store.owners(), store.list(""), "and nothing of a user's was written with it")
        assertNotNull(app.ownerBackupSchedule.status!!.lastMadeSeconds)
        Unit
    }

    // @verifies REQ-SHDR-10#u
    @Test
    fun itWaitsForTheOwnersOwnProfileAndEndsWhenTheRoleChangesHands() = runBlocking {
        val store = MemoryObjectStore()
        val app = phone(place(store), people = true)
        app.choose()
        assertTrue(app.ownerHandOver.takeUp(ANN, HUB))
        app.code()
        assertTrue(app.ownerBackupSchedule.turnOn())
        app.openProfile.select(BO)
        assertEquals(Outcome.NotNow, app.ownerBackupSchedule.runIfDue())
        assertFalse(app.ownerBackupSchedule.turnOn(), "it is not Bo's to turn on")
        assertEquals(emptyList(), store.list(""))
        app.openProfile.select(ANN)
        assertEquals(1, store.owners().size, "made as Ann's profile opened")

        app.ownerHandOver.handOver(ANN, BO)
        assertNotNull(app.ownerBackupSchedule.status, "nothing changes until Bo accepts")
        assertTrue(app.ownerHandOver.accept(BO))
        assertNull(app.ownerBackupSchedule.status)
    }

    // @verifies REQ-SHDR-10#u
    @Test
    fun theOwnersPageTurnsItOnSaysWhenItRanAndTurnsItOff() = runComposeUiTest {
        val store = MemoryObjectStore()
        val app = phone(place(store))
        app.choose()
        app.code()
        var label = ""; var body = ""; var never = ""; var last = ""; var paused = ""; var byHand = ""
        show(app) {
            label = stringResource(Res.string.warranty_owner_auto_switch)
            body = stringResource(Res.string.warranty_owner_auto_body, "the folder")
            never = stringResource(Res.string.warranty_owner_auto_never)
            last = stringResource(Res.string.warranty_owner_auto_last, kotlinx.datetime.Clock.System.now().toString().substringBefore('T'))
            byHand = stringResource(Res.string.warranty_owner_backup_manual)
            paused = stringResource(Res.string.warranty_owner_auto_place_changed, "the folder")
        }
        onNodeWithText(body).assertExists()
        onNodeWithText(byHand).assertExists()
        onNode(isSwitch(label)).assertIsOff()
        onNodeWithText(never).assertDoesNotExist()
        onNode(isSwitch(label)).performScrollTo().performClick()
        waitUntil(timeoutMillis = 30_000) { onAllNodesWithText(last).fetchSemanticsNodes().isNotEmpty() }
        onNode(isSwitch(label)).assertIsOn()
        onNodeWithText(byHand).assertDoesNotExist()
        assertEquals(1, store.owners().size, "the first is made at once")

        app.keyValueStore.putString(EncryptedKeyValueStore.OWNER_SCHEDULE_KEY, """{"place":"another"}""")
        app.ownerBackupSchedule.noteMade(place(id = "another")) // so the page reads it again
        waitForIdle()
        onNodeWithText(paused).assertExists()
        onNode(isSwitch(label)).performScrollTo().performClick()
        waitForIdle()
        onNode(isSwitch(label)).assertIsOff()
        assertNull(app.ownerBackupSchedule.status)
    }

    // @verifies REQ-SHDR-10#u
    @Test
    fun withNoPlaceToWriteToByItselfThePageOffersNoAutomaticBackup() = runComposeUiTest {
        val app = phone()
        app.choose()
        app.code()
        var label = ""; var none = ""
        show(app) { label = stringResource(Res.string.warranty_owner_auto_switch); none = stringResource(Res.string.warranty_owner_auto_no_place) }
        onNodeWithText(none).assertExists()
        onNode(isSwitch(label)).assertDoesNotExist()
    }

    // @verifies REQ-SHDR-10#u
    @Test
    fun thePageSaysWhyNoneWasMadeAndHowToReplaceAnotherDevices() = runComposeUiTest {
        val app = phone(place())
        app.choose()
        app.code()
        app.keyValueStore.putString(EncryptedKeyValueStore.OWNER_SCHEDULE_KEY, """{"place":"the folder","failure":"owner_bundle_present"}""")
        var why = ""; var how = ""
        show(app) {
            why = stringResource(Res.string.migration_backup_auto_failed, stringResource(Res.string.migration_reason_owner_bundle_present))
            how = stringResource(Res.string.warranty_owner_auto_other_device)
        }
        onNodeWithText(why).assertExists()
        onNodeWithText(how).assertExists()
    }

    private fun isSwitch(label: String) = hasContentDescription(label) and SemanticsMatcher.keyIsDefined(SemanticsProperties.ToggleableState)
    private fun ComposeUiTest.show(app: AppServices, read: @androidx.compose.runtime.Composable () -> Unit) {
        setContent { read(); WarrantyOwnerScreen(app, onDone = {}) }
        waitForIdle()
    }

    private companion object {
        const val HUB = "hub-clinic"
        const val ANN = "11111111-1111-4111-8111-111111111111"
        const val BO = "22222222-2222-4222-8222-222222222222"
    }
}
