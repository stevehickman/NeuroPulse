package life.neurone.core.migration

import kotlin.time.Duration
import kotlin.time.Duration.Companion.minutes
import kotlin.time.Duration.Companion.seconds
import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.sync.withLock
import kotlinx.coroutines.withTimeoutOrNull
import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.JsonPrimitive
import kotlinx.serialization.json.contentOrNull
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.common.KeyValueStore
import life.neurone.core.data.BundleSecret
import life.neurone.core.data.RandomSource
import life.neurone.core.data.SystemRandomSource
import life.neurone.core.platform.epochSeconds

// A direct phone-to-phone migration over the local network (SWR-MG-10; issue #569 package 6t).
//
// Everything that decides is in the core (`link.rs`): the pairing code and its policy, the SPAKE2 proof that the other phone
// holds it, the sealed channel, what a peer may ask for. What is here is the host's side of it: a way to reach the other phone
// (the one thing each platform writes, over a local Wi-Fi socket) and the loops around `serve` and `restore`.

/**
 * How two phones reach each other. Each platform writes one over a local Wi-Fi socket; everything above the bytes is shared.
 * The code is never sent through here (it only decides whether the proof succeeds), so a transport may advertise and discover
 * however it likes: a phone that answers is not trusted, it still has to prove it holds the code.
 */
interface LinkTransport {
    /** Make this phone findable and wait for one phone to connect, or null once stopped. Cancel the coroutine to stop. */
    suspend fun accept(): Link?

    /** Find a phone that is waiting and connect to it, or null if none answered. */
    suspend fun connect(): Link?
}

/**
 * An object store held in memory, whose claim is exclusive because every call takes one lock. It holds the bundle of a
 * migration that goes straight to another phone, so there is nothing of it on disk to find afterwards (SWR-MG-06).
 */
class MemoryObjectStore : ObjectStore {
    private val lock = Mutex()
    private val objects = LinkedHashMap<String, ByteArray>()

    override suspend fun get(name: String): ByteArray? = lock.withLock { objects[name]?.copyOf() }
    override suspend fun put(name: String, bytes: ByteArray) = lock.withLock { objects[name] = bytes.copyOf() }
    override suspend fun createIfAbsent(name: String, bytes: ByteArray): Boolean = lock.withLock {
        if (name in objects) false else { objects[name] = bytes.copyOf(); true }
    }
    override suspend fun delete(name: String) = lock.withLock { objects.remove(name); Unit }
    override suspend fun list(prefix: String): List<String> = lock.withLock { objects.keys.filter { it.startsWith(prefix) } }
    override suspend fun freeSpace(): Long? = null
}

/** The route a direct link is: exclusive in this process, direct, and paired by the code. */
val LINK_ROUTE: RouteDescriptor = ObjectStoreRoute("link", atomicClaim = true, direct = true, authenticatedPairing = true)

/**
 * How long a phone waits for the other one in a direct move (`SWR-MG-10`). A phone that is switched off, or that leaves the Wi-Fi, does not
 * hang up, so without a limit the phone that is left would wait for good. Neither figure is derived or measured (`UC-467`).
 */
class LinkLimits(
    /** For what the other phone does by itself: it answers, or takes in the next part of what it is sent. */
    val answer: Duration = 30.seconds,
    /**
     * For what the new phone does while the old one hears nothing and all is well: its person types the recovery code or the passphrase, the
     * key is derived from it, and what was sent is written.
     */
    val person: Duration = 30.minutes,
)

/** The link [reach] makes within [limit], or null if it makes none. */
private suspend fun linkWithin(limit: Duration, reach: suspend () -> Link?): Link? {
    var link: Link? = null
    withTimeoutOrNull(limit) { link = reach() } // Kept from inside: one that was made as the time ran out is used, and not dropped while open.
    return link
}

/**
 * [link] for as long as the other phone is there. A call that gets nowhere within its limit throws, which the flow takes for a link that
 * broke, and after that every call throws at once instead of waiting as long again.
 */
private class TimedLink(private val link: Link, private val limits: LinkLimits) : Link {
    /** How long the other phone may say nothing. */
    var patience: Duration = limits.answer

    /** Whether the other phone was silent for too long. */
    var gaveUp = false
        private set

    /** A backup goes in one message, so each part of it is timed and not the whole: a slow link that gets on is not a silent one. */
    override suspend fun send(bytes: ByteArray) {
        for (start in bytes.indices step PART) {
            within(limits.answer) { link.send(bytes.copyOfRange(start, minOf(start + PART, bytes.size))) }
        }
    }

    override suspend fun receive(): ByteArray? = within(patience) { link.receive() }

    override suspend fun close() = link.close()

    private suspend fun <T> within(limit: Duration, call: suspend () -> T): T {
        if (!gaveUp) withTimeoutOrNull(limit) { listOf(call()) }?.let { return it.single() }
        gaveUp = true
        // Not the time limit's own exception: that is a cancellation, which would end the whole move without a word.
        throw IllegalStateException("the other phone has gone silent")
    }

    private companion object {
        const val PART = 64 * 1024
    }
}

sealed interface LinkSendState {
    data object Idle : LinkSendState

    /** Showing [display]; the other phone has not paired yet. [offer] says what is left of the code. */
    class Waiting(val offer: PairingOffer, val display: String) : LinkSendState

    /** The other phone has proved that it knows the code, which is used by that: it is reading the bundle, and its person is typing the secret. */
    data object Paired : LinkSendState

    /** The other phone has the whole bundle and has confirmed it: this phone may now clear (SWR-MG-08). */
    data object Sent : LinkSendState

    /**
     * The other phone took the claim, and then nothing more was heard of it. It may have everything or not, so this phone is not cleared
     * (SWR-MG-08). The claim on this bundle is taken, so what is moved next is a new one.
     */
    data object Unconfirmed : LinkSendState

    /** The phone could not wait for another (no network, a port in use): the person is told and may try again. */
    data object Failed : LinkSendState

    /**
     * The code is no longer good and nothing was taken: it ran out or was used up, or the phone that paired by it went silent ([reason] is the
     * core's: `code_expired`, `code_spent` or `link_failed`).
     */
    class Spent(val reason: String) : LinkSendState
}

/**
 * The phone that holds the bundle: shows a code and serves its [store] to the phone that proves it knows it. A pairing that
 * does not end in a claim (a wrong secret, a link that dropped) makes a fresh code, since the person will start again. One whose
 * phone goes silent ends the session ([LinkLimits]): nobody may be there to start again.
 */
class LinkSendSession(
    private val store: ObjectStore,
    private val transport: LinkTransport,
    private val random: RandomSource = SystemRandomSource,
    private val clock: () -> Long = ::epochSeconds,
    private val limits: LinkLimits = LinkLimits(),
) {
    private val state = MutableStateFlow<LinkSendState>(LinkSendState.Idle)
    val step: StateFlow<LinkSendState> = state.asStateFlow()

    private val names = MigrationFlow.objectNames()
    private val claim = names["claim"]!!.jsonPrimitive.content
    private val confirmation = names["confirmation"]!!.jsonPrimitive.content

    suspend fun run(): LinkSendState = served().also { state.value = it }

    private suspend fun served(): LinkSendState {
        claimed()?.let { return it }
        var offer = Pairing.newOffer(random, clock)
        while (true) {
            state.value = LinkSendState.Waiting(offer, Pairing.display(offer.code))
            val link = try {
                linkWithin((offer.expiresAt - clock()).seconds, transport::accept)
            } catch (e: CancellationException) {
                throw e
            } catch (e: Exception) {
                return LinkSendState.Failed
            } ?: return LinkSendState.Spent("code_expired")
            val timed = TimedLink(link, limits)
            val done = try {
                MigrationFlow.serve(timed, AskedFor(timed), offer, random, clock)
            } catch (e: CancellationException) {
                throw e
            } catch (e: Exception) {
                buildJsonObject { put("ok", false); put("reason", "link_failed"); put("paired", state.value == LinkSendState.Paired) }
            } finally {
                runCatching { link.close() }
            }
            claimed()?.let { return it }
            val paired = done["paired"]?.jsonPrimitive?.content == "true"
            if (paired && timed.gaveUp) return LinkSendState.Spent("link_failed")
            offer = if (paired) Pairing.newOffer(random, clock) else offer.after(done) ?: run {
                val why = done["reason"]?.jsonPrimitive?.content
                return LinkSendState.Spent(if (why == "code_expired") why else "code_spent")
            }
        }
    }

    /** Where the move stands once a phone has taken the claim, also in an earlier session; null while the bundle is there to be taken. */
    private suspend fun claimed(): LinkSendState? {
        val bundle = bundleNamedIn(store.get(claim) ?: return null)
        val confirmed = bundle != null && bundle == store.get(confirmation)?.let(::bundleNamedIn)
        return if (confirmed) LinkSendState.Sent else LinkSendState.Unconfirmed
    }

    /**
     * [store] as the other phone reaches it, which it does only once it has paired: from the first thing it reads, [link] waits for its person,
     * and once it has confirmed, no longer.
     */
    private inner class AskedFor(private val link: TimedLink) : ObjectStore by store {
        override suspend fun get(name: String): ByteArray? {
            if (state.value != LinkSendState.Paired) {
                state.value = LinkSendState.Paired
                link.patience = limits.person
            }
            return store.get(name)
        }

        override suspend fun put(name: String, bytes: ByteArray) {
            store.put(name, bytes)
            if (name == confirmation) link.patience = limits.answer
        }
    }

    /** The bundle a claim or a confirmation is for, or null if it does not say: the other phone wrote it. */
    private fun bundleNamedIn(bytes: ByteArray): String? = try {
        Json.parseToJsonElement(bytes.decodeToString()).jsonObject["bundleHash"]?.jsonPrimitive?.contentOrNull
    } catch (e: IllegalArgumentException) {
        null
    }
}

/**
 * The phone that restores: reads the code the person typed, finds the other phone, pairs and restores over the sealed link.
 * [run]'s `secretFor` is asked for the recovery code or passphrase only once the bundle's header has been read from the other phone
 * (it is given the header's `kdf`), and returns null if the person declines. Returns the flow's `done` object. This phone waits for nothing
 * but what the other one does by itself, so it ends soon when that has gone silent ([LinkLimits.answer]).
 */
class LinkReceiveSession(
    private val transport: LinkTransport,
    private val keys: KeyValueStore,
    private val items: List<MigrationItemStore> = emptyList(),
    private val random: RandomSource = SystemRandomSource,
    private val clock: () -> Long = ::epochSeconds,
    private val limits: LinkLimits = LinkLimits(),
    /** What was sent is in the store, and the other phone has not been told so yet ([MigrationFlow.run]). */
    private val onRestored: () -> Unit = {},
) {
    suspend fun run(typedCode: String, secretFor: suspend (JsonObject) -> BundleSecret?): JsonObject {
        val code = Pairing.parse(typedCode) ?: return failed("wrong_code")
        val link = try {
            linkWithin(limits.answer, transport::connect)
        } catch (e: CancellationException) {
            throw e
        } catch (e: Exception) {
            null // The other phone refused, or there is no network: as if none had answered.
        } ?: return failed("link_failed")
        val host = StandardMigrationHost(items)
        val params = buildJsonObject {
            put("route", LINK_ROUTE.toJson())
            put("hostItems", JsonArray(host.hostItems.map { JsonPrimitive(it) }))
            put("pairing", buildJsonObject { put("code", code) })
        }
        return try {
            val done = MigrationFlow.run(
                "restore", params, host, null, keys, link = TimedLink(link, limits), random = random, clock = clock, secretProvider = secretFor,
                onRestored = onRestored,
            )
            // The core says of any place that it could not be reached. Here the place is the other phone.
            if (done["reason"]?.jsonPrimitive?.content == "route_unavailable") failed("link_failed") else done
        } catch (e: SecretDeclined) {
            failed("cancelled")
        } finally {
            runCatching { link.close() }
        }
    }

    private fun failed(reason: String) = buildJsonObject { put("ok", false); put("reason", reason) }
}
