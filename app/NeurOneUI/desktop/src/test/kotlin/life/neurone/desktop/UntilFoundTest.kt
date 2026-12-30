package life.neurone.desktop

import kotlin.test.Test
import kotlin.test.assertEquals

class UntilFoundTest {
    // The credential store fails its check while the keychain is locked, and the app says to try the clear again.
    // @verifies SWR-MG-08
    @Test
    fun whatWasNotThereIsLookedForAgainUntilItIsFound() {
        var looked = 0
        val store by UntilFound { "the credential store".takeIf { ++looked == 3 } }
        assertEquals(listOf(null, null, "the credential store", "the credential store"), List(4) { store })
        assertEquals(3, looked)
    }
}
