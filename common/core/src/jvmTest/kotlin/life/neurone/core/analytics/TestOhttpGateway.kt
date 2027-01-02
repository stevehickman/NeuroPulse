package life.neurone.core.analytics

import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.JsonPrimitive
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.data.hexToBytes
import life.neurone.core.npps.NppsCore
import life.neurone.core.platform.toHex

/**
 * The fleet gateway, played by the same core, for the tests of the fleet upload. It asks the way a host does (`SWR-MG-32`): its
 * private key goes beside each request as bytes and its response secret is a key the core keeps, so no test sends a key as hex
 * (the core refuses one, `SWR-MG-32` (h)).
 */
internal class TestOhttpGateway(seed: ByteArray = ByteArray(32) { 5 }) {
    val keyConfig: String
    private val privateKey: ByteArray

    init {
        val r = NppsCore.migrationSecret(
            buildJsonObject { put("op", "ohttpGenerateKey"); put("seed", NppsCore.secretRef(0)); put("keyId", 1) },
            listOf(seed),
        )
        keyConfig = r.answer["keyConfig"]!!.jsonPrimitive.content
        privateKey = r.secrets[0]
    }

    /** Opens [request] as the gateway: the answer names the inner message, and its `secret` is a kept key [reply] uses once. */
    fun open(request: ByteArray): JsonObject = NppsCore.migrationSecret(
        buildJsonObject {
            put("op", "ohttpGatewayOpen"); put("keyConfig", keyConfig); put("privateKey", NppsCore.secretRef(0))
            put("request", request.toHex()); put("keep", true)
        },
        listOf(privateKey.copyOf()),
    ).answer

    /** The gateway's answer to what [opened] opened, sealed with [status], and with [list] as its typed body when there is one. */
    fun reply(opened: JsonObject, status: Int, list: ByteArray? = null, type: String = "application/octet-stream"): ByteArray = NppsCore.migration(
        buildJsonObject {
            put("op", "ohttpGatewaySeal"); put("enc", opened["enc"]!!); put("secret", opened["secret"]!!)
            put("status", status); put("headers", JsonArray(if (list == null) emptyList() else listOf(JsonArray(listOf(JsonPrimitive("content-type"), JsonPrimitive(type))))))
            put("body", (list ?: ByteArray(0)).toHex()); put("entropy", ByteArray(16) { 1 }.toHex())
        },
    )["response"]!!.jsonPrimitive.content.hexToBytes()
}
