package life.neurone.core.protocol

import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertIs
import kotlin.test.assertNotEquals
import kotlin.test.assertNull
import kotlin.test.assertTrue
import life.neurone.core.common.InMemoryKeyValueStore

/** Editing a shape clones it, and a draft whose shape stops fitting is flagged (`REQ-NPPS-38` (c), (d)). */
class NPShapeEditTests {

    private val swell = NPPulseShapeDefinition(name = "Slow swell", dutyPercent = 80.0, rampPercent = 40.0, curve = NPPulseShapeDefinition.CURVE_LINEAR)

    private fun library(): NPProtocolLibrary {
        val kv = InMemoryKeyValueStore()
        kv.putBoolean(NPProtocolLibrary.BIPA_ACCEPTED_KEY, true)
        return NPProtocolLibrary(kv)
    }

    // @verifies REQ-NPPS-38#d
    @Test
    fun editingAShapeClonesItAndLeavesTheOriginalAndRefusesAnEditThatChangesNothing() {
        val lib = library()
        lib.addUserPulseShape(swell)
        val originalHash = NPPulseShapes.hash(swell)
        val result = lib.editPulseShape("Slow swell", swell.copy(dutyPercent = 90.0), "Slower swell")
        assertIs<NPProtocolLibrary.ShapeEditResult.Cloned>(result)
        assertEquals("Slower swell", result.shape.name)
        assertNull(result.shape.signature)
        assertNull(result.shape.creatorKey)
        // The original is as it was; the clone has its own identity.
        val kept = lib.userPulseShapes.first { it.name == "Slow swell" }
        assertEquals(originalHash, NPPulseShapes.hash(kept))
        assertNotEquals(originalHash, NPPulseShapes.hash(result.shape))
        // A name already taken gets a number instead of overwriting anything.
        val again = lib.editPulseShape("Slow swell", swell.copy(dutyPercent = 85.0), "Slower swell")
        assertIs<NPProtocolLibrary.ShapeEditResult.Cloned>(again)
        assertNotEquals("Slower swell", again.shape.name)
        assertEquals(3, lib.userPulseShapes.size)
        // Nothing changes when no figure does.
        assertIs<NPProtocolLibrary.ShapeEditResult.Refused>(lib.editPulseShape("Slow swell", swell, "Same"))
        assertEquals(3, lib.userPulseShapes.size)
        assertIs<NPProtocolLibrary.ShapeEditResult.NotFound>(lib.editPulseShape("No such shape", swell))
    }

    // @verifies REQ-NPPS-38#c
    @Test
    fun aDraftWhoseShapeIsInactivatedIsFlaggedAndAClearedOneIsNot() {
        val lib = library()
        lib.addUserPulseShape(swell)
        val hash = NPPulseShapes.hash(swell)
        val params = NPAudioEntrainmentParams(isochronicTonesHz = 40.0, shape = "Slow swell", shapeHash = hash)
        val draft = NPProtocolDefinition(name = "Swell draft", modalities = listOf(NPProtocolModality(params = NPModalityParams.AudioEntrainment(params))))
        lib.save(NPProtocolEntry.Single(draft))
        val id = draft.id.toString()
        // Control: nothing is flagged while the shape is active.
        assertTrue(lib.shapeDraftErrors().none { it.protocolId == id })
        lib.setShapeActive("Slow swell", false)
        val flagged = lib.shapeDraftErrors().single { it.protocolId == id }
        assertEquals(NPProtocolLibrary.ShapeDraftError.Kind.INACTIVE, flagged.kind)
        // The draft is flagged, not re-pointed: it still names the shape.
        assertEquals("Slow swell", ((lib.userProtocols.first { it.id == draft.id } as NPProtocolEntry.Single).protocol.modalities[0].params as NPModalityParams.AudioEntrainment).params.shape)
        // Re-enabling clears it.
        lib.setShapeActive("Slow swell", true)
        assertTrue(lib.shapeDraftErrors().none { it.protocolId == id })
    }
}
