package life.neurone.core.prediction

import life.neurone.core.analytics.HubTokenTable
import life.neurone.core.common.KeyValueStore
import life.neurone.core.platform.Digests
import life.neurone.core.platform.secureRandomBytes
import life.neurone.core.platform.toHex
import life.neurone.core.protocol.PersistedKeys

/** A predicted fault with its words: what a screen shows. */
data class ShownPrediction(
    val fault: PredictedFault,
    val row: CataloguedFault,
    /** The helmet's own values, in the row's order; empty when they could not be read. */
    val measured: List<String>,
    val canSnooze: Boolean,
)

/**
 * Which of the connected helmet's predicted faults are shown, and to whom (`NP-SW-001` `SWR-PF-03` to `-05`).
 *
 * Nothing here keeps the set: it is given for the connection and forgotten with it (`SWR-PF-02` (b)). What is kept is how often each
 * reminder was snoozed on this install, per helmet, because the limit of `CLAUDE.md` §5.2 is over the reminder's life and not over one
 * connection. A count is kept under a digest of the part and the fault, and is dropped once the helmet no longer has that prediction.
 */
class PredictionReminders(
    private val store: KeyValueStore,
    /** Whether [store] can be read now. While it cannot (the app is locked) no reminder may be snoozed: the count would be lost. */
    private val readable: () -> Boolean = { true },
    private val catalogue: List<CataloguedFault> = PredictionCatalogue.rows,
    private val conditions: HelmetConditions = HelmetConditions.NONE,
    randomBytes: (Int) -> ByteArray = ::secureRandomBytes,
    private val sha256: (ByteArray) -> ByteArray = Digests::sha256,
) {
    private val snoozes = HubTokenTable(
        read = { store.getString(PersistedKeys.PREDICTION_SNOOZE_KEY) },
        write = { store.putString(PersistedKeys.PREDICTION_SNOOZE_KEY, it) },
        randomBytes = randomBytes,
        sha256 = sha256,
    )

    private var hub: String? = null
    private var set: HelmetPredictionSet? = null

    /** Snoozed on this connection: shown again at the next. */
    private val quiet = mutableSetOf<String>()

    /**
     * The set the helmet on this connection holds, or null when the link ended or it has not been read. Each connection starts with
     * nothing snoozed away.
     */
    fun connected(hub: String?, set: HelmetPredictionSet?) {
        if (hub != this.hub || set == null) quiet.clear()
        this.hub = hub
        this.set = set
        if (hub != null && set != null && set.received && readable()) prune(hub, set)
    }

    /**
     * The reminders for whoever starts a session (`SWR-PF-04` (a)): predictions for the helmet, a socket, a port or a module fitted
     * now. One whose measured value could not be read is left out, because a reminder carries the data that triggered it. None of
     * them blocks the session.
     */
    fun forWearer(): List<ShownPrediction> = shown()
        .filter { it.fault.unfittedUid == null && it.measured.size == it.row.conditions.size && digest(it.fault) !in quiet }

    /**
     * What the warranty owner's page says (`SWR-PF-04`, `SWR-PF-05` (c)): every prediction there are words for, the modules not
     * fitted among them.
     */
    fun forOwner(): OwnerView {
        val held = set ?: return OwnerView.Unknown
        if (!held.received) return OwnerView.NoneYet
        if (held.faults.isEmpty()) return OwnerView.None
        val shown = shown()
        // The helmet has predictions this app has no words for, or for modules it cannot find. "None" would be false.
        return if (shown.isEmpty()) OwnerView.Unknown else OwnerView.Faults(shown)
    }

    sealed interface OwnerView {
        /** Nothing true can be said: the helmet's set was not read, or holds only predictions the app does not show. */
        data object Unknown : OwnerView

        /** No list ever reached this helmet. */
        data object NoneYet : OwnerView

        /** The last list was empty. */
        data object None : OwnerView

        data class Faults(val shown: List<ShownPrediction>) : OwnerView
    }

    /** Put [shown] off until the next connection. False, with nothing changed, once its class's limit is reached. */
    fun snooze(shown: ShownPrediction): Boolean {
        val hub = hub ?: return false
        if (!readable()) return false
        val key = digest(shown.fault)
        val counts = counts(hub)
        val before = counts[key] ?: 0
        if (before >= shown.row.reminderClass.maxSnooze) return false
        save(hub, counts + (key to before + 1))
        quiet += key
        return true
    }

    private fun shown(): List<ShownPrediction> {
        val hub = hub ?: return emptyList()
        val may = readable()
        val counts = if (may) counts(hub) else emptyMap()
        return set?.faults.orEmpty().mapNotNull { fault ->
            // A module the helmet cannot resolve is nowhere the owner could look (`SWR-PF-04` (c)).
            if (fault.part == PredictedPart.MODULE && fault.socket == null && fault.unfittedUid == null) return@mapNotNull null
            val row = catalogue.firstOrNull { it.partType == fault.partType && it.faultType == fault.faultType } ?: return@mapNotNull null
            ShownPrediction(
                fault, row, row.conditions.mapNotNull(conditions::current),
                canSnooze = may && (counts[digest(fault)] ?: 0) < row.reminderClass.maxSnooze,
            )
        }
    }

    private fun digest(fault: PredictedFault): String = sha256(fault.identity.encodeToByteArray()).toHex()

    private fun counts(hub: String): Map<String, Int> = snoozes.load(hub).orEmpty().split(' ').mapNotNull { item ->
        val (key, count) = item.split(':').takeIf { it.size == 2 } ?: return@mapNotNull null
        count.toIntOrNull()?.let { key to it }
    }.toMap()

    private fun save(hub: String, counts: Map<String, Int>) {
        if (counts.isEmpty()) snoozes.remove(hub) else snoozes.save(hub, counts.entries.joinToString(" ") { "${it.key}:${it.value}" })
    }

    /** A withdrawn prediction takes its count with it, so one that comes back later is a new reminder. */
    private fun prune(hub: String, set: HelmetPredictionSet) {
        val kept = counts(hub)
        if (kept.isEmpty()) return
        val current = set.faults.map(::digest).toSet()
        val left = kept.filterKeys { it in current }
        if (left.size != kept.size) save(hub, left)
    }
}
