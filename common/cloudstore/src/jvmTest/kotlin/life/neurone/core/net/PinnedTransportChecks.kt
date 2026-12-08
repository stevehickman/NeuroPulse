package life.neurone.core.net

import com.sun.net.httpserver.HttpServer
import com.sun.net.httpserver.HttpsConfigurator
import com.sun.net.httpserver.HttpsServer
import kotlinx.coroutines.runBlocking
import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import java.io.File
import java.net.InetSocketAddress
import java.net.URI
import java.security.KeyStore
import java.security.cert.CertificateFactory
import java.security.cert.X509Certificate
import java.util.concurrent.atomic.AtomicInteger
import javax.net.ssl.KeyManagerFactory
import javax.net.ssl.SSLContext
import kotlin.test.assertEquals
import kotlin.test.assertNotNull
import kotlin.test.assertNull

/**
 * What every platform's fleet transport must do with the relay's pins (`REQ-SHDR-04`), as real TLS handshakes against a
 * loopback HTTPS relay. The rule (`docs/reference/data-architecture-detail.md`): a handshake is refused unless the chain
 * verifies as usual and the LEAF certificate's SPKI SHA-256 is in the pinned set; any member of the set, the primary or a
 * backup, will do. A request with no handshake (plain HTTP) has no leaf to pin and is refused too.
 *
 * Plain functions, not tests, as in [HttpTransportChecks]: Android (OkHttp) and the desktop (the JDK client) each call them
 * from a test of their own, so the two JVM implementations are held to one set of assertions. iOS cannot run a JVM check; it
 * reads the same reference certificates (`app/NeurOneShared/TestData/tls-pin-cases.json`) in its own test.
 *
 * Every refusal is read against a control on the same relay that succeeds, and the relay counts what reaches it. The count is
 * read only after the relay has stopped and finished every exchange it took, so a transport that wrote the record and then
 * gave up still shows in it: a refusal is shown to be the pin's, and to come before the record is sent.
 */
abstract class PinnedTransportChecks {

    /**
     * The platform's fleet transport for [host] with [pins], built as its `fleetTransport(relayHost, pins)` builds it except
     * that [anchors] stand in for the system's trusted roots: no system root will sign for 127.0.0.1.
     */
    protected abstract fun pinnedTransport(host: String, pins: List<String>, anchors: KeyStore): HttpTransport

    /** The pin the platform's own code computes for [certificate], the value it looks up in the pinned set. */
    protected abstract fun platformPin(certificate: X509Certificate): String

    /**
     * The relay: serves the chain's leaf (with its CA) on 127.0.0.1, or plain HTTP when [tls] is false, and counts the requests
     * that reach it. Closing it waits up to a second for the exchanges it has taken to finish.
     */
    private class Relay(chain: TestPki.Chain, private val tls: Boolean = true) : AutoCloseable {
        val requests = AtomicInteger()
        private val server: HttpServer = (if (tls) https(chain) else HttpServer.create(InetSocketAddress(HOST, 0), 0)).apply {
            createContext("/") { exchange ->
                exchange.requestBody.readBytes()
                requests.incrementAndGet()
                val reply = "recorded".encodeToByteArray()
                exchange.sendResponseHeaders(200, reply.size.toLong())
                exchange.responseBody.use { it.write(reply) }
                exchange.close()
            }
            start()
        }
        val url: String = "${if (tls) "https" else "http"}://$HOST:${server.address.port}/relay"
        override fun close() = server.stop(1)

        private fun https(chain: TestPki.Chain): HttpsServer = HttpsServer.create(InetSocketAddress(HOST, 0), 0).apply {
            val password = "check".toCharArray()
            val keys = KeyStore.getInstance("PKCS12").apply {
                load(null, null)
                setKeyEntry("relay", chain.leaf.keys.private, password, arrayOf(chain.leaf.certificate, chain.ca.certificate))
            }
            val managers = KeyManagerFactory.getInstance(KeyManagerFactory.getDefaultAlgorithm()).apply { init(keys, password) }.keyManagers
            httpsConfigurator = HttpsConfigurator(SSLContext.getInstance("TLS").apply { init(managers, null, null) })
        }
    }

    private fun send(transport: HttpTransport, relay: Relay): HttpResponse? = runBlocking {
        transport.post(HttpRequest(relay.url, mapOf("Content-Type" to "application/octet-stream"), "fleet record".encodeToByteArray(), timeoutSeconds = 10))
    }

    /** A pin of a key the relay never presents: the leaf of a chain that has nothing to do with it. */
    private fun strangerPin(): String = TestPki.chain().leaf.pin

    /** The relay's own leaf is answered whether it is pinned as the primary or as the backup: any member of the set will do. */
    fun aPinnedLeafIsAnsweredAsThePrimaryOrTheBackup() {
        val chain = TestPki.chain()
        val relay = Relay(chain)
        relay.use {
            val anchors = TestPki.trustStore(chain.ca.certificate)
            assertEquals(200, send(pinnedTransport(HOST, listOf(chain.leaf.pin, strangerPin()), anchors), relay)?.status, "the leaf pinned as the primary")
            assertEquals(200, send(pinnedTransport(HOST, listOf(strangerPin(), chain.leaf.pin), anchors), relay)?.status, "the leaf pinned as the backup")
        }
        assertEquals(2, relay.requests.get(), "both calls reached the relay")
    }

    /** A leaf whose key is in neither pin is refused, and the record never reaches the relay. */
    fun aLeafWhoseKeyIsNotPinnedIsRefusedBeforeTheRecordIsSent() {
        val chain = TestPki.chain()
        val relay = Relay(chain)
        relay.use {
            val anchors = TestPki.trustStore(chain.ca.certificate)
            assertEquals(200, send(pinnedTransport(HOST, listOf(chain.leaf.pin, strangerPin()), anchors), relay)?.status, "control: the same relay with its leaf pinned")
            assertNull(send(pinnedTransport(HOST, listOf(strangerPin(), strangerPin()), anchors), relay), "a leaf whose key is not in the pinned set")
        }
        assertEquals(1, relay.requests.get(), "only the control reached the relay")
    }

    /** The pin is the leaf's: pinning the CA that issued it, on a chain that verifies, admits nothing. */
    fun pinningTheIssuingCaInsteadOfTheLeafIsRefused() {
        val chain = TestPki.chain()
        val relay = Relay(chain)
        relay.use {
            val anchors = TestPki.trustStore(chain.ca.certificate)
            assertEquals(200, send(pinnedTransport(HOST, listOf(chain.leaf.pin, strangerPin()), anchors), relay)?.status, "control: the leaf pinned")
            assertNull(send(pinnedTransport(HOST, listOf(chain.ca.pin, strangerPin()), anchors), relay), "only the issuing CA's key is pinned")
        }
        assertEquals(1, relay.requests.get(), "only the control reached the relay")
    }

    /**
     * The leaf pin holds whatever spelling the transport's host is given in. Here 127.0.0.1 is given as an IPv4-mapped IPv6
     * address, which a URL parser turns back into 127.0.0.1 before a request is seen. A leaf check that compared the spelling
     * it was given with the request's host would find no match and skip itself, leaving only a pinner that admits the issuing
     * CA. A DNS name in capitals or in Unicode is the same case; the loopback relay has no DNS name to present. A transport
     * that compares no host passes by construction.
     */
    fun aPinnedIssuerIsRefusedWhateverSpellingTheHostIsGivenIn() {
        val chain = TestPki.chain()
        val relay = Relay(chain)
        relay.use {
            val anchors = TestPki.trustStore(chain.ca.certificate)
            assertEquals(200, send(pinnedTransport(MAPPED_HOST, listOf(chain.leaf.pin, strangerPin()), anchors), relay)?.status, "control: the leaf pinned, the host given as $MAPPED_HOST")
            assertNull(send(pinnedTransport(MAPPED_HOST, listOf(chain.ca.pin, strangerPin()), anchors), relay), "only the issuing CA's key is pinned, the host given as $MAPPED_HOST")
        }
        assertEquals(1, relay.requests.get(), "only the control reached the relay")
    }

    /** A pin adds to the usual verification and never replaces it: a pinned leaf from a CA nobody trusts is refused. */
    fun aPinnedLeafWhoseChainDoesNotVerifyIsRefused() {
        val chain = TestPki.chain()
        val relay = Relay(chain)
        relay.use {
            val pins = listOf(chain.leaf.pin, strangerPin())
            assertEquals(200, send(pinnedTransport(HOST, pins, TestPki.trustStore(chain.ca.certificate)), relay)?.status, "control: its CA trusted")
            assertNull(send(pinnedTransport(HOST, pins, TestPki.trustStore(chain.otherCa.certificate)), relay), "the leaf is pinned but its CA is not trusted")
        }
        assertEquals(1, relay.requests.get(), "only the control reached the relay")
    }

    /** A plain-HTTP URL is refused before the record is sent: there is no certificate for the pin to cover. */
    fun aPlainHttpUrlIsRefusedBeforeTheRecordIsSent() {
        val chain = TestPki.chain()
        val relay = Relay(chain, tls = false)
        relay.use {
            // Control: the relay answers plain HTTP from any client, so the refusal below is the transport's.
            val control = java.net.http.HttpClient.newHttpClient().send(
                java.net.http.HttpRequest.newBuilder(URI.create(relay.url)).POST(java.net.http.HttpRequest.BodyPublishers.ofString("control")).build(),
                java.net.http.HttpResponse.BodyHandlers.discarding(),
            )
            assertEquals(200, control.statusCode(), "control: the relay answers plain HTTP")
            assertNull(send(pinnedTransport(HOST, listOf(chain.leaf.pin, strangerPin()), TestPki.trustStore(chain.ca.certificate)), relay), "a plain-HTTP URL to the pinned transport")
        }
        assertEquals(1, relay.requests.get(), "only the control reached the relay")
    }

    /**
     * The platform computes the reference pin for every certificate in `tls-pin-cases.json`, whose pins node:crypto computed
     * (`scripts/gen-tls-pin-fixtures.ts`): five leaf key types, the CA and a self-signed stranger. The iOS test reads the same file.
     */
    fun everyPinMatchesTheReference() {
        val cases = referenceCases()
        assertEquals(7, cases.size, "five leaves, the CA and the stranger")
        val x509 = CertificateFactory.getInstance("X.509")
        for ((label, case) in cases) {
            val certificate = x509.generateCertificate(case.getValue("pem").jsonPrimitive.content.byteInputStream()) as X509Certificate
            assertEquals(case.getValue("pin").jsonPrimitive.content, platformPin(certificate), label)
        }
    }

    private fun referenceCases(): List<Pair<String, JsonObject>> {
        var dir: File? = File(System.getProperty("user.dir")).absoluteFile
        while (dir != null && !File(dir, FIXTURE).isFile) dir = dir.parentFile
        val file = File(assertNotNull(dir, "$FIXTURE not found above ${System.getProperty("user.dir")}"), FIXTURE)
        val root = Json.parseToJsonElement(file.readText()).jsonObject
        return buildList {
            add("ca" to root.getValue("ca").jsonObject)
            add("stranger" to root.getValue("stranger").jsonObject)
            root.getValue("leaves").jsonArray.forEach { add(it.jsonObject.getValue("keyType").jsonPrimitive.content to it.jsonObject) }
        }
    }

    private companion object {
        const val HOST = "127.0.0.1"

        /** [HOST] as an IPv4-mapped IPv6 address: the same host, in a spelling a URL parser canonicalises to [HOST]. */
        const val MAPPED_HOST = "::ffff:127.0.0.1"
        const val FIXTURE = "app/NeurOneShared/TestData/tls-pin-cases.json"
    }
}
