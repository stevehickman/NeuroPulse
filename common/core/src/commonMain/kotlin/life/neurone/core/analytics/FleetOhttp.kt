package life.neurone.core.analytics

import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.JsonPrimitive
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.int
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.data.hexToBytes
import life.neurone.core.npps.NppsCore
import life.neurone.core.platform.secureRandomBytes
import life.neurone.core.platform.toHex
import life.neurone.core.prediction.PredictionList

/**
 * The fleet upload as Oblivious HTTP (RFC 9458; `OI-FLEET-01` (1), `REQ-SHDR-07`), so that the server that reads a helmet's
 * SHDR record never sees the connection's network address. The sealing is the Rust core's (`ohttp.rs`, `CLAUDE.md` §22); this
 * only moves bytes and supplies entropy. A platform's uploader sends [Sealed.request] as `message/ohttp-req` to the **relay**
 * (not the gateway) and hands the answer to [open].
 *
 * What this protects, and what it does not: the address is hidden from the gateway only while the relay and the gateway are
 * run by different parties and the relay keeps no log (`NP-INFRA-001` §3.3b). Nothing here can check that.
 */
object FleetOhttp {
    const val REQUEST_MEDIA_TYPE = "message/ohttp-req"
    const val RESPONSE_MEDIA_TYPE = "message/ohttp-res"
    private const val LIST_MEDIA_TYPE = "application/octet-stream"

    /**
     * A sealed request. [enc] and the response secret are needed once, for the answer. **The secret is not here**: the
     * shared core made it and keeps it, and this holds its handle (`SWR-MG-32` (g)). Opening the answer uses the secret
     * up, right or wrong; a caller that never gets an answer calls [close], which has the core wipe it. [close] after
     * the answer was opened does nothing.
     */
    class Sealed internal constructor(val request: ByteArray, internal val enc: String, internal val secret: JsonObject) {
        fun close() {
            runCatching { NppsCore.migration(buildJsonObject { put("op", "keyRelease"); put("key", secret) }) }
        }

        override fun toString(): String = "Sealed(${request.size} bytes, <the secret is in the core>)"
    }

    /** What the gateway said the fleet service answered. [contentType] is null when the answer names none. */
    class Answer(val status: Int, val body: ByteArray, val contentType: String? = null) {
        val accepted: Boolean get() = status in 200..299

        /** The fleet service will never take this record: its token's registration is not live (`REQ-SHDR-16`). */
        val notLive: Boolean get() = status == NOT_LIVE_STATUS

        /**
         * The helmet's predicted faults as the fleet sent them (`NP-PREDICTIONS-V1`; `SWR-PF-01`), or null: only a `200` carries a
         * list, and one that cannot be read whole is no list. An empty list is a list.
         */
        val predictions: ByteArray?
            get() = body.takeIf { status == 200 && contentType == LIST_MEDIA_TYPE && PredictionList.isWhole(it) }
    }

    /** What an upload came to: what the phone does with its record, and the list the answer carried, if any. */
    class Settled(val outcome: Outcome, val predictions: ByteArray? = null)

    /** What the phone does with the staged record after an upload (`REQ-SHDR-16` (e)). */
    enum class Outcome {
        /** The fleet service took it: delete it. */
        ACCEPTED,

        /** The fleet service answered that the token's registration is not live: delete it, it will never be taken. */
        DROP,

        /** Anything else, a refusal, an error or no answer: keep it and send it again at the next connection. */
        KEEP,
    }

    /**
     * The fleet ingest's answer for a token not on the warranty registry's live-token list (`NP-INFRA-001` §3.3e (2)):
     * the registration was ended or transferred, so the record is dropped, not resent. Distinct from 400, which keeps it.
     */
    const val NOT_LIVE_STATUS = 410

    /**
     * Seal `POST <path>` to [authority] (the fleet service, as the gateway knows it) with the device token header and
     * [payload]. [keyConfigHex] is the gateway's key configuration; one that is not this build's suite is refused.
     */
    fun seal(
        keyConfigHex: String,
        authority: String,
        path: String,
        tokenHeader: String,
        token: String,
        payload: ByteArray,
        entropy: ByteArray = secureRandomBytes(32),
    ): Sealed {
        // The entropy makes the ephemeral key the response secret comes from, so it goes beside the request as bytes; the
        // secret stays in the core (`keep`), and the answer names it.
        val r = NppsCore.migrationSecret(
            buildJsonObject {
                put("op", "ohttpSeal")
                put("keep", true)
                put("keyConfig", keyConfigHex)
                put("method", "POST")
                put("scheme", "https")
                put("authority", authority)
                put("path", path)
                put(
                    "headers",
                    JsonArray(
                        listOf(
                            JsonArray(listOf(JsonPrimitive(tokenHeader), JsonPrimitive(token))),
                            JsonArray(listOf(JsonPrimitive("content-type"), JsonPrimitive("application/octet-stream"))),
                        ),
                    ),
                )
                put("body", payload.toHex())
                put("entropy", NppsCore.secretRef(0))
            },
            listOf(entropy),
        ).answer
        return Sealed(
            r["request"]!!.jsonPrimitive.content.hexToBytes(),
            r["enc"]!!.jsonPrimitive.content,
            r["secret"] as JsonObject,
        )
    }

    /**
     * The gateway's answer to [sealed]; throws [IllegalArgumentException] when it does not authenticate. Either way the
     * response secret is used up: a sealed request has one answer, and a second call for the same one is refused.
     */
    fun open(sealed: Sealed, response: ByteArray): Answer {
        val r = NppsCore.migration(
            buildJsonObject {
                put("op", "ohttpOpen")
                put("enc", sealed.enc)
                put("secret", sealed.secret)
                put("response", response.toHex())
            },
        )
        val type = r["headers"]!!.jsonArray.map { it.jsonArray }.firstOrNull { it[0].jsonPrimitive.content.equals("content-type", ignoreCase = true) }
        return Answer(r["status"]!!.jsonPrimitive.int, r["body"]!!.jsonPrimitive.content.hexToBytes(), type?.get(1)?.jsonPrimitive?.content)
    }

    /**
     * Whether the fleet service took the record, given what came back from the relay: [relayOk] its HTTP success,
     * [contentType] and [body] its answer. The relay's own status says only that it passed the message on, so an answer that
     * is not `message/ohttp-res`, or does not authenticate, is not an acceptance, and neither is the fleet service's refusal.
     */
    fun accepted(sealed: Sealed, relayOk: Boolean, contentType: String?, body: ByteArray?): Boolean =
        outcome(sealed, relayOk, contentType, body) == Outcome.ACCEPTED

    /**
     * What to do with the staged record, given what came back from the relay. Only an authenticated answer from the fleet
     * service itself can say [Outcome.ACCEPTED] or [Outcome.DROP]: the relay cannot forge either, so a relay that answers
     * 410 itself, or a sealed answer that does not open, keeps the record.
     */
    fun outcome(sealed: Sealed, relayOk: Boolean, contentType: String?, body: ByteArray?): Outcome =
        settle(sealed, relayOk, contentType, body).outcome

    /**
     * [outcome], with the predicted faults the same answer carried (`SWR-PF-01` (a)). They are read from the opened answer and nowhere
     * else, so a list the relay or the network wrote is never one.
     */
    fun settle(sealed: Sealed, relayOk: Boolean, contentType: String?, body: ByteArray?): Settled {
        if (!relayOk || contentType != RESPONSE_MEDIA_TYPE || body == null) {
            // No answer to open, so nothing will use the secret up: have the core wipe it.
            sealed.close()
            return Settled(Outcome.KEEP)
        }
        return try {
            val answer = open(sealed, body)
            when {
                answer.accepted -> Settled(Outcome.ACCEPTED, answer.predictions)
                answer.notLive -> Settled(Outcome.DROP)
                else -> Settled(Outcome.KEEP)
            }
        } catch (e: IllegalArgumentException) {
            Settled(Outcome.KEEP)
        }
    }
}
