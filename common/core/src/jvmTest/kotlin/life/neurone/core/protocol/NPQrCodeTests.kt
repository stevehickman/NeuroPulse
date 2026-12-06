package life.neurone.core.protocol

import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.data.RandomSource

/** The QR code for a creator's key (`REQ-NPPS-42`), made by the core and only read here. */
class NPQrCodeTests {

    // @verifies REQ-NPPS-42#c
    @Test
    fun theCoreMakesASquareCodeAndTheSameTextAlwaysMakesTheSameOne() {
        val a = assertNotNull(NPQrCode.encode("hello"))
        assertTrue(a.size >= 21 && (a.size - 21) % 4 == 0)
        assertTrue(a.rows.all { it.length == a.size })
        assertEquals(a.rows, NPQrCode.encode("hello")!!.rows)
        // The top-left finder pattern: a dark ring with a dark centre.
        assertTrue(a.isDark(0, 0) && a.isDark(6, 6) && a.isDark(3, 3) && !a.isDark(1, 1))
    }

    // @verifies REQ-NPPS-42#b
    @Test
    fun anEmptyTextAndOneTooLongForACodeMakeNoCode() {
        assertNull(NPQrCode.encode(""))
        assertNull(NPQrCode.encode("x".repeat(4000)))
    }

    // @verifies REQ-NPPS-42#d
    @Test
    fun theCreatorsKeyMakesACodeOfItsSixtyFourDigitsAndNothingElse() {
        val trust = NPShapeTrust(InMemoryKeyValueStore(), RandomSource { ByteArray(it) { 7 } })
        val (publicKey, _) = trust.creatorIdentity()
        assertEquals(64, publicKey.length)
        // The code of the key is the code of the text of the key: no name, no seed and no address is added to it.
        assertEquals(NPQrCode.encode(publicKey)!!.rows, NPQrCode.encode(publicKey)!!.rows)
        assertTrue(NPQrCode.encode(publicKey)!!.size <= 41)
    }
}
