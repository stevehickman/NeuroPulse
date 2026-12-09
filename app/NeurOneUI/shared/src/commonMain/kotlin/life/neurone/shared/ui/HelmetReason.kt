package life.neurone.shared.ui

// Why a socket is in the state it is in (NP-SIM-FW-001 §25, REQ-SIMFW-18#d, the Principal's ruling of 2026-11-10: show the
// reason beside each state). A reason is a closed set of typed values and never a string a firmware event carries: the
// twin or the hub supplies a status code, a status byte or a fault slot, these functions turn it into one of the values
// below, and the view says it in the user's language through the locale key each value names. A cause the firmware does not
// report is UNREPORTED and is shown as that. No reason is ever inferred: where a state has several causes that the hub
// reports as one code, the reason is that one code (`HubStatusReason.DRIVER_INTERLOCK`), and the table in §25 says so.

/** A reason for a socket state. [key] is the canonical locale key (a key of every locale file); the view maps each value to its resource. */
sealed interface SocketReason {
    val key: String
}

/**
 * The status the hub reported for a command (`np_hub_status_t`, `np_hub_types.h`), for the states REFUSED, WRITE_FAILED and FAULT.
 * [code] is the value in the header; the table in §25 gives the firmware that returns each.
 */
enum class HubStatusReason(val code: Int, override val key: String) : SocketReason {
    /** `NP_HUB_ERR_POWER_BUDGET`: the power governor admitted none of the load (`np_socket_dispatch.c`, `np_pbm_power_gov.c`). */
    POWER_BUDGET(-18, "HELMET_REASON_HUB_POWER_BUDGET"),

    /**
     * `NP_HUB_ERR_SAFETY_REJECTED`: a safety refusal the hub does not split. Since `OI-SIMFW-47` (the Principal, 2026-11-10) the goggles,
     * the probe and the auricular clip no longer return it: each of their checks has its own code below (`REQ-FWHUB-77`). What still
     * returns it is the cervical VNS lockout and its re-enable confirm window (`np_mod_cvns.c`, `np_cvns_reenable.c`).
     */
    DRIVER_INTERLOCK(-10, "HELMET_REASON_HUB_DRIVER_INTERLOCK"),

    /** `NP_HUB_ERR_PHOTIC_ZONE`: photic driving at 1 to 65 Hz is refused until the Oz detector exists (`REQ-FWHUB-66`; at the drive, `np_mod_visual.c`). */
    PHOTIC_ZONE(-30, "HELMET_REASON_HUB_PHOTIC_ZONE"),

    /** `NP_HUB_ERR_IRLT_NOT_CLEARED`: the goggles were asked for IRLT while it is compiled out (`REQ-FWHUB-22`; at the drive, `np_mod_visual.c`). */
    IRLT_NOT_CLEARED(-50, "HELMET_REASON_HUB_IRLT_NOT_CLEARED"),

    /** `NP_HUB_ERR_PPX_HALT`: the photoparoxysmal detector halted photic driving, and the goggles refuse every later drive in the session. */
    PPX_HALT(-32, "HELMET_REASON_HUB_PPX_HALT"),

    /** `NP_HUB_ERR_PPX_BLIND`: photic driving in the zone is permitted but the detector cannot see (`REQ-FWHUB-69`). */
    PPX_BLIND(-33, "HELMET_REASON_HUB_PPX_BLIND"),

    /** `NP_HUB_ERR_GOGGLE_LIFT_UNARMED`: the Hall lift interrupt is not armed, so a lift could not be taken back. */
    GOGGLE_LIFT_UNARMED(-34, "HELMET_REASON_HUB_GOGGLE_LIFT_UNARMED"),

    /** `NP_HUB_ERR_GOGGLES_NOT_SEATED`: not in the wear position, or lifted between the seated read and the enable. */
    GOGGLES_NOT_SEATED(-35, "HELMET_REASON_HUB_GOGGLES_NOT_SEATED"),

    /** `NP_HUB_ERR_EYE_NOT_OPEN`: a retinal mode with the eye not open (IR proximity). */
    EYE_NOT_OPEN(-36, "HELMET_REASON_HUB_EYE_NOT_OPEN"),

    /** `NP_HUB_ERR_MPE_CHECK`: the IEC 62471 exposure check failed. */
    MPE_CHECK(-37, "HELMET_REASON_HUB_MPE_CHECK"),

    /** `NP_HUB_ERR_SLEEVE_NOT_AUTH`: the intranasal probe's sleeve is not authenticated. */
    SLEEVE_NOT_AUTH(-38, "HELMET_REASON_HUB_SLEEVE_NOT_AUTH"),

    /** `NP_HUB_ERR_CONTACT_NOT_CONFIRMED`: the auricular VNS clip's contact impedance is not finite or is outside the window (`REQ-VNSC-07`). */
    CONTACT_NOT_CONFIRMED(-39, "HELMET_REASON_HUB_CONTACT_NOT_CONFIRMED"),

    /** `NP_HUB_ERR_INVALID_ARG`: the command's parameters were too short or out of range. */
    INVALID_ARGUMENT(-2, "HELMET_REASON_HUB_INVALID_ARGUMENT"),

    /** `NP_HUB_ERR_NOT_PRESENT`: the module was not detected. */
    NOT_PRESENT(-3, "HELMET_REASON_HUB_NOT_PRESENT"),

    /** `NP_HUB_ERR_MOD_FAULT`: the module's driver reported a fault (a failed write, a stop that did not land). */
    MODULE_FAULT(-17, "HELMET_REASON_HUB_MODULE_FAULT"),

    /** `NP_HUB_ERR_MOD_INIT`: the module did not initialise. */
    MODULE_INIT(-16, "HELMET_REASON_HUB_MODULE_INIT"),

    /** `NP_HUB_ERR_TIMEOUT`: the link to the safety MCU or the module timed out. */
    TIMEOUT(-12, "HELMET_REASON_HUB_TIMEOUT"),

    /** `NP_HUB_ERR_SAFETY_FAULT`: the safety MCU reported a fault. */
    SAFETY_FAULT(-11, "HELMET_REASON_HUB_SAFETY_FAULT"),

    /** `NP_HUB_ERR_SESSION_ACTIVE`: a session already holds the hub. */
    SESSION_ACTIVE(-13, "HELMET_REASON_HUB_SESSION_ACTIVE"),

    /** A code this table does not name. It is shown as not reported, never guessed at. */
    UNREPORTED(0, "HELMET_REASON_HUB_UNREPORTED"),
    ;

    companion object {
        /** The reason for a hub status code; a code the table does not name is [UNREPORTED]. */
        fun fromCode(code: Int): HubStatusReason = entries.firstOrNull { it != UNREPORTED && it.code == code } ?: UNREPORTED
    }
}

/** Why the safety MCU's line for a commanded module was never enabled (state WITHHELD). */
enum class WithheldReason(override val key: String) : SocketReason {
    /** `NP_SAFETY_STATUS_SIG_PENDING`: the MCU is awaiting the session signature. */
    AWAITING_SESSION_SIGNATURE("HELMET_REASON_WITHHELD_SIGNATURE"),

    /** `NP_SAFETY_STATUS_IMPEDANCE`: a contact check failed, so the line is withheld and not cut. */
    CONTACT_CHECK_FAILED("HELMET_REASON_WITHHELD_CONTACT"),

    /**
     * The hub never asked for this line's enable (its own requested mask has no bit for the line), so there was nothing for the MCU to
     * grant. This is the hub's own record (`np_safety_spi_get_requested_mask`, the `requested` field of the simulator's `safety_state`),
     * and the MCU is not involved (`OI-SIMFW-47`).
     */
    NOT_REQUESTED("HELMET_REASON_WITHHELD_NOT_REQUESTED"),

    /**
     * The unit's signed tier identity does not allow this line: a T2 line (cervical VNS, TMS, 1170 nm, clinical stimulation) on a unit
     * the MCU does not establish as T2. The MCU reports it in the tier report of the reply (`np_safety_tier_report_t`: the REFUSED flag
     * and the reason, read by `np_safety_spi_get_tier_report`), which the simulator's `safety_state` carries as `tier_refused` and
     * `tier_reason`. It applies only to the lines in [TIER_GATED_LINE_MASK], because the flag says a T2 line was refused, not which.
     */
    TIER_GATE("HELMET_REASON_WITHHELD_TIER"),

    /**
     * The MCU's waveform-declaration gate DECIDES the line: an electrical channel whose waveform class was never declared this session
     * (`np_charge_monitor_decl_gate`, OI-CHARGE-05) and nothing else the MCU checks holds the line either, so declaring the class
     * releases it. The MCU says so in its withhold report (`np_safety_withhold_report_t`, window bytes 27 to 37, `OI-SIMFW-61`), which
     * `np_safety_spi_get_withhold_report` reads and the simulator's `safety_state` carries as `withhold_decl_decided`; the status byte is
     * OK and no fault slot is set. A line whose declaration condition holds but which something else also holds is NOT this reason: the
     * report's `withhold_decl` says the condition holds, and only `withhold_decl_decided` says this gate is the cause.
     */
    UNDECLARED_WAVEFORM("HELMET_REASON_WITHHELD_UNDECLARED"),

    /**
     * The MCU's electrode-geometry gate DECIDES the line: the session needs a geometry on it (clinical stimulation, tDCS or BES/tACS)
     * and no valid area command has set one (`np_charge_monitor_geom_gate`, OI-CHARGE-03, -04 and OI-MMSOCK-02), and nothing else the
     * MCU checks holds the line either. Reported in the same withhold report, as the simulator's `withhold_geom_decided`.
     */
    MISSING_GEOMETRY("HELMET_REASON_WITHHELD_GEOMETRY"),

    /**
     * No status flag and no report says why: the MCU withheld the line and none of the causes the hub can read applies, the reply
     * carried no valid withhold report (an older MCU, a corrupt window), or a gate's condition holds for the line but something else
     * also holds it and nothing the hub can read says what (a line held by both charge gates, for one). Shown as what it is.
     */
    UNREPORTED("HELMET_REASON_WITHHELD_UNREPORTED"),
}

/**
 * The enable lines the MCU's tier gate can withhold, as the enable bits the hub requests and the MCU grants: the cervical VNS, TMS,
 * 1170 nm and clinical stimulation lines (`NP_SAFETY_EN_T2_MASK`, `np_safety_protocol.h`; bits 10 to 13 of `np_spi_wire_types.h`).
 * A test holds this to the header.
 */
const val TIER_GATED_LINE_MASK: Int = (1 shl 10) or (1 shl 11) or (1 shl 12) or (1 shl 13)

/** True when [lineBit], one enable bit of the requested mask, is a line the tier gate can withhold. */
fun isTierGatedLine(lineBit: Int): Boolean = lineBit and TIER_GATED_LINE_MASK != 0

/** Why the safety MCU dropped a line it had enabled while the hub still requested it (state CUT_OFF). */
enum class CutoffReason(override val key: String) : SocketReason {
    /** The independent watchdog reset the MCU (`safety_iwdg_reset`); every line the hub still requests is cut. */
    INDEPENDENT_WATCHDOG("HELMET_REASON_CUTOFF_INDEPENDENT_WATCHDOG"),

    /** `NP_SAFETY_STATUS_FAULT` with fault slot 0xFD: the session signature failed. */
    SESSION_SIGNATURE("HELMET_REASON_CUTOFF_SESSION_SIGNATURE"),

    /** `NP_SAFETY_STATUS_FAULT` with another fault slot (an unprovisioned OTP, a root key that fails its CRC, a frozen SysTick, a flash that cannot record a cutoff). */
    MCU_FAULT("HELMET_REASON_CUTOFF_MCU_FAULT"),

    /** `NP_SAFETY_STATUS_THERMAL`: the thermal interlock. */
    THERMAL("HELMET_REASON_CUTOFF_THERMAL"),

    /** `NP_SAFETY_STATUS_CHARGE`: the charge ceiling. */
    CHARGE("HELMET_REASON_CUTOFF_CHARGE"),

    /** `NP_SAFETY_STATUS_CARDIAC`: the cardiac interlock. */
    CARDIAC("HELMET_REASON_CUTOFF_CARDIAC"),

    /** `NP_SAFETY_STATUS_WATCHDOG`: the hub's heartbeat stopped and the MCU's watchdog fired (about 1500 ms). */
    HEARTBEAT_LOST("HELMET_REASON_CUTOFF_HEARTBEAT"),

    /** `NP_SAFETY_STATUS_CUTOFF` and no other flag: the MCU says it cut and says no more. */
    CUTOFF_ONLY("HELMET_REASON_CUTOFF_ONLY"),

    /** The line dropped and no reply has carried a status flag yet (the reply travels with the next heartbeat). */
    UNREPORTED("HELMET_REASON_CUTOFF_UNREPORTED"),
}

/** `NP_SAFETY_STATUS_*` (`firmware/common/include/np_spi_wire_types.h`, lines 195 to 206). */
object SafetyStatusBits {
    const val FAULT = 0x01
    const val WATCHDOG = 0x02
    const val CUTOFF = 0x04
    const val IMPEDANCE = 0x08
    const val THERMAL = 0x10
    const val CHARGE = 0x20
    const val CARDIAC = 0x40
    const val SIG_PENDING = 0x80

    /** The fault slot of a bad session signature (the simulator's scenarios name it, NP-SIM-FW-001 §22; `safety.js` `SLOT_NAMES`). */
    const val SLOT_BAD_SESSION_SIGNATURE = 0xFD
}

/**
 * The reason for a WITHHELD socket from the hub's requested bit for its line, the MCU's last status byte, its tier report and its
 * withhold report (`OI-SIMFW-61`: [geometryDecided] and [declarationDecided] are true when the report's `withhold_geom_decided` /
 * `withhold_decl_decided` names the socket's line, see [isHeldByGate]; both are false when the reply carried no valid report, and
 * when the gate's condition holds but something else also holds the line, which is what the CONDITION masks `withhold_geom` and
 * `withhold_decl` would say and this function deliberately does not read).
 * Order, first match wins: a line the hub never requested (nothing else can apply to it), the session signature (until it clears the MCU
 * grants nothing, so the gates are not the cause), the geometry gate and then the declaration gate when one DECIDES the line (the
 * report never decides a line for both), the contact check, then the tier gate. [tierGated] is true only when [isTierGatedLine] holds
 * for the socket's line and the MCU's tier report says a T2 line was refused. Several can be set at once; the Safety MCU panel shows
 * every flag.
 */
fun withheldReasonOf(
    status: Int,
    requested: Boolean = true,
    tierGated: Boolean = false,
    geometryDecided: Boolean = false,
    declarationDecided: Boolean = false,
): WithheldReason = when {
    !requested -> WithheldReason.NOT_REQUESTED
    status and SafetyStatusBits.SIG_PENDING != 0 -> WithheldReason.AWAITING_SESSION_SIGNATURE
    geometryDecided -> WithheldReason.MISSING_GEOMETRY
    declarationDecided -> WithheldReason.UNDECLARED_WAVEFORM
    status and SafetyStatusBits.IMPEDANCE != 0 -> WithheldReason.CONTACT_CHECK_FAILED
    tierGated -> WithheldReason.TIER_GATE
    else -> WithheldReason.UNREPORTED
}

/** True when the withhold report's [mask] (`withhold_decl_decided` or `withhold_geom_decided`) names the enable bit [lineBit] of a socket's line. */
fun isHeldByGate(mask: Int, lineBit: Int): Boolean = lineBit != 0 && mask and lineBit == lineBit

/**
 * The reason for a CUT_OFF socket from the MCU's last status byte and fault slot, and whether the independent watchdog reset it.
 * Several causes can be set at once (a bad signature sets FAULT and CUTOFF together); the first that matches in this order is
 * shown, and the Safety MCU panel shows every flag: the independent watchdog, a fault (the signature, then any other), the
 * thermal, charge and cardiac interlocks, the heartbeat watchdog, a bare cutoff, and last a cut no reply has explained.
 */
fun cutoffReasonOf(status: Int, faultSlot: Int?, independentWatchdogReset: Boolean): CutoffReason = when {
    independentWatchdogReset -> CutoffReason.INDEPENDENT_WATCHDOG
    status and SafetyStatusBits.FAULT != 0 ->
        if (faultSlot == SafetyStatusBits.SLOT_BAD_SESSION_SIGNATURE) CutoffReason.SESSION_SIGNATURE else CutoffReason.MCU_FAULT
    status and SafetyStatusBits.THERMAL != 0 -> CutoffReason.THERMAL
    status and SafetyStatusBits.CHARGE != 0 -> CutoffReason.CHARGE
    status and SafetyStatusBits.CARDIAC != 0 -> CutoffReason.CARDIAC
    status and SafetyStatusBits.WATCHDOG != 0 -> CutoffReason.HEARTBEAT_LOST
    status and SafetyStatusBits.CUTOFF != 0 -> CutoffReason.CUTOFF_ONLY
    else -> CutoffReason.UNREPORTED
}

/** Every reason a state can show, for the tests and for the view's exhaustive mapping to resources. */
val ALL_SOCKET_REASONS: List<SocketReason> = HubStatusReason.entries + WithheldReason.entries + CutoffReason.entries

/** One line of the view's reasons list: [count] sockets are in [state] for [reason]. */
data class HelmetReasonRow(val state: SocketDrawState, val reason: SocketReason, val count: Int)

/**
 * The reasons list: every (state, reason) pair among the sockets, with how many sockets share it, in the order of the states and
 * then of the reasons. The lattice's tiles are too small to carry a sentence, so the reason sits beside the state's own tile in
 * this list and not on the tile.
 */
fun helmetReasonRows(state: HelmetState): List<HelmetReasonRow> =
    state.sockets.keys
        .mapNotNull { id -> state.reason(id)?.let { state.drawState(id) to it } }
        .groupingBy { it }
        .eachCount()
        .map { (pair, n) -> HelmetReasonRow(pair.first, pair.second, n) }
        .sortedWith(compareBy({ it.state.ordinal }, { it.reason.key }))
