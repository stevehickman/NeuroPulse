package life.neurone.core.research

import kotlinx.coroutines.runBlocking
import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.JsonElement
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.JsonPrimitive
import kotlinx.serialization.json.buildJsonArray
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.int
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.long
import kotlinx.serialization.json.put
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpResponse
import life.neurone.core.net.HttpTransport
import life.neurone.core.npps.NppsCore
import life.neurone.core.platform.toHex
import kotlin.test.AfterTest
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * The app's fetch and supersede, through a relay and a delivery service played by the same core (`REQ-SW03-77` to
 * `REQ-SW03-79`; `NP-SW-PORTAL-API-001` §6a). The fake opens each sealed call with the gateway's key as the service does,
 * answers it from its own pages, pads the answer as the service does, and seals it back.
 */
class StudyRequestChannelTests {
    private fun hex(b: ByteArray) = b.toHex()
    private fun unhex(s: String) = ByteArray(s.length / 2) { i -> s.substring(2 * i, 2 * i + 2).toInt(16).toByte() }
    private fun keyCount(): Int = NppsCore.migration(buildJsonObject { put("op", "keyCount") })["count"]!!.jsonPrimitive.int

    @AfterTest fun stop() { NppsCore.requestObserver = null }

    /** A person's current-device key and the notices it signs, made by the core (`SWR-MG-34`). */
    private inner class Person(fill: Int) {
        val seed = ByteArray(32) { fill.toByte() }
        private val key = NppsCore.migrationSecret(buildJsonObject { put("op", "currentDeviceKey"); put("seed", NppsCore.secretRef(0)) }, listOf(seed)).answer
        val publicKey: String = key["publicKey"]!!.jsonPrimitive.content
        val keyId: String = key["keyId"]!!.jsonPrimitive.content

        fun signature(count: Long): String = NppsCore.migrationSecret(
            buildJsonObject { put("op", "supersededNoticeSign"); put("seed", NppsCore.secretRef(0)); put("count", count) },
            listOf(seed),
        ).answer["signature"]!!.jsonPrimitive.content

        fun held(known: Long?) = StudyRequestChannel.Held(publicKey, known)
    }

    /** One sealed call as the fake service saw it. */
    private class Seen(val url: String, val outerType: String?, val path: String, val headers: JsonArray, val body: JsonObject)

    /**
     * The relay and the delivery service. [answer] decides each call's status and JSON; [relay] may stand in for the relay
     * itself, to fail or to answer with something the service did not send.
     */
    private inner class FakeService(
        val answer: (path: String, body: JsonObject) -> Pair<Int, JsonElement>,
    ) : HttpTransport {
        private val seed = ByteArray(32) { 5 }
        private val generated = NppsCore.migrationSecret(
            buildJsonObject { put("op", "ohttpGenerateKey"); put("seed", NppsCore.secretRef(0)); put("keyId", 1) },
            listOf(seed),
        )
        val keyConfig: String = generated.answer["keyConfig"]!!.jsonPrimitive.content
        private val privateKey = generated.secrets[0]
        val seen = mutableListOf<Seen>()
        var relay: ((sealedAnswer: ByteArray) -> HttpResponse?)? = null

        override suspend fun post(request: HttpRequest): HttpResponse? {
            val opened = NppsCore.migrationSecret(
                buildJsonObject {
                    put("op", "ohttpGatewayOpen"); put("keyConfig", keyConfig); put("privateKey", NppsCore.secretRef(0))
                    put("request", hex(request.body)); put("keep", true)
                },
                listOf(privateKey.copyOf()),
            ).answer
            val path = opened["path"]!!.jsonPrimitive.content
            val body = Json.parseToJsonElement(unhex(opened["body"]!!.jsonPrimitive.content).decodeToString()).jsonObject
            seen += Seen(request.url, request.headers["Content-Type"], path, opened["headers"] as JsonArray, body)
            val (status, json) = answer(path, body)
            // Padded as the service pads it: JSON then spaces, to a multiple of 1024 bytes.
            val text = json.toString().let { it.padEnd((it.length + 1023) / 1024 * 1024, ' ') }
            val sealed = unhex(
                NppsCore.migration(
                    buildJsonObject {
                        put("op", "ohttpGatewaySeal"); put("enc", opened["enc"]!!); put("secret", opened["secret"]!!); put("status", status)
                        put("headers", JsonArray(listOf(JsonArray(listOf(JsonPrimitive("content-type"), JsonPrimitive("application/json"))))))
                        put("body", hex(text.encodeToByteArray())); put("entropy", hex(ByteArray(16) { 1 }))
                    },
                )["response"]!!.jsonPrimitive.content,
            )
            // A relay that stands in answers for itself, no answer included.
            val stand = relay ?: return HttpResponse(200, mapOf("Content-Type" to "message/ohttp-res"), sealed)
            return stand(sealed)
        }
    }

    /** A notice as the service sends it in a page. */
    private fun notice(sequence: Long, keyId: String, count: Long, signature: String) = buildJsonObject {
        put("sequence", sequence); put("keyId", keyId); put("count", count); put("signature", signature)
    }

    /** A delivery service holding [requests] and [notices], answering a fetch with at most [pageSize] of each after the cursors. */
    private fun pages(
        requests: List<Pair<Long, ByteArray>>,
        notices: List<JsonObject>,
        pageSize: Int,
        latest: Pair<Long, Long>? = null,
    ): (String, JsonObject) -> Pair<Int, JsonElement> = { _, body ->
        val rc = body["requestCursor"]!!.jsonPrimitive.long
        val nc = body["noticeCursor"]!!.jsonPrimitive.long
        val r = requests.filter { it.first > rc }.take(pageSize)
        val n = notices.filter { it["sequence"]!!.jsonPrimitive.long > nc }.take(pageSize)
        200 to buildJsonObject {
            put("requestSequence", latest?.first ?: requests.maxOfOrNull { it.first } ?: 0L)
            put("noticeSequence", latest?.second ?: notices.maxOfOrNull { it["sequence"]!!.jsonPrimitive.long } ?: 0L)
            put("requests", buildJsonArray { r.forEach { (s, b) -> add(buildJsonObject { put("sequence", s); put("descriptor", hex(b)) }) } })
            put("notices", JsonArray(n))
        }
    }

    private fun channel(service: FakeService, key: String = service.keyConfig) =
        StudyRequestChannel(
            service,
            gatewayKeyConfigHex = key,
            relayUrl = "https://relay.test/portal",
            supersedeRelayUrl = "https://relay.test/portal/supersede",
            subscribeRelayUrl = "https://relay.test/portal/subscribe",
            randomBytes = { ByteArray(it) { 7 } },
        )

    private val nothing = FakeService { _, _ -> 200 to JsonObject(emptyMap()) }

    // @verifies REQ-SW03-77#a
    @Test fun aWakeIsExactlyTheTwoSequenceNumbers() {
        val w = StudyRequestChannel.Wake.parse("""{"noticeSequence":4,"requestSequence":9}""")!!
        assertEquals(9L to 4L, w.requestSequence to w.noticeSequence)
        for (bad in listOf(
            """{"requestSequence":9}""",
            """{"requestSequence":9,"noticeSequence":4,"study":"s1"}""",
            """{"requestSequence":-1,"noticeSequence":4}""",
            """{"requestSequence":"9","noticeSequence":4}""",
            """{"requestSequence":9.5,"noticeSequence":4}""",
            """[9,4]""",
            "not json",
        )) assertNull(StudyRequestChannel.Wake.parse(bad), bad)
    }

    // @verifies REQ-SW03-79#a
    @Test fun withNoKeyConfigurationNothingIsSent() = runBlocking {
        val c = channel(nothing, key = "")
        val r = c.onWake(StudyRequestChannel.Wake(3, 2), 0, 0, listOf(Person(1).held(null)))
        assertTrue(nothing.seen.isEmpty())
        assertEquals(0L to 0L, r.requestCursor to r.noticeCursor)
        assertFalse(r.complete)
        assertFalse(r.mayExtract, "a device behind the latest notice extracts for no one")
        assertEquals(StudyRequestChannel.Superseded.NOT_SENT, c.supersede(Person(1).seed, 1))
        assertEquals(StudyRequestChannel.Subscription.NOT_SENT, c.subscribe(StudyRequestChannel.PushPlatform.FCM, "f1"))
        assertEquals(StudyRequestChannel.Subscription.NOT_SENT, c.unsubscribe(StudyRequestChannel.PushPlatform.FCM, "f1"))
        assertTrue(nothing.seen.isEmpty())
    }

    // @verifies REQ-SW03-79#a,b,d
    @Test fun eachCallIsSealedToTheRelayAndCarriesOnlyItsOwnFields() = runBlocking {
        val a = Person(1)
        val service = FakeService { path, _ ->
            when (path) {
                PortalConfig.SUPERSEDE_PATH -> 200 to buildJsonObject { put("result", "stored"); put("sequence", 1) }
                PortalConfig.SUBSCRIBE_PATH -> 200 to buildJsonObject { put("result", "subscribed"); put("requestSequence", 0); put("noticeSequence", 0) }
                PortalConfig.UNSUBSCRIBE_PATH -> 200 to buildJsonObject { put("result", "unsubscribed") }
                else -> 200 to buildJsonObject { put("requestSequence", 0); put("noticeSequence", 0); put("requests", JsonArray(emptyList())); put("notices", JsonArray(emptyList())) }
            }
        }
        val c = channel(service)
        c.onWake(StudyRequestChannel.Wake(1, 0), 0, 0, listOf(a.held(1)))
        c.supersede(a.seed, 2)
        c.subscribe(StudyRequestChannel.PushPlatform.APNS, "a1b2")
        c.unsubscribe(StudyRequestChannel.PushPlatform.FCM, "f-9:x")
        assertEquals(
            listOf(PortalConfig.FETCH_PATH, PortalConfig.SUPERSEDE_PATH, PortalConfig.SUBSCRIBE_PATH, PortalConfig.UNSUBSCRIBE_PATH),
            service.seen.map { it.path },
        )
        assertEquals(
            listOf("https://relay.test/portal", "https://relay.test/portal/supersede", "https://relay.test/portal/subscribe", "https://relay.test/portal/subscribe"),
            service.seen.map { it.url },
            "posted to the relay, never to the service: a notice on the supersede route, a subscription and an " +
                "unsubscription on the subscribe route, a fetch on the general one",
        )
        for (s in service.seen) {
            assertEquals("message/ohttp-req", s.outerType)
            assertEquals(listOf("content-type"), s.headers.map { (it as JsonArray)[0].jsonPrimitive.content.lowercase() }, "no header but the content type")
        }
        assertEquals(setOf("requestCursor", "noticeCursor"), service.seen[0].body.keys)
        assertEquals(setOf("publicKey", "keyId", "count", "signature"), service.seen[1].body.keys)
        assertEquals(buildJsonObject { put("platform", "apns"); put("token", "a1b2") }, service.seen[2].body)
        assertEquals(buildJsonObject { put("platform", "fcm"); put("token", "f-9:x") }, service.seen[3].body)
    }

    // @verifies REQ-SW03-79#c
    @Test fun whatAFetchSendsIsTheSameWhateverTheDeviceHolds() = runBlocking {
        val sends = listOf(listOf(Person(1).held(4), Person(2).held(null)), emptyList()).map { held ->
            val service = FakeService(pages(emptyList(), emptyList(), 10, latest = 2L to 2L))
            channel(service).onWake(StudyRequestChannel.Wake(2, 2), 1, 1, held)
            service.seen.map { it.path to it.body.toString() + it.headers.toString() }
        }
        assertEquals(sends[0], sends[1], "the people on the device, their keys and counts change nothing that is sent")
    }

    // @verifies REQ-SW03-77#b
    @Test fun pagesAreFetchedUntilBothCursorsReachTheLatest() = runBlocking {
        val people = (1..5).map { Person(it) }
        val requests = (1L..5L).map { it to byteArrayOf(it.toByte(), 0x4e) }
        val notices = people.mapIndexed { i, p -> notice(i + 1L, p.keyId, 1, p.signature(1)) }
        val service = FakeService(pages(requests, notices, pageSize = 2))
        val r = channel(service).onWake(StudyRequestChannel.Wake(5, 5), 0, 0, emptyList())
        assertEquals(3, service.seen.size, "three pages of two")
        assertEquals(5L to 5L, r.requestCursor to r.noticeCursor)
        assertTrue(r.complete && r.mayExtract)
        assertEquals((1L..5L).toList(), r.requests.map { it.sequence })
        assertContentEquals(byteArrayOf(3, 0x4e), r.requests[2].descriptor, "the bytes the service sent, unread")
    }

    // @verifies REQ-SW03-77#b
    @Test fun aPageThatMovesNeitherCursorEndsTheRunShort() = runBlocking {
        val service = FakeService(pages(emptyList(), emptyList(), 10, latest = 9L to 9L))
        val r = channel(service).onWake(StudyRequestChannel.Wake(1, 1), 0, 0, emptyList())
        assertEquals(1, service.seen.size, "one call, not a loop")
        assertFalse(r.complete)
        assertFalse(r.mayExtract)
    }

    // @verifies REQ-SW03-77#c
    @Test fun onlyAVerifiedHigherCountRetiresAPersonAndTheCountCarriesAcrossPages() = runBlocking {
        val (a, b) = Person(1) to Person(2)
        val notices = listOf(
            notice(1, a.keyId, 9, b.signature(9)), // junk for a: not a's signature
            notice(2, b.keyId, 2, b.signature(2)), // b's own, lower than the count this device knows
            buildJsonObject { put("sequence", 3); put("keyId", a.keyId) }, // malformed
            notice(4, a.keyId, 2, a.signature(2)), // a moved: verified, higher
        )
        val r = channel(FakeService(pages(emptyList(), notices, pageSize = 2))).onWake(StudyRequestChannel.Wake(0, 4), 0, 0, listOf(a.held(1), b.held(3)))
        assertEquals(4L, r.noticeCursor, "junk moves the cursor, and a malformed notice is passed over")
        assertEquals(listOf(a.keyId, b.keyId), r.held.map { it.keyId })
        assertEquals(listOf(true, false), r.held.map { it.retired })
        assertEquals(listOf(2L, 3L), r.held.map { it.knownCount })
        assertTrue(r.mayExtract)
    }

    // @verifies REQ-SW03-77#c
    @Test fun aServiceThatAnswersLessThanThePushSaidDoesNotLetTheDeviceExtract() = runBlocking {
        val p = Person(1)
        val notices = (1L..3L).map { notice(it, p.keyId, it, p.signature(it)) }
        val r = channel(FakeService(pages(emptyList(), notices, 10, latest = 0L to 3L))).onWake(StudyRequestChannel.Wake(0, 5), 0, 0, emptyList())
        assertEquals(3L, r.noticeCursor)
        assertFalse(r.mayExtract, "the push said 5")
        assertFalse(r.complete)
    }

    // @verifies REQ-SW03-77#d
    @Test fun requestsComeOnlyFromAboveTheCursorAndAMalformedOneIsPassedOver() = runBlocking {
        val service = FakeService { _, _ ->
            200 to buildJsonObject {
                put("requestSequence", 4); put("noticeSequence", 0); put("notices", JsonArray(emptyList()))
                put("requests", buildJsonArray {
                    add(buildJsonObject { put("sequence", 1); put("descriptor", "aa") })
                    add(buildJsonObject { put("sequence", 2); put("descriptor", "zz") })
                    add(buildJsonObject { put("sequence", 4); put("descriptor", "0102") })
                    add(buildJsonObject { put("descriptor", "03") })
                })
            }
        }
        val r = channel(service).onWake(StudyRequestChannel.Wake(4, 0), 1, 0, emptyList())
        assertEquals(listOf(4L), r.requests.map { it.sequence })
        assertEquals(4L, r.requestCursor)
        assertTrue(r.complete)
    }

    // @verifies REQ-SW03-77#e
    @Test fun anAnswerTheServiceDidNotGiveEndsTheRunAndKeepsWhatWasDone() = runBlocking {
        val requests = (1L..4L).map { it to byteArrayOf(it.toByte()) }
        for (broken in listOf<(ByteArray) -> HttpResponse?>(
            { null },
            { HttpResponse(502, mapOf("Content-Type" to "message/ohttp-res"), it) },
            { HttpResponse(200, mapOf("Content-Type" to "text/plain"), it) },
            { s -> HttpResponse(200, mapOf("Content-Type" to "message/ohttp-res"), s.copyOf().also { it[it.size - 1] = (it[it.size - 1] + 1).toByte() }) },
        )) {
            val before = keyCount()
            val service = FakeService(pages(requests, emptyList(), pageSize = 2))
            var calls = 0
            service.relay = { s -> if (++calls == 1) HttpResponse(200, mapOf("Content-Type" to "message/ohttp-res"), s) else broken(s) }
            val r = channel(service).onWake(StudyRequestChannel.Wake(4, 0), 0, 0, emptyList())
            assertEquals(2L, r.requestCursor, "the first page stands")
            assertEquals(listOf(1L, 2L), r.requests.map { it.sequence })
            assertFalse(r.complete)
            assertEquals(before, keyCount(), "no response secret is left in the core")
        }
    }

    // @verifies REQ-SW03-78#a
    @Test fun aSupersedeSendsTheNoticeTheCoreSignedAndNeverTheKeyAsText() = runBlocking {
        val a = Person(1)
        val service = FakeService { _, body ->
            val ok = NppsCore.migration(buildJsonObject { put("op", "supersededNoticeVerify"); body.forEach { (k, v) -> put(k, v) } })["ok"]
            200 to buildJsonObject { put("result", if (ok == JsonPrimitive(true)) "stored" else "unverified") }
        }
        val seen = mutableListOf<String>()
        val before = keyCount()
        NppsCore.requestObserver = { seen += it }
        val outcome = channel(service).supersede(a.seed, 3)
        NppsCore.requestObserver = null
        assertEquals(StudyRequestChannel.Superseded.STORED, outcome, "the service's own check accepted it")
        val sent = service.seen.single().body
        assertEquals(a.publicKey to a.keyId, sent["publicKey"]!!.jsonPrimitive.content to sent["keyId"]!!.jsonPrimitive.content)
        assertEquals(3L, sent["count"]!!.jsonPrimitive.long)
        assertTrue(seen.isNotEmpty())
        assertTrue(seen.none { it.contains(hex(a.seed)) }, "the seed is never text in a request to the core")
        assertEquals(before, keyCount())
    }

    // @verifies REQ-SW03-78#b
    @Test fun onlyAnAuthenticatedAnswerFromTheServiceDecidesWhatBecameOfTheNotice() = runBlocking {
        val a = Person(1)
        fun answering(status: Int, json: JsonObject) = FakeService { _, _ -> status to json }
        val stored = buildJsonObject { put("result", "stored"); put("sequence", 7) }
        assertEquals(StudyRequestChannel.Superseded.STORED, channel(answering(200, stored)).supersede(a.seed, 2))
        assertEquals(StudyRequestChannel.Superseded.NOT_HIGHER, channel(answering(200, buildJsonObject { put("result", "not_higher") })).supersede(a.seed, 2))
        assertEquals(StudyRequestChannel.Superseded.REFUSED, channel(answering(503, buildJsonObject { put("refusal", "full") })).supersede(a.seed, 2))
        assertEquals(StudyRequestChannel.Superseded.REFUSED, channel(answering(403, buildJsonObject { put("refusal", "not_verified") })).supersede(a.seed, 2))
        assertEquals(StudyRequestChannel.Superseded.FAILED, channel(answering(200, buildJsonObject { put("result", "what") })).supersede(a.seed, 2))
        // The relay's own answers count for nothing, however they read.
        for (relay in listOf<(ByteArray) -> HttpResponse?>(
            { null },
            { HttpResponse(503, mapOf("Content-Type" to "application/json"), """{"result":"stored"}""".encodeToByteArray()) },
            { HttpResponse(200, mapOf("Content-Type" to "application/json"), """{"result":"stored"}""".encodeToByteArray()) },
            { s -> HttpResponse(200, mapOf("Content-Type" to "message/ohttp-res"), s.copyOf().also { it[20] = (it[20] + 1).toByte() }) },
        )) {
            val service = answering(200, stored).also { it.relay = relay }
            assertEquals(StudyRequestChannel.Superseded.FAILED, channel(service).supersede(a.seed, 2))
        }
    }

    // @verifies REQ-SW03-79#e
    @Test fun aSubscriptionCountsAsDoneOnlyOnTheServicesOwnAnswerThatItWasDone() = runBlocking {
        val fcm = StudyRequestChannel.PushPlatform.FCM
        fun answering(status: Int, json: JsonObject) = FakeService { _, _ -> status to json }
        val subscribed = buildJsonObject { put("result", "subscribed"); put("requestSequence", 4); put("noticeSequence", 2) }
        val unsubscribed = buildJsonObject { put("result", "unsubscribed") }
        assertEquals(StudyRequestChannel.Subscription.DONE, channel(answering(200, subscribed)).subscribe(fcm, "f1"))
        assertEquals(StudyRequestChannel.Subscription.DONE, channel(answering(200, unsubscribed)).unsubscribe(fcm, "f1"))
        assertEquals(StudyRequestChannel.Subscription.FAILED, channel(answering(200, unsubscribed)).subscribe(fcm, "f1"), "the other call's answer")
        assertEquals(StudyRequestChannel.Subscription.FAILED, channel(answering(200, subscribed)).unsubscribe(fcm, "f1"), "the other call's answer")
        val malformed = buildJsonObject { put("refusal", "malformed"); put("field", "token") }
        assertEquals(StudyRequestChannel.Subscription.REFUSED, channel(answering(400, malformed)).subscribe(fcm, "f1"))
        assertEquals(StudyRequestChannel.Subscription.REFUSED, channel(answering(421, buildJsonObject { put("refusal", "route") })).unsubscribe(fcm, "f1"))
        // The relay's own answers count for nothing, however they read.
        for (relay in listOf<(ByteArray) -> HttpResponse?>(
            { null },
            { HttpResponse(200, mapOf("Content-Type" to "application/json"), """{"result":"subscribed"}""".encodeToByteArray()) },
            { s -> HttpResponse(200, mapOf("Content-Type" to "message/ohttp-res"), s.copyOf().also { it[20] = (it[20] + 1).toByte() }) },
        )) {
            val service = answering(200, subscribed).also { it.relay = relay }
            assertEquals(StudyRequestChannel.Subscription.FAILED, channel(service).subscribe(fcm, "f1"))
        }
    }
}
