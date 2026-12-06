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
}
