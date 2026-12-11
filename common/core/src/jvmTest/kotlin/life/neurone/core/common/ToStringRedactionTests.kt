package life.neurone.core.common

import kotlinx.datetime.LocalDate
import life.neurone.core.migration.PairingOffer
import life.neurone.core.models.CervicalFaultLedger
import life.neurone.core.models.CervicalFaultRecord
import life.neurone.core.models.CervicalFaultStatus
import life.neurone.core.models.CervicalPadStatus
import life.neurone.core.models.ClinicianConsentGrant
import life.neurone.core.models.ClinicianUseCaseTier
import life.neurone.core.models.HRVData
import life.neurone.core.models.ResearchCategory
import life.neurone.core.models.ResearchConsentState
import life.neurone.core.models.SessionState
import life.neurone.core.models.StudyInvitation
import life.neurone.core.models.StudyParticipationRecord
import life.neurone.core.models.UHDRElement
import life.neurone.core.research.ResearchSuggestion
import life.neurone.core.session.AdaptTrigger
import life.neurone.core.session.AdaptationEvent
import life.neurone.core.session.CompletedSessionSummary
import life.neurone.core.session.SessionRecord
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertTrue

/**
 * A value that holds a secret or UHDR does not print it (`SWR-MG-28` (f)). No host logs these today; a generated `toString`
 * is how one would start to without anyone deciding it, through a log line, an exception message or a string template.
 */
class ToStringRedactionTests {

    // @verifies SWR-MG-28#f
    @Test
    fun aPairingOfferPrintsItsLifeAndItsTriesAndNotItsCode() {
        val offer = PairingOffer(code = "48151623", expiresAt = 1_700_000_120, triesLeft = 3)
        val text = "$offer"
        assertFalse(text.contains("48151623"), text)
        assertEquals("PairingOffer(code=<redacted>, expiresAt=1700000120, triesLeft=3)", text)
        // The same through a collection and a copy, which format their elements with toString.
        assertFalse(listOf(offer, offer.copy(triesLeft = 2)).toString().contains("48151623"))
        // The code is still there to be shown and served, and equality still sees it.
        assertEquals("48151623", offer.code)
        assertTrue(offer != offer.copy(code = "00000000"))
    }

    // @verifies SWR-MG-28#f
    @Test
    fun aSessionRecordAndASummaryPrintNothingAboutThePerson() {
        val record = SessionRecord(
            id = "record-7f3a", protocolName = "Evening wind-down", sessionDay = "2026-03-09", insertionIndex = 4,
            durationSeconds = 1234.0, averageCoherenceScore = 6.25f, rmssdMilliseconds = 47, impedancePassCount = 7, edfSessionId = 1_741_500_000_123,
        )
        val summary = CompletedSessionSummary.fromRecord(record)
        for (text in listOf(record.toString(), summary.toString(), listOf(record).toString(), "failed for $summary")) {
            for (leak in listOf("Evening", "2026-03-09", "6.25", "47", "1234", "1741500000123", "record-7f3a")) {
                assertFalse(text.contains(leak), "'$leak' is printed: $text")
            }
        }
        assertEquals("SessionRecord(<redacted>)", record.toString())
        assertEquals("CompletedSessionSummary(<redacted>)", summary.toString())
        // What the screens read is unchanged.
        assertEquals(47, summary.rmssdMilliseconds)
        assertEquals(LocalDate(2026, 3, 9), summary.completedAt)
    }

    // @verifies SWR-MG-28#f
    @Test
    fun anAdaptationEventPrintsNeitherItsTriggerNorItsValues() {
        val event = AdaptationEvent(
            sessionOffsetMs = 61_000, trigger = AdaptTrigger.HRV_COHERENCE_LOW, modType = 5, paramId = 2,
            valueBeforeX100 = 4321, valueAfterX100 = 5678, confidencePct = 91,
        )
        val summary = CompletedSessionSummary(
            protocolName = "p", completedAt = LocalDate(2026, 3, 9), durationSeconds = 1, averageCoherenceScore = null,
            rmssdMilliseconds = null, impedancePassCount = 0, adaptationEvents = listOf(event),
        )
        for (text in listOf(event.toString(), listOf(event).toString(), summary.toString())) {
            for (leak in listOf("HRV", "4321", "5678", "61000", "91")) {
                assertFalse(text.contains(leak), "'$leak' is printed: $text")
            }
        }
        assertEquals("AdaptationEvent(<redacted>)", event.toString())
        assertEquals(4321, event.valueBeforeX100)
    }

    // @verifies SWR-MG-28#f
    @Test
    fun theSessionStateAndTheHeartRateVariabilityItHoldsPrintNothingOfThePerson() {
        val hrv = HRVData(coherenceScore = 6.25f, rmssdMilliseconds = 47)
        val state = SessionState.EMPTY.copy(epoch = 1_741_500_123L, hrv = hrv, impedancePassFlags = 0x5a)
        for (text in listOf(hrv.toString(), state.toString(), listOf(state).toString(), "failed for $state")) {
            for (leak in listOf("6.25", "47", "1741500123", "90")) assertFalse(text.contains(leak), "'$leak' is printed: $text")
        }
        assertEquals("HRVData(<redacted>)", hrv.toString())
        assertEquals("SessionState(<redacted>)", state.toString())
        assertEquals(47, state.hrv!!.rmssdMilliseconds)
    }

    // @verifies SWR-MG-28#f
    @Test
    fun theConsentStateTheGrantTheInvitationAndTheParticipationPrintNeitherNamesNorCategories() {
        val consent = ResearchConsentState(contactConsentGranted = true, contactMethod = "someone@example.org", blanketConsentWithdrawnAt = "2026-03-09#000001")
        val grant = ClinicianConsentGrant(
            id = "grant-1", clinicianName = "Dr Example Name", clinicianOrganization = "Example Clinic", tier = ClinicianUseCaseTier.entries.first(), grantedAtDay = "2026-03-09",
        )
        val invitation = StudyInvitation(
            studyId = "study-1", studyTitle = "A study of sleep", researchCategories = ResearchCategory.entries.take(1), approvedElements = setOf(UHDRElement.entries.first()),
            descriptorHash = "abcdef", kAnonymity = 10, dateRoundingDays = 7, posture = StudyInvitation.Posture.entries.first(), receivedOnDay = "2026-03-09",
        )
        val participation = StudyParticipationRecord(id = "p-1", studyId = "study-1", descriptorHash = "abcdef", enrolledOnDay = "2026-03-09", extractBytes = 4096)
        for (v in listOf<Any>(consent, grant, invitation, participation)) {
            for (text in listOf(v.toString(), listOf(v).toString())) {
                for (leak in listOf("someone@example.org", "Example Name", "Example Clinic", "A study of sleep", "2026-03-09", "4096", "abcdef")) {
                    assertFalse(text.contains(leak), "'$leak' is printed: $text")
                }
            }
        }
        assertEquals("ResearchConsentState(<redacted>)", consent.toString())
        assertEquals("someone@example.org", consent.contactMethod)
    }

    // @verifies SWR-MG-28#f
    @Test
    fun theCervicalStatusesAndTheResearchSuggestionPrintNothingOfThePerson() {
        val pads = CervicalPadStatus(listOf(CervicalPadStatus.NeckSide.LEFT), CervicalPadStatus.Check.MID_SESSION)
        val record = CervicalFaultRecord(sessionId = "9f1c4e07d28831b56ae0137c5502fb4d", kind = CervicalFaultRecord.Kind.entries.first())
        val faults = CervicalFaultStatus(CervicalFaultStatus.ReenableState.LOCKOUT, listOf(record), userBlocked = true, outstanding = true, reportValid = true)
        val ledger = CervicalFaultLedger().acknowledge(listOf(record))
        val suggestion = ResearchSuggestion(title = "Sleep and breathing", body = "A body of text", categories = ResearchCategory.entries.take(1), submittedAtDay = "2026-03-09", authorDeviceToken = "tok", pledgeAmount = 25)
        for (v in listOf<Any>(pads, record, faults, ledger, ledger.sessions.single(), suggestion)) {
            for (text in listOf(v.toString(), listOf(v).toString())) {
                for (leak in listOf("LEFT", "9f1c4e07", "LOCKOUT", "true", "Sleep and breathing", "A body of text", "2026-03-09", "25")) {
                    assertFalse(text.contains(leak), "'$leak' is printed: $text")
                }
            }
        }
        assertEquals("CervicalFaultStatus(<redacted>)", faults.toString())
        assertEquals("CervicalFaultLedger(<redacted>)", ledger.toString())
        assertEquals("9f1c4e07d28831b56ae0137c5502fb4d", faults.records.first().sessionId)
    }
}
