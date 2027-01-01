package life.neurone.shared

import kotlinx.coroutines.test.runTest
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.data.BundleKeyDerivation
import life.neurone.core.data.BundleKeyMethod
import life.neurone.core.data.BundleSecret
import life.neurone.core.data.SystemRandomSource
import life.neurone.core.migration.ObjectStore
import life.neurone.core.migration.ObjectStoreRoute
import life.neurone.core.npps.NppsCore
import life.neurone.shared.migration.BackupRecordingsRemoval
import life.neurone.shared.migration.DeletedRecordings
import life.neurone.shared.migration.FolderRemoval
import life.neurone.shared.migration.MemoryObjectStore
import life.neurone.shared.migration.RecordingsFolder
import life.neurone.shared.migration.SecretBackupKey
import life.neurone.shared.migration.WaveformBackup
import life.neurone.shared.migration.WaveformBackupResult
import life.neurone.shared.migration.WaveformRemoval
import life.neurone.shared.migration.WaveformRestoreResult
import life.neurone.shared.session.UhdrFolder
import life.neurone.shared.session.deleteRecordings
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertIs
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * Deleting a person's recordings reaches every folder backup the app can open, and no restore puts a deleted one back (`REQ-SW03-37` (b),
 * `REQ-SW03-29` (a), (c); `OI-PRIV-80` (2), the principal, 2026-12-11, option B).
 */
class RecordingsBackupRemovalTest {

    private class Folder : UhdrFolder {
        override val store: ObjectStore = MemoryObjectStore()
        override fun protect(name: String) {}
    }

    private val route = ObjectStoreRoute("test", atomicClaim = true)
    private fun place(store: ObjectStore = MemoryObjectStore(), label: String = "the drive") = MigrationPlace(label, store, route)
    private fun secret(): BundleSecret = BundleKeyDerivation.newRecoveryCode(SystemRandomSource).secret
    private fun recording(id: Int) = ByteArray(4_000) { ((it + id) * 7 % 251).toByte() }
    private suspend fun Folder.add(vararg ids: Int) = ids.forEach { store.put("session_$it.edf", recording(it)) }
    private suspend fun Folder.names() = store.list("session_").sorted()
    private suspend fun MigrationPlace.files() = store.list("wf-").sorted()

    /** What a backup in [place] holds, read by restoring it on a phone that never deleted anything. */
    private suspend fun heldIn(place: MigrationPlace, s: BundleSecret): List<String> {
        val fresh = Folder()
        WaveformBackup(fresh).restore(place, s)
        return fresh.names()
    }

    private class Fixture(val folder: Folder, val deleted: DeletedRecordings, val backup: WaveformBackup, val kv: InMemoryKeyValueStore)

    private fun fixture(): Fixture {
        val kv = InMemoryKeyValueStore()
        val folder = Folder()
        val deleted = DeletedRecordings(kv)
        return Fixture(folder, deleted, WaveformBackup(folder, deleted = deleted), kv)
    }

    // @verifies REQ-SW03-37#b
    // @verifies REQ-SW03-29#a
    @Test fun deleting_removes_the_recordings_at_once_from_a_set_the_kept_key_opens() = runTest {
        val f = fixture(); f.folder.add(1, 2, 3)
        val place = place(); val s = secret()
        f.backup.backUp(place, BundleKeyMethod.RECOVERY_CODE, s)
        place.store.put("np-migration-bundle.npbk", byteArrayOf(9))
        val removal = BackupRecordingsRemoval({ listOf(RecordingsFolder(place.id) { place }) }, { SecretBackupKey(BundleKeyMethod.RECOVERY_CODE, s) }, f.backup, f.deleted)

        val done = f.folder.deleteRecordings(removal)
        assertEquals(0, done.left)
        val reached = done.backups.single()
        assertIs<FolderRemoval.Removed>(reached)
        assertEquals("the drive", reached.label)
        assertEquals(listOf(WaveformBackup.INDEX_NAME), place.files(), "the index drops them and their files go")
        assertNotNull(place.store.get("np-migration-bundle.npbk"), "the bundle beside them is not touched")
        assertTrue(heldIn(place, s).isEmpty(), "no restore of the backup puts one back")
        assertFalse(removal.pending)
        assertNull(f.kv.getString(DeletedRecordings.KEY), "nothing is kept once every folder is done")
    }

    // @verifies REQ-SW03-37#b
    // @verifies REQ-SW03-29#c
    @Test fun a_restore_never_puts_back_a_recording_deleted_on_this_device_and_removes_it_from_the_set() = runTest {
        val f = fixture(); f.folder.add(1, 2)
        val place = place(); val s = secret()
        f.backup.backUp(place, BundleKeyMethod.RECOVERY_CODE, s)
        // Deleted while the folder could not be reached: listed, not yet removed.
        f.folder.store.delete("session_1.edf")
        f.deleted.add(listOf(place.id), listOf("session_1.edf"))

        val restored = f.backup.restore(place, s)
        assertIs<WaveformRestoreResult.Done>(restored)
        assertEquals(0, restored.restored); assertEquals(1, restored.alreadyHere); assertEquals(1, restored.withheld)
        assertEquals(listOf("session_2.edf"), f.folder.names(), "the deleted recording is not put back")
        assertEquals(listOf("session_2.edf"), heldIn(place, s), "the restore removed it from the set too")
        assertTrue(f.deleted.folders().isEmpty())
    }

    // @verifies REQ-SW03-29#a
    @Test fun the_next_backup_drops_the_deleted_recordings_from_the_set_it_opens() = runTest {
        val f = fixture(); f.folder.add(1, 2, 3)
        val place = place(); val s = secret()
        f.backup.backUp(place, BundleKeyMethod.RECOVERY_CODE, s)
        f.folder.store.delete("session_2.edf")
        f.deleted.add(listOf(place.id), listOf("session_2.edf"))

        val made = f.backup.backUp(place, BundleKeyMethod.RECOVERY_CODE, s)
        assertIs<WaveformBackupResult.Done>(made)
        assertEquals(0, made.written); assertEquals(2, made.total); assertEquals(1, made.removed)
        assertEquals(3, place.files().size, "two recordings and the index: the deleted one's file is gone")
        assertEquals(listOf("session_1.edf", "session_3.edf"), heldIn(place, s))
        assertTrue(f.deleted.folders().isEmpty())
    }

    // @verifies REQ-SW03-37#b
    @Test fun a_folder_that_cannot_be_reached_keeps_them_listed_and_is_finished_when_it_can_be() = runTest {
        val f = fixture(); f.folder.add(1)
        val drive = place(); val s = secret()
        f.backup.backUp(drive, BundleKeyMethod.RECOVERY_CODE, s)
        var plugged = false
        val removal = BackupRecordingsRemoval(
            { listOf(RecordingsFolder(drive.id) { if (plugged) drive else error("not plugged in") }) },
            { SecretBackupKey(BundleKeyMethod.RECOVERY_CODE, s) }, f.backup, f.deleted,
        )

        val done = f.folder.deleteRecordings(removal)
        assertIs<FolderRemoval.NotReached>(done.backups.single())
        assertTrue(removal.pending)
        assertEquals(setOf("session_1.edf"), f.deleted.names())
        assertEquals(listOf("session_1.edf"), heldIn(drive, s), "nothing could be removed yet")

        plugged = true
        assertIs<FolderRemoval.Removed>(removal.retry().single())
        assertFalse(removal.pending)
        assertTrue(heldIn(drive, s).isEmpty())
    }

    // @verifies REQ-SW03-37#b
    @Test fun a_set_this_phone_has_no_key_to_is_left_alone_until_its_secret_opens_it() = runTest {
        val f = fixture(); f.folder.add(1, 2)
        val place = place(); val s = secret()
        f.backup.backUp(place, BundleKeyMethod.RECOVERY_CODE, s)
        val before = place.files()
        val removal = BackupRecordingsRemoval({ listOf(RecordingsFolder(place.id) { place }) }, { null }, f.backup, f.deleted)

        val done = f.folder.deleteRecordings(removal)
        val locked = done.backups.single()
        assertIs<FolderRemoval.Locked>(locked)
        assertEquals("the drive", locked.label)
        assertEquals(before, place.files(), "no key, so nothing is touched: the app cannot tell which file is which")
        assertTrue(removal.pending)

        // A backup made there with its code or passphrase opens the set, and finishes it.
        val made = f.backup.backUp(place, BundleKeyMethod.RECOVERY_CODE, s)
        assertIs<WaveformBackupResult.Done>(made)
        assertEquals(2, made.removed)
        assertTrue(heldIn(place, s).isEmpty())
        assertFalse(removal.pending)
    }

    // @verifies REQ-SW03-37#b
    @Test fun the_person_may_remove_all_of_a_locked_sets_recordings_and_the_bundle_stays() = runTest {
        val f = fixture(); f.folder.add(1, 2)
        val place = place(); val s = secret()
        f.backup.backUp(place, BundleKeyMethod.RECOVERY_CODE, s)
        place.store.put("np-migration-bundle.npbk", byteArrayOf(9))
        val removal = BackupRecordingsRemoval({ listOf(RecordingsFolder(place.id) { place }) }, { null }, f.backup, f.deleted)
        assertIs<FolderRemoval.Locked>(f.folder.deleteRecordings(removal).backups.single())

        val all = removal.removeAll(place.id)
        assertIs<FolderRemoval.Removed>(all)
        assertTrue(place.files().isEmpty(), "every recording and the index are gone")
        assertNotNull(place.store.get("np-migration-bundle.npbk"))
        assertEquals(WaveformRestoreResult.NoneInBackup, WaveformBackup(Folder()).restore(place, s))
        assertFalse(removal.pending)
        assertEquals(WaveformRemoval.NoneInBackup, f.backup.removeAll(place), "an empty folder has nothing left to remove")
    }

    // @verifies REQ-SW03-37#b
    @Test fun a_recording_this_device_holds_again_is_no_longer_deleted() = runTest {
        val f = fixture(); f.folder.add(1)
        val place = place(); val s = secret()
        f.backup.backUp(place, BundleKeyMethod.RECOVERY_CODE, s)
        f.deleted.add(listOf(place.id, "elsewhere"), listOf("session_1.edf"))

        // The recording is on the device (downloaded again, say), so the backup keeps it and the list lets it go.
        val made = f.backup.backUp(place, BundleKeyMethod.RECOVERY_CODE, s) as WaveformBackupResult.Done
        assertEquals(0, made.removed)
        assertEquals(listOf("session_1.edf"), heldIn(place, s))
        assertTrue(f.deleted.names().isEmpty())
        assertTrue(f.deleted.folders().isEmpty(), "a folder left with no name to remove is done")
    }

    // @verifies REQ-SW03-37#b
    @Test fun a_folder_with_no_set_holds_nothing_to_remove_and_is_said_as_nothing() = runTest {
        val f = fixture(); f.folder.add(1)
        val empty = place()
        val removal = BackupRecordingsRemoval({ listOf(RecordingsFolder(empty.id) { empty }) }, { null }, f.backup, f.deleted)
        assertIs<FolderRemoval.NothingThere>(f.folder.deleteRecordings(removal).backups.single())
        assertFalse(removal.pending)

        val none = BackupRecordingsRemoval({ emptyList() }, { null }, f.backup, f.deleted)
        f.folder.add(2)
        assertTrue(f.folder.deleteRecordings(none).backups.isEmpty(), "with no folder backup there is nothing to say or keep")
        assertNull(f.kv.getString(DeletedRecordings.KEY))
    }

    // @verifies REQ-SW03-37#b
    @Test fun a_folder_the_app_no_longer_uses_stays_listed_and_is_said_as_such() = runTest {
        val f = fixture()
        f.deleted.add(listOf("/media/old-drive"), listOf("session_1.edf"))
        val removal = BackupRecordingsRemoval({ emptyList() }, { null }, f.backup, f.deleted)
        val again = removal.retry().single()
        assertIs<FolderRemoval.NotInUse>(again)
        assertEquals("/media/old-drive", again.folder)
        assertTrue(removal.pending, "it is finished only if the person chooses that folder again")
        assertIs<FolderRemoval.NotInUse>(removal.removeAll("/media/old-drive"))
    }

    // @verifies REQ-SW03-37#b
    @Test fun a_recording_the_device_would_not_delete_is_not_removed_from_a_backup() = runTest {
        val kv = InMemoryKeyValueStore()
        val inner = MemoryObjectStore()
        val stuck = object : UhdrFolder {
            override val store: ObjectStore = object : ObjectStore by inner {
                override suspend fun delete(name: String) = if (name == "session_2.edf") error("refused") else inner.delete(name)
            }
            override fun protect(name: String) {}
        }
        stuck.store.put("session_1.edf", recording(1)); stuck.store.put("session_2.edf", recording(2))
        val deleted = DeletedRecordings(kv)
        val backup = WaveformBackup(stuck, deleted = deleted)
        val place = place(); val s = secret()
        backup.backUp(place, BundleKeyMethod.RECOVERY_CODE, s)
        val removal = BackupRecordingsRemoval({ listOf(RecordingsFolder(place.id) { place }) }, { SecretBackupKey(BundleKeyMethod.RECOVERY_CODE, s) }, backup, deleted)

        val done = stuck.deleteRecordings(removal)
        assertEquals(1, done.left)
        assertIs<FolderRemoval.Removed>(done.backups.single())
        assertEquals(listOf("session_2.edf"), heldIn(place, s), "the one the person still holds stays in the backup")
        assertFalse(removal.pending)
    }

    // @verifies REQ-SW03-37#b
    @Test fun the_list_belongs_to_this_install_is_sealed_at_rest_and_is_never_carried() {
        val lists = NppsCore.migration(buildJsonObject { put("op", "itemKeys") })
        fun list(name: String) = lists[name]?.jsonArray?.map { it.jsonPrimitive.content }.orEmpty()
        val carried = lists["carried"]!!.jsonObject.values.flatMap { v -> v.jsonArray.map { it.jsonPrimitive.content } }
        assertTrue(DeletedRecordings.KEY in list("perInstall"), "it names this phone's sessions and goes with a clear or an erase")
        assertFalse(DeletedRecordings.KEY in carried, "no bundle carries it")
        assertTrue(DeletedRecordings.KEY in list("sealedAtRest"), "it is UHDR and sealed with the person's state")
    }
}
