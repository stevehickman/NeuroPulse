package life.neurone.core.prediction

/**
 * Hands the helmet the list its upload was answered with (`SWR-PF-02` (a), (d)): every install that connects then reads one set, from
 * the helmet. The list goes to the helmet it was for and no other, as it came. One that does not reach it is offered again at the
 * next connection, for as long as this process lives: it is never stored here, and the next upload brings the current set again.
 *
 * Used from the app's main thread, as the owner's store is ([life.neurone.core.analytics.FleetUploader]).
 */
class PredictionOffer(
    /**
     * Replace the connected helmet's set, over the encrypted link. False when it did not: no helmet, not the helmet named, or a helmet
     * that will not take it from this app.
     */
    private val write: (hub: String, list: ByteArray) -> Boolean,
) {
    private var pending: Pair<String, ByteArray>? = null

    /** A list came back for [hub]. It replaces one still waiting, for any helmet: only the last upload's is current. */
    fun received(hub: String, list: ByteArray) {
        pending = hub to list
        offer(hub)
    }

    /** The app is linked to [hub], and the link has shown it is encrypted. */
    fun connected(hub: String) = offer(hub)

    /** The warranty owner of [hub] ended the consent, or its custody ended: the list came of that consent and goes with it. */
    fun forget(hub: String) {
        if (pending?.first == hub) pending = null
    }

    private fun offer(hub: String) {
        val (to, list) = pending ?: return
        if (to == hub && write(hub, list)) pending = null
    }
}
