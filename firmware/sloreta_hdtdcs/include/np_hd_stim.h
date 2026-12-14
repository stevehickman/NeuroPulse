/*
 * NeurOne HD-tDCS — Stimulation Delivery API
 * Document: NP-FW-HD-001 Rev 1 §7
 *
 * Programs the 21-ch tACS driver with per-channel DC currents.
 * All enable/disable lines are owned by the safety MCU.
 * Charge density is enforced by safety MCU hardware; this module also
 * integrates it in software, stops the session at the DC session ceiling's
 * trip point (NP-FW-HD-001 §7.4), and reports it for display and UHDR.
 */

#ifndef NP_HD_STIM_H
#define NP_HD_STIM_H

#include "np_hd_types.h"

/* ── Context ─────────────────────────────────────────────────────────────────── */
/*
 * Transparent so callers may embed it by value — np_hd_session holds the single
 * static instance inside its session pool (NP-FW-HD-001 §8).  Do not touch
 * members from outside this module; use the np_hd_stim_* API below.  The
 * safety_cb typedef is declared just below and used by the struct.
 */
typedef struct np_hd_stim_ctx np_hd_stim_ctx_t;

/* ── Safety MCU response callback ───────────────────────────────────────────── */
/*
 * Called asynchronously from the SPI interrupt when the safety MCU replies to
 * an impedance check or stimulation enable request.
 *
 * granted: true if safety MCU approved the request.
 * impedance_kohm: per-electrode impedance array (NP_HD_RING_ELECTRODE_COUNT
 *   entries); valid only for impedance check replies.
 */
typedef void (*np_hd_safety_response_cb_t)(np_hd_stim_ctx_t *ctx,
                                            bool              granted,
                                            const float       impedance_kohm[]);

/* Full definition (after the callback typedef it embeds). */
struct np_hd_stim_ctx {
    np_hd_montage_t          montage;
    np_hd_safety_response_cb_t safety_cb;

    np_hd_stim_phase_t  phase;
    uint32_t            phase_start_ms;
    uint32_t            steady_end_ms;    /* ms timestamp when steady phase ends  */

    uint16_t            target_ua;        /* anode target current                 */
    uint16_t            duration_s;       /* total session including ramps        */

    /* Per-electrode state (anode at index 0, cathodes at 1–4). */
    np_hd_electrode_state_t  elec[NP_HD_RING_ELECTRODE_COUNT];
    uint8_t                  n_elec;

    /* The charge each electrode has carried this session, ramps included, in nC (µA × ms), and the time it was last
     * brought up to.  The session charge check reads it (NP-FW-HD-001 §7.4, REQ-FWHD-01); elec[i].charge_ua_s is the
     * same figure in µC, kept for the display and the UHDR record. */
    uint64_t                 charge_nc[NP_HD_RING_ELECTRODE_COUNT];
    uint32_t                 charge_at_ms;

    bool     impedance_ok;               /* true after impedance check passes    */
    bool     safety_mcu_granted;         /* true after safety MCU allows enable  */
    float    mean_impedance_kohm;

    /* Why the phase is NP_HD_STIM_FAULT: NP_HD_ERR_CHARGE_LIMIT when the session charge reached the trip point (§7.4),
     * NP_HD_ERR_SAFETY_REJECTED when the safety MCU refused the enable, NP_HD_OK before either.  np_hd_session aborts
     * with it, so the UHDR record tells a charge trip from a refusal (NP-FW-HD-001 §8.2). */
    np_hd_status_t fault;
};

/* ── Lifecycle ───────────────────────────────────────────────────────────────── */

/*
 * Initialize stimulation context for the given montage.
 * Maps montage electrodes to tACS driver channels.
 * safety_cb: called when safety MCU responds via SPI.
 */
np_hd_status_t np_hd_stim_init(np_hd_stim_ctx_t         *ctx,
                                 const np_hd_montage_t    *montage,
                                 np_hd_safety_response_cb_t safety_cb);

/* Tear down: forces all driver channels to 0, releases context. */
void np_hd_stim_deinit(np_hd_stim_ctx_t *ctx);

/* ── Impedance check ─────────────────────────────────────────────────────────── */

/*
 * Request the safety MCU to measure electrode impedance for all montage
 * electrodes via 1 kHz AC injection.  Response arrives in safety_cb.
 * Returns NP_HD_ERR_SESSION_ACTIVE if stimulation is already running.
 */
np_hd_status_t np_hd_stim_request_impedance_check(np_hd_stim_ctx_t *ctx);

/* ── Stimulation control ──────────────────────────────────────────────────────── */

/*
 * Request stimulation start.  Sends enable request to safety MCU.
 * Safety MCU confirms impedance + charge density limit before granting.
 * Actual current delivery begins in np_hd_stim_tick() after grant.
 *
 * anode_current_ua: target anode current (≤ NP_HD_MAX_CURRENT_UA).
 *   Cathode currents are anode_current_ua / NP_HD_CATHODE_SPLIT_DENOM each.
 * duration_s: total stimulation time including 30 s ramps.
 */
np_hd_status_t np_hd_stim_start(np_hd_stim_ctx_t *ctx,
                                  uint16_t          anode_current_ua,
                                  uint16_t          duration_s,
                                  uint32_t          now_ms);

/*
 * Immediately stop all stimulation.  Drives all channels to 0 within one
 * SPI transaction.  Safety MCU clears its enable lines independently via
 * the 200 ms heartbeat watchdog (CLAUDE.md §4.2).
 */
void np_hd_stim_stop(np_hd_stim_ctx_t *ctx);

/*
 * Periodic tick — call from a FreeRTOS task at 100 ms interval.
 *
 * Drives the ramp state machine:
 *   RAMP_UP: linearly increases current from 0 to target over 30 s.
 *   STEADY:  holds at target for (duration_s - 60) seconds.
 *   RAMP_DOWN: linearly decreases from target to 0 over 30 s.
 *   DONE:    all channels zeroed; signals session end.
 *
 * Also integrates the charge each electrode carries, in every phase that
 * carries current, and checks it against the DC session ceiling
 * (NP-FW-HD-001 §7.4, REQ-FWHD-01): at NP_HD_CHARGE_TRIP_NC every channel is
 * turned off at once and the phase stays NP_HD_STIM_FAULT, so the session
 * aborts rather than completing.  A FAULT the safety MCU's refusal set is held
 * the same way.
 */
void np_hd_stim_tick(np_hd_stim_ctx_t *ctx, uint32_t now_ms);

/*
 * Deliver the safety MCU's asynchronous response to a previous request.
 * Call from SPI ISR or safety MCU task when SPI reply arrives.
 */
void np_hd_stim_safety_mcu_response(np_hd_stim_ctx_t *ctx,
                                     bool              granted,
                                     const float       impedance_kohm[]);

/* ── Diagnostics ─────────────────────────────────────────────────────────────── */

np_hd_stim_phase_t np_hd_stim_phase(const np_hd_stim_ctx_t *ctx);

/* Accumulated charge delivered to anode electrode this session (µA·s = µC). */
float np_hd_stim_anode_charge_ua_s(const np_hd_stim_ctx_t *ctx);

/*
 * Session charge density at the anode, mC/cm²: the unit of the DC ceiling it is
 * checked against (CLAUDE.md §3).  charge_nc / (1000 × area_mcm2), on the area
 * the check uses.  The anode carries the whole current and each cathode a
 * quarter of it, on the same area, so the anode's density is the highest.
 * This was np_hd_stim_charge_density_uc_cm2(), which divided µC by
 * (area × 1000) and so returned mC/cm² under a µC/cm² name.
 */
float np_hd_stim_charge_density_mc_cm2(const np_hd_stim_ctx_t *ctx);

/*
 * Fill per-electrode state array (NP_HD_RING_ELECTRODE_COUNT entries).
 * Returns NP_HD_ERR_INVALID_ARG if out is NULL.
 */
np_hd_status_t np_hd_stim_get_electrode_states(const np_hd_stim_ctx_t *ctx,
                                                 np_hd_electrode_state_t *out,
                                                 uint8_t                  n);

#endif /* NP_HD_STIM_H */
