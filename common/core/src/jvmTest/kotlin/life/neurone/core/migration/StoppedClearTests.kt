package life.neurone.core.migration

import kotlinx.coroutines.test.runTest
import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.JsonObjectBuilder
import kotlinx.serialization.json.boolean
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.common.ClearRecord
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.ProtectedStorage
import life.neurone.core.data.BundleKeyDerivation
import life.neurone.core.data.BundleKeyMethod
import life.neurone.core.data.BundleSecretResult
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * A clear of the old phone that stops part way (`SWR-MG-08`), over the real core and the stores the app uses. The phone's own record of
 * its backup is sealed under the key that a clear destroys first, so no later try can check a confirmation against it.
 */
class StoppedClearTests {
    /** The app's store on a phone: what is written can be read at once, and is in storage once it is synced, which a full disk refuses. */
    private class Disk(private var stored: Map<String, String> = emptyMap()) : KeyValueStore by InMemoryKeyValueStore() {
        private val values = stored.toMutableMap()
        var isFull = false
        override fun getString(key: String) = values[key]
        override fun putString(key: String, value: String) { values[key] = value }
        override fun remove(key: String) { values.remove(key) }
        override fun sync() {
            check(!isFull) { "the disk is full" }
            stored = values.toMap()
        }

        /** What the app finds when it is started again. */
        fun afterARestart() = Disk(stored)
    }

    /** A phone, and the app that runs on it. */
    private class Phone {
        var disk = Disk()
            private set
        val key = InMemorySecretKeyStore()
        val ownersKey = InMemorySecretKeyStore()
        private var run = open()
        val store get() = run.store

        /** A step of the app's own that fails, and what happens as the key is destroyed. */
        var failingStep: String? = null
        var asTheKeyGoes: () -> Unit = {}

        private fun open() = ProtectedStorage.open(disk, key) { EncryptedKeyValueStore.uhdrKeys() }.withOwnerTier(disk, ownersKey, key)

        fun restart() {
            disk = disk.afterARestart()
            run = open()
        }

        private suspend fun flow(name: String, route: BackupRoute?, erase: Boolean = false, params: JsonObjectBuilder.() -> Unit) = MigrationFlow.run(
            name,
            buildJsonObject {
                put("route", (route ?: InMemoryBackupRoute()).toJson())
                put("hostItems", JsonArray(emptyList()))
                params()
            },
            StandardMigrationHost(emptyList(), route, object : ClearActions {
                override suspend fun run(step: String): Boolean {
                    if (step == failingStep) return false
                    if (step == "destroyEncryptionKey") {
                        this@Phone.run.sealing!!.destroyKey()
                        if (erase) ownersKey.destroy()
                        asTheKeyGoes()
                    }
                    return true
                }
            }),
            (BundleKeyDerivation.passphraseSecret("a long enough passphrase") as BundleSecretResult.Ok).secret, store,
        )

        /** Back the phone up for a move to [route], and answer which backup it is. */
        suspend fun backUpTo(route: BackupRoute): String {
            val done = flow("backup", route) { put("kind", "migrate"); put("method", BundleKeyMethod.PASSPHRASE.wire) }
            assertTrue(done.ok, "$done")
            return done.text("bundleHash")
        }

        suspend fun restoreFrom(route: BackupRoute) = assertTrue(flow("restore", route) {}.ok)
        suspend fun clear(route: BackupRoute, bundleHash: String) = flow("clear", route) { put("bundleHash", bundleHash) }
        suspend fun finishTheClear() = flow("clear", null) { put("resume", true) }
        suspend fun erase() = flow("clear", null, erase = true) { put("erase", true) }
    }

    private val history = "np.session.history"
    private val place = InMemoryBackupRoute()

    /** Ann's phone, whose backup her new phone has restored. */
    private suspend fun movedPhone(): Pair<Phone, String> {
        val old = Phone()
        old.store.putString(history, "ten sessions")
        old.store.putString(EncryptedKeyValueStore.OWNER_ROLE_KEY, "{}")
        val hash = old.backUpTo(place)
        old.disk.sync()
        Phone().restoreFrom(place)
        return old to hash
    }

    /** The same after a clear that stopped at its third step, and after the app was started again. */
    private suspend fun phoneWhoseClearStopped(): Phone {
        val (old, hash) = movedPhone()
        old.failingStep = "forgetPairingRecord"
        assertFalse(old.clear(place, hash).ok)
        old.failingStep = null
        old.restart()
        return old
    }

    // It can be the only copy of what was saved since.
    // @verifies SWR-MG-08
    @Test fun a_backup_no_new_phone_has_read_is_not_cleared_because_an_earlier_clear_had_begun() = runTest {
        val phone = phoneWhoseClearStopped()
        phone.store.putString(history, "a later session")
        val later = InMemoryBackupRoute()

        val answer = phone.clear(later, phone.backUpTo(later))
        assertFalse(answer.ok)
        assertEquals("no_confirmation", answer.text("reason"))
        assertEquals("a later session", phone.store.getString(history))
    }

    // @verifies SWR-MG-08
    // @verifies SWR-MG-17#a
    @Test fun an_erase_destroys_the_keys_made_since_a_clear_stopped_and_all_that_was_sealed_under_them() = runTest {
        val phone = phoneWhoseClearStopped()
        phone.store.putString(history, "a later session")
        assertNotNull(phone.key.load())
        assertNotNull(phone.ownersKey.load())

        assertTrue(phone.erase().ok)
        assertNull(phone.key.load())
        assertNull(phone.ownersKey.load())
        assertNull(phone.disk.getString(history))
        assertNull(phone.disk.getString(EncryptedKeyValueStore.OWNER_ROLE_KEY))
    }

    // @verifies SWR-MG-08
    @Test fun a_clear_whose_disk_fills_up_as_the_key_is_destroyed_can_still_be_finished() = runTest {
        val (phone, hash) = movedPhone()
        phone.asTheKeyGoes = { phone.disk.isFull = true }
        assertFalse(phone.clear(place, hash).ok, "not done while the record of it is in storage")

        phone.asTheKeyGoes = {}
        phone.restart()
        assertNotNull(ClearRecord.begun(phone.disk))
        assertTrue(phone.finishTheClear().ok)
        assertNull(phone.disk.getString(history))
    }

    // The run that failed goes on, and what it saves makes a new key.
    // @verifies SWR-MG-08
    // @verifies SWR-MG-09
    @Test fun a_clear_that_stopped_is_finished_with_the_key_made_since_and_leaves_the_warranty_owners_data() = runTest {
        val phone = phoneWhoseClearStopped()
        phone.store.putString(history, "a later session")

        assertTrue(phone.finishTheClear().ok)
        assertNull(phone.key.load())
        assertNull(phone.disk.getString(history))
        assertEquals("{}", phone.store.getString(EncryptedKeyValueStore.OWNER_ROLE_KEY))
    }

    // @verifies SWR-MG-08
    @Test fun the_key_is_destroyed_only_once_the_record_that_the_clear_has_begun_is_in_storage() = runTest {
        val (phone, hash) = movedPhone()
        var atTheNextLaunch: ClearRecord? = null
        phone.asTheKeyGoes = { atTheNextLaunch = ClearRecord.begun(phone.disk.afterARestart()) }
        assertTrue(phone.clear(place, hash).ok)
        assertFalse(assertNotNull(atTheNextLaunch).keyDestroyed)
    }

    // @verifies SWR-MG-08
    @Test fun a_clear_that_cannot_be_recorded_destroys_nothing_and_has_not_begun() = runTest {
        val (phone, hash) = movedPhone()
        phone.disk.isFull = true
        assertEquals("step_failed", phone.clear(place, hash).text("reason"))
        assertEquals("ten sessions", phone.store.getString(history))
        assertNull(ClearRecord.begun(phone.disk), "nor does this run think so, whose store kept the write that failed")

        phone.disk.isFull = false
        assertTrue(phone.clear(place, hash).ok)
    }

    // @verifies SWR-MG-06
    // @verifies SWR-MG-08
    @Test fun once_a_clear_says_it_is_done_storage_holds_nothing_of_the_persons_and_nothing_more_to_finish() = runTest {
        val (phone, hash) = movedPhone()
        assertNull(ClearRecord.finished(phone.disk))
        assertTrue(phone.clear(place, hash).ok)

        phone.restart()
        assertNull(phone.disk.getString(history))
        assertNull(ClearRecord.begun(phone.disk))
        assertEquals("no_confirmation", phone.finishTheClear().text("reason"))
        assertEquals(ClearRecord(isErase = false, keyDestroyed = false, keyKept = false, removeOsBond = true), ClearRecord.finished(phone.disk))
    }

    // @verifies SWR-MG-06
    // @verifies SWR-MG-17#d
    @Test fun what_a_finished_clear_has_left_to_say_is_there_at_every_launch_until_it_was_read() = runTest {
        val phone = Phone()
        assertTrue(phone.erase().ok)
        repeat(2) {
            phone.restart()
            assertEquals(ClearRecord(isErase = true, keyDestroyed = false, keyKept = false, removeOsBond = true), ClearRecord.finished(phone.disk))
        }
        ClearRecord.wasRead(phone.disk)
        phone.disk.sync()
        phone.restart()
        assertNull(ClearRecord.finished(phone.disk))
    }

    // The next launch tries to remove it again, whether the person has read of it or not.
    // @verifies SWR-MG-17#b
    @Test fun that_an_erase_had_to_leave_a_key_stays_written_down_until_the_key_is_gone() {
        val marker = EncryptedKeyValueStore.clearedMarkerKey()
        val disk = Disk(mapOf(marker to "erase,key,bond"))
        assertTrue(ClearRecord.leftAKey(disk))
        ClearRecord.wasRead(disk)
        assertNull(ClearRecord.finished(disk), "it is not said again")
        assertTrue(ClearRecord.leftAKey(disk))
        ClearRecord.keyIsGone(disk)
        assertNull(disk.getString(marker))

        disk.putString(marker, "erase,key,bond")
        ClearRecord.keyIsGone(disk)
        assertFalse(ClearRecord.leftAKey(disk))
        assertEquals(ClearRecord(isErase = true, keyDestroyed = false, keyKept = false, removeOsBond = true), ClearRecord.finished(disk))
    }

    // @verifies SWR-MG-06
    // @verifies SWR-MG-08
    @Test fun a_record_of_an_earlier_version_counts_as_begun_and_its_marker_says_nothing() = runTest {
        val disk = Disk(mapOf("np.migration.clear-progress" to "destroyEncryptionKey,overwriteAndDeleteFiles", "np.migration.cleared" to "true"))
        assertEquals(ClearRecord(isErase = false, keyDestroyed = true, keyKept = false, removeOsBond = false), ClearRecord.begun(disk))
        assertNull(ClearRecord.finished(disk))
    }

    private companion object {
        val JsonObject.ok get() = this["ok"]!!.jsonPrimitive.boolean
        fun JsonObject.text(key: String) = this[key]!!.jsonPrimitive.content
    }
}
