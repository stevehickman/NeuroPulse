package life.neurone.core.protocol

import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.npps.NppsCore

/**
 * A QR code for a short text (`REQ-NPPS-42`). The code is made once, in the core's `qrEncode`, so every platform draws the same
 * modules for the same text (`CLAUDE.md` §20). A screen only paints what it is given.
 */
object NPQrCode {
    /** The modules of a code: [rows] has [size] strings of [size] characters, `1` for a dark module. No quiet zone is included. */
    class Modules(val rows: List<String>) {
        val size: Int get() = rows.size
        fun isDark(x: Int, y: Int): Boolean = rows[y][x] == '1'
    }

    /** The modules for [text], or null when it is empty or too long for a code. */
    fun encode(text: String): Modules? {
        val answer = try {
            NppsCore.migration(buildJsonObject { put("op", "qrEncode"); put("text", text) })
        } catch (e: IllegalArgumentException) {
            return null
        }
        val rows = answer["rows"]?.jsonArray?.map { it.jsonPrimitive.content } ?: return null
        return Modules(rows)
    }

    /**
     * The text of the first code in a camera picture, or null when none reads or the picture is refused (`REQ-NPPS-44`).
     * [luma] is [width] * [height] brightness bytes, row by row (0 black, 255 white), at most 2,000,000 pixels. The text is
     * the platform camera's to offer to the trusted-keys field only; nothing is trusted by it.
     */
    fun decode(width: Int, height: Int, luma: ByteArray): String? {
        val hex = "0123456789abcdef"
        val digits = StringBuilder(luma.size * 2)
        for (b in luma) { val v = b.toInt() and 0xff; digits.append(hex[v shr 4]).append(hex[v and 15]) }
        val answer = try {
            NppsCore.migration(buildJsonObject { put("op", "qrDecode"); put("width", width); put("height", height); put("luma", digits.toString()) })
        } catch (e: IllegalArgumentException) {
            return null
        }
        return if (answer["found"]?.jsonPrimitive?.content == "true") answer["text"]?.jsonPrimitive?.content else null
    }

    /** The most pixels the core reads (`MAX_PIXELS` in `qr.rs`, `UC-257`). */
    const val MAX_PIXELS: Int = 2_000_000

    /** The widest picture a camera frame is brought down to before it is read: reading a frame of a camera's full size gains nothing and costs time (`UC-257`). */
    const val MAX_SCAN_WIDTH: Int = 640

    /**
     * The least time between two frames a scanner reads, in milliseconds. Five reads a second is enough to catch a code held up to the
     * camera and keeps the processor and the battery quiet (`UC-262`). One figure for every host.
     */
    const val MIN_GAP_MS: Long = 200

    /** A picture ready for [decode]: [luma] is [width] * [height] brightness bytes, row by row. */
    class Frame(val width: Int, val height: Int, val luma: ByteArray)

    /**
     * Brings a camera's brightness plane down to a picture [decode] takes (`REQ-NPPS-44` (f)). [plane] holds [width] by [height] samples
     * with [rowStride] bytes between rows and [pixelStride] between samples (a camera's Y plane has a pixel stride of 1, and a row
     * stride that may be wider than the picture). Every n-th sample of every n-th row is kept, n the least whole number that brings
     * the picture to [MAX_SCAN_WIDTH] wide, so the result is never over [MAX_PIXELS]. Null when the plane is empty or does not
     * hold what its sizes say.
     */
    fun frameLuma(plane: ByteArray, width: Int, height: Int, rowStride: Int, pixelStride: Int): Frame? {
        if (width <= 0 || height <= 0 || rowStride < width * pixelStride || pixelStride <= 0) return null
        if (plane.size < (height - 1) * rowStride + (width - 1) * pixelStride + 1) return null
        val step = (width + MAX_SCAN_WIDTH - 1) / MAX_SCAN_WIDTH
        val w = (width + step - 1) / step
        val h = (height + step - 1) / step
        if (w.toLong() * h > MAX_PIXELS) return null
        val out = ByteArray(w * h)
        for (y in 0 until h) {
            val row = y * step * rowStride
            for (x in 0 until w) out[y * w + x] = plane[row + x * step * pixelStride]
        }
        return Frame(w, h, out)
    }

    /**
     * The text of the first code in a camera's brightness plane, brought down first ([frameLuma], which says what the sizes mean), or null
     * when none reads or the plane does not hold what its sizes say. Every scanner reads a frame through this.
     */
    fun readPlane(plane: ByteArray, width: Int, height: Int, rowStride: Int = width, pixelStride: Int = 1): String? =
        frameLuma(plane, width, height, rowStride, pixelStride)?.let { decode(it.width, it.height, it.luma) }

    /**
     * One brightness byte for each colour of [argb] (`0xAARRGGBB`; alpha is not read), for a camera that gives colours and no brightness
     * plane. The weights are the Rec. 601 luma (77, 150, 29 of 256).
     */
    fun brightness(argb: IntArray): ByteArray = ByteArray(argb.size) {
        val p = argb[it]
        ((77 * ((p shr 16) and 0xFF) + 150 * ((p shr 8) and 0xFF) + 29 * (p and 0xFF)) shr 8).toByte()
    }

    /** True when [text] is what a creator's key code carries: 64 hexadecimal digits, which is what the trusted-keys field takes (`REQ-NPPS-44` (d)). */
    fun isKeyText(text: String): Boolean {
        val t = text.trim()
        return t.length == 64 && t.all { it in '0'..'9' || it in 'a'..'f' || it in 'A'..'F' }
    }
}
