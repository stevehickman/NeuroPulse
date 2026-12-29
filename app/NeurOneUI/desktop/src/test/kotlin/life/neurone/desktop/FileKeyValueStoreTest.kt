package life.neurone.desktop

import java.nio.file.Files
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFails

class FileKeyValueStoreTest {
    // That a clear has begun must be on the disk before its first step, and a write that failed left it in memory only.
    // @verifies SWR-MG-08
    @Test
    fun whatCouldNotBeWrittenIsInTheFileOnceSyncHasAnswered() {
        val folder = Files.createTempDirectory("np-desktop-data").toFile()
        val file = folder.resolve(KEY_VALUE_FILE)
        val store = FileKeyValueStore(file)
        val inTheWay = folder.resolve("$KEY_VALUE_FILE.tmp").also { it.mkdirs() }
        assertFails { store.putString("a", "1") }
        assertFails { store.sync() }
        inTheWay.delete()

        store.sync()
        assertEquals("1", FileKeyValueStore(file).getString("a"))
    }
}
