package life.neurone.core.net

import com.sun.net.httpserver.HttpServer
import kotlinx.coroutines.runBlocking
import java.net.InetSocketAddress
import java.util.concurrent.atomic.AtomicInteger
import kotlin.test.assertEquals
import kotlin.test.assertNull

/**
 * What every app transport sends in the clear: nothing (`SWR-MG-30` (h)), and what its tests' variant sends: plain `http` to a loopback
 * literal only (`SWR-MG-30` (f)). Run against a plain-HTTP listener on 127.0.0.1 that counts what reaches it, so a refusal is shown by
 * nothing arriving, not only by no answer.
 *
 * The checks are plain functions, not tests, as in [HttpTransportChecks]: each JVM platform's transport (the JDK client on desktop, OkHttp
 * on Android) calls them from a test of its own. iOS keeps the same rule and checks it in its own test, with a POSIX listener.
 */
abstract class HttpsOnlyChecks {
    /** Every transport the app makes on this platform: the one its services are given, and the fleet's pinned one. */
    protected abstract fun appTransports(): List<HttpTransport>

    /** The variant the shared checks run, which may also send plain `http` to a loopback literal. */
    protected abstract fun testsVariant(): HttpTransport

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

    fun theAppsTransportsSendNothingOverPlainHttpNotEvenToThisMachine() = Listener().use { l ->
        for (transport in appTransports()) {
            for (url in listOf("http://127.0.0.1:${l.port}/o/x?sig=np-secret", "HTTP://127.0.0.1:${l.port}/o/x", "http://localhost:${l.port}/o/x", "http://[::1]:${l.port}/o/x")) {
                assertNull(get(transport, url), url)
            }
            for (url in listOf("ftp://127.0.0.1:${l.port}/o/x", "ws://127.0.0.1:${l.port}/o/x", "file:///etc/hosts", "//127.0.0.1:${l.port}/o/x")) {
                assertNull(get(transport, url), url)
            }
        }
        assertEquals(0, l.hits.get(), "nothing reached the listener: the transport refused before connecting")
    }

    fun theTestsVariantSendsPlainHttpToALoopbackLiteralOnlyAndNeverToAName() = Listener().use { l ->
        val t = testsVariant()
        assertEquals(200, get(t, "http://127.0.0.1:${l.port}/o/x")?.status)
        assertEquals(1, l.hits.get())
        // localhost resolves to this machine today, which is not a promise about where the next request goes: a name is refused, and nothing is sent.
        assertNull(get(t, "http://localhost:${l.port}/o/x"))
        assertNull(get(t, "http://example.invalid/o/x"))
        assertEquals(1, l.hits.get())
    }
}
