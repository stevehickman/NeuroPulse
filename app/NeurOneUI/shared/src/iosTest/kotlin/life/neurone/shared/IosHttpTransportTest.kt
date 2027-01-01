package life.neurone.shared

import kotlinx.cinterop.ExperimentalForeignApi
import kotlinx.cinterop.alloc
import kotlinx.cinterop.convert
import kotlinx.cinterop.memScoped
import kotlinx.cinterop.ptr
import kotlinx.cinterop.reinterpret
import kotlinx.cinterop.sizeOf
import kotlinx.cinterop.value
import kotlinx.coroutines.runBlocking
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpResponse
import platform.Foundation.NSFileManager
import platform.Foundation.NSString
import platform.Foundation.NSTemporaryDirectory
import platform.Foundation.NSUTF8StringEncoding
import platform.Foundation.NSUUID
import platform.Foundation.stringWithContentsOfFile
import platform.posix.AF_INET
import platform.posix.F_SETFL
import platform.posix.O_NONBLOCK
import platform.posix.SOCK_STREAM
import platform.posix.accept
import platform.posix.bind
import platform.posix.close
import platform.posix.dup
import platform.posix.dup2
import platform.posix.fclose
import platform.posix.fcntl
import platform.posix.fflush
import platform.posix.fileno
import platform.posix.fopen
import platform.posix.getsockname
import platform.posix.listen
import platform.posix.memset
import platform.posix.sockaddr_in
import platform.posix.socket
import platform.posix.socklen_tVar
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNull
import kotlin.test.assertTrue

// SWR-MG-30 (e) on iOS (OI-PRIV-15 (ii)): the contract line on HttpTransport, put to IosHttpTransport as HttpTransportChecks puts it to
// the desktop, Android and live-test transports. A request that cannot be sent is no answer and never an exception, and nothing the
// process writes to its standard output or error holds the request's address or a header. The check sees the two descriptors only, not
// the system's unified log, as the JVM check sees the console and java.util.logging and no other logging library.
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

    /** A TCP listener on 127.0.0.1 that accepts nothing until asked, and then only counts what connected. */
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

        /** How many connections were made since the last call; each is taken and closed. */
        fun connections(): Int {
            var n = 0
            while (true) {
                val c = accept(fd, null, null)
                if (c < 0) return n
                close(c)
                n++
            }
        }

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
}
