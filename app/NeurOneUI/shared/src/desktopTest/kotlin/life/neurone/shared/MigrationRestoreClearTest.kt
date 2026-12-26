package life.neurone.shared

import kotlinx.coroutines.CompletableDeferred
import kotlinx.coroutines.awaitCancellation
import kotlinx.coroutines.cancelAndJoin
import kotlinx.coroutines.launch
import kotlinx.coroutines.test.runTest
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.migration.ClearActions
import life.neurone.core.migration.ObjectStore
import life.neurone.core.migration.ObjectStoreRoute
import life.neurone.core.npps.NppsCore
import life.neurone.shared.migration.BackupKind
import life.neurone.shared.migration.BackupStep
import life.neurone.shared.migration.ClearStep
import life.neurone.shared.migration.MessageGroup
import life.neurone.shared.migration.MigrationBackupModel
import life.neurone.shared.migration.MigrationClearModel
import life.neurone.shared.migration.MigrationRestoreModel
import life.neurone.shared.migration.RestoreReport
import life.neurone.shared.migration.RestoreStep
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertSame
import kotlin.test.assertTrue

/** The restore and clear screens' steps, without Compose: what they ask the core, and in what order (SWR-MG-03 to SWR-MG-09). */
class MigrationRestoreClearTest {
    private class MemoryStore : ObjectStore {
        val objects = linkedMapOf<String, ByteArray>()
        override suspend fun get(name: String) = objects[name]?.copyOf()
        override suspend fun put(name: String, bytes: ByteArray) { objects[name] = bytes.copyOf() }
        override suspend fun createIfAbsent(name: String, bytes: ByteArray): Boolean {
            if (name in objects) return false
            objects[name] = bytes.copyOf()
            return true
        }
        override suspend fun delete(name: String) { objects.remove(name) }
        override suspend fun list(prefix: String) = objects.keys.filter { it.startsWith(prefix) }
        override suspend fun freeSpace(): Long? = 1L shl 30
    }

    private class RecordingActions : ClearActions {
        val ran = mutableListOf<String>()
        override suspend fun run(step: String): Boolean { ran += step; return true }
    }

    private val route = ObjectStoreRoute("test", atomicClaim = true)
    private val passphrase = "a long enough passphrase"

    private fun place(store: ObjectStore) = MigrationPlace("test place", store, route)

    private fun filled(): InMemoryKeyValueStore {
        val carried = NppsCore.migration(buildJsonObject { put("op", "itemKeys") })["carried"]!!.jsonObject
        return InMemoryKeyValueStore().also { kv ->
            carried.values.flatMap { v -> v.jsonArray.map { it.jsonPrimitive.content } }.forEach { kv.putString(it, "value-of-$it") }
        }
    }

    private suspend fun backUp(store: ObjectStore, kv: InMemoryKeyValueStore, secret: String = passphrase) {
        val m = MigrationBackupModel(place(store), kv)
        m.chooseKind(BackupKind.MIGRATE)
        m.continueToMethod()
        m.usePassphrase()
        m.submitPassphrase(secret)
        assertTrue(m.step.value is BackupStep.Done, "the backup was not made: ${m.step.value}")
    }

    private suspend fun restoreOnto(store: ObjectStore, kv: InMemoryKeyValueStore, secret: String = passphrase): MigrationRestoreModel {
        val m = MigrationRestoreModel(place(store), kv)
        m.look()
        m.submitSecret(secret)
        return m
    }

    // @verifies SWR-MG-05
    @Test fun the_restore_screen_reads_the_header_before_it_asks_for_anything() = runTest {
        val store = MemoryStore()
        backUp(store, filled())
        val m = MigrationRestoreModel(place(store), InMemoryKeyValueStore())
        assertEquals(RestoreStep.Looking, m.step.value)
        m.look()
        val s = m.step.value as RestoreStep.EnterSecret
        assertEquals(BackupKind.MIGRATE, s.info.kind)
        assertEquals(life.neurone.core.data.BundleKeyMethod.PASSPHRASE, s.info.method)
        assertNull(s.problem)
    }

    // @verifies SWR-MG-03
    // @verifies SWR-MG-08
    @Test fun a_restore_says_what_it_restored_and_what_it_could_not_and_confirms_last() = runTest {
        val store = MemoryStore()
        val old = filled()
        backUp(store, old)
        val fresh = InMemoryKeyValueStore()
        val m = restoreOnto(store, fresh)
        val r = (m.step.value as RestoreStep.Done).report
        assertTrue("protocols" in r.restored && "sessionHistory" in r.restored)
        assertTrue(r.confirmed)
        assertEquals(old.getString("np.session.history"), fresh.getString("np.session.history"))
        // No consent adapter is wired here, so the backup holds no withdrawal record: it is reported as missing. Grants are
        // never carried, and the person is told their earlier choices were not restored (SWR-MG-04).
        assertTrue("withdrawalState" in r.missing)
        assertTrue(r.consentNotRestored)
    }

    /** A place that takes the new phone's confirmation and never says so: whoever writes it waits until they are cut off. */
    private class SilentOnceConfirmed(val inner: MemoryStore) : ObjectStore by inner {
        val confirmed = CompletableDeferred<Unit>()
        private val confirmation = NppsCore.migration(buildJsonObject { put("op", "objectNames") })["confirmation"]!!.jsonPrimitive.content
        override suspend fun put(name: String, bytes: ByteArray) {
            inner.put(name, bytes)
            if (name == confirmation) { confirmed.complete(Unit); awaitCancellation() }
        }
    }

    // The app that is running reads the store again once a restore has written to it (`OI-PRIV-19`). One that is cut short may have written
    // everything and told the old phone, which may then be cleared: it counts too, though there is no report of it.
    // @verifies SWR-MG-08
    @Test fun the_running_app_hears_of_a_restore_that_finished_or_was_cut_short_and_not_of_one_that_failed() = runTest {
        val store = MemoryStore()
        backUp(store, filled())
        val heard = mutableListOf<RestoreReport?>()

        val refused = MigrationRestoreModel(place(store), InMemoryKeyValueStore(), onRestored = { heard += it })
        refused.look()
        refused.submitSecret("another long enough passphrase")
        assertTrue(heard.isEmpty(), "nothing was written")

        val silent = SilentOnceConfirmed(store)
        val fresh = InMemoryKeyValueStore()
        val left = MigrationRestoreModel(place(silent), fresh, onRestored = { heard += it })
        left.look()
        val restoring = launch { left.submitSecret(passphrase) }
        silent.confirmed.await()
        restoring.cancelAndJoin()
        assertEquals(listOf<RestoreReport?>(null), heard)
        assertEquals("value-of-np.session.history", fresh.getString("np.session.history"), "it had been restored")

        heard.clear()
        backUp(store, filled())
        val finished = MigrationRestoreModel(place(store), InMemoryKeyValueStore(), onRestored = { heard += it })
        finished.look()
        finished.submitSecret(passphrase)
        assertSame((finished.step.value as RestoreStep.Done).report, heard.single())
    }

    // @verifies SWR-MG-02
    // @verifies SWR-MG-07
    @Test fun a_secret_that_does_not_open_the_backup_can_be_tried_again_and_leaves_no_claim() = runTest {
        val store = MemoryStore()
        backUp(store, filled())
        val fresh = InMemoryKeyValueStore()
        val m = MigrationRestoreModel(place(store), fresh)
        m.look()
        m.submitSecret("another long enough passphrase")
        val wrong = (m.step.value as RestoreStep.EnterSecret).problem!!
        assertEquals("authentication_failed", wrong.reason)
        assertEquals(MessageGroup.REASONS, wrong.group)
        assertNull(fresh.getString("np.session.history"), "nothing is applied for a wrong secret")
        m.submitSecret("short")
        assertEquals("too_short", (m.step.value as RestoreStep.EnterSecret).problem!!.reason)
        m.submitSecret(passphrase)
        assertTrue(m.step.value is RestoreStep.Done, "the claim was not taken by the wrong tries")
    }

    // @verifies SWR-MG-07
    @Test fun a_second_phone_cannot_restore_a_backup_that_is_already_claimed() = runTest {
        val store = MemoryStore()
        backUp(store, filled())
        assertTrue(restoreOnto(store, InMemoryKeyValueStore()).step.value is RestoreStep.Done)
        val second = restoreOnto(store, InMemoryKeyValueStore())
        assertEquals("claimed", (second.step.value as RestoreStep.Failed).reason)
    }

    // @verifies SWR-MG-07
    @Test fun the_person_can_release_a_claim_from_the_restore_screen_after_the_secret_opened_the_backup() = runTest {
        val store = MemoryStore()
        backUp(store, filled())
        assertTrue(restoreOnto(store, InMemoryKeyValueStore()).step.value is RestoreStep.Done)
        val second = restoreOnto(store, InMemoryKeyValueStore())
        assertEquals("claimed", (second.step.value as RestoreStep.Failed).reason)
        assertTrue(second.releasable && second.claimIsGenuine)
        second.releaseClaim()
        assertTrue(second.step.value is RestoreStep.EnterSecret, "released: the secret is asked for again and nothing was applied")
        assertTrue(store.objects.keys.none { it.endsWith("claim") }, "the marker is gone")
        assertTrue(restoreOnto(store, InMemoryKeyValueStore()).step.value is RestoreStep.Done, "a restore after the release takes its own claim")
    }

    // @verifies SWR-MG-07
    @Test fun a_new_migration_backup_removes_the_marker_of_the_bundle_it_replaces() = runTest {
        val store = MemoryStore()
        backUp(store, filled())
        assertTrue(restoreOnto(store, InMemoryKeyValueStore()).step.value is RestoreStep.Done)
        val claim = NppsCore.migration(buildJsonObject { put("op", "objectNames") })["claim"]!!.jsonPrimitive.content
        assertNotNull(store.objects[claim])
        backUp(store, filled())
        assertNull(store.objects[claim], "the earlier bundle's marker is gone")
        assertTrue(restoreOnto(store, InMemoryKeyValueStore()).step.value is RestoreStep.Done)
    }

    // @verifies SWR-MG-07
    @Test fun a_planted_marker_is_refused_as_unauthentic_and_released_by_the_person_not_by_the_restore() = runTest {
        val store = MemoryStore()
        backUp(store, filled())
        val claim = NppsCore.migration(buildJsonObject { put("op", "objectNames") })["claim"]!!.jsonPrimitive.content
        store.objects[claim] = """{"token":"anyone","bundleHash":"00"}""".encodeToByteArray()
        val m = restoreOnto(store, InMemoryKeyValueStore())
        assertEquals("claim_unauthentic", (m.step.value as RestoreStep.Failed).reason)
        assertTrue(m.releasable && !m.claimIsGenuine)
        assertNotNull(store.objects[claim], "the restore left it")
        m.releaseClaim()
        assertNull(store.objects[claim])
    }

    // @verifies SWR-MG-05
    @Test fun a_place_with_no_backup_or_no_place_at_all_says_so() = runTest {
        val none = MigrationRestoreModel(place(MemoryStore()), InMemoryKeyValueStore())
        none.look()
        assertEquals("no_bundle", (none.step.value as RestoreStep.Failed).reason)
        assertEquals(RestoreStep.NoPlace, MigrationRestoreModel(null, InMemoryKeyValueStore()).step.value)
    }

    // @verifies SWR-MG-06
    @Test fun a_host_that_cannot_do_the_platforms_clear_steps_says_this_device_cannot_clear_itself() = runTest {
        val store = MemoryStore()
        backUp(store, filled())
        assertEquals(ClearStep.NotAvailable, MigrationClearModel(place(store), InMemoryKeyValueStore(), null).step.value)
        assertEquals(ClearStep.NotAvailable, MigrationClearModel(null, InMemoryKeyValueStore(), RecordingActions()).step.value)
    }

    // @verifies SWR-MG-08
    @Test fun the_old_phone_is_not_cleared_until_the_new_phone_has_confirmed_the_backup() = runTest {
        val store = MemoryStore()
        val old = filled()
        val actions = RecordingActions()
        backUp(store, old)
        val m = MigrationClearModel(place(store), old, actions)
        m.look()
        assertTrue(m.step.value is ClearStep.Confirm)
        m.clear()
        assertEquals("no_confirmation", (m.step.value as ClearStep.Failed).reason)
        assertEquals("value-of-np.session.history", old.getString("np.session.history"), "nothing is erased without the confirmation")
        assertTrue(actions.ran.isEmpty())
    }

    // @verifies SWR-MG-06
    // @verifies SWR-MG-08
    // @verifies SWR-MG-09
    @Test fun after_the_new_phone_confirms_the_clear_runs_the_platforms_steps_and_erases_the_old_phones_data() = runTest {
        val store = MemoryStore()
        val old = filled()
        old.putString("ble.last-hub-id", "hub-1")
        val actions = RecordingActions()
        backUp(store, old)
        assertTrue((restoreOnto(store, InMemoryKeyValueStore()).step.value as RestoreStep.Done).report.confirmed)

        val m = MigrationClearModel(place(store), old, actions)
        m.look()
        m.clear()
        val done = m.step.value as ClearStep.Done
        assertTrue(done.removeBluetoothBond, "the person is told to remove the pairing in the system settings")
        assertEquals(listOf("destroyEncryptionKey", "forgetPairingRecord"), actions.ran)
        assertNull(old.getString("np.session.history"))
        assertNull(old.getString("ble.last-hub-id"))
        assertNotNull(old.getString("np.migration.cleared"))
    }

    // A disk that is full or gone fails a step by throwing. The person is told, as of any step that fails, and the next try carries on.
    // @verifies SWR-MG-08
    @Test fun a_clear_whose_storage_throws_has_failed_and_carries_on_at_the_next_try() = runTest {
        val store = MemoryStore()
        val old = filled()
        backUp(store, old)
        assertTrue((restoreOnto(store, InMemoryKeyValueStore()).step.value as RestoreStep.Done).report.confirmed)
        var broken = true
        val keys = object : KeyValueStore by old {
            override fun remove(key: String) { if (broken) error("the disk is gone") else old.remove(key) }
        }
        val actions = RecordingActions()
        val m = MigrationClearModel(place(store), keys, actions)
        m.look()
        m.clear()
        assertEquals("step_failed", (m.step.value as ClearStep.Failed).reason)

        broken = false
        m.retry()
        m.clear()
        assertTrue(m.step.value is ClearStep.Done)
        assertNull(old.getString("np.session.history"))
        assertEquals(listOf("destroyEncryptionKey", "forgetPairingRecord"), actions.ran, "no step that was done is done again")
    }

    // OI-ANALYTICS-01 (5c): the vendor is asked about the old phone's analytics IDs only once the core has accepted the clear.
    // @verifies REQ-SW03-19#e
    @Test fun the_old_phones_analytics_ids_are_sent_to_the_relay_only_after_the_clear_is_accepted() = runTest {
        val store = MemoryStore()
        val old = filled()
        backUp(store, old)
        val asked = mutableListOf<List<String>>()
        // No confirmation yet: the core refuses, so nothing is asked.
        val refused = MigrationClearModel(place(store), old, RecordingActions(), idsBeforeClear = { listOf("id-1") }, afterClear = { asked += it })
        refused.look()
        refused.clear()
        assertTrue(refused.step.value is ClearStep.Failed)
        assertTrue(asked.isEmpty(), "a refused clear leaves the ID in use and asks nothing")

        assertTrue((restoreOnto(store, InMemoryKeyValueStore()).step.value as RestoreStep.Done).report.confirmed)
        val m = MigrationClearModel(place(store), old, RecordingActions(), idsBeforeClear = { listOf("id-1", "id-2") }, afterClear = { asked += it })
        m.look()
        m.clear()
        assertTrue(m.step.value is ClearStep.Done)
        assertEquals(listOf(listOf("id-1", "id-2")), asked)
    }

    // @verifies REQ-SW03-19#e
    @Test fun a_relay_that_throws_does_not_fail_the_clear() = runTest {
        val store = MemoryStore()
        val old = filled()
        backUp(store, old)
        assertTrue((restoreOnto(store, InMemoryKeyValueStore()).step.value as RestoreStep.Done).report.confirmed)
        val m = MigrationClearModel(place(store), old, RecordingActions(), idsBeforeClear = { listOf("id-1") }, afterClear = { error("relay down") })
        m.look()
        m.clear()
        assertTrue(m.step.value is ClearStep.Done)
    }

    // @verifies SWR-MG-08
    @Test fun a_confirmation_of_another_backup_does_not_clear_the_phone() = runTest {
        val store = MemoryStore()
        val old = filled()
        backUp(store, old)
        assertTrue(restoreOnto(store, InMemoryKeyValueStore()).step.value is RestoreStep.Done)
        // The old phone makes a newer backup: the confirmation on the place is of the earlier one.
        backUp(store, old, "yet another long passphrase")
        val actions = RecordingActions()
        val m = MigrationClearModel(place(store), old, actions)
        m.look()
        m.clear()
        assertEquals("other_bundle", (m.step.value as ClearStep.Failed).reason)
        assertEquals("value-of-np.session.history", old.getString("np.session.history"))
        assertTrue(actions.ran.isEmpty())
    }

    /** A place whose backup is there to read but that takes no write: a read-only folder or an account with no write right. */
    private class ReadOnly(val inner: MemoryStore, var on: Boolean = true) : ObjectStore {
        override suspend fun get(name: String) = inner.get(name)
        override suspend fun put(name: String, bytes: ByteArray) { if (on) error("read-only") else inner.put(name, bytes) }
        override suspend fun createIfAbsent(name: String, bytes: ByteArray): Boolean { if (on) error("read-only"); return inner.createIfAbsent(name, bytes) }
        override suspend fun delete(name: String) { if (on) error("read-only") else inner.delete(name) }
        override suspend fun list(prefix: String) = inner.list(prefix)
        override suspend fun freeSpace(): Long? = inner.freeSpace()
    }

    // @verifies SWR-MG-12
    @Test fun the_place_is_checked_when_the_restore_screen_opens_and_not_where_checks_are_off() = runTest {
        val store = MemoryStore()
        val m = MigrationRestoreModel(place(store), InMemoryKeyValueStore(), storageChecks = true)
        assertNull(m.storage.value)
        assertTrue(m.checkStorage()!!.canMigrate)
        assertTrue(m.storage.value!!.canMigrate)
        assertNull(MigrationRestoreModel(place(store), InMemoryKeyValueStore()).checkStorage())
        val ro = MigrationRestoreModel(place(ReadOnly(store)), InMemoryKeyValueStore(), storageChecks = true)
        assertEquals("write", ro.checkStorage()!!.failedOperation)
    }

    // @verifies SWR-MG-12
    // @verifies SWR-MG-07
    @Test fun a_migration_is_not_restored_from_a_place_that_cannot_take_the_claim_and_leaves_no_claim() = runTest {
        val store = MemoryStore()
        backUp(store, filled())
        val ro = ReadOnly(store)
        val fresh = InMemoryKeyValueStore()
        val m = MigrationRestoreModel(place(ro), fresh, storageChecks = true)
        m.look()
        m.submitSecret(passphrase)
        assertEquals("route_unavailable", (m.step.value as RestoreStep.Failed).reason)
        assertNull(fresh.getString("np.session.history"))
        ro.on = false
        m.retry()
        m.submitSecret(passphrase)
        assertTrue(m.step.value is RestoreStep.Done, "the refused restore took a claim")
    }

    // @verifies SWR-MG-12
    @Test fun a_health_data_backup_is_still_restored_from_a_place_that_takes_no_write() = runTest {
        val store = MemoryStore()
        val b = MigrationBackupModel(place(store), filled())
        b.chooseKind(BackupKind.UHDR)
        b.continueToMethod()
        b.usePassphrase()
        b.submitPassphrase(passphrase)
        assertTrue(b.step.value is BackupStep.Done)
        val m = MigrationRestoreModel(place(ReadOnly(store)), InMemoryKeyValueStore(), storageChecks = true)
        m.look()
        m.submitSecret(passphrase)
        assertTrue(m.step.value is RestoreStep.Done)
    }
}
