package life.neurone.core.analytics

import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.FleetUploadStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.platform.Digests
import life.neurone.core.platform.secureRandomBytes
import life.neurone.core.platform.toHex

/**
 * Whose a helmet's one admin pairing is (`NP-FW-HUB-001` §2.6, §4.7.3; the principal, 2026-11-26, `OI-PRIV-27` Q10). The hub keeps at
 * most one admin pairing and it is the warranty owner's install's; a second admin is refused while one is paired. The app cannot read the
 * pairing table yet (no wire path adds or reports an entry, `OI-SIMFW-71`), so whoever asks [OwnerRoleRecord] says which it is.
 */
enum class AdminPairing {
    /** The helmet has no admin pairing. */
    NONE,

    /** The helmet's admin pairing is this install's. */
    THIS_INSTALL,

    /** Another install holds the helmet's admin pairing: the hub would refuse this install as its admin. */
    ANOTHER_INSTALL,
}

/** Who holds the warranty owner role for one helmet on this install (`NP-SW-001` `REQ-SW03-48` (c)). */
data class OwnerRole(
    /** The profile that holds the role, or `null`: nobody. */
    val holder: String? = null,
    /** The profiles that declined it (`REQ-SW03-48` (e)). None of them is the holder. */
    val declined: Set<String> = emptySet(),
    /** The profile the holder has handed the role to, which has not accepted it yet (`REQ-SW03-48` (f)); `null` when there is none. */
    val handedTo: String? = null,
    /** Whether the holder chose to hand their backups over with the role, as a clinic that is sold would. Only with a [handedTo]. */
    val backupsHandedOver: Boolean = false,
    /**
     * The holder took the role over from someone whose backups did not come with it, and has not made the first backup of their own that
     * the hand-over then calls for ((f)). Kept so that a hand-over that stops half way is finished later.
     */
    val firstBackupOwed: Boolean = false,
    /**
     * False when the line kept for this helmet is not one this version can read (a later version's, or damaged). Such a line may name a
     * holder, so the role is then treated as held by someone this version cannot name: it is offered to no one and taken up by no one.
     */
    val readable: Boolean = true,
)

/**
 * The install's record of who holds the warranty owner role for each helmet (`NP-SW-001` `REQ-SW03-48`; the user, 2026-12-09, `OI-PRIV-89`
 * Q1 to Q3, brief `docs/human-input/oi-priv-89-owner-role-and-login.md` §8).
 *
 * WHAT IT HOLDS ((a), (c)). For each helmet, the profile that holds the owner role or nobody, the profiles that declined it, and a hand-over
 * the holder made that is waiting to be accepted. At most one profile holds the role for a helmet. A profile may hold it with the user role
 * or without it (an organisation's owner-only profile, (b)); this record names the profile and does not say which kind it is. The helmet's
 * half of the record is its one admin pairing, which names the install ((c)); a profile here is a profile of this install only.
 *
 * WHERE IT IS ((c)). One value, [ROLE_KEY], keyed per helmet by `SHA-256(salt ‖ identifier)` as the owner's records are ([HubTokenTable],
 * with a salt of its own), never by the helmet's identifier. It is **read before any login**, because the gate must know whether to offer
 * the role and whose login opens the owner's records: it is in the owner's tier, sealed under the owner's key the device releases, in no
 * user tier, and a user's clear leaves it ([life.neurone.core.common.ProtectedStorage.OWNER_BEFORE_LOGIN_KEYS]). Anyone holding the device
 * can learn from it which profile holds the role for which helmet: random profile ids against salted helmet hashes, nothing about anyone's
 * health. A profile id is written as the hex of its UTF-8 bytes, so any id the profiles use fits the line; an empty id names no profile
 * and is refused.
 *
 * WHAT IS NOT BUILT. There is no login per profile yet (`REQ-SW03-47` (c)): the app's screens ask this record about the open profile, and
 * opening a profile is a selection. They let a person take the role up and hand it over ((h)); the offer at a login ((d)), its decline and
 * giving the role up have no screen. The helmet's admin pairing cannot be read or
 * removed over any wire path (`OI-SIMFW-71`), so the caller supplies [AdminPairing], and giving the role up does not yet remove the
 * install's admin pairing from the hub ((g)). The owner key that a hand-over re-wraps (`REQ-SHDR-10` (n)) does not exist yet. A value the
 * store cannot open at all (the owner's key unusable, or the sealed value damaged) reads as absent, as every sealed value does, so the record
 * then reads as nobody holding the role and a write starts it afresh: failing closed there needs the store to tell an absent value from one
 * it cannot open, which it does not yet (`OI-PRIV-89`).
 *
 * The warranty owner's alone (`CLAUDE.md` §6.0): this class must never reference `ConsentStore` or `ResearchAnalyticsGate`.
 */
class OwnerRoleRecord(
    private val store: KeyValueStore,
    randomBytes: (Int) -> ByteArray = ::secureRandomBytes,
    sha256: (ByteArray) -> ByteArray = Digests::sha256,
) {
    private val table = HubTokenTable(
        read = { store.getString(ROLE_KEY) },
        write = { store.putString(ROLE_KEY, it) },
        randomBytes = randomBytes,
        sha256 = sha256,
    )

    /** Who holds the role for this helmet. Nobody, with no line kept. */
    fun role(hub: String): OwnerRole = table.load(hub)?.let(::decode) ?: OwnerRole()

    /** The profile that holds the role for this helmet, or `null`: nobody, no helmet named, or a line this version cannot read. */
    fun holder(hub: String?): String? = hub?.let { role(it).holder }

    /**
     * Whether [profile] is offered the role for [hub] (`REQ-SW03-48` (d)): only with a helmet named (with none connected nothing is offered),
     * only while the helmet's admin pairing is free or this install's (where acceptance can be honoured, Q2 A), only while nobody holds the
     * role, and never to a profile that declined it ((e)).
     */
    fun isOffered(hub: String?, profile: String, pairing: AdminPairing): Boolean {
        if (hub == null || profile.isEmpty() || !pairing.canBeHonoured()) return false
        val r = role(hub)
        return r.readable && r.holder == null && profile !in r.declined
    }

    /**
     * [offeredTo] accepts the offer ((d)): with the user role, [holder] being [offeredTo] itself, or for an organisation, [holder] being the
     * owner-only profile created for it at that moment ((b)), in which case [offeredTo] keeps its user role and is recorded as neither
     * holder nor decliner. Refused (false) unless [offeredTo] is offered the role now and [holder] has not declined it: an organisation's
     * profile is created as one at that moment, so it cannot have declined, and a profile that declined takes the role up only itself, from
     * the owner page ((e)).
     */
    fun accept(hub: String?, offeredTo: String, pairing: AdminPairing, holder: String = offeredTo): Boolean {
        if (hub == null || holder.isEmpty() || !isOffered(hub, offeredTo, pairing)) return false
        val r = role(hub)
        if (holder in r.declined) return false
        save(hub, r.copy(holder = holder, handedTo = null))
        return true
    }

    /**
     * [profile] declines the offer and keeps the user role ((d), (e)): recorded for that profile and this helmet, and not offered to that
     * profile again unprompted. Refused (false) unless [profile] is offered the role now.
     */
    fun decline(hub: String?, profile: String, pairing: AdminPairing): Boolean {
        if (hub == null || !isOffered(hub, profile, pairing)) return false
        val r = role(hub)
        save(hub, r.copy(declined = r.declined + profile))
        return true
    }

    /**
     * [profile] takes the role up from the owner page ((e)): allowed while nobody holds it, a decline notwithstanding, and only where it can
     * be honoured, as the offer is ((d)). Refused (false) otherwise.
     */
    fun takeUp(hub: String?, profile: String, pairing: AdminPairing): Boolean {
        if (hub == null || profile.isEmpty() || !pairing.canBeHonoured()) return false
        val r = role(hub)
        if (!r.readable || r.holder != null) return false
        save(hub, r.copy(holder = profile, declined = r.declined - profile, handedTo = null))
        return true
    }

    /**
     * The holder, [from], hands the role to another profile on this install, [to], which accepts at its own login ((f)). Refused (false)
     * unless [from] holds the role. Until [to] accepts, [from] still holds it. Everything the owner decided stays where it is, so it carries
     * over unchanged when [to] accepts. **The holder's backups go with it only if the holder says so** ([includeBackups]; the principal,
     * 2026-12-25): the choice is the holder's alone, is made with this hand-over and holds for no other. It is to cover the helmets handed over
     * and no other (2026-12-26), but the install keeps one backup key for every helmet, so no screen may offer it until the backups are split
     * by helmet (`OI-PRIV-20`). A screen hands over every helmet at once, for the same reason: [handOverAll].
     */
    fun handOver(hub: String?, from: String, to: String, includeBackups: Boolean = false): Boolean {
        if (hub == null || to.isEmpty() || from == to) return false
        val r = role(hub)
        if (!r.readable || r.holder != from) return false
        save(hub, r.copy(handedTo = to, backupsHandedOver = includeBackups))
        return true
    }

    /** Whether a hand-over of the role for [hub] waits for [profile] to accept it ((f)). */
    fun isHandedTo(hub: String?, profile: String): Boolean = hub != null && role(hub).let { it.readable && it.holder != null && it.handedTo == profile }

    /**
     * [profile] accepts the hand-over waiting for it ((f)) and holds the role from now on. Refused (false) unless one waits for it.
     * Unless the earlier holder handed their backups over with it, their backup key is destroyed first ([forgetBackups]), so the new
     * holder cannot open a backup made before the hand-over, nor write over one, and owes a first backup of their own ([OwnerRole.firstBackupOwed]).
     */
    fun acceptHandOver(hub: String?, profile: String): Boolean {
        if (!isHandedTo(hub, profile)) return false
        val r = role(hub!!)
        if (!r.backupsHandedOver) forgetBackups()
        save(hub, r.takenOverBy(profile, ownBackups = !r.backupsHandedOver))
        return true
    }

    // Every helmet at once. The app's screens work so ((h)): the install keeps one backup key and one owner's bundle for every helmet, so
    // the role for some of an owner's helmets cannot go without the records of the others until the bundle is split by helmet (OI-PRIV-20).
    // Each writes the one value once, so none is left done for some helmets and not for others.

    /** The profiles that hold the role for some helmet, whether or not they are still on this install. */
    fun holders(): Set<String> = every().values.mapNotNull { it.holder }.toSet()

    /** Whether some helmet's line is one this version cannot read, so who holds the role there is not known. */
    fun hasUnreadable(): Boolean = every().values.any { !it.readable }

    /** Whether [profile] holds the role for some helmet, and no one else does for another. Only then can the role be handed over whole. */
    fun holdsAlone(profile: String): Boolean = !hasUnreadable() && holders() == setOf(profile)

    /**
     * [from] hands the role for every helmet it holds to [to] ((f)), without the backups. Refused (false) unless [holdsAlone]: the owner's
     * bundle holds every helmet's records, so another holder's would go with them.
     */
    fun handOverAll(from: String, to: String): Boolean {
        if (to.isEmpty() || from == to || !holdsAlone(from)) return false
        replaceWhere({ it.holder == from }) { it.copy(handedTo = to, backupsHandedOver = false) }
        return true
    }

    /** The profile [from] has handed the role to and that has not accepted it, or `null`: none. */
    fun waitingFor(from: String): String? = every().values.firstOrNull { it.holder == from && it.handedTo != null }?.handedTo

    /** The holder whose hand-over waits for [profile] to accept it, or `null`: none. */
    fun handedBy(profile: String): String? = every().values.firstOrNull { it.handedTo == profile }?.holder

    /**
     * [profile] accepts the hand-over waiting for it, as [acceptHandOver] does for one helmet, for every helmet the holder has by now: one
     * they took up while it waited goes too, since the key destroyed here is the one for it as well. Refused (false) when none waits, or when
     * the holder no longer [holdsAlone].
     */
    fun acceptAllHandOvers(profile: String): Boolean {
        val from = handedBy(profile) ?: return false
        if (!holdsAlone(from)) return false
        val ownBackups = every().values.any { it.handedTo == profile && !it.backupsHandedOver }
        if (ownBackups) forgetBackups()
        replaceWhere({ it.holder == from }) { it.takenOverBy(profile, ownBackups) }
        return true
    }

    /**
     * Withdraw every hand-over that [profile] made or that waits for it: the holder takes it back, the other profile turns it down, or that
     * profile is removed from the install. The holder still holds the role.
     */
    fun withdrawHandOvers(profile: String) =
        replaceWhere({ it.handedTo != null && (it.holder == profile || it.handedTo == profile) }) { it.copy(handedTo = null, backupsHandedOver = false) }

    /**
     * [profile] takes the role up for every helmet whose holder is no longer among [present], the profiles on this install. A holder cannot
     * be removed ((g)), but a user's clear takes every profile and leaves the role ((c)), and nobody could then hand it over. It goes as in a
     * hand-over without the backups, since whether [profile] is the same person is not known: what the owner decided stays, and the key kept
     * from their recovery code does not. Refused (false) when no holder is missing.
     */
    fun takeUpFromMissing(profile: String, present: Set<String>): Boolean {
        val missing = holders() - present
        if (profile !in present || missing.isEmpty()) return false
        forgetBackups()
        replaceWhere({ it.holder in missing }) { it.takenOverBy(profile, ownBackups = true) }
        return true
    }

    /** Whether [profile] still owes the first backup that taking the role over calls for ((f)). */
    fun owesFirstBackup(profile: String): Boolean = every().values.any { it.holder == profile && it.firstBackupOwed }

    /** [profile] has made that backup. */
    fun firstBackupMade(profile: String) = replaceWhere({ it.holder == profile && it.firstBackupOwed }) { it.copy(firstBackupOwed = false) }

    private fun every(): Map<String, OwnerRole> = table.entries().mapValues { decode(it.value) }

    private fun replaceWhere(which: (OwnerRole) -> Boolean, by: (OwnerRole) -> OwnerRole) =
        table.replace(every().filterValues { it.readable && which(it) }.mapValues { encode(by(it.value)) })

    private fun OwnerRole.takenOverBy(profile: String, ownBackups: Boolean) =
        copy(holder = profile, declined = declined - profile, handedTo = null, backupsHandedOver = false, firstBackupOwed = ownBackups)

    /**
     * The holder, [profile], gives the role up ((g)): that ends the helmet's custody on this install as a change of custody does
     * (`REQ-SHDR-09` (d)), and then the role is open again. The owner's record and its staged SHDR record in [staging] are forgotten, and
     * the hub token kept for the helmet, which is kept only while the owner consents (`REQ-SHDR-08` (e)). All three go through [upload], the
     * SHDR upload's own view ([life.neurone.core.common.ProtectedStorage.fleetUploadStore]): the login never closes it, so the custody always
     * ends, whereas a view the login has closed reads nothing and would forget nothing, releasing the role with the old consent in place. The
     * type admits no other view. The holder's backup key is destroyed too ([forgetBackups]), so whoever takes the role up next cannot open
     * the holder's backups, nor write over them. Refused (false) unless [profile] holds the role. The install's admin pairing is not yet removed from the hub
     * (`OI-SIMFW-71`).
     */
    fun giveUp(hub: String?, profile: String, upload: FleetUploadStore, staging: ShdrStaging? = null): Boolean {
        if (hub == null) return false
        val r = role(hub)
        if (!r.readable || r.holder != profile) return false
        // The custody first: if it cannot be ended now (a write refused), the role is not given up either, so no next holder inherits it.
        FleetUploadGate(FleetUploadRecords(upload, staging = staging)).endCustody(hub)
        SealedDeviceTokenStore(upload).forget(hub)
        forgetBackups()
        save(hub, r.copy(holder = null, handedTo = null, backupsHandedOver = false, firstBackupOwed = false))
        return true
    }

    /**
     * Whether [profile] may be removed from the install ((g)): not while it holds the role for any helmet, until it hands the role over or
     * gives it up. A line this version cannot read may name it, so while any line is unreadable no profile may be removed.
     */
    fun mayRemove(profile: String): Boolean = every().values.none { !it.readable || it.holder == profile }

    /**
     * Destroy the key kept from the holder's recovery code (`REQ-SHDR-10` (q)): it opens every owner backup made under that code. It is
     * removed before the role changes hands, so a change that stops half way leaves no key rather than the wrong person's. The install keeps
     * one such key for every helmet, so a holder who still holds the role for another helmet makes a new code. Their own code still opens
     * the backups they already have. The name those backups are under goes with it, and the list of bundles this device may replace, so the
     * next holder's first backup goes under a name of its own and leaves the earlier ones as they were (`REQ-SHDR-10` (s)). The count of the
     * newest backup seen under that name stays, so an older one of them is still refused here; no backup is named from it.
     */
    private fun forgetBackups() {
        store.remove(EncryptedKeyValueStore.OWNER_BACKUP_KEY)
        store.remove(EncryptedKeyValueStore.OWNER_BUNDLE_ID_KEY)
        store.remove(EncryptedKeyValueStore.OWNER_KNOWN_BUNDLES_KEY)
        store.remove(EncryptedKeyValueStore.OWNER_SCHEDULE_KEY) // the next holder turns on an automatic backup of their own
    }

    private fun save(hub: String, role: OwnerRole) = table.save(hub, encode(role))

    private fun encode(r: OwnerRole): String =
        listOf(
            // Backups are handed over only by a holder who has them, so a line never says both.
            when { r.backupsHandedOver -> FORMAT_WITH_BACKUPS; r.firstBackupOwed -> FORMAT_BACKUP_OWED; else -> FORMAT },
            r.holder?.let(::hexOf).orEmpty(), r.declined.sorted().joinToString(".", transform = ::hexOf), r.handedTo?.let(::hexOf).orEmpty(),
        ).joinToString(",")

    private fun decode(line: String): OwnerRole {
        val p = line.split(',')
        if (p.size != 4 || p[0] !in FORMATS) return UNREADABLE
        val holder = if (p[1].isEmpty()) null else idOf(p[1]) ?: return UNREADABLE
        val declined = if (p[2].isEmpty()) emptySet() else p[2].split('.').map { idOf(it) ?: return UNREADABLE }.toSet()
        val handedTo = if (p[3].isEmpty()) null else idOf(p[3]) ?: return UNREADABLE
        // A hand-over exists only while someone holds the role, and the holder is never among those who declined.
        val waiting = handedTo.takeIf { holder != null && it != holder }
        return OwnerRole(
            holder, declined - setOfNotNull(holder), waiting,
            backupsHandedOver = waiting != null && p[0] == FORMAT_WITH_BACKUPS, firstBackupOwed = holder != null && p[0] == FORMAT_BACKUP_OWED,
        )
    }

    private fun hexOf(id: String): String = id.encodeToByteArray().toHex()

    /** The id written as [h], or `null` when [h] is not hex this record wrote, or names an empty id. */
    private fun idOf(h: String): String? {
        if (h.isEmpty() || h.length % 2 != 0 || !h.all { it in HEX_DIGITS }) return null
        return ByteArray(h.length / 2) { h.substring(2 * it, 2 * it + 2).toInt(16).toByte() }.decodeToString()
    }

    private fun AdminPairing.canBeHonoured(): Boolean = this != AdminPairing.ANOTHER_INSTALL

    companion object {
        /** The role record: per install, sealed under the owner's key, read before any login (`REQ-SW03-48` (c)). */
        const val ROLE_KEY = EncryptedKeyValueStore.OWNER_ROLE_KEY

        private const val FORMAT = "r1"

        /** A line whose waiting hand-over includes the holder's backups. A version that does not know it reads the line as unreadable. */
        private const val FORMAT_WITH_BACKUPS = "r1b"

        /** A line whose holder still owes a first backup of their own. */
        private const val FORMAT_BACKUP_OWED = "r1n"
        private val FORMATS = setOf(FORMAT, FORMAT_WITH_BACKUPS, FORMAT_BACKUP_OWED)
        private const val HEX_DIGITS = "0123456789abcdef"
        private val UNREADABLE = OwnerRole(readable = false)
    }
}
