package life.neurone.core.analytics

import kotlinx.coroutines.runBlocking
import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.data.hexToBytes
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpResponse
import life.neurone.core.net.HttpTransport
import life.neurone.core.npps.NppsCore
import life.neurone.core.platform.toHex
import kotlin.coroutines.EmptyCoroutineContext
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertTrue

/**
 * Which gateway key the fleet upload is sealed to: the signed key list fetched through the relay, kept, and fallen back from
 * (`NP-INFRA-001` §3.3c, `REQ-SHDR-20`). The list is verified by the shared core; here it is signed by the core's own Ed25519,
 * standing in for the offline signing key.
 */
class FleetKeyListTests {
    private val signingSeed = ByteArray(32) { 21 }
    private val publicKey = NppsCore.migrationSecret(
        buildJsonObject { put("op", "ed25519PublicKey"); put("seed", NppsCore.secretRef(0)) },
        listOf(signingSeed.copyOf()),
    ).answer["publicKey"]!!.jsonPrimitive.content

    private val built = TestOhttpGateway(ByteArray(32) { 5 }).keyConfig
    private val rotated = TestOhttpGateway(ByteArray(32) { 6 })

    private fun be64(v: Long) = ByteArray(8) { i -> (v ushr (56 - 8 * i)).toByte() }

    /** A key list as `neurone-fleet-keylist sign` makes it: the context, the two times, the configurations, the signature. */
    private fun list(issued: Long, notAfter: Long, vararg configs: String, seed: ByteArray = signingSeed): ByteArray {
        var body = "np-ohttp-keys-v1\n".encodeToByteArray() + be64(issued) + be64(notAfter)
        for (c in configs) {
            val b = c.hexToBytes()
            body += byteArrayOf((b.size ushr 8).toByte(), b.size.toByte()) + b
        }
        val signature = NppsCore.migrationSecret(
            buildJsonObject { put("op", "ed25519Sign"); put("seed", NppsCore.secretRef(0)); put("message", body.toHex()) },
            listOf(seed.copyOf()),
        ).answer["signature"]!!.jsonPrimitive.content.hexToBytes()
        return body + signature
    }

    /** The relay as the key list sees it: answers `GET /keys` with [served], and counts what it was asked. */
    private class Relay(var served: ByteArray?, var status: Int = 200) : HttpTransport {
        val asked = mutableListOf<HttpRequest>()
        override suspend fun post(request: HttpRequest): HttpResponse? {
            asked += request
            val body = served ?: return null
            return HttpResponse(status, mapOf("Content-Type" to "application/octet-stream"), body)
        }
    }

    private val never = object : HttpTransport {
        override suspend fun post(request: HttpRequest): HttpResponse? = error("a request was made")
    }

    private var clock = 1_800_000_000L

    private fun keys(transport: HttpTransport, store: KeyValueStore? = InMemoryKeyValueStore(), key: String = publicKey) =
        FleetKeyList(transport, store, publicKeyHex = key, now = { clock })

    // @verifies REQ-SHDR-20#c
    @Test fun withNoKeyListKeyNothingIsFetchedAndTheBuildsKeyIsUsed() = runBlocking {
        assertEquals(built, keys(never, key = "").keyConfig(built))
    }

    // @verifies REQ-SHDR-20#d
    @Test fun aGoodListIsFetchedFromTheRelayAndItsNewestUsableKeyIsUsed() = runBlocking {
        val relay = Relay(list(clock - 60, clock + 86_400, rotated.keyConfig, built))
        assertEquals(rotated.keyConfig, keys(relay).keyConfig(built))
        val asked = relay.asked.single()
        assertEquals(FleetConfig.KEYS_URL, asked.url, "the relay, never the gateway")
        assertEquals("GET", asked.method)
        assertEquals(0, asked.body.size)
        assertTrue(asked.url.startsWith("https://${FleetConfig.RELAY_HOST}/"))
    }

    // @verifies REQ-SHDR-20#b
    @Test fun aListThatDoesNotVerifyHasExpiredOrIsOlderThanTheOneHeldIsRefused() = runBlocking {
        // Signed by another key: the relay's own key is never taken.
        val forged = Relay(list(clock - 60, clock + 86_400, rotated.keyConfig, seed = ByteArray(32) { 22 }))
        assertEquals(built, keys(forged).keyConfig(built))
        // Expired.
        assertEquals(built, keys(Relay(list(clock - 7_200, clock - 1, rotated.keyConfig))).keyConfig(built))
        // A replay: an older list, served once the day's refresh is due, does not displace the newer one held.
        val third = TestOhttpGateway(ByteArray(32) { 7 }).keyConfig
        val relay = Relay(list(clock - 60, clock + 7 * 86_400, rotated.keyConfig))
        val k = keys(relay)
        assertEquals(rotated.keyConfig, k.keyConfig(built))
        clock += FleetKeyList.REFRESH_INTERVAL_SECONDS
        relay.served = list(clock - 3 * 86_400, clock + 86_400, third)
        assertEquals(rotated.keyConfig, k.keyConfig(built))
        assertEquals(2, relay.asked.size)
    }

    // @verifies REQ-SHDR-20#d
    @Test fun aListIsKeptAndReadBackByTheNextRunWhichFetchesAgainOnlyWhenTheRefreshIsDue() = runBlocking {
        val store = InMemoryKeyValueStore()
        assertEquals(rotated.keyConfig, keys(Relay(list(clock - 60, clock + 7 * 86_400, rotated.keyConfig)), store).keyConfig(built))
        // The next run, inside the refresh interval: the kept list, verified again, and no request.
        clock += 3_600
        assertEquals(rotated.keyConfig, keys(never, store).keyConfig(built))
        // A kept value someone altered is not taken.
        val kept = store.getString(FleetKeyList.STORE_KEY)!!
        val altered = InMemoryKeyValueStore().also { it.putString(FleetKeyList.STORE_KEY, kept.dropLast(2) + if (kept.endsWith("00")) "01" else "00") }
        assertEquals(built, keys(Relay(null), altered).keyConfig(built))
        // Once the refresh is due, the next upload fetches.
        clock += FleetKeyList.REFRESH_INTERVAL_SECONDS
        val relay = Relay(list(clock - 60, clock + 7 * 86_400, rotated.keyConfig))
        keys(relay, store).keyConfig(built)
        assertEquals(1, relay.asked.size)
    }

    // @verifies REQ-SHDR-20#c
    @Test fun aWithheldListLeavesTheHeldOneInUseUntilItsNotAfterThenTheBuildsKey() = runBlocking {
        val relay = Relay(list(clock - 60, clock + 2 * 86_400, rotated.keyConfig))
        val k = keys(relay)
        assertEquals(rotated.keyConfig, k.keyConfig(built))
        relay.status = 404
        clock += FleetKeyList.REFRESH_INTERVAL_SECONDS
        assertEquals(rotated.keyConfig, k.keyConfig(built), "withheld: the list held is still good")
        relay.served = null
        clock += FleetKeyList.REFRESH_INTERVAL_SECONDS + 1
        assertEquals(built, k.keyConfig(built), "past its notAfter: the build's key")
    }

    // @verifies REQ-SHDR-20#d
    @Test fun aStoreThatCannotBeReadOrWrittenCostsOnlyTheCache() = runBlocking {
        val locked = object : KeyValueStore by InMemoryKeyValueStore() {
            override fun getString(key: String): String? = null
            override fun putString(key: String, value: String) = throw IllegalStateException("locked")
        }
        assertEquals(rotated.keyConfig, keys(Relay(list(clock - 60, clock + 86_400, rotated.keyConfig)), locked).keyConfig(built))
    }

    // @verifies REQ-SHDR-20#c
    @Test fun theUploaderSealsToTheListsKeyAndTheRotatedGatewayOpensIt() = runBlocking {
        val signed = list(clock - 60, clock + 86_400, rotated.keyConfig, built)
        var opened: String? = null
        val relayAndGateway = object : HttpTransport {
            override suspend fun post(request: HttpRequest): HttpResponse? {
                if (request.method == "GET") return HttpResponse(200, emptyMap(), signed)
                // Only the rotated gateway's key opens it: sealed to the build's key, this throws and the upload fails.
                val g = rotated.open(request.body)
                opened = (((g["headers"] as JsonArray)[0]) as JsonArray)[1].jsonPrimitive.content
                return HttpResponse(200, mapOf("Content-Type" to FleetOhttp.RESPONSE_MEDIA_TYPE), rotated.reply(g, 204))
            }
        }
        val gate = WarrantyAnalyticsGate(WarrantyOwnerStore(InMemoryKeyValueStore())).also { it.grant(HUB_ID) }
        val tokens = SealedDeviceTokenStore(InMemoryKeyValueStore())
        val up = FleetUploader(
            tokens, gate, relayAndGateway, gatewayKeyConfigHex = built, storeContext = EmptyCoroutineContext, keyList = keys(relayAndGateway),
        )
        up.setHubIdentifier(HUB_ID)
        assertTrue(up.upload("record".encodeToByteArray()))
        assertEquals(up.deviceToken, opened)
    }

    private companion object {
        const val HUB_ID = "AA:BB:CC:00:00:09"
    }
}
