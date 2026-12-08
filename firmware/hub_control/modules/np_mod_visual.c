/*
 * NeurOne Hub Control — Visual Stimulation Goggles Driver
 * Document: NP-FW-HUB-001 Rev 1 §8.6
 *
 * Controls 108 micro-LEDs per lens (660nm + 808-830nm), 6 zones per eye.
 * Safety interlocks (all three layers independently enforced):
 *   1. IR proximity sensor: eye-open detection before enable
 *   2. Hall sensor: goggle lift → instant LED cutoff (GPIO interrupt, not polled)
 *      — REQ-FWHUB-21.  hall_unseated_isr() below, armed by init() through
 *      np_mod_visual_hal_hall_irq_register() (OI-VIS-07).  Emission is refused
 *      unless the interrupt is armed.  The telemetry poll stays as a backstop
 *      for a missed edge; it is not the control.  The seam is a trap, and the
 *      edge-to-dark time is unmeasured, until OI-BENCH-12 places the element
 *      and OI-FWHUB-26 measures it (NP-FW-HUB-001 Rev 18).
 *   3. Hardware current limit: IEC 62471 MPE ceiling; hardware-enforced by safety MCU
 *   4. ADS1299 Oz channel: photoparoxysmal EEG detection → halt <200ms
 *
 * Invisible Retinal Light Therapy (IRLT; NIR retinal walk): 808-830nm at ≤ MPE during normal-looking wear.  The
 * shared core refuses to compile it (REQ-NPPS-35); a command with irlt_enable set is refused here while
 * NP_IRLT_REGULATORY_CLEARED is 0 (REQ-FWHUB-22).
 * EMDR: alternating L/R LED activation at emdr_cadence_dhz (tenths of a hertz, one full left-right cycle per period).
 * Refused, as photic driving is, when its flash rate across the field (2 x cadence) is in the photic zone (REQ-FWHUB-65 (b)).
 * Each flash is the command's zone mask, wavelength and duty, handed to the HAL as led_set is, and the MPE check is handed
 * the drive it judges (REQ-FWHUB-105; the HAL contract, np_sw02_platform_hal.h, OI-FWHUB-45).
 *
 * HAL stubs:
 *   OI-VIS-01: np_mod_visual_hal_led_set(zone_mask, wl, freq_hz, duty_pct)
 *   OI-VIS-02: np_mod_visual_hal_led_stop()
 *   OI-VIS-03: np_mod_visual_hal_ir_eye_open() → bool
 *   OI-VIS-04: np_mod_visual_hal_goggle_seated() → bool  (see below)
 *
 * What the Hall sensor measures (NP-FW-BENCH-001 OI-BENCH-08, closed):
 *   np_mod_visual_hal_goggle_seated() is true iff the Hall element reads its
 *   actuating magnet, i.e. the goggle assembly is in its lowered wear position
 *   on the headset.  It is a fact about the goggle-to-headset mechanism and
 *   NOTHING ELSE: a headset lying on a bench with its goggles lowered reads
 *   seated.  It is not head presence (that is NP-FW-BENCH-001 §4's EEG gate)
 *   and not eye presence (that is the IR sensor, OI-VIS-03).
 *   Positive sense on purpose: a driver that faults, or cannot tell, returns
 *   false, and false refuses emission.  The former _hall_lifted() had the
 *   permissive answer as its zero value.
 *   Where the element and its magnet are is not yet specified anywhere
 *   (OI-BENCH-12); the six shade-retention N42s per lens rim are the only
 *   magnets NP-TOOL-LENS-001 places, and they are not this magnet.
 *   OI-VIS-05: np_mod_visual_hal_emdr_set(cadence_dhz, zone_mask, wl, duty_pct) — L/R alternation
 *   OI-VIS-06: np_mod_visual_hal_mpe_check(drive) → bool (false = MPE exceeded)
 *   How the HAL may make the light (duty as current or synchronised switching at 1,250 Hz or more; each EMDR flash;
 *   the cadence as one full cycle): the contract in np_sw02_platform_hal.h, REQ-FWHUB-105 (OI-FWHUB-45).
 *   OI-VIS-07: np_mod_visual_hal_hall_irq_register(isr) — the not-seated edge
 */

#include "np_hub_config.h"
#include "np_hub_types.h"
#include "np_module_registry.h"
#include "np_mod_visual.h"
#include "np_ppx_detect.h"
#include "np_ppx_policy.h"
#include "np_safety_spi.h"
#include "np_session_runner.h"
#include "np_cmd_limits.h"
#include <string.h>

#include "np_sw02_platform_hal.h"

/* ── State ───────────────────────────────────────────────────────────────────── */

typedef struct {
    bool    active;
    bool    ppx_halt;    /* photoparoxysmal halt — set by the detector (np_ppx_detect.c) */
    uint8_t last_freq;   /* freq_hz of the drive in progress, with last_mode and last_cadence: the zone test (NP_VISUAL_PPX_ZONE) */
    uint8_t last_cadence; /* emdr_cadence_dhz of the drive in progress */
    bool    hall_irq_armed;
    uint8_t last_mode;
} np_mod_visual_state_t;

static np_mod_visual_state_t s_state;

/* Set by the Hall ISR, and only there.  It is the one field the ISR writes, so
 * s_state stays task-only.  control() clears it before its seated check and
 * reads it after its enable request.  An edge anywhere in between is therefore
 * seen, which a second call to goggle_seated() would not guarantee: the goggle
 * can be lifted and lowered again inside that window. */
static volatile bool s_hall_cut;

/* The goggle Hall edge (REQ-FWHUB-21).  ISR context: no logging, no runner
 * call, no task-level critical section.  It only takes emission away, and it
 * does so here rather than deferring to a task, because a deferral is the
 * poll period again. */
static void hall_unseated_isr(void)
{
    np_mod_visual_hal_led_stop();
    np_safety_spi_request_disable_from_isr(NP_SAFETY_EN_VISUAL);
    s_hall_cut = true;
}

/* Called from the detector's task (np_ppx_feed) when a photoparoxysmal discharge is found.  The LEDs are cut here, at once, and
 * the enable is withdrawn; the session is then held PAUSED with the panic's second step (REQ-FWHUB-67, REQ-FWHUB-72) and not
 * aborted, so the person chooses whether to stop or to resume.  The latch stays until the module is initialised again: after a
 * detection the goggles refuse every later drive in the session, so a resume restarts everything but them. */
static void halt_for(np_hold_cause_t cause)
{
    s_state.ppx_halt = true;
    s_state.active = false;
    np_mod_visual_hal_led_stop();
    np_safety_spi_request_disable(NP_SAFETY_EN_VISUAL);
    (void)np_runner_halt(cause);   /* held paused with the detector's cause, so the app asks the person Stop or Resume */
}

void np_mod_visual_ppx_halt(void)
{
    halt_for(NP_HOLD_DETECTOR_DISCHARGE);
}

/* Is a goggles drive in the risk zone running now, photic or EMDR alternation? The detector's halt means nothing otherwise. */
bool np_mod_visual_photic_zone_active(void)
{
    return s_state.active && NP_VISUAL_PPX_ZONE(s_state.last_mode, s_state.last_freq, s_state.last_cadence);
}

/* The detector's hook (np_ppx_set_halt_fn).  A discharge, or a detector that can no longer see, matters only while the zone is
 * being driven; the detector also watches while nothing photic runs, and that is not a reason to stop anything. */
void np_mod_visual_ppx_notify(np_ppx_verdict_t why)
{
    if (np_mod_visual_photic_zone_active()) {
        halt_for(why == NP_PPX_BLIND ? NP_HOLD_DETECTOR_BLIND : NP_HOLD_DETECTOR_DISCHARGE);
    }
}

/* ── Detect ──────────────────────────────────────────────────────────────────── */

np_hub_status_t np_mod_visual_detect(uint8_t slot, np_hub_mod_type_t *type_out)
{
    (void)slot;
    /* Goggles detected by Hall sensor: magnet present → goggles seated. */
    if (np_mod_visual_hal_goggle_seated()) {
        *type_out = NP_MOD_VISUAL;
        return NP_HUB_OK;
    }
    return NP_HUB_ERR_NOT_PRESENT;
}

/* ── Init ────────────────────────────────────────────────────────────────────── */

np_hub_status_t np_mod_visual_init(uint8_t slot)
{
    (void)slot;
    memset(&s_state, 0, sizeof(s_state));
    s_hall_cut = false;
    np_mod_visual_hal_led_stop();
    /* A goggle that cannot report its own lift is still detected and still
     * reports telemetry.  It never emits: control() refuses it. */
    s_state.hall_irq_armed =
        (np_mod_visual_hal_hall_irq_register(hall_unseated_isr) == NP_HUB_OK);
    return NP_HUB_OK;
}

/* ── Control ─────────────────────────────────────────────────────────────────── */

np_hub_status_t np_mod_visual_control(uint8_t slot, const void *params, uint16_t len)
{
    (void)slot;

    /* Stop */
    if (params == NULL || len == 0U) {
        np_mod_visual_hal_led_stop();
        s_state.active = false;
        np_safety_spi_request_disable(NP_SAFETY_EN_VISUAL);
        return NP_HUB_OK;
    }

    /* Refuse if PPX halt is active */
    if (s_state.ppx_halt) {
        return NP_HUB_ERR_PPX_HALT;
    }

    if (len < sizeof(np_mod_visual_params_t)) {
        return NP_HUB_ERR_INVALID_ARG;
    }

    const np_mod_visual_params_t *p = (const np_mod_visual_params_t *)params;

    /* REQ-FWHUB-78 (l) (the principal, 2026-11-11): the zone mask is 12 bits, and the upper four bits of zone_mask_hi
     * are reserved and must be zero.  A descriptor that sets one is refused; the bits used to be masked off, so such
     * a descriptor lit a different set of zones from the one it named.  Before every other check, so nothing is
     * driven, no enable is requested and a running command is left as it was. */
    if (np_cmd_limits_check(NP_MOD_VISUAL, params, len) != NP_HUB_OK) {
        return NP_HUB_ERR_INVALID_ARG;
    }

    /* REQ-FWHUB-22 (c): a command that asks for IRLT while it is compiled out is refused, not run as its other mode with
     * the flag ignored.  The refusal np_runner_load makes (REQ-FWHUB-22 (b)), made again at the drive.  Nothing is driven
     * and no enable is requested. */
    if (NP_VISUAL_IRLT_REFUSED(p->irlt_enable)) {
        return NP_HUB_ERR_IRLT_NOT_CLEARED;
    }

    /* Safety check 0 (OI-FWHUB-29, REQ-FWHUB-65): a drive inside the photoparoxysmal zone is refused outright.  The Oz
     * detector that would halt a seizure-provoking drive is not built, so the zone is not driven at all; the hub is the
     * control.  (a) Modes 0 (photic) and 3 (combined) drive at freq_hz.  (b) Modes 1 (EMDR) and 3 alternate the lenses at
     * emdr_cadence_dhz, counted across the field as two flashes a cycle (the principal, 2026-12-07, OI-FWHUB-41).  Retinal
     * PBM does neither.  Nothing is driven and no enable is requested. */
    if (NP_VISUAL_PPX_ZONE(p->mode, p->freq_hz, p->emdr_cadence_dhz)) {
        /* REQ-FWHUB-70: the refusal stands unless the detector has the evidence to stand in for it.  REQ-FWHUB-69: and even
         * then the drive does not start unless the detector can see. */
        if (!np_ppx_zone_permitted()) {
            return NP_HUB_ERR_PHOTIC_ZONE;      /* the refusal np_runner_load makes (REQ-FWHUB-66), made again at the drive */
        }
        if (!np_ppx_seeing()) {
            return NP_HUB_ERR_PPX_BLIND;
        }
    }

    /* Safety check 1: Hall sensor — goggles must be seated in the wear
     * position, and the lift interrupt must be armed to take that back.  This
     * says nothing about a head being present; eye presence is check 2, and
     * only for the retinal modes.  The latch is cleared BEFORE the seated read,
     * so a lift after the read is caught after the enable below. */
    if (!s_state.hall_irq_armed) {
        return NP_HUB_ERR_GOGGLE_LIFT_UNARMED;
    }
    s_hall_cut = false;
    if (!np_mod_visual_hal_goggle_seated()) {
        return NP_HUB_ERR_GOGGLES_NOT_SEATED;
    }

    /* Safety check 2: Eye open (IR proximity) required for retinal modes.
     * IRLT path is guarded by NP_IRLT_REGULATORY_CLEARED — if IRLT is
     * not cleared, a command with irlt_enable set was refused above (REQ-FWHUB-22 (c)). */
#if NP_IRLT_REGULATORY_CLEARED
    if ((p->mode == 2U || p->irlt_enable) && !np_mod_visual_hal_ir_eye_open()) {
#else
    if (p->mode == 2U && !np_mod_visual_hal_ir_eye_open()) {
#endif
        return NP_HUB_ERR_EYE_NOT_OPEN;
    }

    /* The whole drive, built once (REQ-FWHUB-105 (d); the principal, 2026-12-08, OI-FWHUB-45).  The MPE check judges it
     * and the LED calls below pass on its fields and nothing else, so what was checked is what is emitted.  The mask is
     * 12 bits; a set reserved bit was refused above (REQ-FWHUB-78 (l)), so nothing is masked off here.  Retinal PBM is
     * 808 nm with no photic switching; a mode passes on no frequency or cadence it does not drive. */
    const bool photic = (p->mode == 0U) || (p->mode == 3U);
    const bool emdr   = (p->mode == 1U) || (p->mode == 3U);
    const np_mod_visual_drive_t drive = {
        .mode             = p->mode,
        .zone_mask        = (uint16_t)((uint16_t)p->zone_mask_lo | ((uint16_t)p->zone_mask_hi << 8)),
        .wl_sel           = (p->mode == 2U) ? 1U : p->wl_select,
        .freq_hz          = photic ? p->freq_hz : 0U,
        .duty_pct         = p->duty_pct,
        .emdr_cadence_dhz = emdr ? p->emdr_cadence_dhz : 0U,
        .irlt_enable      = p->irlt_enable,
    };

    /* Safety check 3: IEC 62471 MPE check, on the drive about to be commanded.  It used to take no argument and run
     * before the drive existed, so it could not judge what was about to be emitted (OI-FWHUB-45). */
    if (!np_mod_visual_hal_mpe_check(&drive)) {
        return NP_HUB_ERR_MPE_CHECK;
    }

    /* OI-SIMFW-20: the status of every LED command is checked.  A command that did not land leaves the LEDs in a state the
     * session did not author, so the call fails closed: everything the call may have started is stopped, no enable is
     * requested, the session is not marked active, and the HAL's status goes back to the caller.  Nothing is reshaped or
     * retried; the protocol is the protocol's. */
    np_hub_status_t led_rc = NP_HUB_OK;

#if NP_IRLT_REGULATORY_CLEARED
    /* IRLT: NIR retinal PBM — gated on RISK-03 Q-13 regulatory opinion.
     * 808-830nm at ≤ MPE, runs concurrently with photic; wl=1 (808nm) only. */
    if (p->irlt_enable) {
        led_rc = np_mod_visual_hal_led_set(drive.zone_mask, 1U, 0U, 10U); /* CW at 10%; the drive's irlt_enable told the MPE check */
    }
#endif

    if (led_rc == NP_HUB_OK) {
        switch (p->mode) {
        case 0: /* photic driving */
            led_rc = np_mod_visual_hal_led_set(drive.zone_mask, drive.wl_sel, drive.freq_hz, drive.duty_pct);
            break;
        case 1: /* EMDR: each flash is the drive's zones, wavelength and duty (REQ-FWHUB-105 (b)) */
            np_mod_visual_hal_emdr_set(drive.emdr_cadence_dhz, drive.zone_mask, drive.wl_sel, drive.duty_pct);
            break;
        case 2: /* retinal PBM — 808-830nm dedicated */
            led_rc = np_mod_visual_hal_led_set(drive.zone_mask, drive.wl_sel, drive.freq_hz, drive.duty_pct);
            break;
        case 3: /* combined photic + EMDR; how the two combine in the light is not stated (OI-FWHUB-46) */
            led_rc = np_mod_visual_hal_led_set(drive.zone_mask, drive.wl_sel, drive.freq_hz, drive.duty_pct);
            if (led_rc == NP_HUB_OK) {
                np_mod_visual_hal_emdr_set(drive.emdr_cadence_dhz, drive.zone_mask, drive.wl_sel, drive.duty_pct);
            }
            break;
        default:
            np_mod_visual_hal_led_stop();
            break;
        }
    }

    if (led_rc != NP_HUB_OK) {
        np_mod_visual_hal_led_stop();
        np_safety_spi_request_disable(NP_SAFETY_EN_VISUAL);
        s_state.active = false;
        return led_rc;
    }

    s_state.active    = true;
    s_state.last_mode = p->mode;
    s_state.last_freq = p->freq_hz;
    s_state.last_cadence = p->emdr_cadence_dhz;
    np_safety_spi_request_enable(NP_SAFETY_EN_VISUAL);

    /* The ISR may have fired between the seated read and here.  If so, it
     * already stopped the LEDs and cleared the bit, but the led_set() and
     * request_enable() above ran after it and undid both. */
    if (s_hall_cut) {
        np_mod_visual_hal_led_stop();
        np_safety_spi_request_disable(NP_SAFETY_EN_VISUAL);
        s_state.active = false;
        return NP_HUB_ERR_GOGGLES_NOT_SEATED;      /* lifted between the seated read and the enable */
    }

    return NP_HUB_OK;
}

/* ── Telemetry ───────────────────────────────────────────────────────────────── */

np_hub_status_t np_mod_visual_telemetry(uint8_t slot, np_telem_record_t *out)
{
    (void)slot;
    if (out == NULL) { return NP_HUB_ERR_INVALID_ARG; }

    out->mod_type = NP_MOD_VISUAL;
    out->slot     = NP_HUB_SLOT_VISUAL;

    np_telem_visual_t *v = &out->data.visual;
    v->active_mode   = s_state.last_mode;                  /* SHDR */
    v->goggle_seated = np_mod_visual_hal_goggle_seated();  /* SHDR */
    v->eye_open      = np_mod_visual_hal_ir_eye_open();    /* UHDR */
    v->ppx_halt      = s_state.ppx_halt;                   /* UHDR (REQ-FWHUB-88) */

    /* Backstop, not the control: the Hall ISR has already cut.  This catches a
     * missed edge, and it clears `active` after an edge whose goggle has since
     * been lowered again.  Re-seating never resumes emission; that takes a new
     * control() command. */
    if (s_state.active && (s_hall_cut || !v->goggle_seated)) {
        np_mod_visual_hal_led_stop();
        np_safety_spi_request_disable(NP_SAFETY_EN_VISUAL);
        s_state.active = false;
    }

    return NP_HUB_OK;
}

/* ── Shutdown ────────────────────────────────────────────────────────────────── */

np_hub_status_t np_mod_visual_shutdown(uint8_t slot)
{
    return np_mod_visual_control(slot, NULL, 0U);
}
