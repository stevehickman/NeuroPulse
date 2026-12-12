package life.neurone.shared

import kotlinx.cinterop.ExperimentalForeignApi
import kotlinx.coroutines.runBlocking
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpResponse
import platform.Foundation.NSFileManager
import platform.Foundation.NSString
import platform.Foundation.NSTemporaryDirectory
import platform.Foundation.NSUTF8StringEncoding
import platform.Foundation.NSUUID
import platform.Foundation.stringWithContentsOfFile
import platform.posix.close
import platform.posix.dup
import platform.posix.dup2
import platform.posix.fclose
import platform.posix.fflush
import platform.posix.fileno
import platform.posix.fopen
import kotlin.test.Test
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
}
