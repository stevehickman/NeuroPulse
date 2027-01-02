package life.neurone.core.analytics

import kotlinx.coroutines.runBlocking
import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.data.hexToBytes
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpResponse
import life.neurone.core.net.HttpTransport
import life.neurone.core.npps.NppsCore
import life.neurone.core.platform.toHex
import kotlin.coroutines.EmptyCoroutineContext
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotEquals
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/** The one helmet most tests connect. */
private const val HUB = "AA:BB:CC:00:00:01"

/**
 * The SHDR fleet uploader, once for every host (`REQ-SHDR-01`, `-02`, `-05`, `-07`): the token logic and the composition rules on
 * plain JVM through the [DeviceTokenStore] and [HttpTransport] seams, and the sealed upload end to end against a gateway played by
 * the shared core. Moved here from the Android module, whose unit tests cannot load the core's native library.
 */
class FleetUploaderTests {

    private class FakeTokenStore : DeviceTokenStore {
        val byHub = mutableMapOf<String, String>()
        val fromHub = mutableSetOf<String>()
        override fun load(hub: String): String? = byHub[hub]
        override fun save(hub: String, token: String) { byHub[hub] = token; fromHub -= hub }
        override fun loadHubToken(hub: String): String? = byHub[hub]?.takeIf { hub in fromHub }
        override fun saveHubToken(hub: String, token: String) { byHub[hub] = token; fromHub += hub }
        override fun forget(hub: String) { byHub.remove(hub); fromHub -= hub }
        val value: String? get() = byHub[HUB]
    }

    /** Staging in memory, keyed as a host keys it. */
    private class MemoryStaging : ShdrStaging {
        val files = mutableMapOf<String, ByteArray>()
        override fun read(helmetKey: String): ByteArray? = files[helmetKey]
        override fun stage(helmetKey: String, record: ByteArray) { require(helmetKey.matches(ShdrStaging.HELMET_KEY)); files[helmetKey] = record }
        override fun clear(helmetKey: String) { files.remove(helmetKey) }
    }

    /** A transport that must not be reached. */
    private val never = object : HttpTransport {
        override suspend fun post(request: HttpRequest): HttpResponse? = error("a request was made")
    }

    private fun uploader(store: DeviceTokenStore, hub: String? = HUB, consented: Boolean = false, transport: HttpTransport = never, key: String = "") =
        FleetUploader(store, WarrantyAnalyticsGate(WarrantyOwnerStore(InMemoryKeyValueStore())).also { if (consented) it.grant(HUB) }, transport, gatewayKeyConfigHex = key, storeContext = EmptyCoroutineContext)
            .also { it.setHubIdentifier(hub) }

    // @verifies REQ-SHDR-02
    @Test fun fallbackTokenIs64Hex() {
        val store = FakeTokenStore()
        val up = uploader(store)
        val token = up.deviceToken!!
        assertEquals(64, token.length)
        assertTrue(token.all { it in "0123456789abcdef" })
        assertEquals(token, store.value, "persisted on first read")
        assertEquals(token, up.deviceToken, "stable across reads")
    }

    // @verifies REQ-SHDR-05#a
    @Test fun tokenIsPerHelmetNotPerPhone() {
        val up = uploader(FakeTokenStore(), hub = "AA:BB:CC:00:00:01")
        val a = up.deviceToken
        up.setHubIdentifier(null)
        up.setHubIdentifier("AA:BB:CC:00:00:02")
        val b = up.deviceToken
        up.setHubIdentifier(null)
        up.setHubIdentifier("AA:BB:CC:00:00:01")
        assertNotNull(a)
        assertNotEquals(a, b)
        assertEquals(a, up.deviceToken)
    }

    // @verifies REQ-SHDR-05#b
    @Test fun noHelmetMeansNoTokenAndNoUpload() = runBlocking {
        val up = uploader(FakeTokenStore(), hub = null, consented = true, key = "00")
        assertNull(up.deviceToken)
        up.upgradeDeviceToken(ByteArray(32) { 1 })
        assertFalse(up.upload(byteArrayOf(1, 2, 3)))
    }

    // @verifies REQ-SHDR-05#c
    @Test fun hubTokenBelongsToItsHelmetOnly() {
        val up = uploader(FakeTokenStore(), hub = "AA:BB:CC:00:00:01", consented = true)
        up.upgradeDeviceToken(ByteArray(32) { 0x42 })
        val a = up.deviceToken
        up.setHubIdentifier(null)
        up.setHubIdentifier("AA:BB:CC:00:00:02")
        assertNotEquals(a, up.deviceToken)
    }

    // @verifies REQ-SHDR-05#a
    @Test fun sealedStoreKeepsATokenPerHelmetAndDropsAPerPhoneValue() {
        val kv = InMemoryKeyValueStore()
        val store = SealedDeviceTokenStore(kv)
        kv.putString(FleetUploader.TOKEN_PREF, "a-token-written-before-tokens-were-per-helmet")
        assertNull(store.load("hub-1"))
        store.save("hub-1", "t1")
        store.save("hub-2", "t2")
        assertEquals("t1", store.load("hub-1"))
        assertEquals("t2", store.load("hub-2"))
    }

    // @verifies REQ-SHDR-02
    @Test fun upgradeAdoptsHubToken() {
        val store = FakeTokenStore()
        val up = uploader(store, consented = true)
        val hub = ByteArray(32) { it.toByte() }
        up.upgradeDeviceToken(hub)
        assertEquals(hub.toHex(), store.value)
        assertEquals(hub.toHex(), up.deviceToken)
    }

    // @verifies REQ-SHDR-02
    @Test fun nullWarrantyTokenDoesNotDowngrade() {
        val store = FakeTokenStore()
        val up = uploader(store, consented = true)
        FleetUploadWiring.applyWarrantyToken(ByteArray(32) { 0x7F }, HUB, up)
        val after = store.value
        assertNotNull(after)
        FleetUploadWiring.applyWarrantyToken(null, HUB, up)
        assertEquals(after, store.value)
    }

    // @verifies REQ-SHDR-02
    @Test fun shortOrLongHubTokenRejected() {
        val store = FakeTokenStore()
        val up = uploader(store, consented = true)
        FleetUploadWiring.applyWarrantyToken(ByteArray(32) { 0x11 }, HUB, up)
        val before = store.value
        up.upgradeDeviceToken(ByteArray(31)); up.upgradeDeviceToken(ByteArray(33)); up.upgradeDeviceToken(ByteArray(0))
        assertEquals(before, store.value)
    }

    // @verifies REQ-SHDR-08#e
    @Test fun hubTokenIsNotStoredWithoutTheHelmetsConsent() {
        val store = FakeTokenStore()
        val up = uploader(store, consented = false)
        up.upgradeDeviceToken(ByteArray(32) { 0x42 })
        assertTrue(store.byHub.isEmpty(), "a phone with no consent for the helmet keeps no copy of its owner's token")
        FleetUploadWiring.applyWarrantyToken(ByteArray(32) { 0x43 }, HUB, up)
        assertTrue(store.byHub.isEmpty())
    }

    // @verifies REQ-SHDR-08#e
    @Test fun heldHubTokenIsStoredByTheFirstUploadAfterConsent() = runBlocking {
        val store = FakeTokenStore()
        val gate = WarrantyAnalyticsGate(WarrantyOwnerStore(InMemoryKeyValueStore()))
        // No gateway key: the upload stops after the gate and the held token, before any request.
        val up = FleetUploader(store, gate, never, gatewayKeyConfigHex = "", storeContext = EmptyCoroutineContext).also { it.setHubIdentifier(HUB) }
        val hubToken = ByteArray(32) { 0x42 }
        up.upgradeDeviceToken(hubToken)
        assertFalse(up.upload(byteArrayOf(1)))
        assertTrue(store.byHub.isEmpty(), "a closed gate stores nothing")
        assertTrue(gate.grant(HUB))
        assertFalse(up.upload(byteArrayOf(1)))
        assertEquals(hubToken.toHex(), store.value, "the hub's token, not an interim one, once the consent is open")
    }

    // @verifies REQ-SHDR-08#e
    @Test fun heldHubTokenIsDroppedByADisconnectAndNeverReachesAnotherHelmet() = runBlocking {
        val store = FakeTokenStore()
        val other = "AA:BB:CC:00:00:02"
        val gate = WarrantyAnalyticsGate(WarrantyOwnerStore(InMemoryKeyValueStore()))
        val up = FleetUploader(store, gate, never, gatewayKeyConfigHex = "", storeContext = EmptyCoroutineContext).also { it.setHubIdentifier(HUB) }
        val hubToken = ByteArray(32) { 0x42 }
        up.upgradeDeviceToken(hubToken)
        up.setHubIdentifier(null)
        up.setHubIdentifier(other)
        assertTrue(gate.grant(other))
        assertFalse(up.upload(byteArrayOf(1)))
        assertNotEquals(hubToken.toHex(), store.byHub[other], "one helmet's token is not stored for another")
        up.setHubIdentifier(null)
        up.setHubIdentifier(HUB)
        assertTrue(gate.grant(HUB))
        assertFalse(up.upload(byteArrayOf(1)))
        assertNotEquals(hubToken.toHex(), store.value, "a disconnect dropped the held token; the hub delivers it again on the next link")
    }

    // @verifies REQ-SHDR-01
    @Test fun uploadGatedByWarrantyConsent() = runBlocking {
        val records = WarrantyOwnerStore(InMemoryKeyValueStore(), staging = MemoryStaging())
        val gate = WarrantyAnalyticsGate(records).also { it.grant(HUB) }
        assertTrue(gate.stage(HUB, byteArrayOf(1, 2, 3)))
        gate.revoke(HUB)
        val up = FleetUploader(FakeTokenStore(), gate, never, gatewayKeyConfigHex = "00", storeContext = EmptyCoroutineContext).also { it.setHubIdentifier(HUB) }
        assertFalse(up.uploadStaged(), "a closed gate makes no attempt")
        assertFalse(uploader(FakeTokenStore(), consented = false, key = "00").upload(byteArrayOf(1)), "and the uploader re-checks it")
    }

    // @verifies REQ-SHDR-02
    @Test fun uploadNoOpWithoutStagingPayload() = runBlocking {
        val gate = WarrantyAnalyticsGate(WarrantyOwnerStore(InMemoryKeyValueStore(), staging = MemoryStaging())).also { it.grant(HUB) }
        val up = FleetUploader(FakeTokenStore(), gate, never, gatewayKeyConfigHex = "00", storeContext = EmptyCoroutineContext).also { it.setHubIdentifier(HUB) }
        assertFalse(up.uploadStaged(), "nothing staged, nothing sent")
    }

    // ── The sealed upload, end to end ────────────────────────────────────────────────────────────────────────────────

    private fun core(op: String, build: kotlinx.serialization.json.JsonObjectBuilder.() -> Unit) =
        NppsCore.migration(buildJsonObject { put("op", op); build() })

    private val ohttpGateway = TestOhttpGateway()
    private val keyConfig = ohttpGateway.keyConfig

    /** The relay and the gateway in one: opens the message, notes the token inside it, answers with [innerStatus] sealed. */
    private inner class Gateway(var innerStatus: Int = 204, var list: ByteArray? = null, var type: String = "application/octet-stream") : HttpTransport {
        val seen = mutableListOf<HttpRequest>()
        var innerToken: String? = null
        var innerBody: String? = null
        override suspend fun post(request: HttpRequest): HttpResponse? {
            seen += request
            val g = ohttpGateway.open(request.body)
            innerToken = (((g["headers"] as JsonArray)[0]) as JsonArray)[1].jsonPrimitive.content
            innerBody = g["body"]!!.jsonPrimitive.content
            val reply = ohttpGateway.reply(g, innerStatus, list, type)
            return HttpResponse(200, mapOf("Content-Type" to FleetOhttp.RESPONSE_MEDIA_TYPE), reply)
        }
    }

    // @verifies REQ-SHDR-07#b
    @Test fun theRelayIsSentASealedMessageAndTheTokenTravelsInsideItOnly() = runBlocking {
        val gw = Gateway()
        val up = uploader(FakeTokenStore(), consented = true, transport = gw, key = keyConfig)
        assertTrue(up.upload("record".encodeToByteArray()))
        val sent = gw.seen.single()
        assertEquals(FleetConfig.RELAY_URL, sent.url)
        assertEquals("message/ohttp-req", sent.headers["Content-Type"])
        assertTrue(sent.headers.keys.none { it.equals(FleetConfig.DEVICE_TOKEN_HEADER, ignoreCase = true) }, "no token header on the wire")
        assertEquals(up.deviceToken, gw.innerToken)
        assertEquals("record".encodeToByteArray().toHex(), gw.innerBody)
    }

    // @verifies REQ-SHDR-08#a
    @Test fun aHelmetWhoseOwnerHasNotConsentedIsNotUploadedThoughAnotherHelmetOnThisPhoneIs() = runBlocking {
        val records = WarrantyOwnerStore(InMemoryKeyValueStore())
        val gate = WarrantyAnalyticsGate(records).also { it.grant(HUB) }
        val gw = Gateway()
        val tokens = FakeTokenStore()
        val up = FleetUploader(tokens, gate, gw, gatewayKeyConfigHex = keyConfig, storeContext = EmptyCoroutineContext)
        // The clinic's helmet connects to a phone whose own helmet is consented: nothing is sent, and no token is made for it.
        val clinic = "AA:BB:CC:00:00:02"
        up.setHubIdentifier(clinic)
        assertFalse(up.upload("record".encodeToByteArray()))
        assertTrue(gw.seen.isEmpty(), "no request was made")
        assertNull(tokens.byHub[clinic])
        // With no helmet connected nothing is sent either.
        up.setHubIdentifier(null)
        assertFalse(up.upload("record".encodeToByteArray()))
        assertTrue(gw.seen.isEmpty())
        // Control: the consented helmet reconnects and its record is taken.
        up.setHubIdentifier(HUB)
        assertTrue(up.upload("record".encodeToByteArray()))
        assertEquals(1, gw.seen.size)
        // And once the clinic's owner consents for its helmet, that helmet uploads under its own token.
        gate.grant(clinic)
        up.setHubIdentifier(clinic)
        assertTrue(up.upload("record".encodeToByteArray()))
        assertNotEquals(tokens.byHub[HUB], tokens.byHub[clinic])
    }

    // @verifies REQ-SHDR-07#c
    @Test fun theFleetServicesOwnRefusalCountsAsNotUploaded() = runBlocking {
        val up = uploader(FakeTokenStore(), consented = true, transport = Gateway(innerStatus = 500), key = keyConfig)
        assertFalse(up.upload("r".encodeToByteArray()))
    }

    // @verifies REQ-SHDR-07#c
    @Test fun noAnswerFromTheRelayCountsAsNotUploaded() = runBlocking {
        val none = object : HttpTransport { override suspend fun post(request: HttpRequest): HttpResponse? = null }
        assertFalse(uploader(FakeTokenStore(), consented = true, transport = none, key = keyConfig).upload("r".encodeToByteArray()))
    }

    // @verifies REQ-SHDR-07#d
    @Test fun withNoGatewayKeyNothingIsSent() = runBlocking {
        assertFalse(uploader(FakeTokenStore(), consented = true, transport = never, key = "").upload("r".encodeToByteArray()))
    }

    // @verifies REQ-SHDR-07#d
    @Test fun aGatewayKeyThatIsNotAKeyConfigurationSendsNothing() = runBlocking {
        assertFalse(uploader(FakeTokenStore(), consented = true, transport = never, key = "zz").upload("r".encodeToByteArray()))
    }

    // ── The predicted faults in the answer (`OI-PRIV-126`) ─────────────────────────────────────────────────────────────

    /** An empty list, and one prediction: the helmet's supercapacitor. */
    private val noFaults = "4e5050460100".hexToBytes()
    private val oneFault = noFaults.copyOf(5) + byteArrayOf(1, 1, 8) + "SUPERCAP".encodeToByteArray() + byteArrayOf(3) + "low".encodeToByteArray() + byteArrayOf(1) + "m".encodeToByteArray()

    /** What the uploader hands on after one staged upload answered by [gateway]. */
    private fun returned(gateway: HttpTransport, during: (WarrantyAnalyticsGate) -> Unit = {}): List<Pair<String, String>> = runBlocking {
        val r = rig()
        r.gate.grant(HUB)
        r.gate.stage(HUB, "record".encodeToByteArray())
        val handed = mutableListOf<Pair<String, String>>()
        val transport = object : HttpTransport {
            override suspend fun post(request: HttpRequest): HttpResponse? = gateway.post(request).also { during(r.gate) }
        }
        FleetUploader(
            r.tokens, r.gate, transport, gatewayKeyConfigHex = keyConfig, storeContext = EmptyCoroutineContext,
            onPredictions = { hub, list -> handed += hub to list.toHex() },
        ).also { it.setHubIdentifier(HUB) }.uploadStaged()
        handed
    }

    // @verifies SWR-PF-01#a,c REQ-SHDR-27#e
    @Test fun aListIsTakenOnlyFromA200ToTheAppsOwnUpload() {
        assertEquals(listOf(HUB to oneFault.toHex()), returned(Gateway(200, oneFault)))
        assertEquals(listOf(HUB to noFaults.toHex()), returned(Gateway(200, noFaults)), "an empty list is a list")
        assertEquals(emptyList(), returned(Gateway(200)), "a 200 with no list")
        for (status in listOf(204, 400, 410, 503)) assertEquals(emptyList(), returned(Gateway(status, oneFault)), "status $status")
        assertEquals(emptyList(), returned(Gateway(200, oneFault, type = "text/html")))
        // The relay's own answer, and one it changed.
        val relay = object : HttpTransport {
            override suspend fun post(request: HttpRequest) = HttpResponse(200, mapOf("Content-Type" to "application/octet-stream"), oneFault)
        }
        assertEquals(emptyList(), returned(relay))
        val tampering = object : HttpTransport {
            override suspend fun post(request: HttpRequest) = Gateway(200, oneFault).post(request)!!.let { a -> HttpResponse(a.status, a.headers, a.body.copyOf().also { it[40] = (it[40] + 1).toByte() }) }
        }
        assertEquals(emptyList(), returned(tampering))
    }

    // @verifies SWR-PF-01#b
    @Test fun aListThatCannotBeReadWholeIsNotHandedOn() {
        assertEquals(emptyList(), returned(Gateway(200, oneFault.copyOf(oneFault.size - 1))))
        assertEquals(emptyList(), returned(Gateway(200, oneFault + 0)))
        assertEquals(emptyList(), returned(Gateway(200, ByteArray(0))), "no bytes are not an empty list")
    }

    // @verifies SWR-PF-02#a
    @Test fun aListIsNotHandedOnOnceTheOwnersConsentEnded() {
        assertEquals(emptyList(), returned(Gateway(200, oneFault)) { it.revoke(HUB) })
        assertEquals(emptyList(), returned(Gateway(200, oneFault)) { it.endCustody(HUB) })
    }

    // ── Custody of the staged record and the owner's decisions (`OI-PRIV-63`) ───────────────────────────────────────

    private class Rig(val staging: MemoryStaging, val records: WarrantyOwnerStore, val gate: WarrantyAnalyticsGate, val tokens: FakeTokenStore)

    private fun rig(): Rig {
        val staging = MemoryStaging()
        val records = WarrantyOwnerStore(InMemoryKeyValueStore(), staging = staging)
        return Rig(staging, records, WarrantyAnalyticsGate(records), FakeTokenStore())
    }

    // @verifies REQ-SHDR-08#f
    @Test fun aStagedRecordIsSentOnlyForTheHelmetThatStagedIt() = runBlocking {
        val r = rig()
        val other = "AA:BB:CC:00:00:02"
        r.gate.grant(HUB)
        r.gate.grant(other)
        assertTrue(r.gate.stage(HUB, "record-of-A".encodeToByteArray()))
        val gw = Gateway()
        val up = FleetUploader(r.tokens, r.gate, gw, gatewayKeyConfigHex = keyConfig, storeContext = EmptyCoroutineContext)
        // Helmet B, whose owner has consented too, connects: A's record does not leave under B's consent and token.
        up.setHubIdentifier(other)
        assertFalse(up.uploadStaged())
        assertTrue(gw.seen.isEmpty(), "no request was made")
        assertEquals(1, r.staging.files.size, "A's record is still waiting for A")
        // A reconnects: its record is sent under its own token, then removed.
        up.setHubIdentifier(HUB)
        assertTrue(up.uploadStaged())
        assertEquals("record-of-A".encodeToByteArray().toHex(), gw.innerBody)
        assertEquals(r.tokens.byHub[HUB], gw.innerToken)
        assertTrue(r.staging.files.isEmpty())
    }

    // @verifies REQ-SHDR-16#e
    @Test fun aNotLiveAnswerDropsTheStagedRecordAndAnyOtherRefusalKeepsIt() = runBlocking {
        val r = rig()
        r.gate.grant(HUB)
        val gw = Gateway(innerStatus = 400)
        val up = FleetUploader(r.tokens, r.gate, gw, gatewayKeyConfigHex = keyConfig, storeContext = EmptyCoroutineContext).also { it.setHubIdentifier(HUB) }
        r.gate.stage(HUB, "a".encodeToByteArray())
        // The fleet service's ordinary refusals keep the record for the next connection.
        for (status in listOf(400, 403, 500, 503)) {
            gw.innerStatus = status
            assertFalse(up.uploadStaged())
            assertEquals(1, r.staging.files.size, "a $status answer dropped the record")
        }
        // The registration is not live (ended or transferred, perhaps on another phone): the record is dropped, not resent.
        gw.innerStatus = FleetOhttp.NOT_LIVE_STATUS
        assertFalse(up.uploadStaged(), "a dropped record is not an upload")
        assertTrue(r.staging.files.isEmpty(), "the record was kept after the not-live answer")
        assertEquals(5, gw.seen.size)
    }

    // @verifies REQ-SHDR-16#e
    @Test fun aNotLiveStatusFromTheRelayItselfKeepsTheRecord() = runBlocking {
        val r = rig()
        r.gate.grant(HUB)
        r.gate.stage(HUB, "a".encodeToByteArray())
        // The relay cannot read the record, so its own 410 says nothing about the registration.
        val relay410 = object : HttpTransport {
            override suspend fun post(request: HttpRequest): HttpResponse? = HttpResponse(410, mapOf("Content-Type" to "text/plain"), ByteArray(0))
        }
        val up = FleetUploader(r.tokens, r.gate, relay410, gatewayKeyConfigHex = keyConfig, storeContext = EmptyCoroutineContext).also { it.setHubIdentifier(HUB) }
        assertFalse(up.uploadStaged())
        assertEquals(1, r.staging.files.size)
    }

    // @verifies REQ-SHDR-08#f
    @Test fun oneReadingOfTheHelmetNamesTheConsentTheTokenAndTheRecord() = runBlocking {
        val r = rig()
        val other = "AA:BB:CC:00:00:02"
        r.gate.grant(HUB)
        r.gate.stage(HUB, "a".encodeToByteArray())
        val gw = Gateway()
        val up = FleetUploader(r.tokens, r.gate, gw, gatewayKeyConfigHex = keyConfig, storeContext = EmptyCoroutineContext)
        // The link has moved on to B (not consented) by the time the uploader's copy is read; the attempt is for the helmet read once.
        up.setHubIdentifier(other)
        assertTrue(up.uploadStaged(HUB))
        assertEquals(r.tokens.byHub[HUB], gw.innerToken, "A's token, not B's")
        assertNull(r.tokens.byHub[other], "no token was made for B")
    }

    // @verifies REQ-SHDR-08#f
    @Test fun nothingIsStagedForAHelmetWhoseOwnerHasNotConsented() {
        val r = rig()
        assertFalse(r.gate.stage(HUB, byteArrayOf(1)), "never asked")
        assertFalse(r.gate.stage(null, byteArrayOf(1)), "no helmet")
        r.gate.grant(HUB)
        r.gate.revoke(HUB)
        assertFalse(r.gate.stage(HUB, byteArrayOf(1)), "said no")
        assertTrue(r.staging.files.isEmpty())
    }

    // @verifies REQ-SHDR-08#g
    @Test fun aRevokeDeletesTheHelmetsStagedRecordSoALaterGrantSendsNothingFromBeforeIt() = runBlocking {
        val r = rig()
        val other = "AA:BB:CC:00:00:02"
        r.gate.grant(HUB)
        r.gate.grant(other)
        r.gate.stage(HUB, byteArrayOf(1))
        r.gate.stage(other, byteArrayOf(2))
        r.gate.revoke(HUB)
        assertNull(r.records.staged(HUB))
        assertEquals(listOf<Byte>(2), r.records.staged(other)?.toList(), "the other helmet's record stays")
        r.gate.grant(HUB)
        val up = FleetUploader(r.tokens, r.gate, never, gatewayKeyConfigHex = keyConfig, storeContext = EmptyCoroutineContext).also { it.setHubIdentifier(HUB) }
        assertFalse(up.uploadStaged(), "the record from before the revoke is gone")
    }

    // @verifies REQ-SHDR-09#d
    @Test fun aDifferentHubTokenOverAKeptOneEndsTheHelmetsCustody() {
        val r = rig()
        val other = "AA:BB:CC:00:00:02"
        val enrolment = CharacterisationEnrolmentGate(r.records, r.gate)
        r.gate.grant(HUB); r.gate.grant(other)
        enrolment.grant(HUB); enrolment.grant(other)
        r.gate.stage(HUB, byteArrayOf(1)); r.gate.stage(other, byteArrayOf(2))
        val up = FleetUploader(r.tokens, r.gate, never, storeContext = EmptyCoroutineContext).also { it.setHubIdentifier(HUB) }
        up.deviceToken // an interim token first
        up.upgradeDeviceToken(ByteArray(32) { 1 })
        assertTrue(r.gate.isOpen(HUB) && enrolment.isOpen(HUB), "a hub token over an interim one is the ordinary upgrade")
        up.upgradeDeviceToken(ByteArray(32) { 1 })
        assertTrue(r.gate.isOpen(HUB) && enrolment.isOpen(HUB), "the same hub token again changes nothing")
        // A factory reset or a new owner: the hub delivers a different token.
        up.upgradeDeviceToken(ByteArray(32) { 2 })
        assertFalse(r.gate.isDecided(HUB), "the old owner's consent is forgotten: the new owner is asked")
        assertFalse(enrolment.isOpen(HUB))
        assertEquals(0, enrolment.consentEpoch(HUB), "the new owner's first enrolment is genuinely their first")
        assertNull(r.records.staged(HUB), "the old owner's staged record is gone")
        assertNull(r.tokens.byHub[HUB], "and the old owner's token; the new one is held, not stored, until the new owner consents")
        // Every other helmet is untouched.
        assertTrue(r.gate.isOpen(other) && enrolment.isOpen(other))
        assertEquals(1, enrolment.consentEpoch(other))
        assertEquals(listOf<Byte>(2), r.records.staged(other)?.toList())
        // The new owner consents; the link drops before any upload, and the hub delivers its token again on the next link.
        r.gate.grant(HUB)
        up.setHubIdentifier(null)
        up.setHubIdentifier(HUB)
        up.upgradeDeviceToken(ByteArray(32) { 2 })
        assertTrue(r.gate.isOpen(HUB), "the new owner's token again is not another change of custody")
        assertEquals(ByteArray(32) { 2 }.toHex(), r.tokens.loadHubToken(HUB), "stored now that the new owner consents")
        // And the new custody does not bring the old enrolment back.
        assertFalse(enrolment.isOpen(HUB))
        assertEquals(1, enrolment.grant(HUB))
    }

    // @verifies REQ-SHDR-09#d
    @Test fun theSealedStoreTellsAHubTokenFromAnInterimOne() {
        val store = SealedDeviceTokenStore(InMemoryKeyValueStore())
        store.save("hub-1", "aa".repeat(32))
        assertEquals("aa".repeat(32), store.load("hub-1"))
        assertNull(store.loadHubToken("hub-1"), "an interim token is not a hub token")
        store.saveHubToken("hub-1", "bb".repeat(32))
        assertEquals("bb".repeat(32), store.load("hub-1"), "the token sent is the bare hex")
        assertEquals("bb".repeat(32), store.loadHubToken("hub-1"))
        assertNull(store.loadHubToken("hub-2"))
    }

    // @verifies REQ-SHDR-09#d
    @Test fun theWiringKeepsAHubTokenForTheHelmetTheLinkNamesWhenItArrives() {
        val r = rig()
        val other = "AA:BB:CC:00:00:02"
        r.gate.grant(HUB)
        r.gate.grant(other)
        val up = FleetUploader(r.tokens, r.gate, never, storeContext = EmptyCoroutineContext).also { it.setHubIdentifier(HUB) }
        FleetUploadWiring.applyWarrantyToken(ByteArray(32) { 1 }, HUB, up)
        // The uploader's copy still says A when B's token arrives: B's token is B's, and A's custody is not ended by it.
        FleetUploadWiring.applyWarrantyToken(ByteArray(32) { 2 }, other, up)
        assertTrue(r.gate.isOpen(HUB))
        assertEquals(ByteArray(32) { 1 }.toHex(), r.tokens.byHub[HUB])
        assertEquals(ByteArray(32) { 2 }.toHex(), r.tokens.byHub[other])
        FleetUploadWiring.applyWarrantyToken(ByteArray(32) { 3 }, null, up)
        assertEquals(ByteArray(32) { 1 }.toHex(), r.tokens.byHub[HUB], "with no helmet named nothing is kept")
    }

    // @verifies REQ-SHDR-08#f
    @Test fun theFileStagingKeepsOneFilePerHelmetKeyAndDropsTheUnboundFile() {
        val dir = kotlin.io.path.createTempDirectory("staging").toFile()
        try {
            java.io.File(dir, FileShdrStaging.LEGACY_FILE_NAME).writeBytes(byteArrayOf(9))
            val staging = FileShdrStaging(dir)
            assertFalse(java.io.File(dir, FileShdrStaging.LEGACY_FILE_NAME).exists(), "a record that names no helmet is never sent")
            val a = "a".repeat(64); val b = "b".repeat(64)
            staging.stage(a, byteArrayOf(1))
            assertNull(staging.read(b))
            assertEquals(listOf<Byte>(1), staging.read(a)?.toList())
            staging.clear(a)
            assertNull(staging.read(a))
            kotlin.test.assertFailsWith<IllegalArgumentException> { staging.read("../AA:BB:CC:00:00:01") }
            kotlin.test.assertFailsWith<IllegalArgumentException> { staging.stage("AA:BB:CC:00:00:01", byteArrayOf(1)) }
        } finally {
            dir.deleteRecursively()
        }
    }

    // @verifies REQ-SHDR-04#a
    @Test fun theRelayHasAPrimaryAndAtLeastOneDistinctBackupPin() {
        val pins = FleetConfig.PINNED_SPKI_HASHES
        assertTrue(pins.size >= 2)
        assertEquals(pins.size, pins.toSet().size)
        assertTrue(pins.all { it.startsWith("sha256/") })
    }
}
