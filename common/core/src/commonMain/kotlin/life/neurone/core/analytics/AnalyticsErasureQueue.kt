package life.neurone.core.analytics

import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.sync.withLock
import kotlinx.serialization.builtins.MapSerializer
import kotlinx.serialization.builtins.serializer
import kotlinx.serialization.json.Json
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.put
import life.neurone.core.common.KeyValueStore
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpTransport
import life.neurone.core.platform.todayIso

/**
 * Erasing a withdrawn person's pseudonymous analytics ID from the vendor (`NP-APP-TELEMETRY-001` §5, `REQ-SW03-19`, `OI-ANALYTICS-01`).
 * Ported from the `AnalyticsErasureQueue` of the retired SwiftUI app, OI-UI-KMP-05; written once for every host.
 *
 * The policy says the ID must be deleted from the vendor within 30 days of a research-consent withdrawal. Resetting the vendor
 * client makes a NEW anonymous ID, so the old one is gone from the phone the moment it runs: unless it was kept, nothing can ever
 * ask for its deletion. So the gate captures it first ([ResearchAnalyticsGate.reset]) and this queue holds it, durably, until the
 * erasure relay has accepted it. A withdrawal made offline is therefore not lost: the request is sent when the phone next can.
 *
 * Contract with the relay (`docs/np_analytics_001.md` §7.6): one `POST <host>/np/erase` with `{"distinct_id": …}` and nothing else.
 * `200`: deleted (erasing an ID the vendor does not hold is a `200` too, so there is no separate "already gone" answer), and the
 * ID is dropped. **Nothing else drops it** (`OI-PRIV-08` (2), `OI-PRIV-48`): the queue holds the only copy. `202` means the relay
 * has queued the ID for a batched delete that has not run yet, so the ID is kept and asked about again, and the drain goes on to
 * the next one. A 401, 403 or 404 is what a misdeployed relay or a proxy in front of it answers, not a verdict on the ID: a 4xx
 * other than 408 and 429 keeps the ID and the drain goes on to the next one (the answer may be about this ID alone); 408, 429,
 * 5xx, any other status (another 2xx included) or no answer keeps it and the rest wait for the next call (the relay is likely
 * unavailable to all of them). Either way an ID is asked about at most
 * once in a drain, and a drain runs at launch, at a withdrawal and before an erase, so a relay that refuses is not asked in a loop.
 *
 * The list is per install and sealed with the rest of the app's state; an ID in it is a pseudonym the vendor holds data under, so it
 * is never written to a log.
 */
class AnalyticsErasureQueue(
    private val store: KeyValueStore,
    private val transport: HttpTransport?,
    /** Today, as an ISO day: the request day of an ID queued with none given. */
    private val today: () -> String = ::todayIso,
    /**
     * Whether the sealed tier is open now. While the presence gate is locked it reads as absent, and a write made then would replace
     * the sealed value at the unlock (`REQ-PRES-01` (d)), so the request days are neither read nor written then.
     */
    private val sealedOpen: () -> Boolean = { true },
    private val baseUrl: () -> String?,
) {
    /** One drain at a time; a second caller waits and then asks about whatever is still queued, so an erase can wait for the answer. */
    private val draining = Mutex()

    /** The IDs still waiting, oldest first. */
    val pending: List<String>
        get() = store.getString(KEY).orEmpty().split('\n').filter { it.isNotEmpty() }

    /**
     * Keep [id] until the relay has answered for it. Persisted before it returns. An ID already queued is not queued twice.
     *
     * [requestedOn] is the day the erasure was asked for, today when not given: the window of `NP-APP-TELEMETRY-001` §5 counts from
     * the request, and a withdrawal held while locked is made later (the user, 2026-12-13). The day is kept sealed, apart from the
     * ID, because the list itself is readable while locked (`REQ-SW03-19` (g)) and a day a person withdrew is theirs; while locked it
     * is not written, and the erase that queued the ID asks the relay at once. An earlier day already kept for [id] stands.
     */
    fun enqueue(id: String, requestedOn: String? = null) {
        if (id.isEmpty() || !VALID.matches(id)) return
        val ids = pending
        if (id !in ids) save(ids + id)
        val day = requestedOn ?: today()
        sealedDays { days -> if (days[id]?.let { it <= day } == true) null else days + (id to day) }
    }

    /** The day [id]'s erasure was asked for, or null when it is not queued, the day is not known or the store is locked. */
    fun requestedOn(id: String): String? =
        if (!sealedOpen()) null else runCatching { readDays()[id] }.getOrNull()?.takeIf { id in pending }

    /**
     * Ask the relay about every queued ID, once each. Does nothing, and makes no network call, when the queue is empty, the build
     * has no analytics host or the host has no transport. Returns when every queued ID has been asked about or the relay stopped
     * answering; [pending] then says what is left. The IDs the relay answered `202` in this drain are returned: they stay in
     * [pending], and the relay holds them for its batched delete, which matters to a caller about to wipe the store.
     */
    suspend fun drain(): Set<String> {
        val transport = transport ?: return emptySet()
        val queuedAtRelay = mutableSetOf<String>()
        draining.withLock {
            for (id in pending) {
                val url = baseUrl()?.let { "$it/$PATH" } ?: return queuedAtRelay
                val body = buildJsonObject { put("distinct_id", id) }.toString().encodeToByteArray()
                val answer = transport.post(HttpRequest(url, mapOf("Content-Type" to "application/json"), body))
                when (outcome(answer?.status)) {
                    Outcome.DONE -> remove(id)
                    Outcome.QUEUED -> queuedAtRelay += id
                    Outcome.REFUSED -> continue
                    Outcome.RETRY_LATER -> return queuedAtRelay
                }
            }
        }
        return queuedAtRelay
    }

    /**
     * Ask the relay about [id] once, without queueing it, and say whether it accepted. For an ID that is leaving with a wiped
     * store (`OI-ANALYTICS-01` (5c)): queueing it would write it back into the store the wipe just emptied. A failure is final,
     * since nothing keeps the ID to ask again. Accepted is `200` (deleted) or `202` (queued at the relay, which deletes it in its
     * next batch without being asked again): nothing here can keep the ID, so the relay's queue is the copy that remains.
     */
    suspend fun eraseNow(id: String): Boolean {
        val transport = transport ?: return false
        if (!VALID.matches(id)) return false
        val url = baseUrl()?.let { "$it/$PATH" } ?: return false
        val body = buildJsonObject { put("distinct_id", id) }.toString().encodeToByteArray()
        val answer = transport.post(HttpRequest(url, mapOf("Content-Type" to "application/json"), body))
        return outcome(answer?.status).let { it == Outcome.DONE || it == Outcome.QUEUED }
    }

    /**
     * [DONE] is `200`: deleted, so the ID is dropped. [QUEUED] is `202`: the relay holds the ID for a batched delete, so the ID is
     * kept and asked about again (`OI-PRIV-48`). [REFUSED] is a 4xx that is not about load: the ID is kept and asked about again at
     * the next drain, never dropped.
     */
    internal enum class Outcome { DONE, QUEUED, REFUSED, RETRY_LATER }

    private fun outcome(status: Int?): Outcome = when {
        status == null -> Outcome.RETRY_LATER
        status == 200 -> Outcome.DONE
        status == 202 -> Outcome.QUEUED
        status == 408 || status == 429 -> Outcome.RETRY_LATER
        status in 400..499 -> Outcome.REFUSED
        else -> Outcome.RETRY_LATER
    }

    private fun remove(id: String) {
        save(pending.filter { it != id })
        sealedDays { days -> if (id in days) days - id else null }
    }

    /** Change the sealed request days, dropping any whose ID left the list; [change] returns null to change nothing. Never throws. */
    private fun sealedDays(change: (Map<String, String>) -> Map<String, String>?) {
        if (!sealedOpen()) return
        runCatching {
            val days = readDays()
            val next = (change(days) ?: days).filterKeys { it in pending }
            if (next == days) return
            if (next.isEmpty()) store.remove(DAYS_KEY) else store.putString(DAYS_KEY, Json.encodeToString(daysSerializer, next))
        }
    }

    private fun readDays(): Map<String, String> =
        store.getString(DAYS_KEY)?.let { text -> runCatching { Json.decodeFromString(daysSerializer, text) }.getOrNull() }.orEmpty()

    private fun save(ids: List<String>) {
        if (ids.isEmpty()) store.remove(KEY) else store.putString(KEY, ids.joinToString("\n"))
    }

    companion object {
        /** The relay's path on the analytics host. */
        const val PATH = "np/erase"
        const val KEY = "np.analytics.pending-erasures"

        /** The day each queued ID's erasure was asked for: sealed, per install, never readable while locked (see [enqueue]). */
        const val DAYS_KEY = "np.analytics.erasure-requested"

        /**
         * The window `NP-APP-TELEMETRY-001` §5 gives the vendor deletion, counted from the request (the user, 2026-12-13). Fixed by that
         * policy; NOT DERIVED: the policy names no source for 30 days (UC-398).
         */
        const val WINDOW_DAYS = 30

        private val daysSerializer = MapSerializer(String.serializer(), String.serializer())

        /** What the vendor's client makes: a UUID or a token of letters, digits and hyphens. Anything else is not queued (it could not be an ID, and a newline would corrupt the list). */
        private val VALID = Regex("^[0-9A-Za-z-]{16,64}$")
    }
}
