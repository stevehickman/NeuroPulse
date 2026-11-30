package life.neurone.core.analytics

import life.neurone.core.ble.CharWindowReport
import life.neurone.core.ble.GattParser
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.protocol.GattSizes
import life.neurone.core.protocol.PersistedKeys
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * The helmet's report that its characterisation window has ended (CHAR_WINDOW, `REQ-FWHUB-99`) reaching the warranty owner's
 * record and making prompt 1 due (`REQ-SHDR-12` (a); `OI-NVRAM-26`). The bytes are the hub's wire value, read through the parser,
 * so a drift between the hub's encoding and the app's reading fails here as well as in the hub's own test.
 */
class CharacterisationWindowWiringTests {

    private class Rig {
        val records = WarrantyOwnerStore(InMemoryKeyValueStore())
        val gate = WarrantyAnalyticsGate(records)
        val char = CharacterisationEnrolmentGate(records, gate)
        val prompts = GeneralShdrConsentPrompts(records, gate)

        fun enrol(hub: String) {
            assertTrue(gate.grant(hub, 0))
            assertNotNull(char.grant(hub))
        }
    }

    private fun wire(programme: Int, state: Int) =
        byteArrayOf((programme and 0xFF).toByte(), (programme shr 8).toByte(), state.toByte())

    private val endedHere = wire(PersistedKeys.CURRENT_PROGRAMME_ID, GattSizes.CHAR_WINDOW_ENDED)

    // @verifies REQ-SHDR-12#a
    @Test
    fun theHubsEndedReportEndsTheEnrolmentAndPutsPromptOne() {
        val r = Rig()
        r.enrol(HUB)
        assertNull(r.prompts.due(HUB), "control: nothing is due while the window is open")

        assertTrue(CharacterisationWindowWiring.apply(GattParser.parseCharWindow(endedHere), HUB, r.char))
        assertFalse(r.char.isOpen(HUB), "the opt-in has turned from yes to no")
        assertTrue(r.char.windowEnded(HUB))
        val p = assertNotNull(r.prompts.due(HUB))
        assertEquals(GeneralConsentPromptKind.WINDOW_ENDED, p.kind)
        assertEquals(GeneralShdrContent.BASELINE, p.shown)
        assertTrue(r.gate.isOpen(HUB), "general consent is left exactly as it was")
    }

    // A report is read at every link; only the first one after the window closed changes anything, so prompt 1 is put once.
    // @verifies REQ-SHDR-12#a
    @Test
    fun aRepeatedReportActsOnce() {
        val r = Rig()
        r.enrol(HUB)
        val report = GattParser.parseCharWindow(endedHere)
        assertTrue(CharacterisationWindowWiring.apply(report, HUB, r.char))
        val p = assertNotNull(r.prompts.due(HUB))
        assertTrue(r.prompts.answer(HUB, p, GeneralConsentAnswer.KEEP))
        assertFalse(CharacterisationWindowWiring.apply(report, HUB, r.char), "a second report finds no enrolment to end")
        assertNull(r.prompts.due(HUB), "and the answered prompt is not put again")
    }

    // @verifies REQ-SHDR-12#a
    @Test
    fun notEndedAnotherProgrammeAMalformedValueOrNoHelmetChangeNothing() {
        val r = Rig()
        r.enrol(HUB)
        val cases = listOf(
            "not ended" to GattParser.parseCharWindow(wire(PersistedKeys.CURRENT_PROGRAMME_ID, GattSizes.CHAR_WINDOW_NOT_ENDED)),
            "another programme's end" to GattParser.parseCharWindow(wire(PersistedKeys.CURRENT_PROGRAMME_ID + 1, GattSizes.CHAR_WINDOW_ENDED)),
            "an undefined state byte" to GattParser.parseCharWindow(wire(PersistedKeys.CURRENT_PROGRAMME_ID, 2)),
            "a short value" to GattParser.parseCharWindow(endedHere.copyOf(2)),
            "a long value" to GattParser.parseCharWindow(endedHere + 0),
        )
        for ((what, report) in cases) {
            assertFalse(CharacterisationWindowWiring.apply(report, HUB, r.char), what)
            assertTrue(r.char.isOpen(HUB), "$what: the enrolment stands")
        }
        assertFalse(CharacterisationWindowWiring.apply(GattParser.parseCharWindow(endedHere), null, r.char), "no helmet named")
        assertTrue(r.char.isOpen(HUB))
        assertNull(r.prompts.due(HUB))
    }

    // An end is per helmet: the report the link to one helmet carries never ends another's enrolment.
    // @verifies REQ-SHDR-12#a
    @Test
    fun theReportEndsOnlyTheHelmetItCameFrom() {
        val r = Rig()
        r.enrol(HUB)
        r.enrol(OTHER)
        assertTrue(CharacterisationWindowWiring.apply(GattParser.parseCharWindow(endedHere), HUB, r.char))
        assertTrue(r.char.isOpen(OTHER))
        assertNull(r.prompts.due(OTHER))
    }

    // A helmet that was never enrolled has no window, so an end reported for it records nothing and asks nothing.
    // @verifies REQ-SHDR-12#e
    @Test
    fun anEndForAHelmetNeverEnrolledRecordsNothing() {
        val r = Rig()
        assertFalse(CharacterisationWindowWiring.apply(GattParser.parseCharWindow(endedHere), HUB, r.char), "never asked")
        assertTrue(r.gate.grant(HUB, 0))
        assertFalse(CharacterisationWindowWiring.apply(GattParser.parseCharWindow(endedHere), HUB, r.char), "never enrolled")
        assertFalse(r.char.windowEnded(HUB))
        assertNull(r.prompts.due(HUB))
    }

    // After the end, the helmet is never enrolled again in the same programme, whatever the owner does.
    // @verifies REQ-SHDR-12#f
    @Test
    fun anEndedWindowIsNeverReEnrolled() {
        val r = Rig()
        r.enrol(HUB)
        assertTrue(CharacterisationWindowWiring.apply(GattParser.parseCharWindow(endedHere), HUB, r.char))
        assertNull(r.char.grant(HUB))
        assertFalse(r.char.isOpen(HUB))
    }

    // @verifies REQ-SHDR-12#a
    @Test
    fun theParserReadsTheProgrammeLittleEndianAndTheState() {
        assertEquals(CharWindowReport(0x0102, true), GattParser.parseCharWindow(byteArrayOf(0x02, 0x01, 1)))
        assertEquals(CharWindowReport(1, false), GattParser.parseCharWindow(byteArrayOf(1, 0, 0)))
        assertEquals(3, GattSizes.CHAR_WINDOW_LEN)
    }

    private companion object {
        const val HUB = "AA:BB:CC:00:00:01"
        const val OTHER = "AA:BB:CC:00:00:02"
    }
}
