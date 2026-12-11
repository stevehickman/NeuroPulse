package life.neurone.core.protocol

import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * `sessions_per_week` and `course_weeks` (NP-NPPS-REF-001 §3) are carried by this app's protocol model, as the core already
 * carried them (`OI-NPPS-VNS-01` (c)). A model built without them used to write neither, so a protocol opened and saved in
 * the app lost its course. REQ-NPPS-49 (d): the model carries every field the protocol sets, and leaves an absent one absent.
 */
class NPPSCourseFieldTests {

    private fun protocol(header: String): NPProtocolDefinition {
        val text = "protocol \"course\" {\n    duration: 10m\n$header    vns_hrv {\n        frequency: 25Hz\n        intensity: 0.5mA\n    }\n}\n"
        return (NPPSParser.parse(text).single() as NPProtocolEntry.Single).protocol
    }

    // @verifies REQ-NPPS-49#d
    @Test fun aStatedCourseIsCarriedFromTheTextToTheModelAndBackToTheText() {
        val p = protocol("    sessions_per_week: 3\n    course_weeks: 6\n")
        assertEquals(3.0, p.sessionsPerWeek)
        assertEquals(6.0, p.courseWeeks)
        val text = NPPSSerializer().serialize(NPProtocolEntry.Single(p))
        assertTrue("sessions_per_week: 3" in text, text)
        assertTrue("course_weeks: 6" in text, text)
        // And back again: the written text reads to the same course.
        val again = (NPPSParser.parse(text).single() as NPProtocolEntry.Single).protocol
        assertEquals(3.0, again.sessionsPerWeek)
        assertEquals(6.0, again.courseWeeks)
    }

    // @verifies REQ-NPPS-49#d
    @Test fun anAbsentCourseStaysAbsent() {
        val p = protocol("")
        assertNull(p.sessionsPerWeek)
        assertNull(p.courseWeeks)
        val text = NPPSSerializer().serialize(NPProtocolEntry.Single(p))
        assertFalse("sessions_per_week" in text, text)
        assertFalse("course_weeks" in text, text)
    }

    // @verifies REQ-NPPS-49#d
    @Test fun aCountThatIsNotAPositiveWholeNumberReachesTheValidatorAsAuthored() {
        // Held as authored, never rounded by the model, so the core's validator sees 2.5 and refuses it.
        val p = protocol("    sessions_per_week: 2.5\n")
        assertEquals(2.5, p.sessionsPerWeek)
        val result = NPProtocolValidator(NPLimitsSet(name = "unlimited")).validate(p)
        assertTrue(result.errors.any { it.parameterKey == "sessionsPerWeek" }, result.errors.toString())
        assertFalse(result.errors.any { it.parameterKey == "courseWeeks" }, result.errors.toString())
    }
}
