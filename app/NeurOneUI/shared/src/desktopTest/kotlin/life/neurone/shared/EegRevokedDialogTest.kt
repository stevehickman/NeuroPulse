package life.neurone.shared

import androidx.compose.runtime.Composable
import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.runBlocking
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.data.BundleKeyDerivation
import life.neurone.core.data.BundleKeyMethod
import life.neurone.core.data.SystemRandomSource
import life.neurone.core.migration.ObjectStore
import life.neurone.core.migration.ObjectStoreRoute
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.shared.ble.UnavailableBleCentral
import life.neurone.shared.migration.MemoryObjectStore
import life.neurone.shared.migration.WaveformBackup
import life.neurone.shared.resources.*
import life.neurone.shared.session.UhdrFolder
import life.neurone.shared.ui.BipaConsentScreen
import life.neurone.shared.ui.EegRecordingsDeleteDialog
import life.neurone.shared.ui.OnboardingKeys
import life.neurone.shared.ui.SettingsScreen
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertTrue

/**
 * Withdrawing the EEG release and deleting EEG recordings are two separate acts (`REQ-SW03-37`; NP-PRIV-ANALYSIS-006 F-16; `OI-PRIV-80`,
 * the principal, 2026-12-01): the withdrawal acts from then on and deletes nothing, the person is told so and where deleting is done,
 * and deleting is its own action in Settings that changes no consent.
 */
@OptIn(ExperimentalTestApi::class)
class EegRevokedDialogTest {
    private val used = listOf(
        Res.string.dashboard_revoke_button, Res.string.eeg_revoked_title, Res.string.eeg_revoked_body, Res.string.common_close,
        Res.string.common_cancel, Res.string.eeg_recordings_heading, Res.string.eeg_recordings_delete_button,
        Res.string.eeg_recordings_delete_title, Res.string.eeg_recordings_delete_confirm, Res.string.eeg_recordings_delete_confirm_button,
        Res.string.eeg_recordings_none, Res.string.eeg_recordings_deleted, Res.string.eeg_recordings_delete_failed,
        Res.string.age_withdrawing_this_release_stops_new_recordings, Res.string.eeg_recordings_backup_remove_all_button,
        Res.string.eeg_recordings_backup_pending, Res.string.eeg_recordings_backup_pending_button, Res.string.eeg_recordings_backup_title,
        Res.string.eeg_recordings_backup_clear,
    )
    private var strings: Map<StringResource, String> = emptyMap()
    private fun text(r: StringResource) = strings.getValue(r)

    private class Folder(override val store: ObjectStore = MemoryObjectStore()) : UhdrFolder {
        override fun protect(name: String) {}
    }

    /** A folder that lists its files and refuses to delete them. */
    private class StuckStore(private val inner: MemoryObjectStore = MemoryObjectStore()) : ObjectStore by inner {
        override suspend fun delete(name: String) = error("refused")
    }

    private fun folderWith(store: ObjectStore = MemoryObjectStore(), vararg names: String) = Folder(store).also { f ->
        runBlocking { names.forEach { f.store.put(it, byteArrayOf(1)) } }
    }

    private fun names(folder: UhdrFolder) = runBlocking { folder.store.list("") }.sorted()

    private fun services(kv: InMemoryKeyValueStore, folder: UhdrFolder?, place: MigrationPlace? = null) = AppServices(
        platform = object : PlatformServices {
            override val keyValueStore = kv
            override val bleCentral = UnavailableBleCentral()
            override val protocolSigner = Ed25519ProtocolSigner()
            override val analyticsBackend = NoOpAnalyticsBackend()
            override val uhdrFolder = folder
            override val migrationPlace = place
            @Composable
            override fun rememberBleConnectAction(): () -> Unit = {}
        },
        scope = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined),
    )

    /** The host's fixed backup place (as on iOS), which can hold a set of recordings. */
    private fun fixedPlace() = MigrationPlace("NeurOne Backups", MemoryObjectStore(), ObjectStoreRoute("documents-folder", atomicClaim = true))

    // @verifies REQ-SW03-37#b
    @Test
    fun theResultSaysWhatDeletingReachedInEachFolderBackupAndALockedOneCanBeEmptied() = runComposeUiTest {
        val kv = InMemoryKeyValueStore()
        val folder = folderWith(names = arrayOf("session_101.edf", "session_102.edf"))
        val place = fixedPlace()
        // A set made by hand: the automatic backup is off, so this phone keeps no key that opens it.
        runBlocking { WaveformBackup(folder).backUp(place, BundleKeyMethod.RECOVERY_CODE, BundleKeyDerivation.newRecoveryCode(SystemRandomSource).secret) }
        val app = services(kv, folder, place)
        var locked = ""
        var removed = ""
        setContent {
            strings = used.associateWith { stringResource(it) }
            locked = stringResource(Res.string.eeg_recordings_backup_locked, place.label)
            removed = stringResource(Res.string.eeg_recordings_backup_removed, place.label)
            SettingsScreen(app)
        }
        onNodeWithText(text(Res.string.eeg_recordings_delete_button)).performScrollTo().performClick()
        waitForIdle()
        onNodeWithText(text(Res.string.eeg_recordings_delete_confirm)).assertExists()
        onNodeWithText(text(Res.string.eeg_recordings_delete_confirm_button)).performClick()
        waitForIdle()
        onNodeWithText(text(Res.string.eeg_recordings_deleted)).assertExists()
        onNodeWithText(locked).assertExists()
        assertTrue(runBlocking { place.store.list("wf-") }.size == 3, "a locked set is not touched until the person chooses")

        onNodeWithText(text(Res.string.eeg_recordings_backup_remove_all_button)).performClick()
        waitForIdle()
        onNodeWithText(removed).assertExists()
        onNodeWithText(locked).assertDoesNotExist()
        assertTrue(runBlocking { place.store.list("wf-") }.isEmpty(), "every recording of that backup is gone")
        assertTrue(app.recordingsRemoval?.pending == false)
    }

    // @verifies REQ-SW03-37#b
    @Test
    fun settingsSaysWhileAFolderBackupStillHoldsDeletedRecordingsAndTriesAgain() = runComposeUiTest {
        val kv = InMemoryKeyValueStore()
        val place = fixedPlace()
        val app = services(kv, folderWith(names = arrayOf("session_101.edf")), place)
        // Deleted while that folder could not be reached; it holds no set now, so trying again finds nothing left.
        app.deletedRecordings.add(listOf(place.id), listOf("session_7.edf"))
        setContent {
            strings = used.associateWith { stringResource(it) }
            SettingsScreen(app)
        }
        onNodeWithText(text(Res.string.eeg_recordings_backup_pending)).performScrollTo().assertExists()
        onNodeWithText(text(Res.string.eeg_recordings_backup_pending_button)).performScrollTo().performClick()
        waitForIdle()
        onNodeWithText(text(Res.string.eeg_recordings_backup_title)).assertExists()
        onNodeWithText(text(Res.string.eeg_recordings_backup_clear)).assertExists()
        onNodeWithText(text(Res.string.common_close)).performClick()
        waitForIdle()
        onNodeWithText(text(Res.string.eeg_recordings_backup_pending)).assertDoesNotExist()
        assertEquals(listOf("session_101.edf"), names(app.platform.uhdrFolder!!), "trying again deletes nothing on this device")
    }

    // @verifies REQ-SW03-37#a
    @Test
    fun withdrawingTheReleaseSaysRecordingsStayAndOffersNoDeletion() = runComposeUiTest {
        val kv = InMemoryKeyValueStore().forThePerson { putBoolean(OnboardingKeys.BIPA_ACCEPTED, true) }
        val folder = folderWith(names = arrayOf("session_101.edf", "session_102.edf"))
        val app = services(kv, folder)
        setContent {
            strings = used.associateWith { stringResource(it) }
            SettingsScreen(app)
        }
        onNodeWithText(text(Res.string.dashboard_revoke_button)).performScrollTo().performClick()
        waitForIdle()
        assertFalse(kv.person().getBoolean(OnboardingKeys.BIPA_ACCEPTED), "the release is withdrawn")
        onNodeWithText(text(Res.string.eeg_revoked_title)).assertExists()
        onNodeWithText(text(Res.string.eeg_revoked_body)).assertExists()
        onNodeWithText(text(Res.string.eeg_recordings_delete_confirm_button)).assertDoesNotExist()
        onNodeWithText(text(Res.string.common_close)).performClick()
        waitForIdle()
        onNodeWithText(text(Res.string.eeg_revoked_title)).assertDoesNotExist()
        assertEquals(listOf("session_101.edf", "session_102.edf"), names(folder), "withdrawing deletes nothing")
    }

    // @verifies REQ-SW03-37#b
    @Test
    fun deletingIsItsOwnActionInSettingsAndChangesNoConsent() = runComposeUiTest {
        val kv = InMemoryKeyValueStore().forThePerson { putBoolean(OnboardingKeys.BIPA_ACCEPTED, true) }
        val folder = folderWith(names = arrayOf("session_101.edf", "session_102.edf", "notes.txt", "session_x.edf"))
        val app = services(kv, folder)
        setContent {
            strings = used.associateWith { stringResource(it) }
            SettingsScreen(app)
        }
        onNodeWithText(text(Res.string.eeg_recordings_delete_button)).performScrollTo().performClick()
        waitForIdle()
        onNodeWithText(text(Res.string.eeg_recordings_delete_confirm)).assertExists()
        onNodeWithText(text(Res.string.eeg_recordings_delete_confirm_button)).performClick()
        waitForIdle()
        onNodeWithText(text(Res.string.eeg_recordings_deleted)).assertExists()
        assertEquals(listOf("notes.txt", "session_x.edf"), names(folder), "only files named as a hub session's recording are deleted")
        assertTrue(kv.person().getBoolean(OnboardingKeys.BIPA_ACCEPTED), "deleting recordings leaves the release as it was")
        onNodeWithText(text(Res.string.dashboard_revoke_button)).assertExists()
    }

    // @verifies REQ-SW03-37#b
    @Test
    fun deletingIsOfferedWhenConsentIsNotGiven() = runComposeUiTest {
        val kv = InMemoryKeyValueStore().forThePerson { putBoolean(OnboardingKeys.BIPA_ACCEPTED, false) }
        val app = services(kv, folderWith(names = arrayOf("session_101.edf")))
        setContent {
            strings = used.associateWith { stringResource(it) }
            SettingsScreen(app)
        }
        onNodeWithText(text(Res.string.eeg_recordings_delete_button)).performScrollTo().assertExists()
    }

    // @verifies REQ-SW03-37#b
    @Test
    fun cancellingTheConfirmationDeletesNothing() = runComposeUiTest {
        val folder = folderWith(names = arrayOf("session_101.edf"))
        var dismissed = false
        setContent {
            strings = used.associateWith { stringResource(it) }
            EegRecordingsDeleteDialog(folder, onDismiss = { dismissed = true })
        }
        waitForIdle()
        onNodeWithText(text(Res.string.common_cancel)).performClick()
        waitForIdle()
        assertTrue(dismissed)
        assertEquals(listOf("session_101.edf"), names(folder), "nothing is deleted until the person confirms")
    }

    // @verifies REQ-SW03-37#b
    @Test
    fun withNoRecordingsOnThisDeviceItSaysSoAndDeletesNothing() = runComposeUiTest {
        val folder = folderWith(names = arrayOf("notes.txt"))
        setContent {
            strings = used.associateWith { stringResource(it) }
            EegRecordingsDeleteDialog(folder, onDismiss = {})
        }
        waitForIdle()
        onNodeWithText(text(Res.string.eeg_recordings_none)).assertExists()
        onNodeWithText(text(Res.string.eeg_recordings_delete_confirm_button)).assertDoesNotExist()
        onNodeWithText(text(Res.string.common_close)).assertExists()
        assertEquals(listOf("notes.txt"), names(folder))
    }

    // @verifies REQ-SW03-37#b
    @Test
    fun aRecordingTheFolderWillNotDeleteIsReportedAsStillThere() = runComposeUiTest {
        val folder = folderWith(StuckStore(), "session_101.edf")
        setContent {
            strings = used.associateWith { stringResource(it) }
            EegRecordingsDeleteDialog(folder, onDismiss = {})
        }
        waitForIdle()
        onNodeWithText(text(Res.string.eeg_recordings_delete_confirm_button)).performClick()
        waitForIdle()
        onNodeWithText(text(Res.string.eeg_recordings_delete_failed)).assertExists()
        onNodeWithText(text(Res.string.eeg_recordings_deleted)).assertDoesNotExist()
    }

    // @verifies REQ-SW03-37#c
    @Test
    fun theReleaseSaysWithdrawingDoesNotDeleteRecordingsAlreadyMade() = runComposeUiTest {
        setContent {
            strings = used.associateWith { stringResource(it) }
            BipaConsentScreen(onAccepted = {}, onDeclined = {})
        }
        waitForIdle()
        onNodeWithText(text(Res.string.age_withdrawing_this_release_stops_new_recordings).trim(), substring = true).assertExists()
    }
}
