package life.neurone.shared

import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.runBlocking
import life.neurone.core.analytics.AdminPairing
import life.neurone.core.analytics.OwnerRoleRecord
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.GatedSecretKeyStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.SecretKeyStore
import life.neurone.core.common.SecretKeyUnavailableException
import life.neurone.core.migration.ObjectStore
import life.neurone.core.migration.ObjectStoreRoute
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.shared.ble.UnavailableBleCentral
import life.neurone.shared.migration.BackupKind
import life.neurone.shared.migration.BackupStep
import life.neurone.shared.migration.FileTransfer
import life.neurone.shared.migration.MemoryObjectStore
import life.neurone.shared.migration.MigrationBackupModel
import life.neurone.shared.migration.MigrationRestoreModel
import life.neurone.shared.migration.OwnerBackup
import life.neurone.shared.migration.OwnerBundleResult
import life.neurone.shared.migration.OwnerCodeStep
import life.neurone.shared.migration.PortableFilePlace
import life.neurone.shared.migration.RestoreStep
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertIs
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/** The run that writes the warranty owner's bundle to a place and the one that restores it (`REQ-SHDR-10` (p), (s)). */
class OwnerBackupTest {
    private class Gated : GatedSecretKeyStore {
        private val real = InMemorySecretKeyStore()
        override var isEnabled = true
        override var isUnlocked = false
            private set
        override suspend fun unlock(reason: String): Boolean { isUnlocked = true; return true }
        override fun lock() { isUnlocked = false }
        override suspend fun enable(reason: String): Boolean = true
        override fun load(): ByteArray? { if (!isUnlocked) throw SecretKeyUnavailableException("locked"); return real.load() }
        override fun store(key: ByteArray) { if (!isUnlocked) throw SecretKeyUnavailableException("locked"); real.store(key) }
        override fun destroy() = real.destroy()
    }

    private fun phone(
        host: KeyValueStore = InMemoryKeyValueStore(), gated: GatedSecretKeyStore? = null, owner: SecretKeyStore? = InMemorySecretKeyStore(),
    ) = AppServices(
        platform = object : PlatformServices {
            override val keyValueStore = host
            override val secretKeyStore = InMemorySecretKeyStore()
            override val ownerKeyStore = owner
            override val gatedKeyStore = gated
            override val bleCentral = UnavailableBleCentral()
            override val protocolSigner = Ed25519ProtocolSigner()
            override val analyticsBackend = NoOpAnalyticsBackend()
            @androidx.compose.runtime.Composable
            override fun rememberBleConnectAction(): () -> Unit = {}
        },
        scope = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined),
    )

    private fun place(store: ObjectStore = MemoryObjectStore()) = MigrationPlace("folder", store, ObjectStoreRoute("folder", atomicClaim = false))
    private fun AppServices.code(): String {
        ownerRecoveryCode.make()
        return assertIs<OwnerCodeStep.ShowCode>(ownerRecoveryCode.step.value).code.also { runBlocking { ownerRecoveryCode.confirmSaved() } }
    }

    private fun AppServices.choose() {
        warrantyOwnerStore.update(CLINIC) { it.copy(fleetConsent = true, fleetDecided = true, stealthForbidden = true, withdrawnFamilies = setOf("calm")) }
        warrantyOwnerStore.update(HOME) { it.copy(fleetDecided = true, withdrawnShapes = setOf("Square")) }
    }

    private fun AppServices.backUp(place: MigrationPlace) = runBlocking { ownerBackup.backUp(place) }
    private fun AppServices.restore(place: MigrationPlace, code: String) = runBlocking { ownerBackup.restore(place, code) }
    private fun ObjectStore.owners() = runBlocking { list("np-owner-bundle-") }
    private fun OwnerBundleResult.reason() = assertIs<OwnerBundleResult.Failed>(this).reason

    // @verifies REQ-SHDR-10#f
    // @verifies REQ-SHDR-10#p
    // @verifies REQ-SHDR-10#s
    @Test
    fun everyChoiceForEveryHelmetIsOnTheNewDeviceAndNothingOfAUsersCame() {
        val place = place()
        val old = phone()
        old.choose()
        old.keyValueStore.putString("np.session.history", "a user's history")
        val code = old.code()
        assertIs<OwnerBundleResult.Done>(old.backUp(place))

        val new = phone()
        assertIs<OwnerBundleResult.Done>(new.restore(place, code))
        for (hub in listOf(CLINIC, HOME)) assertEquals(old.warrantyOwnerStore.record(hub), assertNotNull(new.warrantyOwnerStore.record(hub)))
        assertNull(new.keyValueStore.getString("np.session.history"))
        assertFalse(new.ownerRecoveryCode.isMade, "the key stays with the device it was made on")
    }

    // @verifies REQ-SHDR-10#s
    @Test
    fun theOwnersBundleAndAUsersBackupShareAPlaceAndEachRestoresOnlyItsOwn() {
        val store = MemoryObjectStore()
        val place = place(store)
        val app = phone()
        app.choose()
        app.keyValueStore.putString("np.session.history", "a user's history")
        val code = app.code()
        fun userBackup() = MigrationBackupModel(place, app.installStore).let { m ->
            m.chooseKind(BackupKind.UHDR); m.continueToMethod(); m.usePassphrase()
            runBlocking { m.submitPassphrase("a long enough passphrase") }
            assertIs<BackupStep.Done>(m.step.value)
        }
        userBackup()
        val users = runBlocking { store.get("np-migration-bundle.npbk") }
        assertIs<OwnerBundleResult.Done>(app.backUp(place))
        assertContentEquals(users, runBlocking { store.get("np-migration-bundle.npbk") })
        userBackup()
        assertIs<OwnerBundleResult.Done>(phone().restore(place, code), "the user's next backup left the owner's in place")

        // The owner's bundle under the user's name: the restore screen refuses it and asks for no secret.
        runBlocking { store.put("np-migration-bundle.npbk", store.get(store.owners().single())!!) }
        val restore = MigrationRestoreModel(place, InMemoryKeyValueStore())
        runBlocking { restore.look() }
        assertEquals("wrong_kind", assertIs<RestoreStep.Failed>(restore.step.value).reason)
    }

    // @verifies REQ-SHDR-10#s
    @Test
    fun withNoCodeOrNothingChosenOrNoBundleNothingIsWritten() {
        val store = MemoryObjectStore()
        val app = phone()
        app.choose()
        assertIs<OwnerBundleResult.NoCode>(app.backUp(place(store)))
        val empty = phone()
        val code = empty.code()
        assertEquals("nothing_to_back_up", empty.backUp(place(store)).reason())
        assertEquals(emptyList(), runBlocking { store.list("") })
        assertEquals("no_bundle", empty.restore(place(store), code).reason())
    }

    // @verifies REQ-SHDR-10#s
    @Test
    fun aMistypedOrDifferentCodeChangesNothingAndTheOwnerMayTryAgain() {
        val place = place()
        val old = phone()
        old.choose()
        val code = old.code()
        old.backUp(place)
        val new = phone()
        assertIs<OwnerBundleResult.CodeRefused>(new.restore(place, "not a code"))
        val other = assertIs<OwnerBundleResult.CodeRefused>(new.restore(place, phone().code()))
        assertEquals("authentication_failed", other.problem.reason)
        assertNull(new.warrantyOwnerStore.record(CLINIC))
        assertIs<OwnerBundleResult.Done>(new.restore(place, code))
    }

    // @verifies REQ-SHDR-10#s
    // @verifies REQ-SHDR-09#d
    @Test
    fun aRestoreBringsBackNoConsentRevokedAndNoHelmetPassedOnSinceTheBackup() {
        val place = place()
        val app = phone()
        app.choose()
        val code = app.code()
        app.backUp(place)
        app.warrantyAnalyticsGate.revoke(CLINIC)
        assertEquals("owner_records_present", app.restore(place, code).reason())
        assertFalse(app.warrantyAnalyticsGate.isOpen(CLINIC))
        app.warrantyOwnerStore.forget(CLINIC)
        app.warrantyOwnerStore.forget(HOME)
        assertEquals("owner_records_present", app.restore(place, code).reason())
        assertNull(app.warrantyOwnerStore.record(CLINIC))
    }

    // @verifies REQ-SHDR-10#i
    // @verifies REQ-SHDR-10#s
    @Test
    fun nothingRunsWhileTheOwnerIsNotLoggedInAndALockPartWayEndsTheRun() {
        val gate = Gated()
        val app = phone(gated = gate)
        runBlocking { app.presenceLock!!.unlock("test") }
        app.choose()
        val code = app.code()
        val store = MemoryObjectStore()
        assertIs<OwnerBundleResult.Done>(app.backUp(place(store)))
        val name = store.owners().single()
        val before = runBlocking { store.get(name) }
        app.presenceLock!!.lock()
        assertIs<OwnerBundleResult.NotLoggedIn>(app.backUp(place(store)))
        assertIs<OwnerBundleResult.NotLoggedIn>(app.restore(place(store), code))
        assertContentEquals(before, runBlocking { store.get(name) })

        // The app locks as the bundle is read from the place: nothing is written, and the owner can restore after the next login.
        val newGate = Gated()
        val new = phone(gated = newGate)
        runBlocking { new.presenceLock!!.unlock("test") }
        val locking = object : ObjectStore by store {
            override suspend fun get(name: String): ByteArray? = store.get(name).also { new.presenceLock!!.lock() }
        }
        assertIs<OwnerBundleResult.NotLoggedIn>(new.restore(place(locking), code))
        runBlocking { new.presenceLock!!.unlock("test") }
        assertNull(new.keyValueStore.getString(EncryptedKeyValueStore.OWNER_RECORDS_KEY))
        assertIs<OwnerBundleResult.Done>(new.restore(place(store), code))
    }

    // @verifies REQ-SHDR-10#s
    @Test
    fun aDeviceThatHasNotMetEveryHelmetDoesNotReplaceTheBundleOfOneThatHas() {
        val place = place()
        val clinic = phone()
        clinic.choose()
        val code = clinic.code()
        clinic.backUp(place)
        val new = phone()
        new.warrantyOwnerStore.update(HOME) { it.copy(fleetDecided = true) }
        val newCode = new.code()
        assertIs<OwnerBundleResult.Done>(new.backUp(place), "a device that never restored one has a name of its own")
        assertIs<OwnerBundleResult.Done>(phone().restore(place, newCode))
        val third = phone()
        assertIs<OwnerBundleResult.Done>(third.restore(place, code), "the clinic's bundle is still there")
        val thirdCode = third.code()
        assertIs<OwnerBundleResult.Done>(third.backUp(place), "a device that restored it goes on from it")
        assertEquals(2, place.store.owners().size, "under the same name")
        assertEquals("owner_bundle_present", clinic.backUp(place).reason(), "which the first device may not replace unasked")
        assertIs<OwnerBundleResult.Done>(phone().restore(place, thirdCode))
        assertIs<OwnerBundleResult.Done>(runBlocking { clinic.ownerBackup.backUp(place, replaceOther = true) })
        assertIs<OwnerBundleResult.CodeRefused>(phone().restore(place, thirdCode))
        assertIs<OwnerBundleResult.Done>(phone().restore(place, code))
    }

    // @verifies REQ-SHDR-10#s
    // @verifies REQ-SW03-48#f
    @Test
    fun theNewHoldersFirstBackupLeavesTheEarlierHoldersAsItWas() {
        val store = MemoryObjectStore()
        val app = phone()
        app.choose()
        val roles = OwnerRoleRecord(app.keyValueStore)
        assertTrue(roles.accept(CLINIC, "seller", AdminPairing.NONE))
        val sellers = app.code()
        app.backUp(place(store))
        val name = store.owners().single()
        val earlier = runBlocking { store.get(name) }
        roles.handOver(CLINIC, "seller", "buyer")
        assertTrue(roles.acceptHandOver(CLINIC, "buyer"))

        assertIs<OwnerBundleResult.NoCode>(app.backUp(place(store)))
        val buyers = app.code()
        assertIs<OwnerBundleResult.Done>(app.backUp(place(store)), "no question about the seller's backup")
        assertIs<OwnerBundleResult.Done>(app.backUp(place(store)))
        assertEquals(2, store.owners().size)
        assertContentEquals(earlier, runBlocking { store.get(name) })
        for (code in listOf(sellers, buyers)) assertIs<OwnerBundleResult.Done>(phone().restore(place(store), code))
        runBlocking { store.owners().filter { it != name }.forEach { store.delete(it) } }
        assertIs<OwnerBundleResult.CodeRefused>(phone().restore(place(store), buyers), "the buyer's code never opens the seller's")
    }

    // @verifies REQ-SHDR-10#s
    @Test
    fun aRestoreStoppedHalfWayThenAChoiceThenABackupLeavesTheFullerBundle() {
        val store = MemoryObjectStore()
        val clinic = phone()
        clinic.choose()
        val code = clinic.code()
        clinic.backUp(place(store))
        var stop = true
        val real = InMemoryKeyValueStore()
        val host = object : KeyValueStore by real {
            override fun putString(key: String, value: String) {
                if (stop && key == EncryptedKeyValueStore.OWNER_RECORDS_KEY) error("the write was refused")
                real.putString(key, value)
            }
        }
        val new = phone(host)
        assertEquals("step_failed", new.restore(place(store), code).reason())
        stop = false
        assertNotNull(real.getString(EncryptedKeyValueStore.OWNER_BUNDLE_ID_KEY), "it stopped with the bundle's name here and no record")
        new.warrantyOwnerStore.update(HOME) { it.copy(fleetDecided = true) }
        new.code()
        assertEquals("owner_bundle_present", new.backUp(place(store)).reason())
        assertIs<OwnerBundleResult.Done>(phone().restore(place(store), code))
    }

    // @verifies REQ-SHDR-10#s
    @Test
    fun backupsToTwoPlacesInTurnAskNothing() {
        val places = listOf(place(), place())
        val app = phone()
        app.choose()
        app.code()
        for (p in places + places) assertIs<OwnerBundleResult.Done>(app.backUp(p))
        app.code()
        for (p in places) assertIs<OwnerBundleResult.Done>(app.backUp(p), "a new code changes nothing in that")
    }

    // @verifies REQ-SHDR-10#s
    @Test
    fun anEmptyFirstBackupUnderTheSameCodeNeverHidesTheFullOne() {
        val store = MemoryObjectStore()
        val old = phone()
        old.choose()
        val earlier = old.code()
        old.backUp(place(store))
        val new = phone()
        val code = new.code()
        assertIs<OwnerBundleResult.Done>(runBlocking { new.ownerBackup.backUp(place(store), evenIfEmpty = true) })
        assertIs<OwnerBundleResult.Done>(new.restore(place(store), earlier))
        assertIs<OwnerBundleResult.Done>(new.backUp(place(store)))
        assertEquals(2, store.owners().size, "both open with the one code")
        for (order in listOf(store.owners(), store.owners().reversed())) {
            val there = MemoryObjectStore().also { s -> runBlocking { order.forEach { s.put(it, store.get(it)!!) } } }
            val third = phone()
            assertIs<OwnerBundleResult.Done>(third.restore(place(there), code))
            assertEquals(old.warrantyOwnerStore.record(CLINIC), assertNotNull(third.warrantyOwnerStore.record(CLINIC)))
        }
    }

    // @verifies REQ-SHDR-10#s
    // @verifies REQ-SW03-48#f
    @Test
    fun afterAHandOverWithTheBackupsTheNextBackupTakesTheirPlaceUnderTheNewCode() {
        val store = MemoryObjectStore()
        val app = phone()
        app.choose()
        val roles = OwnerRoleRecord(app.keyValueStore)
        roles.accept(CLINIC, "seller", AdminPairing.NONE)
        val sellers = app.code()
        app.backUp(place(store))
        roles.handOver(CLINIC, "seller", "buyer", includeBackups = true)
        roles.acceptHandOver(CLINIC, "buyer")
        val buyers = app.code()
        assertIs<OwnerBundleResult.Done>(app.backUp(place(store)))
        assertEquals(1, store.owners().size)
        assertIs<OwnerBundleResult.CodeRefused>(phone().restore(place(store), sellers))
        assertIs<OwnerBundleResult.Done>(phone().restore(place(store), buyers))
    }

    // @verifies REQ-SHDR-10#s
    // @verifies REQ-SW03-48#f
    @Test
    fun theFirstBackupAfterAHandOverIsMadeEvenWithNothingToPutInItAndNeverOverAnother() {
        val store = MemoryObjectStore()
        val app = phone()
        val roles = OwnerRoleRecord(app.keyValueStore)
        roles.accept(CLINIC, "seller", AdminPairing.NONE)
        app.code()
        roles.handOver(CLINIC, "seller", "buyer")
        assertTrue(roles.acceptHandOver(CLINIC, "buyer"))
        val code = app.code()
        assertIs<OwnerBundleResult.Done>(runBlocking { app.ownerBackup.backUp(place(store), evenIfEmpty = true) })
        assertIs<OwnerBundleResult.Done>(phone().restore(place(store), code))
        assertEquals("nothing_to_back_up", runBlocking { app.ownerBackup.backUp(place(store), evenIfEmpty = true) }.reason(), "only the first")
        app.choose()
        assertIs<OwnerBundleResult.Done>(app.backUp(place(store)))
        val new = phone()
        assertIs<OwnerBundleResult.Done>(new.restore(place(store), code))
        assertEquals(app.warrantyOwnerStore.record(CLINIC), new.warrantyOwnerStore.record(CLINIC))
    }

    // @verifies REQ-SHDR-10#s
    @Test
    fun anEmptyBackupIsTakenOnlyWhenNothingThereMayBeTheFullOne() {
        val store = MemoryObjectStore()
        val app = phone()
        val code = app.code()
        runBlocking { app.ownerBackup.backUp(place(store), evenIfEmpty = true) }
        assertTrue(assertIs<OwnerBundleResult.Done>(phone().restore(place(store), code)).empty, "the caller can say that nothing was in it")
        runBlocking { store.put("np-owner-bundle-" + "f".repeat(32) + ".npbk", byteArrayOf(1, 2, 3)) }
        assertEquals("malformed", phone().restore(place(store), code).reason())
    }

    // @verifies REQ-SHDR-10#s
    @Test
    fun anOlderCopyOfOneBundleDoesNotStopTheRestoreOfAnother() {
        val folder = MemoryObjectStore()
        val stick = MemoryObjectStore()
        val old = phone()
        old.choose()
        val earlier = old.code()
        old.backUp(place(folder))
        val full = folder.owners().single()
        val new = phone()
        val code = new.code()
        for (s in listOf(folder, stick)) runBlocking { new.ownerBackup.backUp(place(s), evenIfEmpty = true) }
        assertIs<OwnerBundleResult.Done>(new.restore(place(folder), earlier))
        assertIs<OwnerBundleResult.Done>(new.backUp(place(folder)))
        val third = phone()
        assertTrue(assertIs<OwnerBundleResult.Done>(third.restore(place(stick), code)).empty)
        for (order in listOf(folder.owners(), folder.owners().reversed())) {
            val there = MemoryObjectStore().also { s -> runBlocking { order.forEach { s.put(it, folder.get(it)!!) } } }
            val device = phone()
            device.restore(place(stick), code)
            assertFalse(assertIs<OwnerBundleResult.Done>(device.restore(place(there), code)).empty)
        }
        runBlocking { folder.delete(full) }
        assertEquals("older_bundle", third.restore(place(folder), code).reason(), "said when nothing else opens")
    }

    // @verifies REQ-SHDR-10#s
    @Test
    fun aBundleThatIsThereAndCannotBeReadIsNeverTakenForAbsent() {
        val store = MemoryObjectStore()
        val app = phone()
        app.choose()
        val code = app.code()
        app.backUp(place(store))
        val before = runBlocking { store.get(store.owners().single()) }
        val unreadable = object : ObjectStore by store {
            override suspend fun get(name: String): ByteArray? = null
        }
        assertEquals("route_unavailable", app.backUp(place(unreadable)).reason())
        assertContentEquals(before, runBlocking { store.get(store.owners().single()) })
        assertEquals("route_unavailable", phone().restore(place(unreadable), code).reason())
    }

    // @verifies REQ-SHDR-10#s
    @Test
    fun aRestoreLooksPastWhatIsNotTheOwnersAndSaysWhatIsWrongWhenNothingOpens() {
        val store = MemoryObjectStore()
        val app = phone()
        app.choose()
        val code = app.code()
        app.backUp(place(store))
        val good = store.owners().single()
        val bundle = runBlocking { store.get(good)!! }
        val damaged = "np-owner-bundle-" + "0".repeat(32) + ".npbk"
        val files = linkedMapOf(damaged to byteArrayOf(1, 2, 3), good.replace(".npbk", " (1).npbk") to bundle, good to bundle)
        // Whatever the order the place lists them in.
        for (order in listOf(files.keys.toList(), files.keys.reversed())) {
            val there = MemoryObjectStore().also { s -> runBlocking { order.forEach { s.put(it, files.getValue(it)) } } }
            assertIs<OwnerBundleResult.Done>(phone().restore(place(there), code))
            assertEquals("malformed", phone().restore(place(there), phone().code()).reason())
            runBlocking { there.delete(good) }
            assertEquals("malformed", phone().restore(place(there), code).reason())
            runBlocking { there.delete(damaged) }
            assertEquals("no_bundle", phone().restore(place(there), code).reason(), "a copy under a name the app never gives")
        }
        val away = object : ObjectStore by store { override suspend fun list(prefix: String): List<String> = error("offline") }
        assertEquals("route_unavailable", phone().restore(place(away), code).reason())
        // Another owner's bundle that cannot be fetched does not stop the owner's own, and is what is said when nothing opens.
        val partly = MemoryObjectStore().also { s -> runBlocking { s.put(damaged, bundle); s.put(good, bundle) } }
        val stuck = object : ObjectStore by partly {
            override suspend fun get(name: String): ByteArray? = if (name == damaged) error("offline") else partly.get(name)
        }
        assertIs<OwnerBundleResult.Done>(phone().restore(place(stuck), code))
        assertEquals("route_unavailable", phone().restore(place(stuck), phone().code()).reason())
    }

    // @verifies REQ-SHDR-10#s
    @Test
    fun aRestoreThatALockStopsBetweenTheTwoValuesCanBeRunAgain() {
        val place = place()
        val old = phone()
        old.choose()
        val code = old.code()
        old.backUp(place)
        var lock: (() -> Unit)? = null
        val real = InMemoryKeyValueStore()
        val host = object : KeyValueStore by real {
            override fun putString(key: String, value: String) {
                real.putString(key, value)
                if (key == EncryptedKeyValueStore.OWNER_DECISIONS_KEY) lock?.invoke()
            }
        }
        val new = phone(host, Gated())
        runBlocking { new.presenceLock!!.unlock("test") }
        lock = { new.presenceLock!!.lock() }
        assertIs<OwnerBundleResult.NotLoggedIn>(new.restore(place, code))
        assertNotNull(real.getString(EncryptedKeyValueStore.OWNER_DECISIONS_KEY), "it stopped after the first value")
        lock = null
        runBlocking { new.presenceLock!!.unlock("test") }
        assertIs<OwnerBundleResult.Done>(new.restore(place, code))
        assertEquals(old.warrantyOwnerStore.record(CLINIC), new.warrantyOwnerStore.record(CLINIC))
    }

    // @verifies REQ-SHDR-10#s
    @Test
    fun aRunThatCannotKeepTheOwnersValuesRestoresNothingAndSaysSo() {
        val place = place()
        val old = phone()
        old.choose()
        val code = old.code()
        old.backUp(place)
        // The owner's keystore fails at this start, with the owner's values sealed on disk: they are held in memory, and read as absent.
        val host = InMemoryKeyValueStore()
        phone(host).choose()
        val broken = object : SecretKeyStore {
            override fun load(): ByteArray? = throw SecretKeyUnavailableException("the keystore failed")
            override fun store(key: ByteArray) = throw SecretKeyUnavailableException("the keystore failed")
            override fun destroy() = Unit
        }
        val onDisk = host.getString(EncryptedKeyValueStore.OWNER_RECORDS_KEY)
        val new = phone(host, owner = broken)
        assertNull(new.keyValueStore.getString(EncryptedKeyValueStore.OWNER_RECORDS_KEY))
        assertIs<OwnerBundleResult.CannotKeep>(new.restore(place, code))
        assertIs<OwnerBundleResult.CannotKeep>(new.backUp(place))
        assertNull(new.warrantyOwnerStore.record(CLINIC))
        assertEquals(onDisk, host.getString(EncryptedKeyValueStore.OWNER_RECORDS_KEY))
    }

    // @verifies REQ-SHDR-10#s
    @Test
    fun aCodeMadeWhileABackupRunsStopsItAndTheEarlierBundleStands() {
        val store = MemoryObjectStore()
        val app = phone()
        app.choose()
        val first = app.code()
        app.backUp(place(store))
        val meanwhile = object : ObjectStore by store {
            override suspend fun get(name: String): ByteArray? = store.get(name).also { app.code() }
        }
        assertEquals("step_failed", app.backUp(place(meanwhile)).reason())
        assertIs<OwnerBundleResult.Done>(phone().restore(place(store), first))
    }

    // @verifies REQ-SHDR-10#s
    @Test
    fun theAppReadsTheOwnersRecordsAgainAfterARestoreAndOnlyThen() {
        val place = place()
        val old = phone()
        old.choose()
        val code = old.code()
        old.backUp(place)
        val new = phone()
        var read = 0
        val runs = OwnerBackup(new.keyValueStore, new.ownerRecoveryCode, loggedIn = { true }, onRestored = { read++ })
        runBlocking { runs.restore(place, "not a code") }
        assertEquals(0, read)
        assertIs<OwnerBundleResult.Done>(runBlocking { runs.restore(place, code) })
        assertEquals(1, read)
    }

    // @verifies REQ-SHDR-10#s
    @Test
    fun aPlaceThatCannotBeWrittenIsSaidAndTheEarlierBundleStillRestores() {
        val store = MemoryObjectStore()
        val app = phone()
        app.choose()
        val code = app.code()
        app.backUp(place(store))
        val full = object : ObjectStore by store {
            override suspend fun put(name: String, bytes: ByteArray) = error("no space")
        }
        assertEquals("route_unavailable", app.backUp(place(full)).reason())
        assertIs<OwnerBundleResult.Done>(phone().restore(place(store), code))
    }

    // @verifies REQ-SHDR-10#s
    @Test
    fun aNewCodeSealsTheNextBundleAndTheOldCodeOpensItNoMore() {
        val place = place()
        val app = phone()
        app.choose()
        val first = app.code()
        app.backUp(place)
        val second = app.code()
        app.backUp(place)
        assertIs<OwnerBundleResult.CodeRefused>(phone().restore(place, first))
        assertIs<OwnerBundleResult.Done>(phone().restore(place, second))
    }

    // @verifies REQ-SHDR-10#s
    @Test
    fun theOwnersBundleIsAFileOfItsOwnToCarry() {
        val files = linkedMapOf<String, ByteArray>()
        val disk = object : FileTransfer {
            override suspend fun save(name: String, bytes: ByteArray): Boolean { files[name] = bytes; return true }
            override suspend fun open(): ByteArray? = files.values.lastOrNull()
        }
        val app = phone()
        app.choose()
        val code = app.code()
        val here = PortableFilePlace(disk, ownersBundle = true)
        assertIs<OwnerBundleResult.Done>(app.backUp(here.place))
        assertTrue(runBlocking { here.saveBackup() })
        assertTrue(Regex("np-owner-bundle-[0-9a-f]{32}\\.npbk").matches(files.keys.single()), "named for its owner")
        // The person may have given the file another name since.
        files["the clinic's helmets"] = files.remove(files.keys.single())!!
        val there = PortableFilePlace(disk, ownersBundle = true)
        assertTrue(runBlocking { there.openBackup() })
        assertFalse(runBlocking { there.saveBackup() }, "a file that was opened is not a backup that was made")
        assertIs<OwnerBundleResult.Done>(phone().restore(there.place, code))
    }

    private companion object {
        const val CLINIC = "AA:BB:CC:00:00:01"
        const val HOME = "AA:BB:CC:00:00:02"
    }
}
