package life.neurone.shared

import kotlinx.coroutines.test.runTest
import life.neurone.core.analytics.WarrantyOwnerStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.migration.ObjectStore
import life.neurone.core.migration.ObjectStoreRoute
import life.neurone.core.protocol.NPProtocolLibrary
import life.neurone.core.protocol.NPPulseShapeDefinition
import life.neurone.core.protocol.NPShapeTrust
import life.neurone.shared.migration.BackupKind
import life.neurone.shared.migration.BackupStep
import life.neurone.shared.migration.MigrationBackupModel
import life.neurone.shared.migration.MigrationRestoreModel
import life.neurone.shared.migration.RestoreStep
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotEquals
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * The person's pulse shapes, inactive list, creator key and trusted keys move with their protocols in the sealed migration backup,
 * through the backup and restore screens' own models, and the warranty owner's withdrawn list never does (`REQ-NPPS-43` (d),
 * `SWR-MG-01`).
 *
 * Not `REQ-NPPS-43` (c): that part is the browser's sealed protocol backup, and the browser has none. Its places are a file and a
 * cloud account, neither of which a migration may use (`SWR-MG-10`), so its sealed backup is the health-data one, which leaves
 * the protocols out, and its *Save my protocols* file is plain `.npps` without the seed, the trusted keys or the inactive list.
 * Whether that file is sealed and carries them is the principal's decision (`OI-UI-KMP-05` (3)).
 */
class PulseShapeBackupTest {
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

    /** A phone's key-value store that records every key read from it and every key written or removed. */
    private class Recording(val inner: KeyValueStore = InMemoryKeyValueStore()) : KeyValueStore {
        val read = mutableSetOf<String>()
        val written = mutableSetOf<String>()
        override fun getString(key: String): String? { read += key; return inner.getString(key) }
        override fun putString(key: String, value: String) { written += key; inner.putString(key, value) }
        override fun getInt(key: String, default: Int): Int { read += key; return inner.getInt(key, default) }
        override fun putInt(key: String, value: Int) { written += key; inner.putInt(key, value) }
        override fun getBoolean(key: String, default: Boolean): Boolean { read += key; return inner.getBoolean(key, default) }
        override fun putBoolean(key: String, value: Boolean) { written += key; inner.putBoolean(key, value) }
        override fun remove(key: String) { written += key; inner.remove(key) }
        override fun sync() = inner.sync()
    }

    private val route = ObjectStoreRoute("test", atomicClaim = true)
    private val passphrase = "a long enough passphrase"
    private val hub = "hub-1"
    private val swell = NPPulseShapeDefinition(name = "Slow swell", dutyPercent = 80.0, rampPercent = 40.0, curve = NPPulseShapeDefinition.CURVE_LINEAR)

    /** The keys the person's shape state is kept under. */
    private val shapeKeys = setOf(
        NPProtocolLibrary.USER_PROTOCOLS_KEY, NPProtocolLibrary.INACTIVE_SHAPES_KEY, NPShapeTrust.CREATOR_SEED_KEY, NPShapeTrust.TRUSTED_KEYS_KEY,
    )

    // @verifies REQ-NPPS-43#d
    // @verifies SWR-MG-01
    @Test
    fun aMigrationBackupCarriesTheShapesAndKeys_putsBackTheSameCreatorKey_andNeverCarriesTheOwnersList() = runTest {
        val oldKv = Recording()
        val old = NPProtocolLibrary(oldKv)
        assertEquals(NPProtocolLibrary.ShapeResult.Saved, old.addUserPulseShape(swell))
        old.setShapeActive("Slow swell", false)
        val colleague = NPProtocolLibrary(InMemoryKeyValueStore()).shapeTrust.creatorIdentity().first
        assertTrue(old.shapeTrust.trust(colleague, "Dr B"))
        val creatorKey = old.shapeTrust.creatorIdentity().first
        // The warranty owner does not offer the shape on this helmet: the owner's choice, kept in the owner's store.
        WarrantyOwnerStore(oldKv).setShapeOffered(hub, "Slow swell", false)
        assertEquals(setOf("Slow swell"), WarrantyOwnerStore(oldKv).withdrawnShapes(hub))

        val store = MemoryStore()
        oldKv.read.clear()
        val backup = MigrationBackupModel(MigrationPlace("test place", store, route), oldKv)
        backup.chooseKind(BackupKind.MIGRATE)
        backup.continueToMethod()
        backup.usePassphrase()
        backup.submitPassphrase(passphrase)
        val done = backup.step.value as BackupStep.Done
        assertTrue("protocols" in done.written)
        assertTrue(oldKv.read.containsAll(shapeKeys), "the backup read the person's shape state: ${oldKv.read}")
        // The owner's records were never read, so they cannot be in the bundle.
        assertFalse(WarrantyOwnerStore.RECORDS_KEY in oldKv.read)
        // The bundle is sealed: the seed the creator key is made from is not in it.
        val seed = oldKv.inner.getString(NPShapeTrust.CREATOR_SEED_KEY)!!
        assertTrue(store.objects.values.none { it.decodeToString().contains(seed) })

        val freshKv = Recording()
        val restore = MigrationRestoreModel(MigrationPlace("test place", store, route), freshKv)
        restore.look()
        restore.submitSecret(passphrase)
        val report = (restore.step.value as RestoreStep.Done).report
        assertTrue("protocols" in report.restored)
        // Nothing was written under the owner's records, so nothing of the owner's is read from a backup.
        assertFalse(WarrantyOwnerStore.RECORDS_KEY in freshKv.written)
        assertNull(freshKv.inner.getString(WarrantyOwnerStore.RECORDS_KEY))

        val fresh = NPProtocolLibrary(freshKv)
        assertEquals(creatorKey, fresh.shapeTrust.creatorIdentity().first, "the same creator key, so a colleague who trusted it still sees it as trusted")
        // Control: a phone the backup did not reach makes a key of its own, so the key above came from the backup.
        assertNotEquals(creatorKey, NPProtocolLibrary(InMemoryKeyValueStore()).shapeTrust.creatorIdentity().first)
        assertEquals(listOf("Slow swell"), fresh.userPulseShapes.map { it.name })
        assertFalse(fresh.isShapeActive("Slow swell"))
        assertEquals(listOf(NPShapeTrust.TrustedKey(colleague, "Dr B")), fresh.shapeTrust.trustedKeys)
        // The owner's choice stayed behind: on the new phone the shape is offered until the owner withdraws it there.
        assertEquals(emptySet(), WarrantyOwnerStore(freshKv).withdrawnShapes(hub))
    }
}
