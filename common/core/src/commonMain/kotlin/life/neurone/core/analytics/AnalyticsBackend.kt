package life.neurone.core.analytics

// Analytics backend abstraction — port of the AnalyticsBackend protocol of the retired SwiftUI app.
// The concrete production backend (PostHog Android SDK) lives in :app;
// call sites use ResearchAnalyticsGate exclusively and never the SDK directly.

interface AnalyticsBackend {
    fun configure()
    fun reset()
    fun track(event: String, properties: Map<String, String>)

    /**
     * The pseudonymous ID the vendor holds this installation's events under, or null if there is none to erase (nothing was ever
     * sent). The gate reads it before [reset] forgets it, so it can be queued for erasure (`REQ-SW03-19`). It is the stored ID
     * whether or not [configure] has run in this process: events sent in an earlier run are still held under it (`OI-PRIV-08` (1)).
     */
    val distinctId: String? get() = null

    /**
     * Returns once no event this backend sent is still in flight: each has been answered, had no answer, or was cancelled by
     * [reset]. The gate calls it after [reset] and before it asks the erasure relay about the ID, so no event under the ID reaches
     * the vendor after the relay's delete (`REQ-SW03-19` (i)). A backend that sends nothing in the background has nothing to wait for.
     */
    suspend fun awaitCaptures() {}
}
