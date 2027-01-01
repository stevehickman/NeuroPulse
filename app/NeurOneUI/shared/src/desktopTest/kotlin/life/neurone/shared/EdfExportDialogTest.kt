package life.neurone.shared

import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.runBlocking
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.migration.ObjectStore
import life.neurone.shared.migration.FileTransfer
import life.neurone.shared.migration.MemoryObjectStore
import life.neurone.shared.resources.*
import life.neurone.shared.session.EdfDownloadModel
import life.neurone.shared.session.RecordingKey
import life.neurone.shared.session.SealedUhdrFolder
import life.neurone.shared.session.UhdrFolder
import life.neurone.shared.ui.EdfDownloadSection
import org.jetbrains.compose.resources.stringResource
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertTrue

/**
 * The export of a recording as plain EDF+ (`REQ-SW03-87` (d); `OI-EDF-01` Q2, the principal, 2026-12-11): offered for a recording this
 * device holds, and written where the person chooses only after they are told the copy is not protected.
 */
@OptIn(ExperimentalTestApi::class)
class EdfExportDialogTest {

    private class Host : UhdrFolder {
        override val store: ObjectStore = MemoryObjectStore()
        override fun protect(name: String) {}
    }

    /** The system's save dialog, accepting every file it is offered. */
    private class Saving : FileTransfer {
        val saved = mutableListOf<Pair<String, ByteArray>>()
        override suspend fun save(name: String, bytes: ByteArray): Boolean { saved += name to bytes; return true }
        override suspend fun open(): ByteArray? = null
    }

    private val edf = ByteArray(512) { ' '.code.toByte() }.also { it[0] = '0'.code.toByte(); it[300] = 42 }

    private fun heldRecording(): EdfDownloadModel {
        val sealing = EncryptedKeyValueStore(InMemoryKeyValueStore(), InMemorySecretKeyStore(), setOf(RecordingKey.KEY))
        val folder = SealedUhdrFolder(Host(), RecordingKey(sealing, sealing))
        runBlocking { folder.store.put("session_12.edf", edf) }
        return EdfDownloadModel(folder, connected = { true }, ask = { true })
    }

    // @verifies REQ-SW03-87#d
    @Test
    fun aCopyIsWrittenOnlyAfterThePersonIsToldItIsNotProtected() = runComposeUiTest {
        val model = heldRecording()
        val files = Saving()
        var button = ""
        var body = ""
        var confirm = ""
        var done = ""
        setContent {
            button = stringResource(Res.string.edf_export_button)
            body = stringResource(Res.string.edf_export_body)
            confirm = stringResource(Res.string.edf_export_confirm)
            done = stringResource(Res.string.edf_exported)
            EdfDownloadSection(model, 12, files)
        }
        waitForIdle()
        onNodeWithText(button).performClick()
        waitForIdle()
        onNodeWithText(body).assertExists()
        assertTrue(files.saved.isEmpty(), "nothing is written before the person confirms")

        onNodeWithText(confirm).performClick()
        waitUntil(timeoutMillis = 10_000) { files.saved.isNotEmpty() }
        assertEquals("session_12.edf", files.saved.single().first)
        assertContentEquals(edf, files.saved.single().second, "the recording as the hub made it")
        waitForIdle()
        onNodeWithText(done).assertExists()
    }

    // @verifies REQ-SW03-87#d
    @Test
    fun aPersonWhoDoesNotConfirmGetsNoCopy() = runComposeUiTest {
        val model = heldRecording()
        val files = Saving()
        var button = ""
        var cancel = ""
        var body = ""
        setContent {
            button = stringResource(Res.string.edf_export_button)
            cancel = stringResource(Res.string.common_cancel)
            body = stringResource(Res.string.edf_export_body)
            EdfDownloadSection(model, 12, files)
        }
        waitForIdle()
        onNodeWithText(button).performClick()
        waitForIdle()
        onNodeWithText(cancel).performClick()
        waitForIdle()
        onNodeWithText(body).assertDoesNotExist()
        assertTrue(files.saved.isEmpty())
    }
}
