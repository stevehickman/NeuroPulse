package life.neurone.shared.migration

import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.flow.first
import life.neurone.core.analytics.AdminPairing
import life.neurone.core.analytics.OwnerRoleRecord

/** What the owner's page is for the person whose profile is open (`REQ-SW03-48` (h)). */
sealed interface OwnerStanding {
    /** Nobody holds the role here, so the page is open to whoever opens the app. */
    data object Nobody : OwnerStanding
    data object Mine : OwnerStanding

    /** [holder] is another profile on this install, and the page is that person's. */
    data class Another(val holder: String) : OwnerStanding

    /** The holder's profile is no longer on this install ([OwnerRoleRecord.takeUpFromMissing]). */
    data object Missing : OwnerStanding

    /** A later version, or damage, wrote the record: who holds the role is not known. */
    data object Unreadable : OwnerStanding
}

/**
 * The warranty owner role as the app's screens use it (`REQ-SW03-48` (h)): who may open the owner's page, and the hand-over from one profile
 * on this install to another. The rules are [OwnerRoleRecord]'s; this adds what only the app knows, which profiles are here and whether a
 * code or a backup is being made.
 *
 * Opening a profile is a selection until each has a login (`REQ-SW03-47` (c)), so this keeps the page to the right person and does not
 * protect it from someone who opens that person's profile. The page says so.
 */
class OwnerHandOver(
    private val roles: OwnerRoleRecord,
    private val code: OwnerRecoveryCode,
    private val backups: OwnerBackup,
    /** The profiles on this install, or null while they cannot be read. */
    private val profiles: () -> Set<String>?,
) {
    /** False where the owner's values cannot be kept sealed: no role is recorded there, and the page is as it was without one. */
    val isAvailable: Boolean get() = code.isAvailable

    /** With a helmet connected the page is about that helmet; with none, about the owner's backup, which is of every helmet. */
    fun standing(profile: String?, hub: String?): OwnerStanding {
        if (!isAvailable) return OwnerStanding.Nobody
        if (if (hub != null) !roles.role(hub).readable else roles.hasUnreadable()) return OwnerStanding.Unreadable
        val holders = if (hub != null) setOfNotNull(roles.holder(hub)) else roles.holders()
        return when {
            holders.isEmpty() -> OwnerStanding.Nobody
            profile in holders -> OwnerStanding.Mine
            else -> {
                val present = profiles() ?: return OwnerStanding.Unreadable
                holders.firstOrNull { it in present }?.let { OwnerStanding.Another(it) } ?: OwnerStanding.Missing
            }
        }
    }

    fun isOpenTo(profile: String?, hub: String?): Boolean = standing(profile, hub).let { it == OwnerStanding.Nobody || it == OwnerStanding.Mine }

    /** Whether the recovery code and the backup are [profile]'s to use: they are of every helmet, so not where only others hold the role. */
    fun mayBackUp(profile: String?): Boolean = !isAvailable || (!roles.hasUnreadable() && roles.holders().let { it.isEmpty() || profile in it })

    /**
     * The one the role is with, for some other helmet than the one [profile] would take up, or null. One person here at a time may be its
     * owner of record: the install keeps one recovery code and one backup for every helmet, so two would share both, and neither could hand
     * theirs over (`OI-PRIV-20`).
     */
    fun otherHolder(profile: String?): String? = (roles.holders() - setOfNotNull(profile)).firstOrNull { it in profiles().orEmpty() }

    /** Whether some helmet's holder is no longer on this install ([takeUpFromMissing]). */
    val someoneMissing: Boolean get() = isAvailable && profiles()?.let { (roles.holders() - it).isNotEmpty() } == true

    /** Whether who owns some helmet here is not known, so nothing that is of every helmet may be done. */
    val isUnreadable: Boolean get() = isAvailable && roles.hasUnreadable()

    /**
     * The open person says that they own [hub], or act for its owner. Not while anyone else holds the role for another helmet
     * ([otherHolder], [someoneMissing]). The helmet can have no admin pairing yet, since no path adds one
     * (`OI-SIMFW-71`), so the role can be honoured here.
     */
    fun takeUp(profile: String?, hub: String?): Boolean =
        profile != null && isAvailable && !isUnreadable && (roles.holders() - profile).isEmpty() &&
            attempt { roles.takeUp(hub, profile, AdminPairing.NONE) }

    /** Whether [profile] may hand the role over: only one who holds it for every helmet, since one backup holds them all. */
    fun canHandOver(profile: String?): Boolean = profile != null && roles.holdsAlone(profile)

    /** Hand every helmet's role to [to], who must be on this install. The holder's backups never go with it from here. */
    fun handOver(from: String?, to: String): Boolean = from != null && to in profiles().orEmpty() && attempt { roles.handOverAll(from, to) }

    /** The profile that [profile]'s hand-over waits for, or null. */
    fun waitingFor(profile: String?): String? = profile?.takeIf { isAvailable }?.let(roles::waitingFor)

    /** Who has handed [profile] the role, or null. */
    fun handedBy(profile: String?): String? = profile?.takeIf { isAvailable }?.let(roles::handedBy)

    /** Take back the hand-over [profile] made, or turn down the one it was handed. */
    fun withdraw(profile: String?) { profile?.let { attempt { roles.withdrawHandOvers(it); true } } }

    /** Accept the hand-over: false when none waits any more or it could not be written, and the role is then where it was. */
    suspend fun accept(profile: String?): Boolean = profile != null && undisturbed { roles.acceptAllHandOvers(profile) }

    /** Take the role up from a holder whose profile is gone. */
    suspend fun takeUpFromMissing(profile: String?): Boolean =
        profile != null && undisturbed { roles.takeUpFromMissing(profile, profiles().orEmpty()) }

    /** Whether [profile] took the role over and has not made the first backup of its own. */
    fun owesFirstBackup(profile: String?): Boolean = profile != null && isAvailable && roles.owesFirstBackup(profile)
    fun firstBackupMade(profile: String?) { profile?.let { attempt { roles.firstBackupMade(it); true } } }

    /**
     * Change who holds the role with no backup running and no code being set up. A code whose key is still being made when the role changes
     * hands would be kept after it, and the new holder's backups would then be locked with the earlier holder's code.
     */
    private suspend fun undisturbed(change: () -> Boolean): Boolean = backups.betweenRuns {
        code.step.first { it !is OwnerCodeStep.Working }
        code.discard()
        attempt(change)
    }

    /** A write the store refuses (the app locked) changes nothing on the screen but its own answer. */
    private fun attempt(change: () -> Boolean): Boolean = try { change() } catch (e: CancellationException) { throw e } catch (_: Exception) { false }
}
