package life.neurone.shared

import kotlinx.cinterop.ByteVar
import kotlinx.cinterop.ExperimentalForeignApi
import kotlinx.cinterop.IntVar
import kotlinx.cinterop.addressOf
import kotlinx.cinterop.alloc
import kotlinx.cinterop.allocArray
import kotlinx.cinterop.convert
import kotlinx.cinterop.memScoped
import kotlinx.cinterop.ptr
import kotlinx.cinterop.readBytes
import kotlinx.cinterop.reinterpret
import kotlinx.cinterop.sizeOf
import kotlinx.cinterop.usePinned
import kotlinx.cinterop.value
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import kotlinx.coroutines.runBlocking
import kotlinx.coroutines.withTimeoutOrNull
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpResponse
import platform.Foundation.NSFileManager
import platform.Foundation.NSString
import platform.Foundation.NSTemporaryDirectory
import platform.Foundation.NSUTF8StringEncoding
import platform.Foundation.NSUUID
import platform.Foundation.stringWithContentsOfFile
import platform.posix.AF_INET
import platform.posix.EAGAIN
import platform.posix.F_SETFL
import platform.posix.O_NONBLOCK
import platform.posix.SOCK_STREAM
import platform.posix.SOL_SOCKET
import platform.posix.SO_NOSIGPIPE
import platform.posix.accept
import platform.posix.bind
import platform.posix.close
import platform.posix.dup
import platform.posix.dup2
import platform.posix.errno
import platform.posix.fclose
import platform.posix.fcntl
import platform.posix.fflush
import platform.posix.fileno
import platform.posix.fopen
import platform.posix.getsockname
import platform.posix.listen
import platform.posix.memset
import platform.posix.recv
import platform.posix.send
import platform.posix.setsockopt
import platform.posix.sockaddr_in
import platform.posix.socket
import platform.posix.socklen_tVar
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue
import kotlin.time.Duration.Companion.seconds

// SWR-MG-30 (e) on iOS (OI-PRIV-15 (ii)): the contract line on HttpTransport, put to IosHttpTransport as HttpTransportChecks puts it to
// the desktop, Android and live-test transports. A request that cannot be sent is no answer and never an exception, and nothing the
// process writes to its standard output or error holds the request's address or a header. The check sees the two descriptors only, not
// the system's unified log, as the JVM check sees the console and java.util.logging and no other logging library.
// SWR-MG-21 (f) on iOS: a call ends at its time limit whatever its server does, as HttpTransportChecks has it of the other transports.
// Runs on the iOS simulator only (:shared:iosSimulatorArm64Test, the kotlin-ios-ci workflow).
@OptIn(ExperimentalForeignApi::class)
class IosHttpTransportTest {
    private val marker = "np-contract-marker-4f1c"

    /** The requests that cannot be sent: each carries [marker] in its address and in a header. */
    private val unsendable = listOf(
        "https://exa mple.invalid/?k=$marker", // not an address NSURL takes: a space in the host
        "nonsense://example.invalid/?k=$marker", // a scheme the session has no protocol for
        "https://127.0.0.1:1/?k=$marker", // a loopback port nothing listens on
        "http://127.0.0.1:1/?k=$marker", // the same in plain http, whatever the platform makes of it
    )

    /** Runs [block] with the standard output and error written to a file, and gives back what was written there. */
    private fun <T> capturingConsole(block: () -> T): Pair<T, String> {
        val path = NSTemporaryDirectory() + "np-transport-" + NSUUID().UUIDString + ".txt"
        val file = fopen(path, "w") ?: error("no temporary file")
        fflush(null)
        val savedOut = dup(1)
        val savedErr = dup(2)
        dup2(fileno(file), 1)
        dup2(fileno(file), 2)
        val result = try {
            block()
        } finally {
            fflush(null)
            dup2(savedOut, 1)
            dup2(savedErr, 2)
            close(savedOut)
            close(savedErr)
            fclose(file)
        }
        val written = NSString.stringWithContentsOfFile(path, NSUTF8StringEncoding, null) ?: ""
        NSFileManager.defaultManager.removeItemAtPath(path, null)
        return result to written
    }

    // @verifies SWR-MG-30#e
    @Test
    fun aRequestThatCannotBeSentIsNoAnswerNeverAnExceptionAndItsAddressIsNotWrittenOut() {
        val transport = IosHttpTransport()
        val (answers, console) = capturingConsole {
            unsendable.map { url ->
                runCatching {
                    runBlocking { transport.post(HttpRequest(url, mapOf("Authorization" to "Bearer $marker"), ByteArray(0), "POST", 5)) }
                }
            }
        }
        answers.forEachIndexed { i, outcome ->
            assertTrue(outcome.isSuccess, "request $i threw ${outcome.exceptionOrNull()?.let { it::class.simpleName }}")
            assertNull(outcome.getOrNull() as HttpResponse?, "request $i was answered")
            val message = outcome.exceptionOrNull()?.message.orEmpty()
            assertFalse(marker in message, "request $i surfaced its address")
        }
        assertFalse(marker in console, "the address or a header was written to the standard output or error")
    }

    /** The server's end of a connection. Like [Listener], it never waits: a test and its server take turns on one thread. */
    private class Connection(private val fd: Int) {
        init {
            fcntl(fd, F_SETFL, O_NONBLOCK)
            // Otherwise a send to a caller that has hung up ends the whole test process with a signal.
            memScoped {
                val on = alloc<IntVar>()
                on.value = 1
                setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, on.ptr, sizeOf<IntVar>().convert())
            }
        }

        /** What came since the last call, which may be nothing; null when the caller has hung up. */
        fun received(): String? = memScoped {
            val buffer = allocArray<ByteVar>(4096)
            val n = recv(fd, buffer, 4096.convert(), 0).toInt()
            when {
                n > 0 -> buffer.readBytes(n).decodeToString()
                n < 0 && errno == EAGAIN -> ""
                else -> null
            }
        }

        /** Sends [text]; false when the caller has hung up. */
        fun sent(text: String): Boolean {
            val bytes = text.encodeToByteArray()
            return bytes.usePinned { send(fd, it.addressOf(0), bytes.size.convert(), 0) } >= 0
        }

        fun hangUp() {
            close(fd)
        }
    }

    /** A TCP listener on 127.0.0.1 that accepts nothing until asked. */
    private class Listener {
        private val fd: Int = socket(AF_INET, SOCK_STREAM, 0).also { check(it >= 0) { "no socket" } }
        val port: Int = memScoped {
            val addr = alloc<sockaddr_in>()
            memset(addr.ptr, 0, sizeOf<sockaddr_in>().convert())
            addr.sin_len = sizeOf<sockaddr_in>().convert()
            addr.sin_family = AF_INET.convert()
            addr.sin_port = 0.convert() // any free port
            addr.sin_addr.s_addr = 0x0100007Fu // 127.0.0.1 in network byte order, as this little-endian target stores it
            check(bind(fd, addr.ptr.reinterpret(), sizeOf<sockaddr_in>().convert()) == 0) { "bind" }
            check(listen(fd, 8) == 0) { "listen" }
            val length = alloc<socklen_tVar>()
            length.value = sizeOf<sockaddr_in>().convert()
            check(getsockname(fd, addr.ptr.reinterpret(), length.ptr) == 0) { "getsockname" }
            val raw = addr.sin_port.toInt()
            ((raw and 0xff) shl 8) or ((raw shr 8) and 0xff) // network to host byte order, on this little-endian target
        }

        init {
            fcntl(fd, F_SETFL, O_NONBLOCK)
        }

        /** The next connection that was made, or null when none is waiting. */
        fun next(): Connection? = accept(fd, null, null).takeIf { it >= 0 }?.let(::Connection)

        /** How many connections were made since the last call; each is taken and closed. */
        fun connections(): Int = generateSequence { next() }.onEach { it.hangUp() }.count()

        fun stop() {
            close(fd)
        }
    }

    // @verifies SWR-MG-30#h
    @Test
    fun plainHttpIsNeverSentNotEvenToAListenerOnThisMachine() {
        val listener = Listener()
        try {
            val transport = IosHttpTransport()
            val plain = listOf("http://127.0.0.1:${listener.port}/?k=$marker", "HTTP://127.0.0.1:${listener.port}/?k=$marker", "http://localhost:${listener.port}/?k=$marker")
            for (url in plain) {
                assertNull(runBlocking { transport.post(HttpRequest(url, emptyMap(), ByteArray(0), "GET", 2)) }, "plain request ${plain.indexOf(url)} was answered")
            }
            assertEquals(0, listener.connections(), "a plain request connected: it was handed to the session")
            // The control: the same request over https does connect (and gets no answer, since nothing there speaks TLS), so the
            // listener would have seen a plain one had it been sent.
            assertNull(runBlocking { transport.post(HttpRequest("https://127.0.0.1:${listener.port}/", emptyMap(), ByteArray(0), "GET", 2)) })
            assertTrue(listener.connections() >= 1, "the https control never reached the listener, so the plain check shows nothing")
        } finally {
            listener.stop()
        }
    }

    /** The transport the checks below put to a server on this machine: it differs from the app's only in also sending plain `http` to a loopback literal. */
    private fun testsVariant() = IosHttpTransport(pinnedHost = null, pins = emptySet(), plainHttpToLoopback = true)

    // @verifies SWR-MG-30#f
    @Test
    fun theTestsVariantSendsPlainHttpToALoopbackLiteralOnlyAndNeverToAName() {
        val listener = Listener()
        try {
            val variant = testsVariant()
            // localhost resolves to this machine today, which is not a promise about where the next request goes: a name is refused.
            for (host in listOf("localhost", "example.invalid")) {
                assertNull(runBlocking { variant.post(HttpRequest("http://$host:${listener.port}/", emptyMap(), ByteArray(0), "GET", 2)) }, host)
            }
            assertEquals(0, listener.connections(), "a plain request to a name connected")
            assertNull(runBlocking { variant.post(HttpRequest("http://127.0.0.1:${listener.port}/", emptyMap(), ByteArray(0), "GET", 2)) })
            assertTrue(listener.connections() >= 1, "a plain request to the loopback literal never reached the listener")
        } finally {
            listener.stop()
        }
    }

    /**
     * Answers the next call to [listener] with [pieces], one every 100 ms, and then says nothing more. It does not hang up either, unless
     * [hangsUp]: only the caller can end the call.
     */
    private suspend fun answer(listener: Listener, pieces: Sequence<String>, hangsUp: Boolean) {
        var caller = listener.next()
        while (caller == null) {
            delay(10)
            caller = listener.next()
        }
        try {
            var asked = ""
            while (!asked.endsWith("\r\n\r\n")) { // the request's own lines, up to the blank one that ends them
                asked += caller.received() ?: return
                delay(10)
            }
            for (piece in pieces) {
                if (!caller.sent(piece)) return
                delay(100)
            }
            while (!hangsUp && caller.received() != null) delay(10)
        } finally {
            caller.hangUp()
        }
    }

    /**
     * What a call that may take [limit] seconds gives when it is answered with [pieces] (see [answer]). The check fails if the call has not ended
     * by itself long after that, and if it has ended but not hung up: left open, its connection would go on taking in an answer that nobody
     * waits for.
     */
    private fun called(what: String, pieces: Sequence<String>, limit: Int = 1, hangsUp: Boolean = false): HttpResponse? = runBlocking {
        val listener = Listener()
        try {
            val server = launch { answer(listener, pieces, hangsUp) }
            var ended = false
            val answer = withTimeoutOrNull(10.seconds) {
                testsVariant().post(HttpRequest("http://127.0.0.1:${listener.port}/o/bundle", emptyMap(), ByteArray(0), "GET", limit)).also { ended = true }
            }
            assertTrue(ended, "$what: a call that may take $limit s was still waiting after 10 s")
            assertNotNull(withTimeoutOrNull(5.seconds) { server.join() }, "$what: the call was given up, and its connection left open")
            answer
        } finally {
            listener.stop()
        }
    }

    /** The start of an answer that is not whole until "and half" has come. */
    private val partOfAnAnswer = "HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nContent-Length: 13\r\n\r\nhalf "

    // @verifies SWR-MG-21#f
    @Test
    fun aCallWhoseServerGoesSilentIsGivenUpAtItsTimeLimit() {
        assertNull(called("silent before its answer", emptySequence()))
        assertNull(called("silent part way through its answer", sequenceOf(partOfAnAnswer)))
    }

    // @verifies SWR-MG-21#f
    @Test
    fun aCallWhoseAnswerIsStillComingIsGivenUpAtItsTimeLimit() {
        // The control: an answer that comes a little at a time comes whole, when it has all come within the limit.
        val slow = called("a slow answer", sequenceOf(partOfAnAnswer, "and ", "half"), limit = 5, hangsUp = true)
        assertEquals("half and half", slow?.body?.decodeToString())
        // One byte every 100 ms, so the answer is never silent for long, and never whole.
        val endless = sequenceOf("HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nContent-Length: 1000000\r\n\r\n") + generateSequence { "." }
        assertNull(called("still sending its answer", endless))
    }

    // @verifies SWR-MG-21#f
    @Test
    fun anAnswerCutOffPartWayIsNoAnswer() {
        assertNull(called("cut off part way through its answer", sequenceOf(partOfAnAnswer), hangsUp = true))
    }
}
