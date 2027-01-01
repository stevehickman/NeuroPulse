package life.neurone.core.profile

import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * The patient salt card through the app's binding (`NP-FW-EMMC-002` §C.8.10). `common/testdata/salt-card-golden.json` is the shared
 * core's (`common/npps-core/tests/salt_card.rs`), so this binding reads the same card the core made.
 */
class NPSaltCardTest {
    private val golden: JsonObject =
        Json.parseToJsonElement(javaClass.getResourceAsStream("/salt-card-golden.json")!!.bufferedReader().readText()).jsonObject

    private fun bytes(hex: String) = ByteArray(hex.length / 2) { hex.substring(2 * it, 2 * it + 2).toInt(16).toByte() }
    private fun hex(b: ByteArray) = b.joinToString("") { ((it.toInt() and 0xff) + 0x100).toString(16).substring(1) }
    private fun field(name: String) = golden.getValue(name).jsonPrimitive.content

    // @verifies REQ-EMMC2-14#a
    @Test
    fun the_golden_card_offers_each_helmet_its_own_salts_in_order_and_none_for_another() {
        val session = NPSaltCard.Session(bytes(field("card")))
        for (h in golden.getValue("helmets").jsonArray.map { it.jsonObject }) {
            val (found, reason) = session.candidates(h.getValue("serial").jsonPrimitive.content)
            assertNull(reason)
            assertEquals(h.getValue("salts").jsonArray.map { it.jsonPrimitive.content }, found.map { hex(it.salt) })
            assertTrue(found.all { it.profileIdHex == h.getValue("profileId").jsonPrimitive.content })
        }
        val (none, reason) = session.candidates(field("absent"))
        assertTrue(none.isEmpty())
        assertEquals("no_entry", reason)
        assertEquals("SALT_CARD_NO_ENTRY", NPSaltCard.messageKey(reason!!))
    }

    // @verifies REQ-EMMC2-15#a
    @Test
    fun clearing_the_session_overwrites_the_card_and_every_salt_it_handed_out() {
        val card = bytes(field("card"))
        val session = NPSaltCard.Session(card)
        val serial = golden.getValue("helmets").jsonArray[1].jsonObject.getValue("serial").jsonPrimitive.content
        val (found, _) = session.candidates(serial)
        assertEquals(2, found.size)
        session.close()
        assertTrue(session.isCleared)
        assertTrue(card.all { it.toInt() == 0 }, "the card the session held is overwritten")
        assertTrue(found.all { c -> c.salt.all { it.toInt() == 0 } }, "every salt handed out is overwritten")
        assertEquals(emptyList<NPSaltCard.Candidate>() to "cleared", session.candidates(serial))
        assertNull(session.cardBytes())
    }

    // @verifies REQ-EMMC2-14#b
    @Test
    fun issue_record_a_create_print_and_scan_back() {
        var n = 0
        val issued = NPSaltCard.issue { count -> ByteArray(count) { (0x40 + it + n++).toByte() } }
        assertNotNull(issued.card)
        val serial = "a1".repeat(32)
        val salt = ByteArray(32) { (it * 3 + 1).toByte() }
        val made = NPSaltCard.edit(issued.card!!, NPSaltCard.Edit.RECORD_CREATED, serial, "d0".repeat(16), salt)
        assertEquals(1, made.entries)
        val again = NPSaltCard.edit(made.card!!, NPSaltCard.Edit.RECORD_CREATED, serial, "d0".repeat(16), salt)
        assertEquals("exists", again.reason)

        val qr = assertNotNull(NPSaltCard.qr(made.card!!))
        val scale = 4
        val w = (qr.size + 8) * scale
        val luma = ByteArray(w * w) { -1 }
        for (y in 0 until qr.size) for (x in 0 until qr.size) if (qr.isDark(x, y)) {
            for (dy in 0 until scale) for (dx in 0 until scale) luma[((y + 4) * scale + dy) * w + (x + 4) * scale + dx] = 0
        }
        val scanned = assertNotNull(NPSaltCard.scan(w, w, luma))
        assertContentEquals(made.card, scanned.card)
        assertNull(NPSaltCard.scan(8, 8, ByteArray(64) { -1 }))
        assertEquals("SALT_CARD_UNREADABLE", NPSaltCard.messageKey("malformed"))
        assertEquals("SALT_CARD_FULL", NPSaltCard.messageKey("full"))
    }
}
