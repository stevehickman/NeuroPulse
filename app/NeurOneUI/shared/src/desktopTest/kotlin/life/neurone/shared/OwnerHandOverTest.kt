package life.neurone.shared

import androidx.compose.ui.test.ComposeUiTest
import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.hasText
import androidx.compose.ui.test.assertIsNotEnabled
import androidx.compose.ui.test.isToggleable
import androidx.compose.ui.test.onAllNodesWithText
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.launch
import kotlinx.coroutines.runBlocking
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.migration.ObjectStoreRoute
import life.neurone.core.protocol.NPLimitsStore
import life.neurone.core.protocol.PersistedKeys
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.shared.ble.UnavailableBleCentral
import life.neurone.shared.migration.FileTransfer
import life.neurone.shared.migration.MemoryObjectStore
import life.neurone.shared.migration.OwnerBackupModel
import life.neurone.shared.migration.OwnerBackupStep
import life.neurone.shared.migration.OwnerBundleResult
import life.neurone.shared.migration.OwnerCodeStep
import life.neurone.shared.migration.OwnerStanding
import life.neurone.shared.resources.*
import life.neurone.shared.ui.NeurOneApp
import life.neurone.shared.ui.OnboardingKeys
import life.neurone.shared.ui.OwnerTakeOverScreen
import life.neurone.shared.ui.ProfilesScreen
import life.neurone.shared.ui.WarrantyOwnerScreen
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertIs
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

private const val HELMET = "AA:BB:CC:DD:EE:01"
private const val SECOND = "AA:BB:CC:DD:EE:02"
private const val ANN = "ann"
private const val BO = "bo"

/** The warranty owner role on the app's screens, and its hand-over from one person on the install to another (`REQ-SW03-48` (f) to (h)). */
@OptIn(ExperimentalTestApi::class)
class OwnerHandOverTest {
    private class Files(var saves: Boolean = true) : FileTransfer {
        var file: ByteArray? = null
        override suspend fun save(name: String, bytes: ByteArray): Boolean = saves.also { if (it) file = bytes }
        override suspend fun open(): ByteArray? = file
    }

    private fun install(place: MigrationPlace? = null, sealed: Boolean = true, kv: KeyValueStore = InMemoryKeyValueStore()): AppServices {
        kv.putBoolean(PersistedKeys.FIRST_SETUP_KEY, true)
        kv.putString(NPLimitsStore.PROFILES_KEY, """[{"id":"$ANN","name":"Ann"},{"id":"$BO","name":"Bo"}]""")
        kv.putString(NPLimitsStore.ACTIVE_PROFILE_KEY, ANN)
        val app = AppServices(
            platform = object : PlatformServices {
                override val keyValueStore = kv
                override val secretKeyStore = if (sealed) InMemorySecretKeyStore() else null
                override val ownerKeyStore = if (sealed) InMemorySecretKeyStore() else null
                override val bleCentral = UnavailableBleCentral()
                override val protocolSigner = Ed25519ProtocolSigner()
                override val analyticsBackend = NoOpAnalyticsBackend()
                override val migrationPlace = place
                @androidx.compose.runtime.Composable
                override fun rememberBleConnectAction(): () -> Unit = {}
            },
            scope = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined),
        )
        for (who in listOf(BO, ANN)) {
            app.limitsStore.setActiveProfile(who)
            app.keyValueStore.putBoolean(PersistedKeys.AGE_CONFIRMED_KEY, true)
            app.keyValueStore.putBoolean(OnboardingKeys.BIPA_ACCEPTED, true)
            app.keyValueStore.putBoolean(OnboardingKeys.CONSENT_SHOWN, true)
        }
        return app
    }

    private fun place(store: MemoryObjectStore = MemoryObjectStore()) = MigrationPlace("the folder", store, ObjectStoreRoute("folder", atomicClaim = false))
    private fun AppServices.code(): String {
        ownerRecoveryCode.make()
        return assertIs<OwnerCodeStep.ShowCode>(ownerRecoveryCode.step.value).code.also { runBlocking { ownerRecoveryCode.confirmSaved() } }
    }
    private fun AppServices.choose(hub: String = HELMET) = warrantyOwnerStore.update(hub) { it.copy(fleetDecided = true, fleetConsent = true) }

    // @verifies REQ-SW03-48#h
    @Test
    fun thePageIsOpenToEveryoneUntilSomeoneHoldsTheRoleAndThenToThatPersonOnly() {
        val app = install()
        val h = app.ownerHandOver
        assertEquals(OwnerStanding.Nobody, h.standing(BO, HELMET))
        assertFalse(h.takeUp(ANN, null), "with no helmet there is no role to take")
        assertTrue(h.takeUp(ANN, HELMET))
        assertFalse(h.takeUp(BO, HELMET))
        for (hub in listOf(HELMET, null)) {
            assertEquals(OwnerStanding.Mine, h.standing(ANN, hub))
            assertEquals(OwnerStanding.Another(ANN), h.standing(BO, hub))
            assertFalse(h.isOpenTo(BO, hub))
        }
        assertEquals(OwnerStanding.Nobody, h.standing(BO, SECOND), "no one owns the other helmet")
        assertFalse(h.mayBackUp(BO), "but the backup is of every helmet, so it is not Bo's")
        assertEquals(ANN, h.otherHolder(BO))
        assertFalse(h.takeUp(BO, SECOND), "two owners would share one code, and neither could hand over")
        assertTrue(h.takeUp(ANN, SECOND) && h.canHandOver(ANN))
    }

    // @verifies REQ-SW03-48#h
    @Test
    fun anEmptyFirstBackupWrittenButNotRecordedIsNotAskedForForGood() = runBlocking {
        val folder = place()
        val app = install(folder)
        app.ownerHandOver.takeUp(ANN, HELMET)
        app.ownerHandOver.handOver(ANN, BO)
        app.ownerHandOver.accept(BO)
        app.code()
        assertIs<OwnerBundleResult.Done>(app.ownerBackup.backUp(folder, evenIfEmpty = true)) // and the app stopped here
        assertTrue(app.ownerHandOver.owesFirstBackup(BO))
        val model = OwnerBackupModel(
            app.ownerBackup, folder, null, firstOwed = { app.ownerHandOver.owesFirstBackup(BO) }, onMade = { app.ownerHandOver.firstBackupMade(BO) },
        )
        model.toPlace()
        assertIs<OwnerBackupStep.Done>(model.step.value)
        assertFalse(app.ownerHandOver.owesFirstBackup(BO))
    }

    // @verifies REQ-SW03-48#h
    @Test
    fun whereNothingIsKeptSealedNoRoleIsRecordedAndThePageIsOpenAsBefore() {
        val h = install(sealed = false).ownerHandOver
        assertFalse(h.isAvailable || h.takeUp(ANN, HELMET))
        assertEquals(OwnerStanding.Nobody, h.standing(BO, HELMET))
        assertTrue(h.mayBackUp(BO))
    }

    // @verifies REQ-SW03-48#f
    // @verifies REQ-SW03-48#h
    @Test
    fun aCodeStillBeingSetUpDoesNotOutliveTheHandOver() = runBlocking {
        val store = MemoryObjectStore()
        val app = install(place(store))
        app.choose()
        app.ownerHandOver.takeUp(ANN, HELMET)
        app.ownerHandOver.handOver(ANN, BO)
        app.ownerRecoveryCode.make()
        val deriving = launch(Dispatchers.Unconfined) { app.ownerRecoveryCode.confirmSaved() }
        assertIs<OwnerCodeStep.Working>(app.ownerRecoveryCode.step.value, "the slow derivation has begun")
        assertTrue(app.ownerHandOver.accept(BO))
        deriving.join()
        assertFalse(app.ownerRecoveryCode.isMade, "Ann's key is not kept for Bo's backups")

        // One on show when the role changes hands is destroyed, and saying it is saved keeps nothing.
        app.ownerHandOver.handOver(BO, ANN)
        app.ownerRecoveryCode.make()
        assertTrue(app.ownerHandOver.accept(ANN))
        app.ownerRecoveryCode.confirmSaved()
        assertFalse(app.ownerRecoveryCode.isMade)
    }

    // @verifies REQ-SW03-48#f
    // @verifies REQ-SW03-48#h
    @Test
    fun theFirstBackupIsMadeEvenWhenEmptyAndIsOwedUntilItIsReallyKept() = runBlocking {
        val app = install()
        app.ownerHandOver.takeUp(ANN, HELMET)
        app.ownerHandOver.handOver(ANN, BO)
        app.ownerHandOver.accept(BO)
        val code = app.code()
        val files = Files(saves = false)
        val model = OwnerBackupModel(
            app.ownerBackup, null, files, firstOwed = { app.ownerHandOver.owesFirstBackup(BO) }, onMade = { app.ownerHandOver.firstBackupMade(BO) },
        )
        model.toFile()
        assertIs<OwnerBackupStep.SaveFile>(model.step.value)
        model.saveFile()
        assertTrue(app.ownerHandOver.owesFirstBackup(BO), "a file not saved is no backup")
        model.back()
        files.saves = true
        model.toFile()
        assertIs<OwnerBackupStep.SaveFile>(model.step.value, "asked for again, it is made again")
        model.saveFile()
        assertFalse(app.ownerHandOver.owesFirstBackup(BO))
        val carried = place(MemoryObjectStore().also { it.put("np-owner-bundle-" + "0".repeat(32) + ".npbk", files.file!!) })
        assertTrue(assertIs<OwnerBundleResult.Done>(install().ownerBackup.restore(carried, code)).empty)
        model.back()
        model.toFile()
        assertEquals("nothing_to_back_up", assertIs<OwnerBundleResult.Failed>(assertIs<OwnerBackupStep.Stopped>(model.step.value).why).reason, "only the first")
    }

    // @verifies REQ-SW03-48#g
    @Test
    fun theHoldersProfileIsNotRemovedAndRemovingTheOtherTakesTheHandOverBack() {
        val app = install()
        app.ownerHandOver.takeUp(ANN, HELMET)
        assertEquals(AppServices.RemovalBlocked.HOLDS_OWNER_ROLE, app.removalBlocked(ANN))
        assertFalse(app.removeProfile(ANN))
        assertTrue(app.limitsStore.profiles.any { it.id == ANN })
        app.ownerHandOver.handOver(ANN, BO)
        assertTrue(app.removeProfile(BO))
        assertNull(app.ownerHandOver.waitingFor(ANN))
        assertEquals(OwnerStanding.Mine, app.ownerHandOver.standing(ANN, HELMET))
    }

    // @verifies REQ-SW03-48#h
    @Test
    fun aHolderNoLongerOnTheInstallDoesNotCloseThePageForGood() = runBlocking {
        val app = install()
        app.choose()
        app.ownerHandOver.takeUp(ANN, HELMET)
        app.code()
        app.limitsStore.deleteProfile(ANN) // as a user's clear takes every profile, and leaves the role
        assertEquals(OwnerStanding.Missing, app.ownerHandOver.standing(BO, HELMET))
        assertTrue(app.ownerHandOver.takeUpFromMissing(BO))
        assertEquals(OwnerStanding.Mine, app.ownerHandOver.standing(BO, HELMET))
        assertFalse(app.ownerRecoveryCode.isMade)
        assertTrue(app.ownerHandOver.owesFirstBackup(BO))
        assertTrue(assertNotNull(app.warrantyOwnerStore.record(HELMET)).fleetConsent)
    }

    // @verifies REQ-SW03-48#h
    @Test
    fun aMissingHoldersHelmetsAreTakenUpWithoutConnectingThem() = runComposeUiTest {
        val app = install()
        app.ownerHandOver.takeUp(ANN, HELMET)
        app.limitsStore.setActiveProfile(BO)
        app.limitsStore.deleteProfile(ANN)
        assertFalse(app.ownerHandOver.takeUp(BO, SECOND), "Ann's helmet would keep Bo from ever handing over")
        app.gattManager.onConnected(SECOND)
        show { WarrantyOwnerScreen(app, onDone = {}) }
        shows(Res.string.warranty_owner_role_missing)
        shows(Res.string.warranty_owner_role_missing_elsewhere)
        hides(Res.string.warranty_owner_role_take_up)
        click(Res.string.warranty_owner_role_missing_take_up)
        waitFor(Res.string.warranty_owner_take_over_code)
        assertEquals(OwnerStanding.Mine, app.ownerHandOver.standing(BO, HELMET))
        assertTrue(app.ownerHandOver.takeUp(BO, SECOND) && app.ownerHandOver.canHandOver(BO))
    }

    // @verifies REQ-SW03-48#h
    @Test
    fun whoeverTakesTheRoleUpIsToldOfACodeMadeBefore() = runComposeUiTest {
        val app = install()
        app.gattManager.onConnected(HELMET)
        app.code()
        app.limitsStore.setActiveProfile(BO)
        show { WarrantyOwnerScreen(app, onDone = {}) }
        shows(Res.string.warranty_owner_role_code_exists)
        click(Res.string.warranty_owner_role_take_up)
        hides(Res.string.warranty_owner_role_code_exists)
        assertTrue(app.ownerRecoveryCode.isMade, "it may be their own")
    }

    // @verifies REQ-SW03-48#h
    @Test
    fun aTakeOverAnsweredElsewhereClosesAndSaysNothingUntrue() = runComposeUiTest {
        val app = install()
        app.ownerHandOver.takeUp(ANN, HELMET)
        app.limitsStore.setActiveProfile(BO)
        var closed = false
        show { OwnerTakeOverScreen(app, onDone = { closed = true }) }
        assertTrue(closed)
        hides(Res.string.warranty_owner_take_over_done)
    }

    private val used = listOf(
        Res.string.warranty_owner_role_nobody, Res.string.warranty_owner_role_no_helmet, Res.string.warranty_owner_role_take_up, Res.string.warranty_owner_role_mine,
        Res.string.warranty_owner_role_hand_over, Res.string.warranty_owner_role_take_back, Res.string.warranty_owner_role_no_lock,
        Res.string.warranty_owner_role_unfinished, Res.string.warranty_owner_role_finish, Res.string.warranty_owner_role_answer,
        Res.string.warranty_owner_hand_over_backups, Res.string.warranty_owner_hand_over_here_only, Res.string.warranty_owner_take_over_accept,
        Res.string.warranty_owner_take_over_decline, Res.string.warranty_owner_take_over_not_now, Res.string.warranty_owner_take_over_code,
        Res.string.warranty_owner_take_over_later, Res.string.warranty_owner_take_over_backup, Res.string.warranty_owner_take_over_done,
        Res.string.warranty_owner_code_make, Res.string.migration_backup_continue, Res.string.warranty_owner_backup_done_body, Res.string.common_back, Res.string.common_close,
        Res.string.warranty_owner_offered_title, Res.string.warranty_owner_first_intro, Res.string.tab_history, Res.string.history_session_history,
        Res.string.warranty_owner_code_title, Res.string.warranty_owner_backup_title, Res.string.warranty_owner_role_missing,
        Res.string.warranty_owner_role_missing_take_up, Res.string.warranty_owner_role_missing_elsewhere, Res.string.warranty_owner_role_code_exists,
    )
    private var strings: Map<StringResource, String> = emptyMap()
    private val named = mutableMapOf<String, String>()
    private fun text(r: StringResource) = strings.getValue(r)
    private fun ComposeUiTest.click(words: String) { onNodeWithText(words).performScrollTo().performClick(); waitForIdle() }
    private fun ComposeUiTest.click(r: StringResource) = click(text(r))
    private fun ComposeUiTest.shows(r: StringResource) = onNodeWithText(text(r)).assertExists()
    private fun ComposeUiTest.hides(r: StringResource) = onNodeWithText(text(r)).assertDoesNotExist()
    private fun ComposeUiTest.waitFor(r: StringResource) =
        waitUntil(timeoutMillis = 30_000) { onAllNodes(hasText(text(r))).fetchSemanticsNodes().isNotEmpty() }
    private fun ComposeUiTest.show(content: @androidx.compose.runtime.Composable () -> Unit) {
        setContent {
            strings = used.associateWith { stringResource(it) }
            named["hand to Bo"] = stringResource(Res.string.warranty_owner_hand_over_confirm, "Bo")
            named["waiting"] = stringResource(Res.string.warranty_owner_role_waiting, "Bo")
            named["one owner"] = stringResource(Res.string.warranty_owner_role_one_owner, "Ann")
            named["closed"] = stringResource(Res.string.warranty_owner_role_closed, "Ann")
            named["offer"] = stringResource(Res.string.warranty_owner_take_over_body, "Ann")
            named["to place"] = stringResource(Res.string.warranty_owner_backup_to_place, "the folder")
            named["not removed"] = stringResource(Res.string.profile_remove_owner, "Ann")
            named["remove"] = stringResource(Res.string.ui_delete)
            content()
        }
        waitForIdle()
    }

    // @verifies REQ-SW03-48#h
    @Test
    fun theOwnerSaysSoHandsTheRoleOverAndMayTakeItBack() = runComposeUiTest {
        val app = install()
        show { WarrantyOwnerScreen(app, onDone = {}) }
        shows(Res.string.warranty_owner_role_nobody)
        shows(Res.string.warranty_owner_role_no_helmet)
        hides(Res.string.warranty_owner_role_take_up)
        app.gattManager.onConnected(HELMET)
        waitForIdle()
        shows(Res.string.warranty_owner_role_no_lock)
        click(Res.string.warranty_owner_role_take_up)
        shows(Res.string.warranty_owner_role_mine)
        shows(Res.string.warranty_owner_role_no_lock)
        click(Res.string.warranty_owner_role_hand_over)
        shows(Res.string.warranty_owner_hand_over_backups)
        shows(Res.string.warranty_owner_hand_over_here_only)
        onNodeWithText(named.getValue("hand to Bo")).assertDoesNotExist()
        onNodeWithText("Ann").assertDoesNotExist()
        click("Bo")
        click(named.getValue("hand to Bo"))
        onNodeWithText(named.getValue("waiting")).assertExists()
        assertEquals(ANN, app.ownerHandOver.handedBy(BO))
        assertEquals(OwnerStanding.Mine, app.ownerHandOver.standing(ANN, HELMET))
        click(Res.string.warranty_owner_role_take_back)
        shows(Res.string.warranty_owner_role_hand_over)
        assertNull(app.ownerHandOver.handedBy(BO))
    }

    // @verifies REQ-SHDR-10#q
    // @verifies REQ-SW03-48#h
    @Test
    fun aCodeOnShowIsNotDestroyedByLeavingForTheHandOver() = runComposeUiTest {
        val app = install()
        app.gattManager.onConnected(HELMET)
        app.ownerHandOver.takeUp(ANN, HELMET)
        show { WarrantyOwnerScreen(app, onDone = {}) }
        click(Res.string.warranty_owner_code_make)
        onNodeWithText(text(Res.string.warranty_owner_role_hand_over)).assertIsNotEnabled()
        assertIs<OwnerCodeStep.ShowCode>(app.ownerRecoveryCode.step.value)
    }

    // @verifies REQ-SW03-48#f
    // @verifies REQ-SW03-48#h
    @Test
    fun theOtherPersonIsAskedAsTheirProfileOpensAndIsLedToTheirOwnCodeAndBackup() = runComposeUiTest {
        val store = MemoryObjectStore()
        val app = install(place(store))
        app.choose()
        app.ownerHandOver.takeUp(ANN, HELMET)
        val anns = app.code()
        runBlocking { app.ownerBackup.backUp(place(store)) }
        app.ownerHandOver.handOver(ANN, BO)
        show { NeurOneApp(app) }
        onNodeWithText(named.getValue("offer")).assertDoesNotExist()
        app.limitsStore.setActiveProfile(BO)
        waitForIdle()
        onNodeWithText(named.getValue("offer")).assertExists()
        click(Res.string.warranty_owner_take_over_accept)
        shows(Res.string.warranty_owner_take_over_code)
        assertEquals(OwnerStanding.Mine, app.ownerHandOver.standing(BO, HELMET))
        click(Res.string.warranty_owner_code_make)
        val bos = assertIs<OwnerCodeStep.ShowCode>(app.ownerRecoveryCode.step.value).code
        onNodeWithText(text(Res.string.warranty_owner_take_over_later)).assertIsNotEnabled()
        onNode(isToggleable()).performScrollTo().performClick()
        click(Res.string.migration_backup_continue)
        waitFor(Res.string.warranty_owner_take_over_backup)
        click(named.getValue("to place"))
        waitFor(Res.string.warranty_owner_backup_done_body)
        click(Res.string.common_back)
        shows(Res.string.warranty_owner_take_over_done)
        click(Res.string.common_close)
        hides(Res.string.warranty_owner_take_over_done)
        assertFalse(app.ownerHandOver.owesFirstBackup(BO))
        assertEquals(2, runBlocking { store.list("") }.size, "Ann's backup stands beside Bo's")
        for (code in listOf(anns, bos)) assertIs<OwnerBundleResult.Done>(runBlocking { install().ownerBackup.restore(place(store), code) })
    }

    // @verifies REQ-SW03-48#h
    @Test
    fun aHandOverMayWaitOrBeTurnedDownAndOneStoppedHalfWayIsFinishedFromThePage() = runComposeUiTest {
        val app = install()
        app.ownerHandOver.takeUp(ANN, HELMET)
        app.ownerHandOver.handOver(ANN, BO)
        app.limitsStore.setActiveProfile(BO)
        show { WarrantyOwnerScreen(app, onDone = {}) }
        onNodeWithText(named.getValue("closed")).assertExists()
        hides(Res.string.warranty_owner_offered_title)
        click(Res.string.warranty_owner_role_answer)
        click(Res.string.warranty_owner_take_over_not_now)
        assertEquals(ANN, app.ownerHandOver.handedBy(BO), "it still waits")
        click(Res.string.warranty_owner_role_answer)
        click(Res.string.warranty_owner_take_over_decline)
        assertNull(app.ownerHandOver.handedBy(BO))
        hides(Res.string.warranty_owner_role_answer)
        onNodeWithText(named.getValue("closed")).assertExists()

        app.ownerHandOver.handOver(ANN, BO)
        assertTrue(runBlocking { app.ownerHandOver.accept(BO) })
        app.gattManager.onConnected(HELMET)
        waitForIdle()
        shows(Res.string.warranty_owner_role_unfinished)
        click(Res.string.warranty_owner_role_finish)
        shows(Res.string.warranty_owner_take_over_code)
        click(Res.string.warranty_owner_take_over_later)
        shows(Res.string.warranty_owner_role_unfinished)
    }

    // @verifies REQ-SHDR-10#o
    // @verifies REQ-SW03-48#h
    @Test
    fun aHelmetSomeoneElseOwnsDoesNotPutTheOwnersPageFirst() = runComposeUiTest {
        val app = install()
        app.ownerHandOver.takeUp(ANN, HELMET)
        app.limitsStore.setActiveProfile(BO)
        show { NeurOneApp(app) }
        app.gattManager.onConnected(HELMET)
        waitForIdle()
        onNodeWithText(named.getValue("closed")).assertDoesNotExist()
        hides(Res.string.warranty_owner_first_intro)
        app.limitsStore.setActiveProfile(ANN)
        waitForIdle()
        shows(Res.string.warranty_owner_first_intro)
    }

    // @verifies REQ-SW03-48#h
    @Test
    fun aPersonWhoOwnsNoHelmetHereSeesNoCodeOrBackupOfTheOwners() = runComposeUiTest {
        val app = install()
        app.ownerHandOver.takeUp(ANN, HELMET)
        app.limitsStore.setActiveProfile(BO)
        app.gattManager.onConnected(SECOND)
        show { WarrantyOwnerScreen(app, onDone = {}) }
        shows(Res.string.warranty_owner_offered_title)
        hides(Res.string.warranty_owner_code_title)
        hides(Res.string.warranty_owner_backup_title)
        hides(Res.string.warranty_owner_role_take_up)
        onNodeWithText(named.getValue("one owner")).assertExists()
    }

    // @verifies REQ-SW03-48#g
    @Test
    fun theProfilesPageSaysWhyTheHoldersProfileStays() = runComposeUiTest {
        val app = install()
        app.ownerHandOver.takeUp(ANN, HELMET)
        show { ProfilesScreen(app.limitsStore, onDone = {}, onRemove = { app.removeProfile(it) }, removalBlocked = app::removalBlocked) }
        onAllNodesWithText(named.getValue("remove"))[0].performScrollTo().performClick()
        waitForIdle()
        onNodeWithText(named.getValue("not removed")).assertExists()
        assertTrue(app.limitsStore.profiles.any { it.id == ANN })
    }
}
