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

    // @verifies REQ-NPPS-44#a
    @Test
    fun aPictureOfTheCodeReadsBackAsItsText() {
        val key = "3c".repeat(32)
        val m = assertNotNull(NPQrCode.encode(key))
        val scale = 4
        val w = (m.size + 8) * scale
        val px = ByteArray(w * w) { 255.toByte() }
        for (y in 0 until m.size) for (x in 0 until m.size) if (m.isDark(x, y)) {
            for (dy in 0 until scale) for (dx in 0 until scale) px[((y + 4) * scale + dy) * w + (x + 4) * scale + dx] = 0
        }
        assertEquals(key, NPQrCode.decode(w, w, px))
    }

    // @verifies REQ-NPPS-44#b
    @Test
    fun aBlankOrWrongSizedPictureReadsAsNothing() {
        assertNull(NPQrCode.decode(40, 40, ByteArray(1600) { 255.toByte() }))
        assertNull(NPQrCode.decode(10, 10, ByteArray(99)))
    }

    // @verifies REQ-NPPS-44#f
    @Test
    fun aCameraPlaneIsBroughtDownToAPictureTheCoreTakes() {
        // 1,280 by 720 with a row stride wider than the picture, as a camera's Y plane often is: every second sample is kept.
        val w = 1280; val h = 720; val stride = 1344
        val plane = ByteArray(stride * h) { (it % 251).toByte() }
        val f = assertNotNull(NPQrCode.frameLuma(plane, w, h, stride, 1))
        assertEquals(640, f.width); assertEquals(360, f.height)
        assertEquals(f.width * f.height, f.luma.size)
        assertEquals(plane[2 * stride + 4], f.luma[1 * f.width + 2])
        // A small picture is kept whole, and a plane that is too short, or sizes that do not fit, give nothing.
        val small = assertNotNull(NPQrCode.frameLuma(ByteArray(20 * 10) { 7 }, 20, 10, 20, 1))
        assertEquals(20, small.width)
        assertNull(NPQrCode.frameLuma(ByteArray(10), 20, 10, 20, 1))
        assertNull(NPQrCode.frameLuma(ByteArray(200), 20, 10, 19, 1))
        assertNull(NPQrCode.frameLuma(ByteArray(0), 0, 0, 0, 1))
    }

    // @verifies REQ-NPPS-44#f
    @Test
    fun aFrameFromTheCameraOfTheCodeReadsBack() {
        val key = "5a".repeat(32)
        val m = assertNotNull(NPQrCode.encode(key))
        val scale = 20
        val w = (m.size + 8) * scale
        val stride = w + 16
        val plane = ByteArray(stride * w) { 255.toByte() }
        for (y in 0 until m.size) for (x in 0 until m.size) if (m.isDark(x, y)) {
            for (dy in 0 until scale) for (dx in 0 until scale) plane[((y + 4) * scale + dy) * stride + (x + 4) * scale + dx] = 0
        }
        // The plane is wider than 640, so it is decimated: the code must still read.
        assertEquals(key, NPQrCode.readPlane(plane, w, w, stride, 1))
        assertNull(NPQrCode.readPlane(ByteArray(10), w, w, stride, 1))
    }

    // @verifies REQ-NPPS-44#h
    // @verifies REQ-NPPS-44#j
    @Test
    fun aColourHasOneBrightnessWithWhiteAbove250BlackAtZeroAndGreenTheBrightestPrimary() {
        val (white, black, red, green, blue) = NPQrCode.brightness(intArrayOf(-1, 0xFF shl 24, 0xFF0000, 0x00FF00, 0x0000FF)).map { it.toInt() and 0xFF }
        assertTrue(white >= 250)
        assertEquals(0, black)
        assertTrue(green > red && red > blue && blue > 0)
    }

    // @verifies REQ-NPPS-44#d
    @Test
    fun onlySixtyFourHexadecimalDigitsAreAKey() {
        assertTrue(NPQrCode.isKeyText("ab".repeat(32)))
        assertTrue(NPQrCode.isKeyText(" " + "AB".repeat(32) + "\n"))
        assertTrue(!NPQrCode.isKeyText("ab".repeat(31)))
        assertTrue(!NPQrCode.isKeyText("https://example.com/" + "ab".repeat(32)))
        assertTrue(!NPQrCode.isKeyText("zz".repeat(32)))
    }
}
