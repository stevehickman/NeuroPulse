package life.neurone.core.analytics

import life.neurone.core.ble.CharWindowReport
import life.neurone.core.protocol.PersistedKeys

/**
 * Where the helmet's report that its characterisation window has ended (CHAR_WINDOW, `REQ-FWHUB-99`) meets the warranty owner's
 * record (`OI-NVRAM-26`; `REQ-SHDR-12` (a)). The same rule on every host that reads the characteristic, so it is testable here.
 *
 * The hub decides the end in firmware (its record budget is spent, or its programme is built out: `NP-FW-EMMC-002` §H.3.4) and
 * reports it per helmet and per programme. This ends that helmet's enrolment with [CharacterisationEnrolmentGate.endWindow], which
 * records the end as its own state and makes prompt 1 due ([GeneralShdrConsentPrompts]); it is called on every report and acts
 * once, because after the first an enrolment no longer stands to end.
 *
 * Only an end in the programme this app enrols in is applied: a report from a hub on another programme says nothing about an
 * enrolment made here. "Not ended" changes nothing, so a hub that cannot tell, or a helmet never enrolled, never reaches the
 * record. [hub] is the helmet the GATT link names as the report arrives; with none named nothing is recorded.
 *
 * The warranty owner's alone (`CLAUDE.md` §6.0, `REQ-CONSENT-01`): this must never reference `ConsentStore`.
 */
object CharacterisationWindowWiring {
    /** Returns true when this report ended the helmet's enrolment (and so made prompt 1 due). */
    fun apply(report: CharWindowReport?, hub: String?, gate: CharacterisationEnrolmentGate): Boolean {
        if (report == null || !report.ended || report.programmeId != PersistedKeys.CURRENT_PROGRAMME_ID) return false
        return gate.endWindow(hub)
    }
}
