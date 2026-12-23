package life.neurone.desktop

import java.awt.image.BufferedImage
import kotlin.test.Test
import kotlin.test.assertEquals

class DesktopQrScannerTest {

    // @verifies REQ-NPPS-44#h
    @Test
    fun brightnessIsOneByteForEachPixelWithWhiteAbove250AndBlackAtZero() {
        val image = BufferedImage(2, 1, BufferedImage.TYPE_INT_RGB)
        image.setRGB(0, 0, 0xFFFFFF)
        image.setRGB(1, 0, 0x000000)
        val luma = DesktopQrScanner.brightness(image)
        assertEquals(2, luma.size)
        assert((luma[0].toInt() and 0xFF) >= 250)
        assertEquals(0, luma[1].toInt())
    }
}
