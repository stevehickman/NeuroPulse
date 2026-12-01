package life.neurone.shared

/**
 * The app container: what the system deletes with the app (on iOS, `NSUserDefaults`, `Documents/` and `Library/`). The Keychain is not
 * part of it.
 */
interface InstallContainer {
    /** Whether this container's install has already been checked ([checkReinstall] wrote the marker). */
    fun hasMarker(): Boolean

    /** Keep the marker in the container, so it goes with the app and a reinstall starts without it. */
    fun writeMarker()

    /**
     * Whether the container holds anything of the app's besides the marker: a stored value or a file. Answer true when unsure: a wrong
     * true only leaves a leftover key in place, a wrong false would delete a key that protects data.
     */
    fun holdsAppState(): Boolean
}

/** What deleting one Keychain item did. */
enum class KeychainDelete {
    /** There was an item and it is gone. */
    DELETED,

    /** There was no item. */
    NOT_FOUND,

    /** The Keychain did not delete it (any other status). The item may still be there. */
    FAILED,
}

/** One Keychain item the app keeps, which outlives the app on iOS. [delete] must not ask for the person's presence. */
interface LeftoverKeychainItem {
    /** The item's name in a log line and a result: its Keychain service. Never a value. */
    val name: String

    fun delete(): KeychainDelete
}

/** What the launch check found and did (`SWR-MG-17` (d), `OI-PRIV-78` Q2). */
sealed interface ReinstallCheck {
    /** The marker was there: this install was checked at an earlier launch. Nothing was touched. */
    data object AlreadyChecked : ReinstallCheck

    /**
     * No marker, but the container holds the app's state: a build that wrote no marker was upgraded, or a container was restored from a
     * backup made by one. The marker was written and **no item was deleted**: the items may protect that state.
     */
    data object Upgraded : ReinstallCheck

    /** No marker, an empty container and no Keychain item: a first install. The marker was written. */
    data object FreshInstall : ReinstallCheck

    /** No marker and an empty container, so the items protected nothing that remains: [deleted] were deleted and the marker was written. */
    data class Purged(val deleted: List<String>) : ReinstallCheck

    /**
     * At least one item could not be deleted. The marker was **not** written, so the next launch tries again while the container is
     * still empty. If this run writes state first, the next launch reads as [Upgraded] and the item left becomes this install's key.
     */
    data class Incomplete(val deleted: List<String>, val failed: List<String>) : ReinstallCheck
}

/**
 * On iOS, delete the Keychain items a removed install left behind, at the first launch after a reinstall (`SWR-MG-17` (d); `OI-PRIV-78`
 * Q2, the principal 2026-12-01). iOS keeps Keychain items when the app is removed (widely reported, not documented by Apple; confirmed on
 * the `OI-PRES-07` device run), while the container that held what they sealed goes with the app. A key that protected erased data is
 * what `OI-PRES-10` rules an erase does not leave behind. Call it at launch, **before anything opens a store or reads a key**.
 *
 * **The rule.** An item is deleted only when the marker is absent **and** the container holds nothing of the app's. Everything a key in
 * this Keychain sealed lives in the container, so a key found beside an empty container protects nothing, and deleting it can lose no
 * data, whatever build or event left it there. The marker makes the check run once per install; it is not what makes it safe.
 *
 * **Edge cases.**
 *  - *An upgrade from a build that wrote no marker* has no marker and a live key. Its container holds the values the key sealed, so it reads
 *    as [ReinstallCheck.Upgraded]: the marker is written and nothing is deleted. An install of such a build whose container is empty though a
 *    key exists (the key was made and nothing it sealed remains) is purged, which is correct for the same reason.
 *  - *A container restored from a device backup* carries the marker, or the state of a build that wrote none, so it is never purged against.
 *    The items are `ThisDeviceOnly`, so on another phone none come back and the sealed values stay unreadable, as before this check.
 *  - *A gated install* (`np.presence.enabled`): the gate's flag is in the container and its item (`.userPresence`) is deleted like the
 *    other. Deleting a Keychain item needs no presence and reads nothing, as an erase needs none (`TieredKeyValueStore.remove`,
 *    `IosGatedSecretKeyStore.destroy`). The flag went with the container, so the reinstall opens ungated, with nothing to gate.
 *  - *#936 (a gated install whose item is gone while sealed values remain)*: the purge never makes that state, because it deletes only
 *    beside an empty container. After a reinstall, no item and no sealed value is the legitimate empty state of a new install.
 *  - *A delete that fails* leaves the marker unwritten: see [ReinstallCheck.Incomplete]. The first launch after a reinstall is one the
 *    person started (a reinstalled app has no background task yet), so the Keychain is open and a failure is not expected.
 *  - *A container that becomes empty later* (the in-app erase clears it) keeps its marker and is not checked again: the erase deletes the
 *    keys itself (`SWR-MG-17` (b)).
 */
fun checkReinstall(container: InstallContainer, items: List<LeftoverKeychainItem>): ReinstallCheck {
    if (container.hasMarker()) return ReinstallCheck.AlreadyChecked
    if (container.holdsAppState()) {
        container.writeMarker()
        return ReinstallCheck.Upgraded
    }
    val deleted = mutableListOf<String>()
    val failed = mutableListOf<String>()
    // Every item is tried, even after one fails, so a failure leaves as little behind as it can.
    for (item in items) {
        when (item.delete()) {
            KeychainDelete.DELETED -> deleted += item.name
            KeychainDelete.NOT_FOUND -> Unit
            KeychainDelete.FAILED -> failed += item.name
        }
    }
    if (failed.isNotEmpty()) return ReinstallCheck.Incomplete(deleted, failed)
    container.writeMarker()
    return if (deleted.isEmpty()) ReinstallCheck.FreshInstall else ReinstallCheck.Purged(deleted)
}
