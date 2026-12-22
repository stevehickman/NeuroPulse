/*
 * NeurOne sLORETA-guided HD-tDCS — Configuration Constants
 * Document: NP-FW-HD-001 Rev 1 §3
 * Target: NXP i.MX RT1062 (Cortex-M7, 600 MHz)
 *
 * Safety limits per CLAUDE.md §3 T2 additions and Bikson lab (2016) safety
 * analysis for Ag/AgCl sintered 3.5 mm electrodes.
 */

#ifndef NP_HD_CONFIG_H
#define NP_HD_CONFIG_H

#include <stdint.h>

#include "../../common/include/np_shared_constants.h"
#include "../../common/include/np_hw_profiles.h"   /* OI-HWPROF-01 (1): NP_HW_V1_HD_TDCS_ELECTRODE_AREA_CM2 */
#include "../../common/include/np_app_wire_constants.h"   /* OI-HWPROF-01 (3): NP_CLINICAL_TACS_MAX_CHANNELS */
#include "../../common/include/np_safety_mcu_constants.h"   /* NP_CHARGE_DC_LIMIT_MC_CM2, the DC charge ceiling */

/* ── EEG acquisition ────────────────────────────────────────────────────────── */
#define NP_HD_EEG_CHANNELS          21U     /* T2 21-ch qEEG wet gel cap         */
#define NP_HD_RESTING_DURATION_S    120U    /* 2-min eyes-closed resting state   */

/* ── sLORETA source model ───────────────────────────────────────────────────── */
/* Scalar sLORETA (dominant dipole orientation per voxel, pre-selected offline). */
/* Weight matrix precomputed from BEM forward model on MNI152 standard head.    */
#define NP_HD_SLORETA_N_VOXELS      2447U   /* cortical mesh, 7 mm MNI grid      */
#define NP_HD_SLORETA_N_CH          NP_HD_EEG_CHANNELS
/* Weight matrix footprint: 2447 x 21 x float32 = 205,548 B, ON-CHIP.           */
/* This said "in LPSDR4" until NP-SW-CI-001 §4.13 (closes OI-SWCI-46).  There   */
/* is no external SDRAM on this device — nothing configures the SEMC, no part   */
/* is selected — and this matrix plus np_hd_session.c's 9,788 B source-power    */
/* array is the whole demand that named it: 215,336 B against 312,716 B of      */
/* measured free staging region and ~439 KB of unallocated established DTCM.    */
/* Nothing allocates the matrix yet (§8 loads it from the Config partition at   */
/* session start); when something does, it is an ordinary static in .bss unless */
/* a bench measurement earns it DTCM, per §4.12.3.                              */
#define NP_HD_WEIGHT_MATRIX_BYTES   ((uint32_t)(NP_HD_SLORETA_N_VOXELS) *  \
                                     (uint32_t)(NP_HD_SLORETA_N_CH) *      \
                                     (uint32_t)sizeof(float))

/* ── sLORETA spectral analysis (Welch, 500 Hz / 1024 pt = 0.4883 Hz/bin) ───── */
#define NP_HD_SLORETA_FFT_SIZE      1024U
#define NP_HD_SLORETA_OVERLAP       512U    /* 50 % overlap                      */
#define NP_HD_SLORETA_EPOCHS        64U     /* epochs averaged for covariance    */

/* Band bins (0.4883 Hz/bin) */
#define NP_HD_DELTA_BIN_LO          1U      /* 0.49 Hz                           */
#define NP_HD_DELTA_BIN_HI          8U      /* 3.91 Hz                           */
#define NP_HD_THETA_BIN_LO          9U      /* 4.39 Hz                           */
#define NP_HD_THETA_BIN_HI          16U     /* 7.81 Hz                           */
#define NP_HD_ALPHA_BIN_LO          17U     /* 8.30 Hz                           */
#define NP_HD_ALPHA_BIN_HI          26U     /* 12.70 Hz                          */
#define NP_HD_BETA_BIN_LO           27U     /* 13.18 Hz                          */
#define NP_HD_BETA_BIN_HI           61U     /* 29.79 Hz                          */

/* Number of analysis bands (delta, theta, alpha, beta — see np_hd_band_t).     */
#define NP_HD_BAND_COUNT            4U

/*
 * Contiguous FFT-bin span retained per epoch for the per-band cross-spectral
 * covariance.  Only these bins are kept, so the per-epoch spectral scratch is
 * 21 ch × 61 bins × 2 (re/im) × float32 ≈ 10 KB rather than the 168 KB a full
 * 21 × 1024 complex spectrum would need.
 *
 * The four bands above happen to tile this span without gaps today.  Nothing
 * depends on that: np_sloreta.c derives a bin→band table from the macros above
 * at init, and a bin inside the span belonging to no band is simply dropped.
 * Widening or re-cutting a band therefore needs no change outside this header.
 */
#define NP_HD_BAND_BIN_LO           NP_HD_DELTA_BIN_LO
#define NP_HD_BAND_BIN_HI           NP_HD_BETA_BIN_HI
#define NP_HD_BAND_BIN_COUNT        ((NP_HD_BAND_BIN_HI) - (NP_HD_BAND_BIN_LO) + 1U)

/* ── Electrode geometry ─────────────────────────────────────────────────────── */
/* Ag/AgCl sintered 3.5 mm diameter, dual-rated EEG recording + tDCS delivery. */
#define NP_HD_ELECTRODE_DIAM_MM     3.5f
/* OI-HWPROF-01 (1): the area is a hardware design constant, HD_TDCS_ELECTRODE_AREA_CM2 in the hardware profile
 * (hardware/profiles/hw-v<N>.json, π × (0.175 cm)² = 0.0962 cm²), read from np_hw_profiles.h, which
 * scripts/sync-constants.ts writes from it; the apps and the hub read the same figure.  This module has no
 * hardware version of its own and takes version 1's, the only version there is; a second version whose HD
 * electrode differs needs the module to be told its helmet's version (OI-HWPROF-01).  The m² figure is
 * computed from it, never stated beside it (CLAUDE.md §18). */
#define NP_HD_ELECTRODE_AREA_CM2    NP_HW_V1_HD_TDCS_ELECTRODE_AREA_CM2
#define NP_HD_ELECTRODE_AREA_M2     (NP_HD_ELECTRODE_AREA_CM2 * 1.0e-4f) /* for A/m² computation */
/* The same area in milli-cm², FLOORED (96), as the hub declares it to the safety MCU (np_safety_chan_limit_cmd_t in
 * np_spi_wire_types.h): a smaller area is a smaller charge budget, so the floor is the strict direction.  The session
 * charge budget below is computed on it, so this module's check and the safety MCU's interlock divide by one number. */
#define NP_HD_ELECTRODE_AREA_MCM2   NP_HW_V1_HD_TDCS_ELECTRODE_AREA_MCM2

/* ── Safety limits (enforced by safety MCU — app cannot override) ───────────── */
/*
 * ⚠ THE THREE LIMITS BELOW CANNOT ALL HOLD ON THIS ELECTRODE — OI-TCAP-01.
 * Surfaced by NP-HW-TCAP-001 §4.2 while specifying what the cap conductor must
 * carry.  On NP_HD_ELECTRODE_AREA_CM2 = 0.0962 cm²:
 *
 *   2 mA  → 207.9 A/m², which is 34.6x NP_HD_MAX_ELECTRODE_DENSITY_A_M2 (6.0).
 *           Delivering 2 mA within that density needs ~3.33 cm² — a 20.6 mm
 *           pellet, not 3.5 mm.  3.5 mm is an EEG dimension carried into a
 *           stimulation duty.
 *   40 µC/cm² per phase caps a sinusoid at I <= 3.85 µC * pi * f, i.e. 0.48 mA
 *           at 40 Hz and 1.21 mA at 100 Hz — so the clinical tACS ceiling of
 *           4 mA is unreachable across the whole band.  The binding limit is
 *           frequency-dependent and NO CONSTANT HERE EXPRESSES THAT.
 *
 * NOT A LIVE HAZARD: the T2 module drivers are stubs (np_mod_t2_stubs.c), no cap
 * exists, and the safety MCU's charge-density interlock is an independent path.
 * It is a specification defect, and it must not reach a cap drawing.  Resolving
 * it (enlarge the electrode / lower the current / revisit the 6.0 A/m² basis for
 * 3.5 mm HD electrodes) is an EE + Clinical decision — do not pick one here.
 */
#define NP_HD_MAX_CURRENT_UA        2000U   /* 2 mA per electrode                */
/* µC/cm² per PHASE: the ceiling for the charge-balanced waveforms these electrodes carry (clinical tACS on the T2 cap,
 * NP-HW-TCAP-001 §4.2).  It is NOT the HD-tDCS ceiling.  HD-tDCS is DC, and CLAUDE.md §3 gives a DC channel its charge
 * per SESSION; comparing a session total with a per-phase limit is the error np_hd_stim.c made until 2026-12-12.  The
 * HD-tDCS ceiling is NP_HD_SESSION_CHARGE_LIMIT_NC below. */
#define NP_HD_MAX_CHARGE_DENSITY_UC_CM2   40.0f /* µC/cm² per phase (charge-balanced) */
/* OI-TCAP-02: this macro and NP_HD_ELECTRODE_AREA_M2 have NO production
 * consumer.  The only reference in the tree asserts that this constant is
 * <= 6.0f, which is a tautology over a #define and not a check on any delivered
 * current.  A declared limit that nothing enforces reads as a control in a
 * design review and is not one.  Give it a consumer or retire it. */
#define NP_HD_MAX_ELECTRODE_DENSITY_A_M2   6.0f /* tissue current density limit  */
/* The HD-tDCS ramp is a fixed 30 s, up and down.  It is fixed because it is the tDCS ramp the specification sets
 * (CLAUDE.md §3), not a value tuned for HD; it may not be shorter than the tDCS minimum, which the assertion holds, so
 * a change to that minimum cannot leave this one under it. */
#define NP_HD_RAMP_DURATION_S       30U
_Static_assert(NP_HD_RAMP_DURATION_S >= NP_TDCS_MIN_RAMP_S, "the HD-tDCS ramp is under the minimum tDCS ramp (NP_TDCS_MIN_RAMP_S)");
#define NP_HD_RAMP_MS               ((uint32_t)NP_HD_RAMP_DURATION_S * 1000U)   /* the one place the ramp is read in ms */

/* Charge per phase on one electrode, µC: the per-phase density times the area (3.85 µC today).  Computed from the two,
 * never stated beside them (CLAUDE.md §18): it used to be the literal 3.85f, which would not have moved with either.
 * Charge-balanced waveforms only, like the density it comes from. */
#define NP_HD_MAX_CHARGE_PER_PHASE_UC   (NP_HD_MAX_CHARGE_DENSITY_UC_CM2 * NP_HD_ELECTRODE_AREA_CM2)

/* ── HD-tDCS session charge (DC) — NP-FW-HD-001 §7.4, REQ-FWHD-01 ─────────── */
/*
 * HD-tDCS is DC, so its charge ceiling is the per-session one (CLAUDE.md §3: 150 mC/cm² per session per electrode,
 * derived in NP-DT-001 §3.2.1 and DI-SAFE-01, still awaiting regulatory sign-off under OI-CHARGE-06).
 * NP_CHARGE_DC_LIMIT_MC_CM2 is that ceiling: TDCS_MAX_SESSION_CHARGE_DENSITY_MC_CM2 in common/npps/constants.json,
 * written into np_safety_mcu_constants.h by scripts/sync-constants.ts.  The safety MCU's charge monitor
 * (np_charge_monitor.c) compiles the same header, so this check and the Class C interlock compare against one figure.
 *
 * The budget on one electrode, in nC, is computed from it and the area exactly as np_charge_monitor.c's
 * session_limit_nc() computes the safety MCU's:
 *
 *   mC/cm² × (area_mcm2 / 1000) cm² × 10⁶ nC/mC  =  ceiling × 1000 × area_mcm2
 *
 * That is 14,400,000 nC (14.4 mC) on the 3.5 mm electrode today, which 1 mA carries in 14.4 s.  The 30 s ramp up of a
 * 1 mA session (NP_HD_DEFAULT_CURRENT_UA) carries 15 mC by itself, so no such session can finish inside the ceiling.
 * That is the open conflict of OI-CHARGE-06 (and the OI-FMEA-08 brief §2.5), not a property of this check.
 */
#define NP_HD_SESSION_CHARGE_LIMIT_NC \
    ((uint64_t)NP_CHARGE_DC_LIMIT_MC_CM2 * 1000ULL * (uint64_t)NP_HD_ELECTRODE_AREA_MCM2)

/*
 * The software check stops the session at 95 % of that budget.  NOT DERIVED (UC-381): no source or derivation for the
 * 95 % was found, and whether any margin is kept, and whether a charge cutoff should ramp down rather than stop at once,
 * is OI-FMEA-08 (docs/human-input/oi-fmea-08-charge-cutoff-ramp.md).  It reserves no room for a ramp: on reaching it,
 * every channel is turned off at once.  The trip point is floored to a whole nC, the strict direction.
 */
#define NP_HD_CHARGE_TRIP_PERCENT   95U
#define NP_HD_CHARGE_TRIP_NC        (NP_HD_SESSION_CHARGE_LIMIT_NC * (uint64_t)NP_HD_CHARGE_TRIP_PERCENT / 100ULL)

/* ── Montage configuration ──────────────────────────────────────────────────── */
#define NP_HD_RING_CATHODE_COUNT    4U      /* 4×1: 4 return cathodes            */
#define NP_HD_RING_ELECTRODE_COUNT  5U      /* 1 anode + 4 cathodes              */
#define NP_HD_BILATERAL_ELEC_COUNT  10U     /* bilateral 4×1: 10 total           */
#define NP_HD_STD_2ELEC_COUNT       2U      /* standard 2-electrode fallback     */

/* Cathode current per electrode in 4×1 ring (current splits equally):          */
/* anode current / 4. For 1 mA anode: 0.25 mA per cathode.                     */
#define NP_HD_CATHODE_SPLIT_DENOM   4U

/* ── tACS driver channel mapping ────────────────────────────────────────────── */
/* 21-ch tACS driver: one channel per cap electrode, no sharing.  Specified by  */
/* NP-HW-TCAP-001 §3; see the note above k_driver_channel[] in np_hd_montage.c  */
/* for why this is not 16.  The count is the hardware profiles'               */
/* CLINICAL_TACS_MAX_CHANNELS, generated into np_app_wire_constants.h          */
/* (OI-HWPROF-01 (3)), the macro the hub's NP_CLIN_TACS_CHANNELS also is; it   */
/* must equal the §3 row count (checked by check-tcap-map.ts).                 */
#define NP_HD_DRIVER_CHANNELS       NP_CLINICAL_TACS_MAX_CHANNELS
/* Returned by np_hd_electrode_driver_channel() for an out-of-range electrode. */
#define NP_HD_DRIVER_CH_NONE        0xFFU

/* ── Impedance and quality checks ───────────────────────────────────────────── */
#define NP_HD_MAX_IMPEDANCE_KOHM    10U     /* abort stimulation if exceeded     */
#define NP_HD_IMPEDANCE_CHECK_FREQ_HZ 1000U /* AC impedance check frequency     */

/* ── Concurrent EEG during tDCS ─────────────────────────────────────────────── */
/* ADS1299 input MUX switches to short during current steps to suppress DC jump.*/
#define NP_HD_EEG_BLANK_WINDOW_US   200U    /* blanking per current step edge    */
/* SNR threshold for FAI-HD04 acceptance: EEG SNR ≥ 20 dB in alpha band        */
#define NP_HD_EEG_MIN_SNR_DB        20.0f

/* ── Stimulation session parameters ─────────────────────────────────────────── */
#define NP_HD_DEFAULT_CURRENT_UA    1000U   /* 1 mA anode (within 2 mA limit)   */
/* The one limit on session length, and it is DERIVED (the principal, 2026-11-19: a limit may rest on a mechanical or
 * implementation reason).  A session holds a ramp up and a ramp down of NP_HD_RAMP_DURATION_S each, and the ramp down
 * starts at (length - one ramp), so a session shorter than two ramps would start ramping down before it finished ramping
 * up, and its steady-phase end would wrap below zero.  np_hd_stim_start refuses it. */
/* The formula is written once, as a macro, because _Static_assert needs a constant expression and a function call is not
 * one.  The function and every compile-time check use this macro, so they cannot disagree. */
#define NP_HD_MIN_SESSION_FOR_RAMP_S(ramp_s)   (2U * (uint32_t)(ramp_s))   /* a ramp up and a ramp down */
static inline uint32_t np_hd_min_session_s(uint32_t ramp_s)
{
    return NP_HD_MIN_SESSION_FOR_RAMP_S(ramp_s);
}
/* With today's fixed ramp.  The minimum is a function of the ramp, so it moves with it: change NP_HD_RAMP_DURATION_S and this
 * changes, and a ramp that becomes a per-session value passes its own length to np_hd_min_session_s() where the session is
 * checked (np_hd_stim_start). */
#define NP_HD_MIN_SESSION_S         NP_HD_MIN_SESSION_FOR_RAMP_S(NP_HD_RAMP_DURATION_S)   /* 60 s today */

/* Session length DEFAULTS, not limits (the principal, 2026-11-19).  Nothing refuses a session for being shorter than the
 * first or longer than the second: a limit needs research literature that documents why it should exist (or a mechanical
 * reason, as above), and none is cited for either figure (register row UC-190).  What bounds the dose is the safety MCU's
 * per-session charge ceiling (CLAUDE.md §3), whatever the length.  The first is also the length used when a session is
 * configured with none. */
#define NP_HD_DEFAULT_SESSION_MIN_S 120U    /* 2 minutes: the shortest the defaults suggest */
#define NP_HD_DEFAULT_SESSION_MAX_S 1800U   /* 30 minutes: the longest the defaults suggest; no firmware path reads it */
_Static_assert(NP_HD_DEFAULT_SESSION_MIN_S >= NP_HD_MIN_SESSION_S, "the default session must be one that can run");

/* ── Safety MCU heartbeat ───────────────────────────────────────────────────── */
/* HD-tDCS shares the 200 ms SPI heartbeat from the main safety architecture.   */
/* All HD-tDCS enable lines are owned by the safety MCU GPIO (CLAUDE.md §4.2). */

/* ── MNI coordinate range ───────────────────────────────────────────────────── */
#define NP_HD_MNI_COORD_MAX_MM      150     /* maximum MNI coordinate magnitude  */

/* ── SHDR telemetry keys ─────────────────────────────────────────────────────── */
#define NP_HD_SHDR_SESSION_KEY      "hd_tdcs_session_v1"
#define NP_HD_SHDR_IMPEDANCE_KEY    "hd_electrode_impedance_v1"
#define NP_HD_SHDR_MONTAGE_KEY      "hd_montage_log_v1"

#endif /* NP_HD_CONFIG_H */
