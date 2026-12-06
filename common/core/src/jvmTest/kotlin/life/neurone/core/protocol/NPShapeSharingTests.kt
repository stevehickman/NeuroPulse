package life.neurone.core.protocol

import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue
import life.neurone.core.common.InMemoryKeyValueStore

/** Sharing a shape and importing one (`REQ-NPPS-41`), between two people's libraries. */
class NPShapeSharingTests {

    private fun library(): NPProtocolLibrary {
        val kv = InMemoryKeyValueStore()
        kv.putBoolean(NPProtocolLibrary.BIPA_ACCEPTED_KEY, true)
        return NPProtocolLibrary(kv)
    }

    private val swell = NPPulseShapeDefinition(name = "Slow swell", dutyPercent = 80.0, rampPercent = 40.0, curve = NPPulseShapeDefinition.CURVE_LINEAR, author = "Dr A")

    // @verifies REQ-NPPS-41#a
    @Test
    fun aSharedShapeIsSignedWithTheCreatorsKeyAndCarriesNoId() {
        val a = library()
        assertEquals(NPProtocolLibrary.ShapeResult.Saved, a.addUserPulseShape(swell))
        val text = a.shareShapeScript("Slow swell")
        assertNotNull(text)
        val shared = (NPPSParser.parse(text).single() as NPProtocolEntry.PulseShape).shape
        assertNull(shared.id)
        assertEquals(a.shapeTrust.creatorIdentity().first, shared.creatorKey)
        assertNotNull(shared.signature)
        // Control: no shape of that name is the person's, so nothing is written.
        assertNull(a.shareShapeScript("No such shape"))
        assertNull(a.shareShapeScript("Sine wave"))
    }

    // @verifies REQ-NPPS-41#b
    @Test
    fun importingShowsWhoMadeTheShapeAndSavesNothingUntilAccepted() {
        val a = library()
        a.addUserPulseShape(swell)
        val text = a.shareShapeScript("Slow swell")!!
        val b = library()
        val offers = b.previewShapeImport(text)
        assertEquals(1, offers.size)
        assertTrue(offers[0].check.accepted)
        assertEquals("unverified", offers[0].check.trust)
        assertEquals(a.shapeTrust.creatorIdentity().second, offers[0].check.fingerprint)
        assertTrue(b.userPulseShapes.isEmpty(), "a preview saves nothing")
        // Once the person trusts the creator, the same file names them.
        b.shapeTrust.trust(a.shapeTrust.creatorIdentity().first, "Dr A (clinic)")
        assertEquals("Dr A (clinic)", b.previewShapeImport(text)[0].check.trustedName)
        assertEquals(NPProtocolLibrary.ShapeResult.Saved, b.acceptShapeImport(offers[0].shape))
        // Forwarding keeps the creator: a third person sees the first person's key, not the sender's.
        val forwarded = (NPPSParser.parse(b.shareShapeScript("Slow swell")!!).single() as NPProtocolEntry.PulseShape).shape
        assertEquals(a.shapeTrust.creatorIdentity().first, forwarded.creatorKey)
    }

    // @verifies REQ-NPPS-41#c
    @Test
    fun anUnsignedAlteredOrDuplicateShapeIsRefused() {
        val a = library()
        a.addUserPulseShape(swell)
        val b = library()
        // Unsigned.
        val unsigned = b.previewShapeImport(NppsText.of(swell))
        assertFalse(unsigned[0].check.accepted)
        assertEquals(NPShapeTrust.ImportCheck.Refusal.UNSIGNED, unsigned[0].check.refusal)
        assertEquals(NPProtocolLibrary.ShapeResult.Refused, b.acceptShapeImport(swell))
        // Altered after signing.
        val signed = (NPPSParser.parse(a.shareShapeScript("Slow swell")!!).single() as NPProtocolEntry.PulseShape).shape
        assertEquals(NPProtocolLibrary.ShapeResult.Refused, b.acceptShapeImport(signed.copy(dutyPercent = 90.0)))
        // Control: the unaltered one is accepted, and a second copy under the same name is refused, not overwritten.
        assertEquals(NPProtocolLibrary.ShapeResult.Saved, b.acceptShapeImport(signed))
        assertEquals(NPProtocolLibrary.ShapeResult.NameTaken, b.acceptShapeImport(signed))
        assertTrue(b.previewShapeImport(a.shareShapeScript("Slow swell")!!)[0].nameTaken)
        assertEquals(1, b.userPulseShapes.size)
    }
}

/** A shape as the one-block `.npps` text the serializer writes. */
private object NppsText {
    fun of(shape: NPPulseShapeDefinition): String = NPPSSerializer().serialize(NPProtocolEntry.PulseShape(shape))
}
