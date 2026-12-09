package life.neurone.core.analytics

import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNull
import kotlin.test.assertTrue
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.protocol.NPProtocolLibrary

/** The owner's offering of pulse shapes (`REQ-NPPS-40`), beside the offering of protocols (`WarrantyOwnerOfferedTests`). */
class WarrantyOwnerShapesTests {

    private val helmetA = "AA:BB:CC:00:00:01"
    private val helmetB = "AA:BB:CC:00:00:02"

    private class Rig {
        val kv = InMemoryKeyValueStore()
        val owner = WarrantyOwnerStore(kv)
        var connected: String? = null
        val library: NPProtocolLibrary

        init {
            kv.putBoolean(NPProtocolLibrary.BIPA_ACCEPTED_KEY, true)
            library = NPProtocolLibrary(kv, ownerWithdrawnShapes = { owner.withdrawnShapes(connected) })
        }
    }

    // @verifies REQ-NPPS-40#a
    @Test
    fun theOwnersWithdrawnShapesAreKeptPerHelmetAndNeverInThePersonsKeys() {
        val r = Rig()
        val before = r.kv.getString(WarrantyOwnerStore.RECORDS_KEY)
        r.owner.setShapeOffered(helmetA, "Sine wave", false)
        assertEquals(setOf("Sine wave"), r.owner.withdrawnShapes(helmetA))
        assertTrue(r.owner.withdrawnShapes(helmetB).isEmpty())
        assertTrue(r.owner.withdrawnShapes(null).isEmpty())
        // Nothing of the person's changed: the library's own keys are untouched.
        listOf(NPProtocolLibrary.USER_PROTOCOLS_KEY, NPProtocolLibrary.INACTIVE_SHAPES_KEY).forEach { assertNull(r.kv.getString(it), it) }
        // Offering it again clears it, and a record that withdraws nothing is the v4 line it always was.
        r.owner.setShapeOffered(helmetA, "Sine wave", true)
        assertTrue(r.owner.withdrawnShapes(helmetA).isEmpty())
        assertTrue(r.kv.getString(WarrantyOwnerStore.RECORDS_KEY) != before)
        assertFalse(r.owner.record(helmetA)!!.let { it.withdrawnShapes.isNotEmpty() })
    }

    // @verifies REQ-NPPS-40#b
    @Test
    fun aShapeNotOfferedOrInactiveOrMissingCannotBeNamedAndTheLibrarySaysWhich() {
        val r = Rig()
        r.connected = helmetA
        // Control: a shipped shape is pickable.
        assertNull(r.library.shapePickRefusal("Sine wave"))
        r.owner.setShapeOffered(helmetA, "Sine wave", false)
        assertEquals("not_offered", r.library.shapePickRefusal("Sine wave"))
        // Another helmet offers it.
        r.connected = helmetB
        assertNull(r.library.shapePickRefusal("Sine wave"))
        r.library.setShapeActive("Square wave", false)
        assertEquals("inactive", r.library.shapePickRefusal("Square wave"))
        assertEquals("missing", r.library.shapePickRefusal("No such shape"))
        // Re-enabling it makes it pickable again.
        r.library.setShapeActive("Square wave", true)
        assertNull(r.library.shapePickRefusal("Square wave"))
        assertTrue(r.library.pickableShapes.any { it.name == "Square wave" })
    }
}
