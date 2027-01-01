package life.neurone.core.analytics

import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.FleetUploadStore
import life.neurone.core.common.InMemoryKeyValueStore
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * The install's record of who holds the warranty owner role for each helmet (`NP-SW-001` `REQ-SW03-48`; the user, 2026-12-09, `OI-PRIV-89`).
 * Where the record is kept (read before any login, a user's clear leaves it) is tested over the real stores in
 * `OwnerRecordsAndAUsersClearTests`.
 */
class OwnerRoleRecordTests {
    private val helmet = "AA:BB:CC:DD:EE:FF"
    private val otherHelmet = "11:22:33:44:55:66"

    // Profile ids as the individual profiles make them (a random UUID), and an organisation's owner-only profile.
    private val clinician = "0f5c2a54-8f0e-4b8e-9d6e-6f3d2b1a0c11"
    private val patient = "7d1e9b20-3c4a-4f5b-8e6d-1a2b3c4d5e6f"
    private val parent = "c3b2a190-8f7e-4d6c-9b5a-0e1f2a3b4c5d"
    private val clinic = "owner-only:clinic"

    private class Rig {
        val kv = InMemoryKeyValueStore()
        val roles = OwnerRoleRecord(kv)
        val owner = WarrantyOwnerStore(kv)
    }

    // @verifies REQ-SW03-48#a
    @Test
    fun atMostOneProfileHoldsTheRoleForAHelmet() {
        val r = Rig()
        assertTrue(r.roles.accept(helmet, clinician, AdminPairing.NONE))
        assertEquals(clinician, r.roles.holder(helmet))
        assertFalse(r.roles.isOffered(helmet, patient, AdminPairing.THIS_INSTALL), "held: offered to no one else")
        assertFalse(r.roles.accept(helmet, patient, AdminPairing.THIS_INSTALL))
        assertFalse(r.roles.takeUp(helmet, patient, AdminPairing.THIS_INSTALL), "nor taken up from the owner page")
        assertEquals(clinician, OwnerRoleRecord(r.kv).holder(helmet), "kept across a restart")
        // Each helmet has its own role: holding one holds no other.
        assertNull(r.roles.holder(otherHelmet))
        assertTrue(r.roles.accept(otherHelmet, patient, AdminPairing.NONE))
        assertEquals(clinician, r.roles.holder(helmet))
        assertEquals(patient, r.roles.holder(otherHelmet))
    }

    // @verifies REQ-SW03-48#c
    @Test
    fun theRecordNamesTheProfileAndTheDeclinesByASaltedHashOfTheHelmetNeverItsIdentifier() {
        val r = Rig()
        r.roles.decline(helmet, patient, AdminPairing.NONE)
        r.roles.accept(helmet, clinician, AdminPairing.NONE)
        val role = r.roles.role(helmet)
        assertEquals(clinician, role.holder)
        assertEquals(setOf(patient), role.declined)
        val value = r.kv.getString(OwnerRoleRecord.ROLE_KEY)!!
        assertFalse(helmet in value || helmet.replace(":", "") in value, "the helmet's Bluetooth address is not stored")
        assertFalse(clinician in value, "a profile id is written as hex, never as its text")
        val lines = value.lines()
        assertEquals(2, lines.size, "a salt and one line for the helmet")
        assertTrue(lines.drop(1).all { it.substringBefore('\t').matches(Regex("^[0-9a-f]{64}$")) })
        // The record is the install's role record and nothing of the owner's decisions: it is its own value.
        assertNull(r.kv.getString(WarrantyOwnerStore.RECORDS_KEY))
        assertNull(r.kv.getString(WarrantyOwnerStore.DECISIONS_KEY))
    }

    // @verifies REQ-SW03-48#d
    @Test
    fun theRoleIsOfferedOnlyWithAHelmetWhosePairingCanBeHonouredWhileNobodyHoldsIt() {
        val r = Rig()
        assertFalse(r.roles.isOffered(null, patient, AdminPairing.NONE), "with no helmet connected nothing is offered")
        assertTrue(r.roles.isOffered(helmet, patient, AdminPairing.NONE), "a helmet with no admin pairing")
        assertTrue(r.roles.isOffered(helmet, patient, AdminPairing.THIS_INSTALL), "a helmet whose admin pairing is this install's")
        // A patient's own phone meeting a clinic's helmet: the hub would refuse a second admin, so the phone offers nothing.
        assertFalse(r.roles.isOffered(helmet, patient, AdminPairing.ANOTHER_INSTALL))
        assertFalse(r.roles.accept(helmet, patient, AdminPairing.ANOTHER_INSTALL))
        assertFalse(r.roles.takeUp(helmet, patient, AdminPairing.ANOTHER_INSTALL))
        assertFalse(r.roles.decline(helmet, patient, AdminPairing.ANOTHER_INSTALL), "nothing to decline where nothing is offered")
        assertNull(r.roles.holder(helmet))
        assertNull(r.kv.getString(OwnerRoleRecord.ROLE_KEY), "nothing was written")
    }

    // @verifies REQ-SW03-48#d
    @Test
    fun theOfferIsAcceptedWithTheUserRoleOrForAnOrganisationOrDeclined() {
        // Accepted with the user role: the person's own profile holds it.
        val family = Rig()
        assertTrue(family.roles.accept(helmet, parent, AdminPairing.NONE))
        assertEquals(parent, family.roles.holder(helmet))

        // Accepted for an organisation: the owner-only profile made for it holds the role, and the person who was offered it keeps
        // the user role only, neither holding the role nor recorded as declining it.
        val clinicTablet = Rig()
        assertTrue(clinicTablet.roles.accept(helmet, clinician, AdminPairing.NONE, holder = clinic))
        assertEquals(OwnerRole(holder = clinic), clinicTablet.roles.role(helmet))

        // Declined: the profile keeps its user role and the role stays open for the next profile.
        val shared = Rig()
        assertTrue(shared.roles.decline(helmet, patient, AdminPairing.NONE))
        assertNull(shared.roles.holder(helmet))
        assertTrue(shared.roles.isOffered(helmet, parent, AdminPairing.NONE))
    }

    // @verifies REQ-SW03-48#e
    @Test
    fun aDeclineIsNotOfferedAgainButMayBeTakenBackWhileNobodyHoldsTheRole() {
        val r = Rig()
        assertTrue(r.roles.decline(helmet, patient, AdminPairing.NONE))
        assertFalse(r.roles.isOffered(helmet, patient, AdminPairing.NONE), "not offered to that profile again unprompted")
        assertFalse(r.roles.accept(helmet, patient, AdminPairing.NONE))
        assertTrue(r.roles.isOffered(otherHelmet, patient, AdminPairing.NONE), "a decline is for one helmet only")
        assertTrue(r.roles.isOffered(helmet, parent, AdminPairing.NONE), "and for one profile only")
        assertFalse(r.roles.accept(helmet, parent, AdminPairing.NONE, holder = patient), "nor is it made the holder through another profile's offer")
        assertNull(r.roles.holder(helmet))
        // While nobody holds it, the profile that declined may take it up from the owner page.
        assertTrue(r.roles.takeUp(helmet, patient, AdminPairing.NONE))
        assertEquals(OwnerRole(holder = patient), r.roles.role(helmet), "holding it, it is no longer among those who declined")

        // Not while another profile holds it.
        val held = Rig()
        held.roles.decline(helmet, patient, AdminPairing.NONE)
        held.roles.accept(helmet, parent, AdminPairing.NONE)
        assertFalse(held.roles.takeUp(helmet, patient, AdminPairing.NONE))
        assertEquals(parent, held.roles.holder(helmet))
    }

    // @verifies REQ-SW03-48#f
    @Test
    fun theHolderHandsTheRoleOverAndEverythingTheOwnerDecidedCarriesOver() {
        val r = Rig()
        r.roles.accept(helmet, clinician, AdminPairing.NONE)
        WarrantyAnalyticsGate(r.owner).grant(helmet)
        r.owner.update(helmet) { it.copy(stealthForbidden = true) }
        r.owner.setOffered(helmet, "gamma", offered = false)
        val decided = r.owner.record(helmet)

        assertFalse(r.roles.handOver(helmet, patient, parent), "only the holder hands the role over")
        assertTrue(r.roles.handOver(helmet, clinician, parent))
        assertEquals(clinician, r.roles.holder(helmet), "the holder holds it until the other profile accepts")
        assertFalse(r.roles.acceptHandOver(helmet, patient), "no other profile can accept it")
        assertTrue(r.roles.isHandedTo(helmet, parent))
        assertTrue(r.roles.acceptHandOver(helmet, parent), "accepted at the other profile's own login")
        assertEquals(OwnerRole(holder = parent, firstBackupOwed = true), r.roles.role(helmet))
        assertEquals(decided, r.owner.record(helmet), "consent, stealth lock and offered set carry over unchanged")
        assertFalse(r.roles.isHandedTo(helmet, parent), "the hand-over is done")
    }

    // @verifies REQ-SW03-48#f
    @Test
    fun acceptingAHandOverDestroysTheEarlierHoldersBackupKeyAndOnlyAcceptingDoes() {
        val key = EncryptedKeyValueStore.OWNER_BACKUP_KEY
        val r = Rig()
        r.roles.accept(helmet, clinician, AdminPairing.NONE)
        r.kv.putString(key, "kept-key")
        r.roles.handOver(helmet, clinician, parent)
        assertEquals("kept-key", r.kv.getString(key), "the holder still holds the role until the other accepts")
        assertFalse(r.roles.acceptHandOver(helmet, patient), "not the profile it was handed to")
        assertEquals("kept-key", r.kv.getString(key), "a refused acceptance destroys nothing")
        assertTrue(r.roles.acceptHandOver(helmet, parent))
        assertNull(r.kv.getString(key), "the new holder has no key to the earlier holder's backups")
    }

    // @verifies REQ-SW03-48#f
    @Test
    fun theHoldersBackupsGoWithTheRoleOnlyWhenTheHolderSaysSoForThatHandOver() {
        val key = EncryptedKeyValueStore.OWNER_BACKUP_KEY
        val r = Rig()
        r.roles.accept(helmet, clinician, AdminPairing.NONE)
        r.kv.putString(key, "kept-key")
        assertFalse(r.roles.handOver(helmet, parent, parent, includeBackups = true))
        assertFalse(r.roles.handOver(helmet, patient, parent, includeBackups = true), "only the holder may say so")
        assertTrue(r.roles.handOver(helmet, clinician, parent, includeBackups = true))
        val later = OwnerRoleRecord(r.kv)
        assertTrue(later.role(helmet).backupsHandedOver, "kept until the other accepts, across a restart")
        assertTrue(later.acceptHandOver(helmet, parent))
        assertEquals("kept-key", r.kv.getString(key), "the backups came with the role")
        assertFalse(later.role(helmet).backupsHandedOver, "the choice was for that hand-over only")

        // The next hand-over says nothing about backups, so they do not go.
        later.handOver(helmet, parent, patient)
        assertTrue(later.acceptHandOver(helmet, patient))
        assertNull(r.kv.getString(key))
    }

    // @verifies REQ-SW03-48#f
    // @verifies REQ-SW03-48#g
    // @verifies REQ-SHDR-10#s
    // @verifies REQ-SHDR-10#u
    @Test
    fun theNameAndTheScheduleOfTheHoldersBackupsGoWithTheKey() {
        val keys = listOf(EncryptedKeyValueStore.OWNER_BUNDLE_ID_KEY, EncryptedKeyValueStore.OWNER_KNOWN_BUNDLES_KEY, EncryptedKeyValueStore.OWNER_SCHEDULE_KEY)
        val r = Rig()
        fun kept() = keys.map { r.kv.getString(it) }
        fun keep() = keys.forEach { r.kv.putString(it, "kept") }
        r.roles.accept(helmet, clinician, AdminPairing.NONE)
        keep()
        r.roles.handOver(helmet, clinician, parent, includeBackups = true)
        r.roles.acceptHandOver(helmet, parent)
        assertEquals(keys.map<String, String?> { "kept" }, kept(), "the new holder goes on with the backups that came with the role")
        r.roles.handOver(helmet, parent, clinician)
        assertEquals(keys.map<String, String?> { "kept" }, kept())
        r.roles.acceptHandOver(helmet, clinician)
        assertEquals(keys.map { null }, kept(), "the next backup is the new holder's own")
        keep()
        r.roles.giveUp(helmet, clinician, FleetUploadStore(r.kv))
        assertEquals(keys.map { null }, kept())
    }

    // @verifies REQ-SW03-48#f
    @Test
    fun aHandOverMadeAgainWithoutTheBackupsTakesTheChoiceBack() {
        val key = EncryptedKeyValueStore.OWNER_BACKUP_KEY
        val r = Rig()
        r.roles.accept(helmet, clinician, AdminPairing.NONE)
        r.kv.putString(key, "kept-key")
        r.roles.handOver(helmet, clinician, parent, includeBackups = true)
        r.roles.handOver(helmet, clinician, parent)
        assertTrue(r.roles.acceptHandOver(helmet, parent))
        assertNull(r.kv.getString(key))
    }

    // @verifies REQ-SW03-48#g
    @Test
    fun givingTheRoleUpDestroysTheHoldersBackupKeyForWhoeverTakesItUpNext() {
        val key = EncryptedKeyValueStore.OWNER_BACKUP_KEY
        val r = Rig()
        r.roles.accept(helmet, clinician, AdminPairing.NONE)
        r.kv.putString(key, "kept-key")
        assertFalse(r.roles.giveUp(helmet, patient, FleetUploadStore(r.kv)))
        assertEquals("kept-key", r.kv.getString(key), "only the holder gives it up")
        assertTrue(r.roles.giveUp(helmet, clinician, FleetUploadStore(r.kv)))
        assertNull(r.kv.getString(key))
    }

    // @verifies REQ-SW03-48#g
    @Test
    fun theHolderCannotBeRemovedUntilItHandsTheRoleOverOrGivesItUp() {
        val r = Rig()
        r.roles.accept(helmet, clinician, AdminPairing.NONE)
        assertFalse(r.roles.mayRemove(clinician), "a profile holding the role is not removed")
        assertTrue(r.roles.mayRemove(patient), "a profile holding nothing may be")
        r.roles.handOver(helmet, clinician, parent)
        assertFalse(r.roles.mayRemove(clinician), "a hand-over not yet accepted leaves the holder holding it")
        r.roles.acceptHandOver(helmet, parent)
        assertTrue(r.roles.mayRemove(clinician), "handed over")
        assertFalse(r.roles.mayRemove(parent))
    }

    // @verifies REQ-SW03-48#g
    @Test
    fun givingTheRoleUpEndsTheHelmetsCustodyAndOpensTheRoleAgain() {
        val r = Rig()
        val staging = MemoryStaging()
        val owner = WarrantyOwnerStore(r.kv, staging = staging)
        r.roles.accept(helmet, clinician, AdminPairing.NONE)
        WarrantyAnalyticsGate(owner).grant(helmet)
        owner.update(helmet) { it.copy(stealthForbidden = true) }
        assertTrue(owner.stage(helmet, byteArrayOf(1, 2)))
        WarrantyAnalyticsGate(owner).grant(otherHelmet)
        val tokens = SealedDeviceTokenStore(r.kv)
        tokens.saveHubToken(helmet, "ab".repeat(32))
        // The upload's view: here the rig's one store, as an ungated run's is.
        val upload = FleetUploadStore(r.kv)

        assertFalse(r.roles.giveUp(helmet, patient, upload, staging), "only the holder gives it up")
        assertTrue(r.roles.giveUp(helmet, clinician, upload, staging))
        assertNull(owner.record(helmet), "the owner's record for it is forgotten: the next holder inherits no consent it never gave")
        assertNull(owner.staged(helmet), "and its staged record")
        assertNull(tokens.load(helmet), "and the hub token kept under that consent")
        assertTrue(owner.record(otherHelmet)!!.fleetConsent, "every other helmet's record stays")
        assertNull(r.roles.holder(helmet))
        assertTrue(r.roles.isOffered(helmet, parent, AdminPairing.THIS_INSTALL), "the role is open again")
        assertTrue(r.roles.mayRemove(clinician))
    }

    // @verifies REQ-SW03-48#h
    @Test
    fun theRoleForEveryHelmetIsHandedOverTogetherAndOnlyByOneWhoHoldsThemAll() {
        val key = EncryptedKeyValueStore.OWNER_BACKUP_KEY
        val r = Rig()
        r.roles.accept(helmet, clinician, AdminPairing.NONE)
        r.roles.accept(otherHelmet, patient, AdminPairing.NONE)
        assertFalse(r.roles.holdsAlone(clinician))
        assertFalse(r.roles.handOverAll(clinician, parent), "the backup holds the other holder's records too")
        assertNull(r.roles.waitingFor(clinician))
        r.roles.giveUp(otherHelmet, patient, FleetUploadStore(r.kv))
        r.roles.takeUp(otherHelmet, clinician, AdminPairing.NONE)

        r.kv.putString(key, "kept-key")
        assertFalse(r.roles.handOverAll(clinician, clinician))
        assertFalse(r.roles.handOverAll(patient, parent), "only the holder hands the role over")
        assertTrue(r.roles.handOverAll(clinician, parent))
        assertEquals(parent, r.roles.waitingFor(clinician))
        assertEquals(clinician, r.roles.handedBy(parent))
        assertFalse(r.roles.acceptAllHandOvers(patient))
        assertEquals("kept-key", r.kv.getString(key), "nothing changes until it is accepted")
        assertTrue(r.roles.acceptAllHandOvers(parent))
        assertEquals(listOf<String?>(parent, parent), listOf(helmet, otherHelmet).map { r.roles.holder(it) })
        assertNull(r.kv.getString(key))
        assertNull(r.roles.handedBy(parent))
        assertTrue(r.roles.mayRemove(clinician))
    }

    // @verifies REQ-SW03-48#h
    @Test
    fun aHelmetTakenUpWhileTheHandOverWaitsGoesWithItAndASecondHolderStopsIt() {
        val key = EncryptedKeyValueStore.OWNER_BACKUP_KEY
        val r = Rig()
        r.roles.accept(helmet, clinician, AdminPairing.NONE)
        r.kv.putString(key, "kept-key")
        r.roles.handOverAll(clinician, parent)
        r.roles.accept(otherHelmet, patient, AdminPairing.NONE)
        assertFalse(r.roles.acceptAllHandOvers(parent), "the kept key is the patient's too")
        assertEquals("kept-key", r.kv.getString(key))
        r.roles.giveUp(otherHelmet, patient, FleetUploadStore(r.kv))
        r.kv.putString(key, "kept-key")
        r.roles.takeUp(otherHelmet, clinician, AdminPairing.NONE)
        assertTrue(r.roles.acceptAllHandOvers(parent))
        for (hub in listOf(helmet, otherHelmet)) assertEquals(OwnerRole(holder = parent, firstBackupOwed = true), r.roles.role(hub))
        assertNull(r.kv.getString(key))
    }

    // @verifies REQ-SW03-48#h
    @Test
    fun aHandOverIsTakenBackOrTurnedDownAndTheHolderKeepsTheRoleAndTheKey() {
        val key = EncryptedKeyValueStore.OWNER_BACKUP_KEY
        for (by in listOf(clinician, parent)) {
            val r = Rig()
            r.roles.accept(helmet, clinician, AdminPairing.NONE)
            r.kv.putString(key, "kept-key")
            r.roles.handOverAll(clinician, parent)
            r.roles.withdrawHandOvers(patient)
            assertEquals(parent, r.roles.waitingFor(clinician), "no one else's word withdraws it")
            r.roles.withdrawHandOvers(by)
            assertFalse(r.roles.acceptAllHandOvers(parent))
            assertEquals(OwnerRole(holder = clinician), r.roles.role(helmet))
            assertEquals("kept-key", r.kv.getString(key))
        }
    }

    // @verifies REQ-SW03-48#f
    // @verifies REQ-SW03-48#h
    @Test
    fun theFirstBackupIsOwedAcrossARestartUntilItIsMade() {
        val r = Rig()
        r.roles.accept(helmet, clinician, AdminPairing.NONE)
        assertFalse(r.roles.owesFirstBackup(clinician), "only a hand-over calls for one")
        r.roles.handOverAll(clinician, parent)
        assertFalse(r.roles.owesFirstBackup(parent))
        r.roles.acceptAllHandOvers(parent)
        val later = OwnerRoleRecord(r.kv)
        assertTrue(later.owesFirstBackup(parent))
        assertFalse(later.owesFirstBackup(clinician))
        later.firstBackupMade(clinician)
        assertTrue(later.owesFirstBackup(parent), "another's backup is not theirs")
        later.firstBackupMade(parent)
        assertEquals(OwnerRole(holder = parent), OwnerRoleRecord(r.kv).role(helmet))
    }

    // @verifies REQ-SW03-48#h
    @Test
    fun aHolderWhoseProfileIsGoneIsReplacedAndTheirBackupKeyIsNotKept() {
        val key = EncryptedKeyValueStore.OWNER_BACKUP_KEY
        val r = Rig()
        r.roles.accept(helmet, clinician, AdminPairing.NONE)
        WarrantyAnalyticsGate(r.owner).grant(helmet)
        r.kv.putString(key, "kept-key")
        assertFalse(r.roles.takeUpFromMissing(patient, setOf(clinician, patient)), "the holder is here")
        assertFalse(r.roles.takeUpFromMissing(patient, setOf(parent)), "nor by a profile that is not here")
        assertEquals("kept-key", r.kv.getString(key))
        assertTrue(r.roles.takeUpFromMissing(patient, setOf(patient, parent)))
        assertEquals(OwnerRole(holder = patient, firstBackupOwed = true), r.roles.role(helmet))
        assertNull(r.kv.getString(key))
        assertTrue(r.owner.record(helmet)!!.fleetConsent, "what the owner decided stays")
    }

    // @verifies REQ-SW03-48#h
    @Test
    fun aLineThisVersionCannotReadStopsEveryHandOverAndIsLeftAsItWas() {
        val r = Rig()
        r.roles.accept(helmet, clinician, AdminPairing.NONE)
        r.roles.accept(otherHelmet, clinician, AdminPairing.NONE)
        val value = r.kv.getString(OwnerRoleRecord.ROLE_KEY)!!
        val line = value.lines().last()
        val later = value.replace(line, line.replace("r1,", "r9,"))
        r.kv.putString(OwnerRoleRecord.ROLE_KEY, later)
        assertTrue(r.roles.hasUnreadable())
        assertFalse(r.roles.handOverAll(clinician, parent))
        r.roles.takeUpFromMissing(parent, setOf(parent))
        assertTrue(line.replace("r1,", "r9,") in r.kv.getString(OwnerRoleRecord.ROLE_KEY)!!)
    }

    // A line this version cannot read may name a holder, so it offers the role to no one and lets no profile be removed.
    // @verifies REQ-SW03-48#a
    @Test
    fun aLineThisVersionCannotReadOffersTheRoleToNoOne() {
        val r = Rig()
        r.roles.accept(helmet, clinician, AdminPairing.NONE)
        val value = r.kv.getString(OwnerRoleRecord.ROLE_KEY)!!
        val line = value.lines().last().substringAfter('\t')
        for (bad in listOf("r2,${line.substringAfter(',')}", "r1,zz,,", "r1,,", "r1,61,,,", "r1,61,6.,", "r1,6,,")) {
            r.kv.putString(OwnerRoleRecord.ROLE_KEY, value.replace(line, bad))
            assertFalse(r.roles.role(helmet).readable, bad)
            assertNull(r.roles.holder(helmet), bad)
            assertFalse(r.roles.isOffered(helmet, patient, AdminPairing.NONE), bad)
            assertFalse(r.roles.takeUp(helmet, patient, AdminPairing.NONE), bad)
            assertFalse(r.roles.mayRemove(patient), bad)
        }
        // Control: the line as written reads.
        r.kv.putString(OwnerRoleRecord.ROLE_KEY, value)
        assertEquals(clinician, r.roles.holder(helmet))
    }

    private class MemoryStaging : ShdrStaging {
        val files = mutableMapOf<String, ByteArray>()
        override fun read(helmetKey: String): ByteArray? = files[helmetKey]
        override fun stage(helmetKey: String, record: ByteArray) { require(helmetKey.matches(ShdrStaging.HELMET_KEY)); files[helmetKey] = record }
        override fun clear(helmetKey: String) { files.remove(helmetKey) }
    }
}
