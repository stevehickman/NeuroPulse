package life.neurone.core.research

import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.JsonElement
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.JsonPrimitive
import kotlinx.serialization.json.booleanOrNull
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.contentOrNull
import kotlinx.serialization.json.intOrNull
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.longOrNull
import kotlinx.serialization.json.put
import life.neurone.core.analytics.FleetOhttp
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpTransport
import life.neurone.core.npps.NppsCore
import life.neurone.core.platform.secureRandomBytes
import life.neurone.core.platform.toHex

/**
 * The app's side of the study request delivery service (`NP-SW-PORTAL-API-001` §6a, DRAFT; `OI-PRIV-68`, `OI-PRIV-69`;
 * `REQ-SW03-77` to `REQ-SW03-79`): it fetches requests and superseded notices when a push wakes the app, sends the
 * person's superseded notice after a move, and subscribes and unsubscribes the device's push channel. Every call is
 * Oblivious HTTP, sealed to the service's key and posted to the relay ([PortalConfig]), so the service never sees the
 * phone's address; a notice goes to the relay's `supersede` route, a subscription or an unsubscription to its `subscribe`
 * route, and every other call to its general route (ruled 2026-12-11). With no key configuration nothing is sent.
 *
 * **It fetches only on a wake** ([onWake] takes one). The app does not fetch on opening, which would be the poll the principal
 * ruled out, and a push that never arrives means the request is missed (deliver-once, ruled 2026-11-21).
 *
 * **Its calls say nothing about the person.** A fetch carries the two cursors; a notice the four signed fields; a
 * subscription the push channel, its platform and its token. Nothing here
 * reads the consent store: what to do with a request is decided after it arrives, on the device, user by user
 * (`REQ-CONSENT-25`).
 *
 * **Everything the service sends is untrusted.** Notices go through the core's `supersededCatchUp` against the keys the
 * device holds, and requests are handed on as bytes for the descriptor's signature to be checked on the device
 * (`StudyDescriptorVerifier`, `OI-CONSENT-07`). What is not built: the host's push registration and receipt, deciding when
 * to subscribe, choosing where to start (`cursors`, §6a call 3b), the store of the cursors and the held keys, and handing a
 * request to `ConsentEngine.admit()`.
 */
class StudyRequestChannel(
    private val transport: HttpTransport,
    private val gatewayKeyConfigHex: String = PortalConfig.GATEWAY_KEY_CONFIG_HEX,
    private val relayUrl: String = PortalConfig.RELAY_URL,
    private val supersedeRelayUrl: String = PortalConfig.SUPERSEDE_RELAY_URL,
    private val subscribeRelayUrl: String = PortalConfig.SUBSCRIBE_RELAY_URL,
    private val randomBytes: (Int) -> ByteArray = ::secureRandomBytes,
) {
    /** The push's payload: the latest request and notice sequence numbers, and nothing else (§6a call 3). */
    class Wake(val requestSequence: Long, val noticeSequence: Long) {
        companion object {
            /** A wake, or `null` for anything that is not exactly the two numbers, each a whole number of zero or more. */
            fun parse(payload: String): Wake? {
                val o = runCatching { Json.parseToJsonElement(payload) }.getOrNull() as? JsonObject ?: return null
                if (o.keys != setOf(REQUEST_SEQUENCE, NOTICE_SEQUENCE)) return null
                return Wake(whole(o[REQUEST_SEQUENCE]) ?: return null, whole(o[NOTICE_SEQUENCE]) ?: return null)
            }
        }
    }

    /** A person this device is current for: the public half of their current-device key (hex) and the highest count known for it. */
    class Held(val publicKeyHex: String, val knownCount: Long?)

    /** A held key after a wake: its key id, the highest count now known, and whether a verified higher count retired it. */
    class HeldAfter(val keyId: String, val knownCount: Long?, val retired: Boolean)

    /** A request as the service sent it: its sequence number and the descriptor's bytes, not yet read or verified. */
    class FetchedRequest(val sequence: Long, val descriptor: ByteArray)

    /**
     * What one wake did. The caller keeps the cursors and the held keys' counts together, and the requests until they are
     * handled: the cursors have moved past them. [mayExtract] is true only once the notice cursor has reached the latest
     * notice sequence the device was told of (`SWR-MG-35`). [complete] is false when the run stopped short of that.
     */
    class CatchUp(
        val requestCursor: Long,
        val noticeCursor: Long,
        val held: List<HeldAfter>,
        val requests: List<FetchedRequest>,
        val mayExtract: Boolean,
        val complete: Boolean,
    )

    /** What became of a superseded notice. */
    enum class Superseded {
        /** The service keeps it (or already kept the same notice, sent again after a lost answer). */
        STORED,

        /** The service holds a higher count for the key: the person has moved since. */
        NOT_HIGHER,

        /** The service answered with a refusal: not verified, its store full, or unavailable. Nothing was kept. */
        REFUSED,

        /** No answer the service itself gave: the relay's own error, an answer that does not open, or none. */
        FAILED,

        /** Nothing was sent: no key configuration. */
        NOT_SENT,
    }

    /** The push service that issued a device's token (§6a call 1). */
    enum class PushPlatform(val wire: String) {
        APNS("apns"),
        FCM("fcm"),
    }

    /** What became of a subscription or an unsubscription. */
    enum class Subscription {
        /** The service answered that it was done: subscribed, or unsubscribed (the same whether or not it held the channel). */
        DONE,

        /** The service answered with a refusal: the channel malformed, or the service unavailable. Nothing changed. */
        REFUSED,

        /** No answer the service itself gave that it was done: the relay's own answer, one that does not open, or none. */
        FAILED,

        /** Nothing was sent: no key configuration. */
        NOT_SENT,
    }

    /**
     * Fetch what follows the cursors after [wake], page by page, until both cursors reach the larger of the wake's numbers
     * and the first answer's, so a service that answers less than the push said does not let the device extract early.
     * A page that moves neither cursor ends the run, and so does any call without an authenticated answer: what was
     * already processed is kept. With no key configuration, or with nothing new, nothing is sent. [held] is checked by the
     * core before anything is sent; a key that is not 32 bytes throws [IllegalArgumentException].
     */
    suspend fun onWake(wake: Wake, requestCursor: Long, noticeCursor: Long, held: List<Held>): CatchUp {
        require(requestCursor >= 0 && noticeCursor >= 0) { "a cursor is a whole number" }
        var known = held.map { it.publicKeyHex to it.knownCount }
        catchUp(noticeCursor, wake.noticeSequence, known, JsonArray(emptyList()))
        var (rc, nc) = requestCursor to noticeCursor
        var (requestTarget, noticeTarget) = wake.requestSequence to wake.noticeSequence
        val retired = mutableSetOf<String>()
        val requests = mutableListOf<FetchedRequest>()
        var first = true
        while (gatewayKeyConfigHex.isNotEmpty() && (rc < requestTarget || nc < noticeTarget)) {
            val page = fetchPage(rc, nc) ?: break
            if (first) {
                requestTarget = maxOf(requestTarget, page.requestSequence)
                noticeTarget = maxOf(noticeTarget, page.noticeSequence)
                first = false
            }
            val after = catchUp(nc, noticeTarget, known, page.notices)
            known = held.indices.map { i -> held[i].publicKeyHex to after.held[i].knownCount }
            after.held.filter { it.retired }.forEach { retired += it.keyId }
            var nextRc = rc
            for (e in page.requests) {
                val o = e as? JsonObject ?: continue
                val seq = whole(o["sequence"]) ?: continue
                if (seq <= rc || requests.any { it.sequence == seq }) continue
                nextRc = maxOf(nextRc, seq)
                val bytes = (o["descriptor"] as? JsonPrimitive)?.takeIf { it.isString }?.content?.let(::unhex)?.takeIf { it.isNotEmpty() }
                if (bytes != null) requests += FetchedRequest(seq, bytes)
            }
            val moved = nextRc > rc || after.cursor > nc
            rc = nextRc
            nc = after.cursor
            if (!moved) break
        }
        val last = catchUp(nc, noticeTarget, known, JsonArray(emptyList()))
        return CatchUp(
            requestCursor = rc,
            noticeCursor = nc,
            held = last.held.map { HeldAfter(it.keyId, it.knownCount, it.keyId in retired) },
            requests = requests.sortedBy { it.sequence },
            mayExtract = last.mayExtract,
            complete = rc >= requestTarget && nc >= noticeTarget,
        )
    }

    /**
     * Send the person's superseded notice for [count] (§6a call 4). The core makes the public key and signs the notice from
     * [seed], the person's current-device key, which reaches it as bytes beside the request and never as text (`SWR-MG-32`);
     * the array stays the caller's to clear. The count is the move's, from the core's `supersededNextCount`.
     */
    suspend fun supersede(seed: ByteArray, count: Long): Superseded {
        require(count >= 0) { "a count is a whole number" }
        if (gatewayKeyConfigHex.isEmpty()) return Superseded.NOT_SENT
        val key = NppsCore.migrationSecret(buildJsonObject { put("op", "currentDeviceKey"); put("seed", NppsCore.secretRef(0)) }, listOf(seed)).answer
        val signed = NppsCore.migrationSecret(
            buildJsonObject { put("op", "supersededNoticeSign"); put("seed", NppsCore.secretRef(0)); put("count", count) },
            listOf(seed),
        ).answer
        val body = buildJsonObject {
            put("publicKey", key.getValue("publicKey"))
            put("keyId", signed.getValue("keyId"))
            put("count", count)
            put("signature", signed.getValue("signature"))
        }
        val opened = call(supersedeRelayUrl, PortalConfig.SUPERSEDE_PATH, body) ?: return Superseded.FAILED
        val b = opened.body ?: return Superseded.FAILED
        return when {
            opened.status == 200 && b["result"] == JsonPrimitive("stored") -> Superseded.STORED
            opened.status == 200 && b["result"] == JsonPrimitive("not_higher") -> Superseded.NOT_HIGHER
            opened.status != 200 && (b["refusal"] as? JsonPrimitive)?.isString == true -> Superseded.REFUSED
            else -> Superseded.FAILED
        }
    }

    /**
     * Subscribe this device's push channel, the [platform] and the [token] its push service issued (§6a call 1), on the
     * relay's `subscribe` route, which the relay may limit per address (ruled 2026-12-11). Whether and when to subscribe
     * (while the device is current for at least one of its users, once) is the caller's. The answer's sequence numbers move
     * nothing here: where a device starts is its own choice by age (§6a call 3b), and starting at the latest notice could
     * skip one it needs (`SWR-MG-35`).
     */
    suspend fun subscribe(platform: PushPlatform, token: String): Subscription =
        channelCall(PortalConfig.SUBSCRIBE_PATH, platform, token, done = "subscribed")

    /** Unsubscribe the same channel (§6a call 2), on the same route: a device current for no one unsubscribes. */
    suspend fun unsubscribe(platform: PushPlatform, token: String): Subscription =
        channelCall(PortalConfig.UNSUBSCRIBE_PATH, platform, token, done = "unsubscribed")

    private suspend fun channelCall(path: String, platform: PushPlatform, token: String, done: String): Subscription {
        if (gatewayKeyConfigHex.isEmpty()) return Subscription.NOT_SENT
        val body = buildJsonObject { put("platform", platform.wire); put("token", token) }
        val opened = call(subscribeRelayUrl, path, body) ?: return Subscription.FAILED
        val b = opened.body ?: return Subscription.FAILED
        return when {
            opened.status == 200 && b["result"] == JsonPrimitive(done) -> Subscription.DONE
            opened.status != 200 && (b["refusal"] as? JsonPrimitive)?.isString == true -> Subscription.REFUSED
            else -> Subscription.FAILED
        }
    }

    private class Opened(val status: Int, val body: JsonObject?)

    private class Page(val requestSequence: Long, val noticeSequence: Long, val requests: JsonArray, val notices: JsonArray)

    private class Applied(val cursor: Long, val mayExtract: Boolean, val held: List<HeldAfter>)

    private suspend fun fetchPage(requestCursor: Long, noticeCursor: Long): Page? {
        val o = call(relayUrl, PortalConfig.FETCH_PATH, buildJsonObject { put(REQUEST_CURSOR, requestCursor); put(NOTICE_CURSOR, noticeCursor) }) ?: return null
        val b = o.body?.takeIf { o.status == 200 } ?: return null
        return Page(
            whole(b[REQUEST_SEQUENCE]) ?: return null,
            whole(b[NOTICE_SEQUENCE]) ?: return null,
            b["requests"] as? JsonArray ?: return null,
            b["notices"] as? JsonArray ?: return null,
        )
    }

    /** One page through the core's `supersededCatchUp` (`SWR-MG-35`): the page is passed as the service sent it. */
    private fun catchUp(cursor: Long, latest: Long, known: List<Pair<String, Long?>>, notices: JsonArray): Applied {
        val r = NppsCore.migration(
            buildJsonObject {
                put("op", "supersededCatchUp")
                put("cursor", cursor)
                put("latest", latest)
                put("held", JsonArray(known.map { (key, count) -> buildJsonObject { put("publicKey", key); put("knownCount", count) } }))
                put("notices", notices)
            },
        )
        val held = (r.getValue("held") as JsonArray).map {
            val h = it as JsonObject
            HeldAfter(h.getValue("keyId").jsonPrimitive.content, h["knownCount"]?.jsonPrimitive?.longOrNull, h["retired"]?.jsonPrimitive?.booleanOrNull == true)
        }
        return Applied(r.getValue("cursor").jsonPrimitive.longOrNull ?: cursor, r["mayExtract"]?.jsonPrimitive?.booleanOrNull == true, held)
    }

    /**
     * One sealed call, posted to the relay route [url]. `null` when there is no answer the service itself gave: the seal could not be made,
     * the relay failed or answered something that is not `message/ohttp-res`, or the answer does not open. The response
     * secret stays in the core until the answer is opened, and is released here on every path.
     */
    private suspend fun call(url: String, path: String, body: JsonObject): Opened? {
        val entropy = randomBytes(32)
        val sealed = try {
            NppsCore.migrationSecret(
                buildJsonObject {
                    put("op", "ohttpSeal")
                    put("keep", true)
                    put("keyConfig", gatewayKeyConfigHex)
                    put("method", "POST")
                    put("scheme", "https")
                    put("authority", PortalConfig.PORTAL_AUTHORITY)
                    put("path", path)
                    put("headers", JsonArray(listOf(JsonArray(listOf(JsonPrimitive("content-type"), JsonPrimitive(JSON_TYPE))))))
                    put("body", body.toString().encodeToByteArray().toHex())
                    put("entropy", NppsCore.secretRef(0))
                },
                listOf(entropy),
            ).answer
        } catch (e: IllegalArgumentException) {
            return null
        } finally {
            entropy.fill(0)
        }
        val secret = sealed["secret"] as? JsonObject ?: return null
        try {
            val request = sealed["request"]?.jsonPrimitive?.contentOrNull?.let(::unhex) ?: return null
            val answer = transport.post(HttpRequest(url, mapOf("Content-Type" to FleetOhttp.REQUEST_MEDIA_TYPE), request))
            if (answer == null || answer.status !in 200..299 || answer.header("Content-Type") != FleetOhttp.RESPONSE_MEDIA_TYPE) return null
            val opened = try {
                NppsCore.migration(
                    buildJsonObject {
                        put("op", "ohttpOpen")
                        put("enc", sealed.getValue("enc"))
                        put("secret", secret)
                        put("response", answer.body.toHex())
                    },
                )
            } catch (e: IllegalArgumentException) {
                return null
            }
            val status = opened["status"]?.jsonPrimitive?.intOrNull ?: return null
            val text = opened["body"]?.jsonPrimitive?.contentOrNull?.let(::unhex)?.decodeToString() ?: return null
            return Opened(status, runCatching { Json.parseToJsonElement(text) }.getOrNull() as? JsonObject)
        } finally {
            // Used up by the open; with no answer to open, the core wipes it now. After an open this does nothing.
            runCatching { NppsCore.migration(buildJsonObject { put("op", "keyRelease"); put("key", secret) }) }
        }
    }

    companion object {
        const val REQUEST_SEQUENCE = "requestSequence"
        const val NOTICE_SEQUENCE = "noticeSequence"
        const val REQUEST_CURSOR = "requestCursor"
        const val NOTICE_CURSOR = "noticeCursor"
        private const val JSON_TYPE = "application/json"
    }
}

/** A whole number of zero or more, written as a JSON number; `null` for anything else. */
private fun whole(e: JsonElement?): Long? = (e as? JsonPrimitive)?.takeIf { !it.isString }?.longOrNull?.takeIf { it >= 0 }

/** Lowercase or uppercase hex, decoded; `null` for anything else. */
private fun unhex(s: String): ByteArray? {
    if (s.length % 2 != 0) return null
    val out = ByteArray(s.length / 2)
    for (i in out.indices) {
        val hi = s[2 * i].digitToIntOrNull(16) ?: return null
        val lo = s[2 * i + 1].digitToIntOrNull(16) ?: return null
        out[i] = (hi * 16 + lo).toByte()
    }
    return out
}
