package life.neurone.desktop

import com.sun.net.httpserver.HttpServer
import kotlinx.coroutines.runBlocking
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpTransport
import life.neurone.core.net.HttpTransportChecks
import java.net.InetSocketAddress
import java.util.concurrent.atomic.AtomicInteger
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * The desktop transport against the shared checks of what it does with the method it is handed (SWR-MG-11). Their server is a plain-HTTP
 * listener on 127.0.0.1, so they run the tests' variant, which differs from the app's only in also sending plain `http` to a loopback
 * literal (`SWR-MG-30` (f)); [JdkHttpTransportHttpsOnlyTest] holds the app's own transport to `https`.
 */
class JdkHttpTransportTest : HttpTransportChecks() {
    override fun transport(): HttpTransport = JdkHttpTransport(JdkHttpTransport.defaultClient(), plainHttpToLoopback = true)

    // @verifies SWR-MG-11#calls
    @Test fun delete() = deleteIsSentAsDeleteWithNoBody()

    // @verifies SWR-MG-11#calls
    @Test fun put() = putCarriesItsBodyAndContentType()

    // @verifies SWR-MG-11#calls
    @Test fun post() = theDefaultMethodIsStillPostWithItsBody()

    // @verifies SWR-MG-11#calls
    @Test fun getAndHead() = getAndHeadCarryNoBody()

    // @verifies SWR-MG-11#calls
    @Test fun refusal() = aRefusalIsAnAnswerWithItsStatusAndHeaders()

    // @verifies SWR-MG-11#calls
    @Test fun noServer() = noServerGivesNullNotAnException()

    // @verifies SWR-MG-30#e
    @Test fun urlIsNeverLoggedOrSurfaced() = theRequestUrlIsNeverLoggedOrSurfaced()
}

/** `SWR-MG-30` (h): the transport the desktop app uses sends `https` only, and plain `http` goes nowhere, this machine included. */
class JdkHttpTransportHttpsOnlyTest {
    /** A plain-HTTP listener on 127.0.0.1 that counts what reaches it. */
    private class Listener : AutoCloseable {
        val hits = AtomicInteger()
        private val server = HttpServer.create(InetSocketAddress("127.0.0.1", 0), 0).also { s ->
            s.createContext("/") { ex ->
                hits.incrementAndGet()
                ex.requestBody.readBytes()
                ex.sendResponseHeaders(200, -1)
                ex.close()
            }
            s.start()
        }
        val port get() = server.address.port

        override fun close() = server.stop(0)
    }

    private fun get(transport: HttpTransport, url: String) =
        runBlocking { transport.post(HttpRequest(url, mapOf("Authorization" to "Bearer np-secret"), ByteArray(0), method = "GET", timeoutSeconds = 5)) }

    // @verifies SWR-MG-30#h
    @Test
    fun theAppsTransportSendsNothingOverPlainHttpNotEvenToThisMachine() = Listener().use { l ->
        // The constructor DesktopPlatformServices calls, and the fleet transport.
        for (transport in listOf(JdkHttpTransport(), JdkHttpTransport(JdkHttpTransport.defaultClient()), pinnedFleetTransport(listOf("sha256/AAAA")))) {
            for (url in listOf("http://127.0.0.1:${l.port}/o/x?sig=np-secret", "HTTP://127.0.0.1:${l.port}/o/x", "http://localhost:${l.port}/o/x", "http://[::1]:${l.port}/o/x")) {
                assertNull(get(transport, url), url)
            }
            for (url in listOf("ftp://127.0.0.1:${l.port}/o/x", "ws://127.0.0.1:${l.port}/o/x", "file:///etc/hosts", "//127.0.0.1:${l.port}/o/x")) {
                assertNull(get(transport, url), url)
            }
        }
        assertEquals(0, l.hits.get(), "nothing reached the listener: the transport refused before connecting")
    }

    // @verifies SWR-MG-30#f
    @Test
    fun theTestsVariantSendsPlainHttpToALoopbackLiteralOnlyAndNeverToAName() = Listener().use { l ->
        val t = JdkHttpTransport(JdkHttpTransport.defaultClient(), plainHttpToLoopback = true)
        assertEquals(200, get(t, "http://127.0.0.1:${l.port}/o/x")?.status)
        assertEquals(1, l.hits.get())
        // localhost resolves to this machine today, which is not a promise about where the next request goes: a name is refused, and nothing is sent.
        assertNull(get(t, "http://localhost:${l.port}/o/x"))
        assertNull(get(t, "http://example.invalid/o/x"))
        assertEquals(1, l.hits.get())
        for (literal in listOf("127.0.0.1", "127.9.8.7", "::1", "[::1]")) assertTrue(JdkHttpTransport.isLoopbackLiteral(literal), literal)
        for (other in listOf(null, "", "localhost", "127.0.0.1.example.com", "10.0.0.5", "0.0.0.0", "::", "128.0.0.1", "example.com")) {
            assertFalse(JdkHttpTransport.isLoopbackLiteral(other), other.toString())
        }
    }
}
