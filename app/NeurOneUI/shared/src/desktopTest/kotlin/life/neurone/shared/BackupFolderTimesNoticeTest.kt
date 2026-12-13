package life.neurone.shared

import androidx.compose.runtime.Composable
import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.migration.ObjectStoreRoute
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.shared.ble.UnavailableBleCentral
import life.neurone.shared.migration.MemoryObjectStore
import life.neurone.shared.resources.*
import life.neurone.shared.ui.MigrationBackupScreen
import org.jetbrains.compose.resources.stringResource
import kotlin.test.Test

/**
 * A backup folder whose files show when they were written (Android's folder dialog, whose provider sets each file's times and offers no
 * call to change them) is said on the backup screen before any backup is made, and only there (`REQ-SW03-29` (f); the principal,
 * 2026-12-11, `OI-BACKUP-02` A).
 */
@OptIn(ExperimentalTestApi::class)
class BackupFolderTimesNoticeTest {

    private fun services(place: MigrationPlace) = AppServices(
        platform = object : PlatformServices {
            override val keyValueStore = InMemoryKeyValueStore()
            override val bleCentral = UnavailableBleCentral()
            override val protocolSigner = Ed25519ProtocolSigner()
            override val analyticsBackend = NoOpAnalyticsBackend()
            override val migrationPlace = place
            @Composable
            override fun rememberBleConnectAction(): () -> Unit = {}
        },
        scope = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined),
    )

    private fun place(showsWriteTimes: Boolean) = MigrationPlace(
        "Backups", MemoryObjectStore(), ObjectStoreRoute("android-folder", atomicClaim = false), showsWriteTimes = showsWriteTimes,
    )

    // @verifies REQ-SW03-29#f
    @Test
    fun aFolderThatShowsWhenEachFileWasWrittenIsSaidBeforeAnyBackupIsMade() = runComposeUiTest {
        var notice = ""
        var firstChoice = ""
        val app = services(place(showsWriteTimes = true))
        setContent {
            notice = stringResource(Res.string.migration_backup_folder_shows_times)
            firstChoice = stringResource(Res.string.migration_backup_kind_uhdr_title)
            MigrationBackupScreen(app, onDone = {})
        }
        waitForIdle()
        onNodeWithText(notice).assertExists()
        onNodeWithText(firstChoice).assertExists() // still at the first choice: nothing has been backed up
    }

    // @verifies REQ-SW03-29#f
    @Test
    fun aFolderWhoseTimesTheAppSetsHasNoSuchNotice() = runComposeUiTest {
        var notice = ""
        val app = services(place(showsWriteTimes = false))
        setContent {
            notice = stringResource(Res.string.migration_backup_folder_shows_times)
            MigrationBackupScreen(app, onDone = {})
        }
        waitForIdle()
        onNodeWithText(notice).assertDoesNotExist()
    }
}
