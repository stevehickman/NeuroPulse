package life.neurone.core.net

import kotlin.test.Test
import kotlin.test.assertFalse
import kotlin.test.assertTrue

/** The one host a test transport may reach over plain `http` (`SWR-MG-30` (f)): a loopback address written as a literal, never a name. */
class LoopbackLiteralTests {
    // @verifies SWR-MG-30#f
    @Test
    fun onlyALoopbackAddressWrittenAsALiteralIsOneAndNoNameOrLookalikeIs() {
        for (literal in listOf("127.0.0.1", "127.9.8.7", "127.255.255.255", "127.0.0.0", "::1", "[::1]")) {
            assertTrue(isLoopbackLiteral(literal), literal)
        }
        val others = listOf(
            null, "", "localhost", "LOCALHOST", "localhost.", "example.com", "127.0.0.1.example.com",
            "10.0.0.5", "0.0.0.0", "128.0.0.1", "::", "0:0:0:0:0:0:0:1", "[::1", "::1]",
            // Not literals, though some parsers read them as 127.0.0.1 and others as names to look up: refused, not guessed at.
            "127.1", "127.0.0.01", "0177.0.0.1", "127.0.0.256", "127.0.0.1.", "127..0.1", "127.0.0.-1", "127.0.0.+1", " 127.0.0.1", "127.0.0.1 ",
        )
        for (other in others) assertFalse(isLoopbackLiteral(other), other.toString())
    }
}
