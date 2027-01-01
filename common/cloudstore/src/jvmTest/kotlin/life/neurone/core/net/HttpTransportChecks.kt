package life.neurone.core.net

import com.sun.net.httpserver.HttpServer
import kotlinx.coroutines.runBlocking
import kotlinx.coroutines.withTimeoutOrNull
import java.net.InetAddress
import java.net.InetSocketAddress
import java.net.ServerSocket
import java.util.concurrent.CopyOnWriteArrayList
import kotlin.concurrent.thread
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNull
import kotlin.test.assertTrue
import kotlin.time.Duration.Companion.seconds

/**
 * What every [HttpTransport] must do with the method it is handed, run against a loopback server (SWR-MG-11: the cloud object
 * stores need DELETE and PUT-style calls, and not only the POST and GET the firmware and fleet calls use), and with the time it is
 * given (SWR-MG-21 (f)).
 *
 * The checks are plain functions, not tests, so each platform's transport (OkHttp on Android, the JDK client on desktop, and any
 * later one) calls them from a test of its own in whatever test framework its module uses. Shared here once because the same
 * assertions must hold for all of them.
 */
abstract class HttpTransportChecks {
    protected abstract fun transport(): HttpTransport

    private class Seen(val method: String, val path: String, val headers: Map<String, String>, val body: ByteArray)

    private class Loopback(private val replyStatus: Int, private val replyHeaders: Map<String, String>) {
        val seen = CopyOnWriteArrayList<Seen>()
        private val server = HttpServer.create(InetSocketAddress("127.0.0.1", 0), 0).also { s ->
            s.createContext("/") { ex ->
                val body = ex.requestBody.readBytes()
                seen += Seen(ex.requestMethod, ex.requestURI.rawPath, ex.requestHeaders.entries.associate { it.key.lowercase() to it.value.first() }, body)
                replyHeaders.forEach { (k, v) -> ex.responseHeaders.add(k, v) }
                if (ex.requestMethod == "HEAD") {
                    ex.sendResponseHeaders(replyStatus, -1)
                } else {
                    val out = "reply".encodeToByteArray()
                    ex.sendResponseHeaders(replyStatus, out.size.toLong())
                    ex.responseBody.use { it.write(out) }
                }
                ex.close()
            }
            s.start()
        }
        val port get() = server.address.port
        fun url(path: String) = "http://127.0.0.1:$port$path"
        fun stop() = server.stop(0)
    }

    private fun <T> withServer(status: Int = 200, headers: Map<String, String> = emptyMap(), block: suspend (Loopback) -> T): T {
        val s = Loopback(status, headers)
        try {
            return runBlocking { block(s) }
        } finally {
            s.stop()
        }
    }

    fun deleteIsSentAsDeleteWithNoBody(): Unit = withServer { s ->
        val r = transport().post(HttpRequest(s.url("/o/claim"), emptyMap(), ByteArray(0), method = "DELETE"))!!
        assertEquals(200, r.status)
        val seen = s.seen.single()
        assertEquals("DELETE", seen.method)
        assertEquals("/o/claim", seen.path)
        assertEquals(0, seen.body.size)
    }

    fun putCarriesItsBodyAndContentType(): Unit = withServer { s ->
        val body = ByteArray(3000) { (it * 7).toByte() }
        transport().post(HttpRequest(s.url("/o/bundle"), mapOf("Content-Type" to "application/octet-stream", "Authorization" to "Bearer t"), body, method = "PUT"))!!
        val seen = s.seen.single()
        assertEquals("PUT", seen.method)
        assertContentEquals(body, seen.body)
        assertEquals("application/octet-stream", seen.headers["content-type"]?.substringBefore(';'))
        assertEquals("Bearer t", seen.headers["authorization"])
    }

    fun theDefaultMethodIsStillPostWithItsBody(): Unit = withServer { s ->
        transport().post(HttpRequest(s.url("/up"), emptyMap(), byteArrayOf(1, 2, 3)))!!
        val seen = s.seen.single()
        assertEquals("POST", seen.method)
        assertContentEquals(byteArrayOf(1, 2, 3), seen.body)
    }

    fun getAndHeadCarryNoBody(): Unit = withServer { s ->
        val g = transport().post(HttpRequest(s.url("/o/x?alt=media"), emptyMap(), ByteArray(0), method = "GET"))!!
        assertEquals("reply", g.body.decodeToString())
        val h = transport().post(HttpRequest(s.url("/o/x"), emptyMap(), ByteArray(0), method = "HEAD"))!!
        assertEquals(200, h.status)
        assertEquals(listOf("GET", "HEAD"), s.seen.map { it.method })
        assertTrue(s.seen.all { it.body.isEmpty() })
        assertEquals("/o/x?alt=media".substringBefore('?'), s.seen[0].path)
    }

    fun aRefusalIsAnAnswerWithItsStatusAndHeaders(): Unit = withServer(status = 412, headers = mapOf("X-Reason" to "precondition")) { s ->
        val r = transport().post(HttpRequest(s.url("/up"), emptyMap(), byteArrayOf(1), method = "POST"))
        assertEquals(412, r!!.status)
        assertEquals("precondition", r.header("x-reason"))
    }

    /**
     * The contract line of [HttpTransport]: the request URL is never logged or surfaced. A URL whose query holds a marker is sent three ways (answered,
     * to a port nothing listens on, and malformed), and the marker must appear in nothing the transport wrote to the console or to `java.util.logging`
     * and in nothing it threw. **What this cannot see:** a log written through another logging library, or to a file.
     *
     * The logging levels are left as the process has them. Raising them all to `ALL` turns on the JDK HTTP client's own debug logger on JDK 17
     * (`jdk.internal.httpclient.debug`, which is loggable whenever its `java.util.logging` level allows it), and that logger prints requests: it is
     * a switch an operator sets on the JDK, not something the transport writes.
     */
    fun theRequestUrlIsNeverLoggedOrSurfaced() {
        val marker = "np-secret-" + java.util.UUID.randomUUID()
        val records = java.util.concurrent.CopyOnWriteArrayList<String>()
        val handler = object : java.util.logging.Handler() {
            override fun publish(record: java.util.logging.LogRecord) {
                // The loopback server below is in this process and logs each request it receives at FINE: that is the far end, not the transport.
                if (record.loggerName?.startsWith("com.sun.net.httpserver") == true) return
                records += (record.message ?: "") + " " + (record.parameters?.joinToString(" ") ?: "") + " " + (record.thrown?.toString() ?: "")
            }

            override fun flush() {}

            override fun close() {}
        }
        val root = java.util.logging.Logger.getLogger("")
        val oldOut = System.out
        val oldErr = System.err
        val console = java.io.ByteArrayOutputStream()
        val thrown = mutableListOf<Throwable>()
        root.addHandler(handler)
        handler.level = java.util.logging.Level.ALL
        System.setOut(java.io.PrintStream(console, true))
        System.setErr(java.io.PrintStream(console, true))
        try {
            val live = Loopback(200, emptyMap())
            val dead = Loopback(200, emptyMap()).also { it.stop() }
            try {
                val urls = listOf(
                    live.url("/o/x?sig=$marker&ckWebAuthToken=$marker"),
                    dead.url("/o/x?sig=$marker"),
                    "https://exa mple.invalid:notaport/o/x?sig=$marker",
                    "nonsense://$marker",
                )
                for (u in urls) {
                    try {
                        runBlocking { transport().post(HttpRequest(u, mapOf("Authorization" to "Bearer $marker"), ByteArray(0), method = "GET", timeoutSeconds = 5)) }
                    } catch (e: Throwable) {
                        thrown += e
                    }
                }
            } finally {
                live.stop()
            }
        } finally {
            System.setOut(oldOut)
            System.setErr(oldErr)
            root.removeHandler(handler)
        }
        assertTrue(thrown.isEmpty(), "a request that cannot be sent is null, not an exception: " + thrown.map { it::class.simpleName })
        assertTrue(marker !in console.toString(), "the transport wrote the request's address or a header to the console")
        assertTrue(records.none { marker in it }, "the transport logged the request's address or a header: " + records.filter { marker in it }.map { it.replace(marker, "<marker>").take(160) })
    }

    /**
     * A server on this machine that answers one request with [first] and, after a pause, with [rest]. When there is no [rest] it says nothing
     * more, and it does not hang up either, unless [hangsUp]: only the caller can end the call. When it [neverStops], it goes on sending, a byte
     * every 100 ms, until the caller hangs up.
     */
    private class SlowServer(first: String, rest: String? = null, hangsUp: Boolean = false, neverStops: Boolean = false) : AutoCloseable {
        private val listener = ServerSocket(0, 1, InetAddress.getByName("127.0.0.1"))
        val url = "http://127.0.0.1:${listener.localPort}/o/bundle"

        /** Whether the caller is on the line: from its connection until it hangs up. */
        @Volatile
        var connected = false
            private set

        init {
            thread(isDaemon = true) {
                runCatching { // ends when the caller hangs up, or when the check closes the listener
                    listener.accept().use { s ->
                        connected = true
                        val asked = s.getInputStream().bufferedReader()
                        while (!asked.readLine().isNullOrEmpty()) Unit // the request's own lines, up to the blank one that ends them
                        s.getOutputStream().run { write(first.encodeToByteArray()); flush() }
                        if (rest != null) {
                            Thread.sleep(300)
                            s.getOutputStream().run { write(rest.encodeToByteArray()); flush() }
                        }
                        while (neverStops) { // a write fails once the caller has hung up
                            s.getOutputStream().run { write('.'.code); flush() }
                            Thread.sleep(100)
                        }
                        if (!hangsUp) while (asked.read() >= 0) Unit
                    }
                }
                connected = false
            }
        }

        override fun close() = listener.close()
    }

    /** The start of an answer that is not whole until "and half" has come. */
    private val partOfAnAnswer = "HTTP/1.1 200 OK\r\nContent-Length: 13\r\n\r\nhalf "

    /** What a call to [s] that may take one second gives; the check fails if it has not ended by itself long after that. */
    private fun callThatMayTakeASecond(transport: HttpTransport, s: SlowServer, what: String): HttpResponse? {
        var ended = false
        val r = runBlocking {
            withTimeoutOrNull(10.seconds) {
                transport.post(HttpRequest(s.url, emptyMap(), ByteArray(0), method = "GET", timeoutSeconds = 1)).also { ended = true }
            }
        }
        assertTrue(ended, "$what: a call that may take 1 s was still waiting after 10 s")
        return r
    }

    /** The call to [s] is no answer, and it is also hung up on: left open, its connection would go on taking in an answer that nobody waits for. */
    private fun assertGivenUp(transport: HttpTransport, s: SlowServer, what: String) {
        assertNull(callThatMayTakeASecond(transport, s, what), "$what: that is no answer")
        val until = System.nanoTime() + 5.seconds.inWholeNanoseconds
        while (s.connected && System.nanoTime() < until) Thread.sleep(10)
        assertFalse(s.connected, "$what: the call was given up, and its connection left open")
    }

    /**
     * A call ends at its time limit ([HttpRequest.timeoutSeconds]) wherever its server went silent: before the answer, or part way through it.
     * A client can hold to the first and miss the second: the JDK's own request timeout stops counting when the headers arrive, and on a
     * computer an answer that stopped after them was waited for without end (2026-12-28).
     */
    fun aCallWhoseServerGoesSilentIsGivenUpAtItsTimeLimit() {
        val transport = transport()
        // The control: a pause is not an end. The same answer, finished within the limit, comes whole.
        SlowServer(partOfAnAnswer, rest = "and half").use { s ->
            val r = runBlocking { transport.post(HttpRequest(s.url, emptyMap(), ByteArray(0), method = "GET")) }
            assertEquals("half and half", r?.body?.decodeToString())
        }
        for ((what, sent) in listOf("silent before its answer" to "", "silent part way through its answer" to partOfAnAnswer)) {
            SlowServer(sent).use { s -> assertGivenUp(transport, s, what) }
        }
    }

    /**
     * The limit is on the whole call and not on how long nothing comes: an answer that is still coming when it has passed is given up too. A
     * client can miss this one and hold to the others: iOS's own timeouts start again whenever data comes.
     */
    fun aCallWhoseAnswerIsStillComingIsGivenUpAtItsTimeLimit() {
        SlowServer("HTTP/1.1 200 OK\r\nContent-Length: 1000000\r\n\r\n", neverStops = true).use { s ->
            assertGivenUp(transport(), s, "still sending its answer")
        }
    }

    /** An answer whose connection is lost part way through it is no answer: neither the part that came, nor a call that never ends. */
    fun anAnswerCutOffPartWayIsNoAnswer() {
        SlowServer(partOfAnAnswer, hangsUp = true).use { s ->
            assertNull(callThatMayTakeASecond(transport(), s, "cut off part way through its answer"))
        }
    }

    fun noServerGivesNullNotAnException() {
        val s = Loopback(200, emptyMap())
        val url = s.url("/gone")
        s.stop()
        assertNull(runBlocking { transport().post(HttpRequest(url, emptyMap(), ByteArray(0), method = "DELETE", timeoutSeconds = 5)) })
    }
}
