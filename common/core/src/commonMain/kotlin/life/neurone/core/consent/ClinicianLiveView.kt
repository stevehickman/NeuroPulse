package life.neurone.core.consent

import kotlinx.serialization.Serializable
import life.neurone.core.models.ClinicianConsentGrant
import life.neurone.core.models.PacerPhase
import life.neurone.core.models.SessionProgress
import life.neurone.core.models.SessionState
import life.neurone.core.models.SessionStatus
import life.neurone.core.models.UHDRElement

/**
 * The in-room clinician live view (`docs/reference/consent-engine.md` §6.5, `REQ-CONSENT-29`; the principal, 2026-12-07,
 * `OI-PRIV-91` option D, built under `OI-PRIV-95` option A).
 *
 * A clinician who supervises a session sees the person's data live only in the room, in the NeurOne app on the device the
 * helmet is connected to. What the view shows is computed here, from the two things the helmet's own link gives the app
 * ([SessionState] and [SessionProgress], both parsed from the link and from nothing else) and the grant the person chose.
 * It is computed again on every live update, so a grant that is revoked, lapses or is no longer readable because the person
 * is not present shows nothing from the next update on (`REQ-CONSENT-29` (c)).
 */
object ClinicianLiveView {

    /**
     * One value the helmet's link gives the app during a session, and the UHDR element a grant must reach for a clinician
     * to see it (`docs/reference/consent-engine.md` §6.5, the live-value table). Clinicians select use cases, never data
     * elements (`CLAUDE.md` §6.1); a value is shown only when one of the grant's use cases needs its element.
     *
     * Where a value matches no element exactly it is placed under the most restrictive element it could belong to, as
     * `CLAUDE.md` §5.1 rules for an undecided field ("when in doubt → UHDR"); the principal accepted that default on
     * 2026-12-07 (`OI-PRIV-95`).
     */
    enum class LiveValue(val element: UHDRElement) {
        /** Running, paused or finished: when a session runs is a session timestamp (`CLAUDE.md` §5.1). */
        SESSION_STATUS(UHDRElement.SESSION_TIMESTAMPS),
        /** The protocol the session runs. */
        PROTOCOL(UHDRElement.PROTOCOL_PARAMETERS),
        /** The helmet's elapsed and remaining time. */
        ELAPSED(UHDRElement.SESSION_DURATION),
        /** HRV coherence score. */
        HRV_COHERENCE(UHDRElement.HRV_TIME_SERIES),
        /** HRV RMSSD. */
        HRV_RMSSD(UHDRElement.HRV_TIME_SERIES),
        /** The breathing pacer's phase. It follows the HRV biofeedback, so it goes with HRV, the more restrictive choice. */
        PACER(UHDRElement.HRV_TIME_SERIES),
        /** Per-electrode contact. It is read from the EEG electrodes, so it goes with EEG waveforms, not with any lower tier. */
        ELECTRODE_CONTACT(UHDRElement.EEG_WAVEFORMS),
    }

    /** What the view may show now: a value is null when the grant does not reach its element. */
    data class Frame(
        val status: SessionStatus?,
        val protocolId: Int?,
        val elapsedMs: Long?,
        val remainingMs: Long?,
        val hrvCoherence: Float?,
        val hrvRmssdMs: Int?,
        val pacerPhase: PacerPhase?,
        val pacerElapsedPercent: Int?,
        val electrodeContactFlags: Int?,
    ) {
        override fun toString(): String = "ClinicianLiveView.Frame(<redacted>)"
    }

    /**
     * The elements a clinician may see live under [grant] on [today]: data recorded today, under a grant in force today
     * (`REQ-CONSENT-18`). A live value is recorded today, so a grant whose scopes reach only earlier data shows none of it.
     */
    fun visibleElements(grant: ClinicianConsentGrant?, today: String): Set<UHDRElement> =
        grant?.elementsVisibleForDataRecordedOn(today, today).orEmpty()

    /** The live values [grant] reaches on [today]. */
    fun visibleValues(grant: ClinicianConsentGrant?, today: String): Set<LiveValue> {
        val elements = visibleElements(grant, today)
        return LiveValue.entries.filter { it.element in elements }.toSet()
    }

    /**
     * The view's content for one live update, or null when it shows nothing: no grant, a grant not in force, a grant that
     * reaches none of the live values, or no session on the link. Every value is copied only if the grant reaches its element.
     */
    fun frame(
        session: SessionState,
        progress: SessionProgress?,
        grant: ClinicianConsentGrant?,
        today: String,
    ): Frame? {
        val values = visibleValues(grant, today)
        if (values.isEmpty()) return null
        fun <T> shown(value: LiveValue, of: () -> T): T? = if (value in values) of() else null
        val hrv = session.hrv
        return Frame(
            status = shown(LiveValue.SESSION_STATUS) { session.status },
            protocolId = shown(LiveValue.PROTOCOL) { session.protocolId },
            elapsedMs = shown(LiveValue.ELAPSED) { progress?.elapsedMs },
            remainingMs = shown(LiveValue.ELAPSED) { progress?.remainingMs },
            hrvCoherence = shown(LiveValue.HRV_COHERENCE) { hrv?.coherenceScore },
            hrvRmssdMs = shown(LiveValue.HRV_RMSSD) { hrv?.rmssdMilliseconds },
            pacerPhase = shown(LiveValue.PACER) { session.pacerPhase },
            pacerElapsedPercent = shown(LiveValue.PACER) { session.pacerElapsedPercent },
            electrodeContactFlags = shown(LiveValue.ELECTRODE_CONTACT) { session.impedancePassFlags },
        )
    }
}

/**
 * One clinician live view, as the person's audit record keeps it (`REQ-CONSENT-29` (d)): which grant, which elements, when it
 * started and when it ended. UHDR (`CLAUDE.md` §5.1: it says when a session was watched), held in the person's consent store
 * under their key and never sent anywhere. [endedAt] is null while the view is open, and stays null if the app stopped before
 * it could write the end: the record then says the end was not recorded, rather than guessing one.
 */
@Serializable
data class ClinicianViewRecord(
    val id: String,
    val grantId: String,
    val elements: Set<UHDRElement>,
    /** ISO-8601 instant, to the second. */
    val startedAt: String,
    val endedAt: String? = null,
) {
    override fun toString(): String = "ClinicianViewRecord(<redacted>)"
}
