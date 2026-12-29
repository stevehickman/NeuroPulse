package life.neurone.desktop

import kotlinx.coroutines.runBlocking
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.put
import life.neurone.core.migration.FileStore
import life.neurone.core.migration.MigrationFlow
import life.neurone.core.migration.StandardMigrationHost
import life.neurone.shared.migration.DeviceKeys
import life.neurone.shared.migration.EraseActions
import life.neurone.shared.migration.FolderProblem
import java.nio.file.Files
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFailsWith

class DesktopOwnFilesTest {

    // @verifies SWR-MG-06
    @Test
    fun theClearTakesTheKeyValueFileAndLeavesTheBackupPlaceInTheSameFolder() = runBlocking<Unit> {
        val data = Files.createTempDirectory("np-desktop-data").toFile()
        data.resolve("np-app.properties").writeBytes(ByteArray(64) { 1 })
        data.resolve("np-app.properties.tmp").writeBytes(ByteArray(8) { 2 })
        data.resolve(BACKUP_FOLDER).mkdirs()
        data.resolve(BACKUP_FOLDER).resolve("bundle").writeBytes(ByteArray(100) { 3 })

        val files = desktopOwnFiles(data, data.resolve(BACKUP_FOLDER).path)
        assertEquals(listOf("data/np-app.properties", "data/np-app.properties.tmp"), files.list().map { it.path })
        files.delete("data/np-app.properties")
        assertEquals(false, data.resolve("np-app.properties").exists())
        assertFailsWith<IllegalArgumentException> { files.delete("data/$BACKUP_FOLDER/bundle") }
        assertEquals(100, data.resolve(BACKUP_FOLDER).resolve("bundle").length())
    }

    // It says that the erase has begun, so the next launch can finish one that the app was ended in for as long as there is anything else.
    // @verifies SWR-MG-08
    @Test
    fun theKeyValueFileIsTheLastOfTheFilesToGo() = runBlocking<Unit> {
        val data = Files.createTempDirectory("np-desktop-data").toFile()
        val store = FileKeyValueStore(data.resolve(KEY_VALUE_FILE)).also { it.putString("np.session.history", "ten sessions") }
        for (name in listOf("another.txt", "UHDR/session.edf", UNREADABLE_FILE_PREFIX + KEY_VALUE_FILE, "zone.txt")) data.resolve(name).also { it.parentFile.mkdirs() }.writeBytes(ByteArray(8))
        val files = desktopOwnFiles(data, data.resolve(BACKUP_FOLDER).path)
        val deleted = mutableListOf<String>()
        val watched = object : FileStore by files {
            override suspend fun delete(path: String) { deleted += path; files.delete(path) }
        }

        val erase = buildJsonObject { put("erase", true); put("canRemoveOsBond", false) }
        val done = MigrationFlow.run("clear", erase, StandardMigrationHost(emptyList(), null, EraseActions(DeviceKeys(store, null)) {}), null, store, null, watched)
        assertEquals("true", done["ok"].toString())
        assertEquals(5, deleted.size)
        assertEquals("data/$KEY_VALUE_FILE", deleted.last())
        assertEquals(null, FileKeyValueStore(data.resolve(KEY_VALUE_FILE)).getString("np.session.history"))
    }
}

class DesktopFolderPlacesTest {

    private fun temp() = Files.createTempDirectory("np-folder").toFile()

    // @verifies SWR-MG-10
    @Test
    fun theDataFolderAFolderAboveItAndAFolderInsideItOtherThanTheDefaultAreRefused() {
        val root = temp()
        val data = root.resolve("app-data").also { it.mkdirs() }
        val places = DesktopFolderPlaces(data) { null }
        assertEquals(FolderProblem.HoldsAppData, places.refusal(data.path), "the data folder itself")
        assertEquals(FolderProblem.HoldsAppData, places.refusal(root.path), "a folder above it")
        assertEquals(FolderProblem.HoldsAppData, places.refusal(data.resolve("..").path), "spelled with ..")
        assertEquals(FolderProblem.InsideAppData, places.refusal(data.resolve("mine").also { it.mkdirs() }.path), "a folder inside it other than the default: a locked erase would clear it")
        assertEquals(null, places.refusal(places.defaultFolder), "the default folder inside it is kept by every erase")
        assertEquals(null, places.refusal(temp().path), "a folder elsewhere")
    }

    // @verifies SWR-MG-10
    @Test
    fun aFolderThatDoesNotExistIsNotMadeExceptTheDefault() {
        val data = temp()
        val places = DesktopFolderPlaces(data) { null }
        assertFailsWith<IllegalArgumentException> { places.placeAt(data.parentFile.resolve("unplugged-drive").path) }
        assertEquals(false, data.parentFile.resolve("unplugged-drive").exists(), "nothing was made")
        places.placeAt(places.defaultFolder)
        assertEquals(true, data.resolve(BACKUP_FOLDER).isDirectory, "the default is made on first use")
    }

    // @verifies SWR-MG-10
    @Test
    fun theDialogsAnswerIsWhatChooseReturns() = runBlocking<Unit> {
        val data = temp()
        val elsewhere = temp()
        assertEquals(elsewhere.path, DesktopFolderPlaces(data) { elsewhere }.choose(data.path))
        assertEquals(null, DesktopFolderPlaces(data) { null }.choose(data.path), "a cancel")
    }

    // @verifies SWR-MG-06
    @Test
    fun theClearKeepsTheChosenFolderOnlyWhenItIsInsideTheDataFolder() = runBlocking<Unit> {
        val data = temp()
        val inside = data.resolve("my backups/week1").also { it.mkdirs() }.also { it.resolve("bundle").writeBytes(ByteArray(5)) }
        data.resolve("np-app.properties").writeBytes(ByteArray(5))
        assertEquals(listOf("data/np-app.properties"), desktopOwnFiles(data, inside.path).list().map { it.path })
        assertEquals(setOf("data/my backups/week1/bundle", "data/np-app.properties"), desktopOwnFiles(data, temp().path).list().map { it.path }.toSet(),
            "a folder outside the data folder keeps nothing here, so everything in the data folder is listed")
    }
}
