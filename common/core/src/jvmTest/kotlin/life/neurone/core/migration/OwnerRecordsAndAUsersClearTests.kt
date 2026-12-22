package life.neurone.core.migration

import kotlinx.coroutines.test.runTest
import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.boolean
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.analytics.AdminPairing
import life.neurone.core.analytics.FileShdrStaging
import life.neurone.core.analytics.FleetUploadGate
import life.neurone.core.analytics.FleetUploadRecords
import life.neurone.core.analytics.FleetUploader
import life.neurone.core.analytics.HubTokenTable
import life.neurone.core.analytics.OwnerRoleRecord
import life.neurone.core.analytics.SealedDeviceTokenStore
import life.neurone.core.analytics.WarrantyAnalyticsGate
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
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpResponse
import life.neurone.core.net.HttpTransport
import life.neurone.core.platform.toHex
import kotlin.coroutines.EmptyCoroutineContext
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
    private val otherHub = "11:22:33:44:55:66"
    private val history = "np.session.history"
    /** A profile id as the individual profiles make them. */
    private val holder = "0f5c2a54-8f0e-4b8e-9d6e-6f3d2b1a0c11"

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
        WarrantyOwnerStore(storage.store).update(hub) { it.copy(fleetConsent = true, fleetDecided = true, stealthForbidden = true) }
        val ownerKeys = EncryptedKeyValueStore.warrantyOwnerKeys()
        for (key in listOf(WarrantyOwnerStore.RECORDS_KEY, WarrantyOwnerStore.DECISIONS_KEY)) {
            val raw = install.host.getString(key)!!
            assertTrue(raw.startsWith(EncryptedKeyValueStore.PREFIX), "$key sealed at rest")
            assertNull(EncryptedKeyValueStore(install.host, install.data, ownerKeys).getString(key), "$key not under the user's key")
            assertNotNull(EncryptedKeyValueStore(install.host, install.owner, ownerKeys).getString(key), "$key under the owner's")
            assertTrue(storage.keepsFromTheClear(key))
            assertFalse(key in EncryptedKeyValueStore.uhdrKeys(), "$key in no user tier")
        }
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
    // @verifies REQ-SW03-48#c
    @Test
    fun aUsersMoveOffTheDeviceLeavesTheOwnersRecordsTokenAndStagedRecords() = runTest {
        val install = Install()
        val storage = install.open()
        val folder = kotlin.io.path.createTempDirectory("owner-staging").toFile()
        val staging = FileShdrStaging(folder)
        val owner = WarrantyOwnerStore(storage.store, staging = staging)
        owner.update(hub) { it.copy(fleetConsent = true, fleetDecided = true, stealthForbidden = true) }
        assertTrue(OwnerRoleRecord(storage.store).accept(hub, holder, AdminPairing.NONE))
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
        assertNull(OwnerRoleRecord(fresh.store).holder(hub), "nor the role record")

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
        assertEquals(holder, OwnerRoleRecord(after.store).holder(hub), "the role record stays: the user's clear leaves it")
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
        val upload = FleetUploadGate(FleetUploadRecords(storage.fleetUploadStore, staging = staging))
        assertTrue(upload.isOpen(hub), "the upload sees the owner's past consent")
        assertTrue(upload.stagedRecord(hub)!!.contentEquals(byteArrayOf(4, 2)), "and the staged record")
        assertEquals("ab".repeat(32), life.neurone.core.analytics.SealedDeviceTokenStore(storage.fleetUploadStore).loadHubToken(hub), "and the token")
        assertFalse(upload.isOpen("11:22:33:44:55:66"), "a helmet whose owner never consented sends nothing")
        assertNull(upload.stagedRecord("11:22:33:44:55:66"))
        folder.deleteRecursively()
    }

    // @verifies REQ-SHDR-10#l
    @Test
    fun theUploadOpensTheOwnersConsentAndNothingElseOfTheOwnersLoggedInOrNot() {
        val install = GatedInstall()
        val storage = install.open()
        install.logIn()
        val screens = WarrantyOwnerStore(storage.store)
        WarrantyAnalyticsGate(screens).grant(hub)
        screens.update(hub) { it.copy(stealthForbidden = true) }
        screens.setOffered(hub, "gamma", offered = false)
        screens.setShapeOffered(hub, "Sine wave", offered = false)
        assertTrue(OwnerRoleRecord(storage.store).accept(hub, holder, AdminPairing.NONE))

        for (loggedIn in listOf(true, false)) {
            if (!loggedIn) install.lock.lock()
            val upload = storage.fleetUploadStore
            assertTrue(FleetUploadGate(FleetUploadRecords(upload)).isOpen(hub), "the consent opens to the upload (logged in: $loggedIn)")
            // The consent value holds the consent alone: one seven-field line per helmet, and nothing of the owner's other decisions.
            val consent = upload.getString(WarrantyOwnerStore.RECORDS_KEY)!!
            assertTrue(consent.lines().drop(1).all { it.substringAfter('\t').startsWith("v6,") && it.substringAfter('\t').split(',').size == 7 }, consent)
            listOf("gamma", "Sine wave").forEach { assertFalse(it.encodeToByteArray().toHex() in consent, "$it is not in the consent value") }
            for (key in listOf(WarrantyOwnerStore.DECISIONS_KEY, OwnerRoleRecord.ROLE_KEY)) {
                assertNull(upload.getString(key), "$key does not open to the upload (logged in: $loggedIn)")
                assertFailsWith<SecretKeyUnavailableException>("no write") { upload.putString(key, "replaced") }
                assertFailsWith<SecretKeyUnavailableException>("no removal") { upload.remove(key) }
            }
        }
        install.logIn()
        val record = screens.record(hub)!!
        assertTrue(record.stealthForbidden && record.withdrawnFamilies == setOf("gamma") && record.withdrawnShapes == setOf("Sine wave"), "control: the owner's page opens them")
    }

    // @verifies REQ-SHDR-09#d
    // @verifies REQ-SHDR-10#l
    @Test
    fun aCustodyTheUploadEndsWithTheOwnerAbsentForgetsTheOwnersDecisionsWithoutReadingThem() {
        val install = GatedInstall()
        val storage = install.open()
        val folder = kotlin.io.path.createTempDirectory("owner-staging").toFile()
        val staging = FileShdrStaging(folder)
        install.logIn()
        val screens = WarrantyOwnerStore(storage.store, staging = staging)
        for (h in listOf(hub, otherHub)) {
            WarrantyAnalyticsGate(screens).grant(h)
            screens.update(h) { it.copy(stealthForbidden = true) }
            screens.setOffered(h, "gamma", offered = false)
        }
        assertTrue(screens.stage(hub, byteArrayOf(7)))
        SealedDeviceTokenStore(storage.store).saveHubToken(hub, "ab".repeat(32))
        install.lock.lock()

        // A different hub token over the kept one (a factory reset or a new owner), with the owner logged out.
        val uploadStore = storage.fleetUploadStore
        val uploader = FleetUploader(SealedDeviceTokenStore(uploadStore), FleetUploadGate(FleetUploadRecords(uploadStore, staging = staging)), noRequests, storeContext = EmptyCoroutineContext)
        uploader.upgradeDeviceToken(ByteArray(32) { 0xCD.toByte() }, hub)

        install.logIn()
        assertNull(screens.record(hub), "the helmet reads as never asked: no consent, no stealth lock, no offered set")
        assertNull(screens.staged(hub), "and nothing staged")
        assertTrue(screens.record(otherHub)!!.let { it.fleetConsent && it.stealthForbidden }, "every other helmet's record stays")
        // The owner's next write deletes the ended custody's decisions, which the upload could not read.
        screens.update(otherHub) { it }
        assertEquals(1, storage.store.getString(WarrantyOwnerStore.DECISIONS_KEY)!!.lines().size, "only the other helmet's decisions are left")
        // The new owner starts from nothing: the old owner's decisions do not come back with the new custody's first record.
        screens.update(hub) { it.copy(fleetDecided = true) }
        val fresh = screens.record(hub)!!
        assertFalse(fresh.stealthForbidden || fresh.fleetConsent)
        assertTrue(fresh.withdrawnFamilies.isEmpty())
        folder.deleteRecursively()
    }

    // @verifies REQ-SHDR-09#d
    // @verifies REQ-SHDR-10#l
    @Test
    fun aNewOwnersFirstWriteThatStopsHalfWayNeverHandsThemTheEndedCustodysDecisions() {
        val install = GatedInstall()
        val storage = install.open()
        install.logIn()
        val screens = WarrantyOwnerStore(storage.store)
        for (h in listOf(hub, otherHub)) {
            WarrantyAnalyticsGate(screens).grant(h)
            screens.update(h) { it.copy(stealthForbidden = true) }
            screens.setOffered(h, "gamma", offered = false)
        }
        install.lock.lock()
        // The upload ends the custody with the owner logged out: the consent line goes, and the decisions line stays, unread.
        FleetUploadRecords(storage.fleetUploadStore).forget(hub)
        install.logIn()

        // The new owner's first write stops after the consent value and before the decisions value. The helmet's line keeps its key
        // (the salt stays), so the ended custody's decisions line would be read as the new owner's if it were still there.
        var consentWritten = false
        val stopping = object : KeyValueStore by storage.store {
            override fun putString(key: String, value: String) {
                if (key == WarrantyOwnerStore.DECISIONS_KEY && consentWritten) throw IllegalStateException("the write stopped here")
                storage.store.putString(key, value)
                if (key == WarrantyOwnerStore.RECORDS_KEY) consentWritten = true
            }
        }
        assertFailsWith<IllegalStateException> { WarrantyOwnerStore(stopping).update(hub) { it.copy(fleetDecided = true) } }

        val fresh = assertNotNull(screens.record(hub), "the consent value was written")
        assertFalse(fresh.fleetConsent, "granting nothing")
        assertFalse(fresh.stealthForbidden, "the old owner's stealth lock does not come back")
        assertTrue(fresh.withdrawnFamilies.isEmpty(), "nor the families the old owner withdrew")
        assertTrue(screens.record(otherHub)!!.let { it.stealthForbidden && it.withdrawnFamilies == setOf("gamma") }, "every other helmet's decisions stay")
    }

    // @verifies REQ-SHDR-10#l
    @Test
    fun aRecordAnEarlierVersionKeptInOneValueReadsInFullAndIsSplitAtTheFirstReadTheLoginOpens() {
        val install = GatedInstall()
        val storage = install.open()
        install.logIn()
        // The line the version before the split wrote: the stealth lock, an offered family and a shape withdrawn, beside the consent.
        val hex = { id: String -> id.encodeToByteArray().toHex() }
        HubTokenTable({ storage.store.getString(WarrantyOwnerStore.RECORDS_KEY) }, { storage.store.putString(WarrantyOwnerStore.RECORDS_KEY, it) })
            .save(hub, "v5,1,0,0,0,1,${hex("gamma")},1,0,0,0,0,${hex("Sine wave")}")
        install.lock.lock()

        // Made and read while the owner is logged out, the screens' store reads nothing and splits nothing; the upload reads the consent
        // from the earlier line, which holds every field until the login opens the store, as it did under every earlier version.
        val screens = WarrantyOwnerStore(storage.store)
        assertNull(screens.record(hub))
        assertTrue(FleetUploadGate(FleetUploadRecords(storage.fleetUploadStore)).isOpen(hub))
        assertTrue(hex("gamma") in storage.fleetUploadStore.getString(WarrantyOwnerStore.RECORDS_KEY)!!, "not split yet")

        // The first read the login opens splits it, though the owner changes nothing.
        install.logIn()
        val earlier = screens.record(hub)!!
        assertTrue(earlier.fleetConsent && earlier.fleetDecided && earlier.stealthForbidden, "it reads in full")
        assertEquals(setOf("gamma"), earlier.withdrawnFamilies)
        assertEquals(setOf("Sine wave"), earlier.withdrawnShapes)
        val consent = storage.fleetUploadStore.getString(WarrantyOwnerStore.RECORDS_KEY)!!
        listOf("gamma", "Sine wave").forEach { assertFalse(hex(it) in consent, "$it left the consent value") }
        assertNull(storage.fleetUploadStore.getString(WarrantyOwnerStore.DECISIONS_KEY), "and the upload does not open where they went")
        install.lock.lock()
        assertTrue(FleetUploadGate(FleetUploadRecords(storage.fleetUploadStore)).isOpen(hub), "the consent still opens to the upload, logged out")
        install.logIn()
        assertEquals(earlier, screens.record(hub), "the split changes nothing the record says")
    }

    // @verifies REQ-SW03-48#c
    @Test
    fun theRoleRecordIsReadBeforeAnyLoginUnderTheOwnersKeyWhileTheOwnersRecordsStayClosed() {
        val install = GatedInstall()
        val storage = install.open()
        install.logIn()
        WarrantyAnalyticsGate(WarrantyOwnerStore(storage.store)).grant(hub)
        install.lock.lock()

        val roles = OwnerRoleRecord(storage.store)
        assertTrue(roles.isOffered(hub, holder, AdminPairing.NONE), "the gate can tell, with nobody logged in, whether to offer the role")
        assertTrue(roles.accept(hub, holder, AdminPairing.NONE))
        assertEquals(holder, OwnerRoleRecord(storage.store).holder(hub), "and whose login opens the owner's records")
        assertNull(WarrantyOwnerStore(storage.store).record(hub), "while the owner's records stay closed")

        val ownerKeys = EncryptedKeyValueStore.warrantyOwnerKeys()
        assertTrue(OwnerRoleRecord.ROLE_KEY in ownerKeys, "in the owner's tier")
        assertTrue(install.host.getString(OwnerRoleRecord.ROLE_KEY)!!.startsWith(EncryptedKeyValueStore.PREFIX), "sealed at rest")
        assertNotNull(EncryptedKeyValueStore(install.host, install.owner, ownerKeys).getString(OwnerRoleRecord.ROLE_KEY), "under the owner's key, which the device releases")
        assertNull(EncryptedKeyValueStore(install.host, install.device, ownerKeys).getString(OwnerRoleRecord.ROLE_KEY), "not under the device tier's key")
        assertFalse(OwnerRoleRecord.ROLE_KEY in EncryptedKeyValueStore.uhdrKeys() || OwnerRoleRecord.ROLE_KEY in EncryptedKeyValueStore.deviceTierKeys(), "in no user tier")
    }

    // @verifies REQ-SW03-48#g
    @Test
    fun givingTheRoleUpEndsTheCustodyThroughTheUploadsViewWhichTheLoginNeverCloses() {
        val install = GatedInstall()
        val storage = install.open()
        install.logIn()
        val screens = WarrantyOwnerStore(storage.store)
        WarrantyAnalyticsGate(screens).grant(hub)
        screens.update(hub) { it.copy(stealthForbidden = true) }
        SealedDeviceTokenStore(storage.store).saveHubToken(hub, "ab".repeat(32))
        val roles = OwnerRoleRecord(storage.store)
        assertTrue(roles.accept(hub, holder, AdminPairing.NONE))
        install.lock.lock()

        // Through the upload's view the custody ends whether or not the owner's records are open, so the role is never released with
        // the old owner's consent still in place. The view is the only one the give-up takes: the screens' store is not a FleetUploadStore.
        assertTrue(roles.giveUp(hub, holder, storage.fleetUploadStore))
        assertNull(roles.holder(hub), "the role is open again")
        install.logIn()
        assertNull(screens.record(hub), "the custody ended: no consent and no stealth lock for the next holder to inherit")
        assertNull(SealedDeviceTokenStore(storage.store).load(hub), "nor the hub token")
    }

    /** A transport the tests above never reach: a change of custody posts nothing. */
    private val noRequests = object : HttpTransport {
        override suspend fun post(request: HttpRequest): HttpResponse? = error("a request was made")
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
