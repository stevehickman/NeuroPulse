package life.neurone.core.migration

import kotlinx.coroutines.test.runTest
import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.boolean
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.analytics.FileShdrStaging
import life.neurone.core.analytics.WarrantyOwnerStore
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.GatedSecretKeyStore
import life.neurone.core.common.PresenceLock
import life.neurone.core.common.SecretKeyUnavailableException
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.ProtectedStorage
import life.neurone.core.common.SecretKeyStore
import life.neurone.core.data.BundleKeyDerivation
import life.neurone.core.data.BundleKeyMethod
import life.neurone.core.data.BundleSecretResult
import life.neurone.core.data.RandomSource
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFailsWith
import kotlin.test.assertFalse
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * A user's move off a device has no effect on the warranty owner's data (`REQ-SHDR-10` (e); the principal, 2026-11-30, `OI-PRIV-63`).
 * The owner's records and hub token are sealed under the owner's own key, so the clear that destroys the user's data key and forgets
 * every user key leaves them readable; the erase (`SWR-MG-17`) destroys the owner's key and forgets them too. Run over the real stores and
 * the real flow, not a stand-in.
 */
class OwnerRecordsAndAUsersClearTests {
    private class Counting(private var n: Int = 0) : RandomSource {
        override fun nextBytes(count: Int): ByteArray = ByteArray(count) { (n++ * 37 + 11).toByte() }
    }

    private val hub = "AA:BB:CC:DD:EE:FF"
    private val history = "np.session.history"

    /** One install: its host store and its two keys, opened as the app opens them. */
    private class Install(val host: KeyValueStore = InMemoryKeyValueStore(), val data: SecretKeyStore = InMemorySecretKeyStore(), val owner: SecretKeyStore = InMemorySecretKeyStore()) {
        fun open(): ProtectedStorage =
            ProtectedStorage.open(host, data) { EncryptedKeyValueStore.uhdrKeys() }.withOwnerTier(host, owner, data)
    }

    /** The clear's two platform steps as the app's are, over this run's sealing store (`SharedClearActions`). */
    private class UserClearActions(private val storage: ProtectedStorage) : ClearActions {
        override suspend fun run(step: String): Boolean = when (step) {
            "destroyEncryptionKey" -> { storage.sealing!!.destroyKey(); true }
            "forgetPairingRecord" -> true
            else -> false
        }
    }

    private val secret by lazy { (BundleKeyDerivation.passphraseSecret("a long enough passphrase") as BundleSecretResult.Ok).secret }

    private fun params(route: RouteDescriptor, build: kotlinx.serialization.json.JsonObjectBuilder.() -> Unit) = buildJsonObject {
        put("route", route.toJson())
        put("hostItems", JsonArray(emptyList()))
        build()
    }

    private val JsonObject.ok get() = this["ok"]!!.jsonPrimitive.boolean

    // @verifies REQ-SHDR-10#e
    @Test
    fun theOwnersRecordsAreSealedUnderTheOwnersKeyAndNotTheUsers() {
        val install = Install()
        val storage = install.open()
        WarrantyOwnerStore(storage.store).update(hub) { it.copy(fleetConsent = true, fleetDecided = true) }
        val raw = install.host.getString(WarrantyOwnerStore.RECORDS_KEY)!!
        assertTrue(raw.startsWith(EncryptedKeyValueStore.PREFIX), "sealed at rest")
        val ownerKeys = EncryptedKeyValueStore.warrantyOwnerKeys()
        assertNull(EncryptedKeyValueStore(install.host, install.data, ownerKeys).getString(WarrantyOwnerStore.RECORDS_KEY), "not under the user's key")
        assertNotNull(EncryptedKeyValueStore(install.host, install.owner, ownerKeys).getString(WarrantyOwnerStore.RECORDS_KEY), "under the owner's")
        assertTrue(storage.keepsFromTheClear(WarrantyOwnerStore.RECORDS_KEY))
        assertFalse(WarrantyOwnerStore.RECORDS_KEY in EncryptedKeyValueStore.uhdrKeys(), "in no user tier")
    }

    // @verifies REQ-SHDR-10#e
    @Test
    fun aValueAnEarlierVersionSealedUnderTheDataKeyMovesUnderTheOwnersKey() {
        val install = Install()
        // An earlier version sealed the owner's records under the one data key.
        EncryptedKeyValueStore(install.host, install.data, setOf(WarrantyOwnerStore.RECORDS_KEY)).putString(WarrantyOwnerStore.RECORDS_KEY, "earlier")
        install.open()
        val ownerKeys = EncryptedKeyValueStore.warrantyOwnerKeys()
        assertEquals("earlier", EncryptedKeyValueStore(install.host, install.owner, ownerKeys).getString(WarrantyOwnerStore.RECORDS_KEY))
    }

    // @verifies REQ-SHDR-10#e
    // @verifies SWR-MG-09
    @Test
    fun aUsersMoveOffTheDeviceLeavesTheOwnersRecordsTokenAndStagedRecords() = runTest {
        val install = Install()
        val storage = install.open()
        val folder = kotlin.io.path.createTempDirectory("owner-staging").toFile()
        val staging = FileShdrStaging(folder)
        val owner = WarrantyOwnerStore(storage.store, staging = staging)
        owner.update(hub) { it.copy(fleetConsent = true, fleetDecided = true, stealthForbidden = true) }
        storage.store.putString(EncryptedKeyValueStore.SHDR_DEVICE_TOKEN_KEY, "hub-token-table")
        storage.store.putString(history, "ten sessions")
        assertTrue(owner.stage(hub, byteArrayOf(1, 2, 3)))
        val userFile = java.io.File(folder, "user-history.db").apply { writeBytes(ByteArray(100) { 7 }) }

        val route = InMemoryBackupRoute()
        val random = Counting()
        val host = StandardMigrationHost(emptyList(), route, UserClearActions(storage))
        val backup = MigrationFlow.run("backup", params(route) { put("kind", "migrate"); put("method", BundleKeyMethod.PASSPHRASE.wire) }, host, secret, storage.store, null, random = random)
        assertTrue(backup.ok, "$backup")
        val fresh = Install().open()
        assertTrue(MigrationFlow.run("restore", params(route) {}, StandardMigrationHost(emptyList(), route), secret, fresh.store, null, random = Counting(90)).ok)
        assertNull(WarrantyOwnerStore(fresh.store).record(hub), "a user's bundle carries nothing of the owner's")

        val files = DirectoryFileStore(folder)
        val clear = MigrationFlow.run(
            "clear", buildJsonObject { put("bundleHash", backup["bundleHash"]!!.jsonPrimitive.content); put("canRemoveOsBond", false) },
            host, null, storage.store, files = files, random = random,
        )
        assertTrue(clear.ok, "$clear")

        val after = install.open()
        assertNull(after.store.getString(history), "the user's data is gone")
        assertFalse(userFile.exists(), "the user's files are gone")
        val ownerAfter = WarrantyOwnerStore(after.store, staging = staging)
        val record = ownerAfter.record(hub)
        assertNotNull(record, "the owner's record is still readable")
        assertTrue(record.fleetConsent && record.stealthForbidden)
        assertEquals("hub-token-table", after.store.getString(EncryptedKeyValueStore.SHDR_DEVICE_TOKEN_KEY))
        assertTrue(ownerAfter.staged(hub)!!.contentEquals(byteArrayOf(1, 2, 3)), "the staged SHDR record stays")
        folder.deleteRecursively()
    }

    // @verifies SWR-MG-17#a
    @Test
    fun anEraseRemovesTheOwnersKeyRecordsAndStagedRecords() = runTest {
        val install = Install()
        val storage = install.open()
        val folder = kotlin.io.path.createTempDirectory("owner-staging").toFile()
        val staging = FileShdrStaging(folder)
        val owner = WarrantyOwnerStore(storage.store, staging = staging)
        owner.update(hub) { it.copy(fleetConsent = true, fleetDecided = true) }
        assertTrue(owner.stage(hub, byteArrayOf(9)))

        val actions = object : ClearActions {
            override suspend fun run(step: String): Boolean = when (step) {
                "destroyEncryptionKey" -> { install.data.destroy(); install.owner.destroy(); true }
                "forgetPairingRecord" -> true
                else -> false
            }
        }
        val done = MigrationFlow.run(
            "clear", buildJsonObject { put("erase", true); put("canRemoveOsBond", false) },
            StandardMigrationHost(emptyList(), null, actions), null, install.host, files = DirectoryFileStore(folder), random = Counting(),
        )
        assertTrue(done.ok, "$done")
        assertNull(install.owner.load(), "the owner's key is destroyed")
        assertNull(install.host.getString(WarrantyOwnerStore.RECORDS_KEY), "the owner's records are forgotten")
        assertTrue(folder.listFiles().orEmpty().isEmpty(), "the staged records are overwritten and deleted")
        folder.deleteRecursively()
    }

    // @verifies REQ-SHDR-10#e
    @Test
    fun theStagedFileNamesCarryThePrefixTheCoreLeavesOnAUsersClear() {
        assertTrue(FileShdrStaging.fileName("ab".repeat(32)).startsWith(EncryptedKeyValueStore.ownerFilePrefix()))
    }

    /** A presence key the "platform" releases only after [unlock]: the device's gate, which is the owner's login for now (`OI-PRIV-89`). */
    private class Gate : GatedSecretKeyStore {
        private val real = InMemorySecretKeyStore()
        override var isUnlocked = false
            private set
        override val isEnabled = true
        override suspend fun unlock(reason: String): Boolean { isUnlocked = true; return true }
        override fun lock() { isUnlocked = false }
        override suspend fun enable(reason: String): Boolean = true
        override fun load(): ByteArray? { if (!isUnlocked) throw SecretKeyUnavailableException("locked"); return real.load() }
        override fun store(key: ByteArray) { if (!isUnlocked) throw SecretKeyUnavailableException("locked"); real.store(key) }
        override fun destroy() = real.destroy()
    }

    private class GatedInstall {
        val host = InMemoryKeyValueStore()
        val device = InMemorySecretKeyStore()
        val owner = InMemorySecretKeyStore()
        val gate = Gate()
        val lock = PresenceLock(gate, { 0L })
        fun open(): ProtectedStorage = ProtectedStorage.openGated(
            host, device, gate, lock, { EncryptedKeyValueStore.uhdrKeys() }, { EncryptedKeyValueStore.deviceTierKeys() },
        ).withOwnerTier(host, owner, device)
        fun logIn() = kotlinx.coroutines.runBlocking { lock.unlock("Log in") }
    }

    // @verifies REQ-SHDR-10#i
    @Test
    fun theOwnersRecordsAreClosedUntilTheOwnerLogsIn() {
        val install = GatedInstall()
        val storage = install.open()
        val owner = WarrantyOwnerStore(storage.store)
        assertFailsWith<SecretKeyUnavailableException>("no write before the login") { owner.update(hub) { it.copy(fleetConsent = true) } }
        assertNull(install.host.getString(WarrantyOwnerStore.RECORDS_KEY), "nothing was written")
        install.logIn()
        owner.update(hub) { it.copy(fleetConsent = true, fleetDecided = true) }
        val sealed = install.host.getString(WarrantyOwnerStore.RECORDS_KEY)
        install.lock.lock()
        assertNull(owner.record(hub), "logged out, the record reads as absent, never as its value")
        assertNull(storage.store.getString(EncryptedKeyValueStore.SHDR_DEVICE_TOKEN_KEY))
        assertFailsWith<SecretKeyUnavailableException> { owner.update(hub) { it.copy(stealthForbidden = true) } }
        assertEquals(sealed, install.host.getString(WarrantyOwnerStore.RECORDS_KEY), "a refused write changes nothing on disk")
        install.logIn()
        assertTrue(owner.record(hub)!!.fleetConsent, "logged in again, it opens")
    }

    // @verifies REQ-SHDR-10#j
    @Test
    fun oneLoginOpensBothTheOwnersRecordsAndThePersonsOwnData() {
        val install = GatedInstall()
        val storage = install.open()
        install.logIn()
        storage.store.putString(history, "ten sessions")
        WarrantyOwnerStore(storage.store).update(hub) { it.copy(fleetConsent = true, fleetDecided = true) }
        install.lock.lock()
        assertNull(storage.store.getString(history))
        assertNull(WarrantyOwnerStore(storage.store).record(hub))
        install.logIn()
        assertEquals("ten sessions", storage.store.getString(history), "the user's data")
        assertNotNull(WarrantyOwnerStore(storage.store).record(hub), "and the owner's records, from the one login")
    }

    // @verifies REQ-SHDR-10#l
    @Test
    fun aPastConsentUploadsWithTheOwnerLoggedOutWhileTheScreensStayClosed() {
        val install = GatedInstall()
        val storage = install.open()
        val folder = kotlin.io.path.createTempDirectory("owner-staging").toFile()
        val staging = FileShdrStaging(folder)
        install.logIn()
        val screens = WarrantyOwnerStore(storage.store, staging = staging)
        life.neurone.core.analytics.WarrantyAnalyticsGate(screens).grant(hub)
        assertTrue(screens.stage(hub, byteArrayOf(4, 2)))
        life.neurone.core.analytics.SealedDeviceTokenStore(storage.store).saveHubToken(hub, "ab".repeat(32))
        install.lock.lock()

        assertNull(screens.record(hub), "the owner page reads nothing while the owner is logged out")
        val upload = life.neurone.core.analytics.WarrantyAnalyticsGate(WarrantyOwnerStore(storage.fleetUploadStore, staging = staging))
        assertTrue(upload.isOpen(hub), "the upload sees the owner's past consent")
        assertTrue(upload.stagedRecord(hub)!!.contentEquals(byteArrayOf(4, 2)), "and the staged record")
        assertEquals("ab".repeat(32), life.neurone.core.analytics.SealedDeviceTokenStore(storage.fleetUploadStore).loadHubToken(hub), "and the token")
        assertFalse(upload.isOpen("11:22:33:44:55:66"), "a helmet whose owner never consented sends nothing")
        assertNull(upload.stagedRecord("11:22:33:44:55:66"))
        folder.deleteRecursively()
    }

    /** The app's own folder as a [FileStore], as the JVM hosts list it for the clear. */
    private class DirectoryFileStore(private val folder: java.io.File) : FileStore {
        override suspend fun list(): List<StoredFile> = folder.listFiles().orEmpty().filter { it.isFile }.map { StoredFile(it.path, it.length()) }
        override suspend fun write(path: String, offset: Long, bytes: ByteArray) {
            java.io.RandomAccessFile(path, "rw").use { it.seek(offset); it.write(bytes) }
        }
        override suspend fun sync(path: String) {}
        override suspend fun delete(path: String) { java.io.File(path).delete() }
    }
}
