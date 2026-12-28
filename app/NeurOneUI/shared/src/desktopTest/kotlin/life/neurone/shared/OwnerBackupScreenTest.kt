package life.neurone.shared

import androidx.compose.ui.test.ComposeUiTest
import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.assertIsEnabled
import androidx.compose.ui.test.assertIsNotEnabled
import androidx.compose.ui.test.assertTextContains
import androidx.compose.ui.test.hasSetTextAction
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.test.performTextReplacement
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.runBlocking
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.SecretKeyStore
import life.neurone.core.migration.ObjectStoreRoute
import life.neurone.core.protocol.PersistedKeys
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.shared.ble.UnavailableBleCentral
import life.neurone.shared.migration.BACKUP_FOLDER_KEY
import life.neurone.shared.migration.FileTransfer
import life.neurone.shared.migration.FolderPlaces
import life.neurone.shared.migration.FolderProblem
import life.neurone.shared.migration.MemoryObjectStore
import life.neurone.shared.migration.OwnerBackupModel
import life.neurone.shared.migration.OwnerBackupStep
import life.neurone.shared.migration.OwnerBundleResult
import life.neurone.shared.migration.OwnerCodeStep
import life.neurone.shared.migration.OwnerRestoreModel
import life.neurone.shared.migration.OwnerRestoreStep
import life.neurone.shared.resources.*
import life.neurone.shared.ui.NeurOneApp
import life.neurone.shared.ui.OnboardingKeys
import life.neurone.shared.ui.WarrantyOwnerScreen
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertIs
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertSame
import kotlin.test.assertTrue

/** The warranty owner's backup and restore screens and the models behind them (`REQ-SHDR-10` (t)). */
@OptIn(ExperimentalTestApi::class)
class OwnerBackupScreenTest {
    /** The system's file dialogs: [saves] and [opens] say whether the person goes through with them. */
    private class Files(var saves: Boolean = true, var opens: Boolean = true) : FileTransfer {
        var file: ByteArray? = null
        /** What the owner does in the app while the dialog has not answered yet. */
        var meanwhile: () -> Unit = {}
        override suspend fun save(name: String, bytes: ByteArray): Boolean { meanwhile(); return saves.also { if (it) file = bytes } }
        override suspend fun open(): ByteArray? { meanwhile(); return file.takeIf { opens } }
    }

    /** A host that lets a person choose the folder of the install's backups; [defaultFolder] until they do. */
    private class Folders(private val store: MemoryObjectStore) : FolderPlaces {
        override val defaultFolder = "the default"
        override suspend fun choose(current: String): String = "the folder"
        override fun placeAt(folder: String) = MigrationPlace(folder, store, ObjectStoreRoute("local-folder", atomicClaim = true))
        override fun refusal(folder: String): FolderProblem? = null
    }

    private fun phone(
        place: MigrationPlace? = null, files: Files? = null, owner: SecretKeyStore? = InMemorySecretKeyStore(),
        kv: KeyValueStore = InMemoryKeyValueStore(), folders: FolderPlaces? = null, memoryOnly: Boolean = false,
    ) = AppServices(
        platform = object : PlatformServices {
            override val keyValueStore = kv
            override val folderPlaces = folders
            override val holdsStateInMemoryOnly = memoryOnly
            override val secretKeyStore = if (owner == null) null else InMemorySecretKeyStore()
            override val ownerKeyStore = owner
            override val bleCentral = UnavailableBleCentral()
            override val protocolSigner = Ed25519ProtocolSigner()
            override val analyticsBackend = NoOpAnalyticsBackend()
            override val migrationPlace = place
            @androidx.compose.runtime.Composable
            override fun rememberFileTransfer(): FileTransfer? = files
            @androidx.compose.runtime.Composable
            override fun rememberBleConnectAction(): () -> Unit = {}
        },
        scope = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined),
    )

    private fun place(store: MemoryObjectStore = MemoryObjectStore()) = MigrationPlace("the folder", store, ObjectStoreRoute("folder", atomicClaim = false))
    private fun AppServices.code(): String {
        ownerRecoveryCode.make()
        return assertIs<OwnerCodeStep.ShowCode>(ownerRecoveryCode.step.value).code.also { runBlocking { ownerRecoveryCode.confirmSaved() } }
    }
    private fun AppServices.choose(hub: String = HUB) = warrantyOwnerStore.update(hub) { it.copy(fleetDecided = true, withdrawnFamilies = setOf("calm")) }
    private fun AppServices.backupTo(place: MigrationPlace?, files: Files? = null) = OwnerBackupModel(ownerBackup, place, files)
    private fun AppServices.restoreFrom(place: MigrationPlace?, files: Files? = null) = OwnerRestoreModel(ownerBackup, place, files)

    // @verifies REQ-SHDR-10#t
    @Test
    fun anotherDevicesBackupIsReplacedOnlyOnTheOwnersWord() = runBlocking {
        val place = place()
        val first = phone()
        first.choose()
        val firstCode = first.code()
        first.ownerBackup.backUp(place)
        val second = phone()
        second.ownerBackup.restore(place, firstCode)
        val secondCode = second.code()
        second.ownerBackup.backUp(place)

        val model = first.backupTo(place)
        model.replace()
        assertIs<OwnerBackupStep.Choose>(model.step.value, "there is nothing to replace yet")
        model.toPlace()
        assertIs<OwnerBackupStep.AskReplace>(model.step.value)
        assertIs<OwnerBundleResult.Done>(phone().ownerBackup.restore(place, secondCode), "the other device's backup is as it was")
        model.back()
        assertIs<OwnerBackupStep.Choose>(model.step.value)
        assertIs<OwnerBundleResult.Done>(phone().ownerBackup.restore(place, secondCode), "and still is")

        model.toPlace()
        model.replace()
        assertEquals("the folder", assertIs<OwnerBackupStep.Done>(model.step.value).place)
        assertIs<OwnerBundleResult.CodeRefused>(phone().ownerBackup.restore(place, secondCode))
        assertIs<OwnerBundleResult.Done>(phone().ownerBackup.restore(place, firstCode))
        Unit
    }

    // @verifies REQ-SHDR-10#t
    @Test
    fun aBackupToAFileIsNotCalledMadeUntilTheFileIsSaved() = runBlocking {
        val files = Files(saves = false)
        val app = phone()
        app.choose()
        val code = app.code()
        val model = app.backupTo(null, files)
        model.toPlace()
        assertIs<OwnerBackupStep.Choose>(model.step.value, "there is no place, so nothing runs")
        model.toFile()
        assertFalse(assertIs<OwnerBackupStep.SaveFile>(model.step.value).notSaved)
        assertNull(files.file)
        model.saveFile()
        assertTrue(assertIs<OwnerBackupStep.SaveFile>(model.step.value).notSaved)
        files.saves = true
        model.saveFile()
        assertNull(assertIs<OwnerBackupStep.Done>(model.step.value).place)

        val new = phone()
        val restore = new.restoreFrom(null, files)
        files.opens = false
        restore.fromFile()
        assertTrue(assertIs<OwnerRestoreStep.Choose>(restore.step.value).noFile)
        files.opens = true
        restore.fromFile()
        restore.submit(code)
        assertFalse(assertIs<OwnerRestoreStep.Done>(restore.step.value).empty)
        assertEquals(app.warrantyOwnerStore.record(HUB), assertNotNull(new.warrantyOwnerStore.record(HUB)))
    }

    // @verifies REQ-SHDR-10#t
    @Test
    fun aFileDialogThatAnswersLateChangesNothingTheOwnerHasGoneOnTo() = runBlocking {
        val place = place()
        val files = Files()
        val app = phone()
        app.choose()
        val code = app.code()
        app.ownerBackup.backUp(place)
        val backup = app.backupTo(place, files)
        backup.toFile()
        files.meanwhile = { backup.back() }
        backup.saveFile()
        assertIs<OwnerBackupStep.Choose>(backup.step.value)

        files.file = byteArrayOf(1)
        val new = phone()
        val restore = new.restoreFrom(place, files)
        files.meanwhile = { restore.fromPlace() }
        restore.fromFile()
        restore.submit(code)
        assertIs<OwnerRestoreStep.Done>(restore.step.value, "from the place the owner chose last, not from the file")
        Unit
    }

    // @verifies REQ-SHDR-10#t
    @Test
    fun aRefusedCodeMayBeTypedAgainAndAnyOtherRefusalSaysWhy() = runBlocking {
        val place = place()
        val old = phone()
        val none = old.backupTo(place).also { it.toPlace() }
        assertSame(OwnerBundleResult.NoCode, assertIs<OwnerBackupStep.Stopped>(none.step.value).why)
        old.choose()
        val code = old.code()
        old.backupTo(place).toPlace()

        val new = phone()
        val model = new.restoreFrom(place)
        model.submit(code)
        assertIs<OwnerRestoreStep.Choose>(model.step.value, "no place was chosen")
        model.fromPlace()
        var shown = false
        model.submit("not a code") { shown = model.step.value is OwnerRestoreStep.Running }
        assertTrue(shown, "the screen says it is restoring before the slow work starts")
        assertNotNull(assertIs<OwnerRestoreStep.EnterCode>(model.step.value).problem)
        assertNull(new.warrantyOwnerStore.record(HUB))
        model.submit(code)
        assertIs<OwnerRestoreStep.Done>(model.step.value)

        // This device now has the owner's records, so a second restore is refused before a code would matter.
        val again = new.restoreFrom(place).also { it.fromPlace(); it.submit(code) }
        assertEquals("owner_records_present", assertIs<OwnerBundleResult.Failed>(assertIs<OwnerRestoreStep.Stopped>(again.step.value).why).reason)
    }

    // @verifies REQ-SHDR-10#t
    @Test
    fun aBackupWithNoHelmetInItIsNotCalledARestoreOfAnything() = runBlocking {
        val place = place()
        val old = phone()
        val code = old.code()
        assertIs<OwnerBundleResult.Done>(old.ownerBackup.backUp(place, evenIfEmpty = true))
        val model = phone().restoreFrom(place).also { it.fromPlace(); it.submit(code) }
        assertTrue(assertIs<OwnerRestoreStep.Done>(model.step.value).empty)
    }

    private val used = listOf(
        Res.string.warranty_owner_backup_button, Res.string.warranty_owner_restore_button, Res.string.warranty_owner_backup_needs_code,
        Res.string.warranty_owner_backup_unavailable, Res.string.warranty_owner_backup_body, Res.string.warranty_owner_backup_manual,
        Res.string.warranty_owner_first_restore, Res.string.warranty_owner_first_intro, Res.string.warranty_owner_backup_done_body,
        Res.string.warranty_owner_backup_to_file, Res.string.warranty_owner_backup_file_ready, Res.string.migration_file_save, Res.string.migration_file_open,
        Res.string.warranty_owner_restore_done_body, Res.string.warranty_owner_restore_other_device, Res.string.migration_restore_button,
        Res.string.warranty_owner_restore_note, Res.string.warranty_owner_code_make, Res.string.warranty_owner_restore_empty,
        Res.string.tab_settings, Res.string.settings_warranty_owner_button, Res.string.common_back, Res.string.warranty_owner_restore_intro, Res.string.migration_backup_no_place,
    )
    private var strings: Map<StringResource, String> = emptyMap()
    private var toPlace = ""
    private var fromPlace = ""
    private fun text(r: StringResource) = strings.getValue(r)
    private fun ComposeUiTest.click(words: String) { onNodeWithText(words).performScrollTo().performClick(); waitForIdle() }
    private fun ComposeUiTest.click(r: StringResource) = click(text(r))
    private fun ComposeUiTest.shows(r: StringResource) = onNodeWithText(text(r)).assertExists()
    private fun ComposeUiTest.hides(r: StringResource) = onNodeWithText(text(r)).assertDoesNotExist()
    private fun ComposeUiTest.waitFor(r: StringResource) =
        waitUntil(timeoutMillis = 30_000) { onAllNodes(androidx.compose.ui.test.hasText(text(r))).fetchSemanticsNodes().isNotEmpty() }
    private fun ComposeUiTest.show(app: AppServices, first: Boolean = false, guard: ScreenCaptureGuard? = null) {
        setContent {
            strings = used.associateWith { stringResource(it) }
            toPlace = stringResource(Res.string.warranty_owner_backup_to_place, "the folder")
            fromPlace = stringResource(Res.string.warranty_owner_restore_from_place, "the folder")
            androidx.compose.runtime.CompositionLocalProvider(LocalScreenCaptureGuard provides (guard ?: LocalScreenCaptureGuard.current)) {
                WarrantyOwnerScreen(app, onDone = {}, first = first)
            }
        }
        waitForIdle()
    }

    // @verifies REQ-SHDR-10#m
    // @verifies REQ-SHDR-10#t
    @Test
    fun theOwnerBacksUpToThePlaceAndToAFileAndTheInstallsBackupPlaceIsUntouched() = runComposeUiTest {
        val store = MemoryObjectStore()
        val files = Files()
        val app = phone(files = files, folders = Folders(store))
        runBlocking { app.backupFolder!!.choose() }
        assertEquals("the folder", app.keyValueStore.getString(BACKUP_FOLDER_KEY))
        app.choose()
        val before = app.backupPlace.value
        val code = app.code()
        show(app)
        shows(Res.string.warranty_owner_backup_body)
        shows(Res.string.warranty_owner_backup_manual)
        click(Res.string.warranty_owner_backup_button)
        click(toPlace)
        waitFor(Res.string.warranty_owner_backup_done_body)
        click(Res.string.common_back)
        click(Res.string.warranty_owner_backup_button)
        click(Res.string.warranty_owner_backup_to_file)
        waitFor(Res.string.warranty_owner_backup_file_ready)
        assertNull(files.file)
        click(Res.string.migration_file_save)
        waitFor(Res.string.warranty_owner_backup_done_body)
        assertSame(before, app.backupPlace.value)
        assertEquals("the folder", app.keyValueStore.getString(BACKUP_FOLDER_KEY))
        assertEquals(1, runBlocking { store.list("") }.size, "only the owner's bundle is in the place")
        assertNotNull(files.file)
        assertIs<OwnerBundleResult.Done>(runBlocking { phone().ownerBackup.restore(place(store), code) })
    }

    // @verifies REQ-SHDR-10#t
    @Test
    fun withNoCodeThePageOffersNoBackupAndWithNoPlaceTheScreenSaysSo() = runComposeUiTest {
        show(phone())
        shows(Res.string.warranty_owner_backup_needs_code)
        hides(Res.string.warranty_owner_backup_button)
        click(Res.string.warranty_owner_restore_button)
        shows(Res.string.migration_backup_no_place)
    }

    // @verifies REQ-SHDR-10#t
    @Test
    fun whereTheOwnersValuesCannotBeSealedNeitherIsOffered() = runComposeUiTest {
        show(phone(owner = null), first = true)
        shows(Res.string.warranty_owner_backup_unavailable)
        for (r in listOf(Res.string.warranty_owner_backup_button, Res.string.warranty_owner_restore_button, Res.string.warranty_owner_first_restore)) hides(r)
    }

    // @verifies REQ-SHDR-10#m
    @Test
    fun whereNothingIsKeptThePageDoesNotSayThatTheChoicesAre() = runComposeUiTest {
        show(phone(owner = null, memoryOnly = true))
        hides(Res.string.warranty_owner_backup_body)
    }

    // @verifies REQ-SHDR-10#t
    @Test
    fun onceAChoiceIsMadeForAnyHelmetNoRestoreIsOffered() = runComposeUiTest {
        val app = phone()
        app.choose("another helmet")
        show(app, first = true)
        shows(Res.string.warranty_owner_first_intro)
        shows(Res.string.warranty_owner_restore_note)
        hides(Res.string.warranty_owner_first_restore)
        hides(Res.string.warranty_owner_restore_button)
    }

    // @verifies REQ-SHDR-10#q
    // @verifies REQ-SHDR-10#t
    @Test
    fun aCodeOnShowIsNotDestroyedByTheRestoreOnTheFirstPage() = runComposeUiTest {
        val app = phone()
        show(app, first = true)
        onNodeWithText(text(Res.string.warranty_owner_restore_button)).assertIsEnabled()
        click(Res.string.warranty_owner_code_make)
        assertIs<OwnerCodeStep.ShowCode>(app.ownerRecoveryCode.step.value)
        onNodeWithText(text(Res.string.warranty_owner_restore_button)).assertIsNotEnabled()
    }

    // @verifies REQ-SHDR-10#t
    @Test
    fun aRestoreThatBroughtNothingLeavesTheOfferStandingAndTheTypedCodeIsNotKept() = runComposeUiTest {
        val place = place()
        val old = phone()
        val code = old.code()
        runBlocking { old.ownerBackup.backUp(place, evenIfEmpty = true) }
        show(phone(place), first = true)
        click(Res.string.warranty_owner_restore_button)
        click(fromPlace)
        onNode(hasSetTextAction()).performTextReplacement("half a code")
        click(Res.string.common_back)
        click(fromPlace)
        onNode(hasSetTextAction()).assertTextContains("")
        onNode(androidx.compose.ui.test.hasText("half a code")).assertDoesNotExist()
        onNode(hasSetTextAction()).performTextReplacement(code)
        click(Res.string.migration_restore_button)
        waitFor(Res.string.warranty_owner_restore_empty)
        click(Res.string.common_back)
        shows(Res.string.warranty_owner_first_restore)
    }

    // @verifies REQ-SHDR-10#o
    // @verifies REQ-SHDR-10#t
    @Test
    fun aHelmetThatConnectsDoesNotEndABackupOrRestoreTheOwnerHasOpen() = runComposeUiTest {
        val kv = InMemoryKeyValueStore().apply { putBoolean(PersistedKeys.FIRST_SETUP_KEY, true) }.forThePerson {
            putBoolean(PersistedKeys.AGE_CONFIRMED_KEY, true)
            putBoolean(OnboardingKeys.BIPA_ACCEPTED, true)
            putBoolean(OnboardingKeys.CONSENT_SHOWN, true)
        }
        val app = phone(place(), kv = kv)
        setContent { strings = used.associateWith { stringResource(it) }; NeurOneApp(app) }
        waitForIdle()
        onNodeWithText(text(Res.string.tab_settings)).performClick()
        waitForIdle()
        click(Res.string.settings_warranty_owner_button)
        click(Res.string.warranty_owner_restore_button)
        app.gattManager.onConnected(HUB)
        waitForIdle()
        shows(Res.string.warranty_owner_restore_intro)
        click(Res.string.common_back)
        shows(Res.string.warranty_owner_first_intro)
    }

    // @verifies REQ-SHDR-10#t
    // @verifies REQ-SW03-36#b
    @Test
    fun aNewPhonesFirstPageOffersTheRestoreAndTheCodeIsKeptOutOfCapture() = runComposeUiTest {
        val place = place()
        val old = phone()
        old.choose()
        val code = old.code()
        assertIs<OwnerBundleResult.Done>(runBlocking { old.ownerBackup.backUp(place) })
        val calls = mutableListOf<Boolean>()
        val new = phone(place)
        show(new, first = true, guard = ScreenCaptureGuard { calls += it })
        shows(Res.string.warranty_owner_first_restore)
        assertEquals(emptyList(), calls)
        click(Res.string.warranty_owner_restore_button)
        assertEquals(listOf(true), calls)
        shows(Res.string.warranty_owner_restore_intro)
        click(fromPlace)
        onNode(hasSetTextAction()).performTextReplacement("not a code")
        click(Res.string.migration_restore_button)
        waitUntil(timeoutMillis = 30_000) { onAllNodes(hasSetTextAction()).fetchSemanticsNodes().isNotEmpty() }
        onNode(hasSetTextAction()).performTextReplacement(code)
        click(Res.string.migration_restore_button)
        waitFor(Res.string.warranty_owner_restore_done_body)
        shows(Res.string.warranty_owner_restore_other_device)
        assertEquals(old.warrantyOwnerStore.record(HUB), assertNotNull(new.warrantyOwnerStore.record(HUB)))
        click(Res.string.common_back)
        assertEquals(listOf(true, false), calls)
        hides(Res.string.warranty_owner_first_restore)
        assertFalse(new.ownerRecoveryCode.isMade)
        shows(Res.string.warranty_owner_backup_needs_code)
    }

    private companion object {
        const val HUB = "hub-clinic"
    }
}
