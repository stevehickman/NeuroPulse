/*
 * NeurOne 1064nm Smart Zone Module — Configuration Constants
 * Document: NP-FW-PBM1064-001 Rev 1 §3
 * Target: ST STM32N657 (Cortex-M55, 600 MHz)
 *
 * Hardware context:
 *   Pin 10 = SDA (repurposed LED_B line), Pin 11 = SCL
 *   Pin 18 = ZONE_ID: 3.3 kΩ for smart module, 10k–220k for base modules
 *   10 kΩ pull-up to 3.3 V on hub PCB.
 *
 *   Smart module ZONE_ID (3.3 kΩ):
 *     Vout = 3.3 V × 3300 / (10000 + 3300) = 0.819 V → ADC ≈ 1016 counts
 *   Threshold: ADC < 1100 → smart module; 1100–4000 → base module.
 */

#ifndef NP_PBM_CONFIG_H
#define NP_PBM_CONFIG_H

#include "../../common/include/np_shared_constants.h"

/* ── Smart module ZONE_ID ADC threshold ─────────────────────────────────────── */

#define NP_PBM_ADC_SMART_MAX        1099U   /* < 1100 → smart module detected  */
#define NP_PBM_ADC_BASE_MIN         1100U   /* ≥ 1100 → base module ladder     */
#define NP_PBM_ADC_NO_MODULE_MIN    4000U   /* ≥ 4000 → no module present      */

/* ── Debounce (RISK-18; same policy as base modules) ─────────────────────────── */

#define NP_PBM_DEBOUNCE_READS       3U      /* ADC reads per cycle             */
#define NP_PBM_DEBOUNCE_MAJORITY    2U      /* ≥ 2/3 must agree                */
#define NP_PBM_DEBOUNCE_INTERVAL_MS 100U
#define NP_PBM_INSERTION_SETTLE_MS  20U
#define NP_PBM_REMOVAL_DEBOUNCE_MS  50U
#define NP_PBM_POLL_IDLE_MS         50U
#define NP_PBM_POLL_ACTIVE_MS       100U

/* ── I2C protocol ───────────────────────────────────────────────────────────── */

/* On-module 3-channel LED driver I2C address (7-bit). */
#define NP_PBM_I2C_ADDR             0x30U
#define NP_PBM_I2C_PROBE_TIMEOUT_MS 5U
#define NP_PBM_I2C_CLK_HZ          400000UL   /* 400 kHz fast mode            */
#define NP_PBM_I2C_STATUS_POLL_MS   5000U      /* 5 s periodic STATUS read     */

/* ── Driver IC register addresses (0x00–0x0D) ───────────────────────────────── */

#define NP_PBM_REG_STATUS           0x00U
#define NP_PBM_REG_CH_ENABLE        0x01U
#define NP_PBM_REG_CUR_A            0x02U   /* 660nm                          */
#define NP_PBM_REG_CUR_B            0x03U   /* 808nm                          */
#define NP_PBM_REG_CUR_C            0x04U   /* 1064nm                         */
/* 0x05-0x07 were PWM_FREQ_A/B/C, one-byte codes for six frequencies.  They are retired and reserved (read 0, writes
 * acknowledged and ignored); the pulse frequency is now the 32-bit millihertz registers FREQ_x below
 * (NP-FW-PBM1064-001 s5.1, s5.2; OI-PBMTILE-01). */
#define NP_PBM_REG_DUTY_A           0x08U
#define NP_PBM_REG_DUTY_B           0x09U
#define NP_PBM_REG_DUTY_C           0x0AU
#define NP_PBM_REG_THERMAL          0x0BU
#define NP_PBM_REG_FAULT_LATCH      0x0CU
#define NP_PBM_REG_CONFIG           0x0DU
/* Pulse frequency, millihertz, 32 bits little-endian, 0 = continuous wave.  One register per channel, four bytes each. */
#define NP_PBM_REG_FREQ_A           0x12U
#define NP_PBM_REG_FREQ_B           0x16U
#define NP_PBM_REG_FREQ_C           0x1AU

/* ── STATUS register bit masks ───────────────────────────────────────────────── */

#define NP_PBM_STATUS_FAULT         (1U << 0)
#define NP_PBM_STATUS_THERMAL       (1U << 1)
#define NP_PBM_STATUS_OCP_A         (1U << 2)
#define NP_PBM_STATUS_OCP_B         (1U << 3)
#define NP_PBM_STATUS_OCP_C         (1U << 4)

/* ── CH_ENABLE register bit masks ────────────────────────────────────────────── */

#define NP_PBM_CH_A_EN              (1U << 0)   /* 660nm                      */
#define NP_PBM_CH_B_EN              (1U << 1)   /* 808nm                      */
#define NP_PBM_CH_C_EN              (1U << 2)   /* 1064nm                     */
#define NP_PBM_CH_ALL_EN            (NP_PBM_CH_A_EN | NP_PBM_CH_B_EN | NP_PBM_CH_C_EN)

/* ── CONFIG register bit masks ───────────────────────────────────────────────── */

#define NP_PBM_CONFIG_SOFT_RESET    (1U << 0)
#define NP_PBM_CONFIG_PWM_MODE      (1U << 1)
#define NP_PBM_CONFIG_SYNC_EN       (1U << 2)

/* ── Duty cycle ceiling (25%, IEC 60601 peak pulsed limit) ──────────────────── */

/*
 * DUTY register encodes 0.5% per LSB: 0x00=0%, 0x32=25%, 0xC8=100%.
 * Hub firmware never writes > NP_PBM_DUTY_MAX_REG to any DUTY register: a command
 * above it is REFUSED, never clamped (NP-FW-HUB-001 REQ-FWHUB-78).  INTERIM: the
 * 25 % cap is retired as policy (CLAUDE.md Rev 59) and this bound goes when the
 * pre-signing check of OI-HEXTILE-31 is built.
 */
#define NP_PBM_DUTY_MAX_REG         0x32U   /* 50 decimal; 25% duty           */
#define NP_PBM_DUTY_FULL_REG        0xC8U   /* 200 decimal; 100% (CW ref)     */

/* ── Pulse frequency ─────────────────────────────────────────────────────────── */

/* 0 millihertz is continuous wave.  Any other value is a frequency in millihertz.  There is no code table: the six
 * codes of NP-FW-PBM1064-001 s5.2 (2, 6, 10, 20 and 40 Hz and CW) are retired (OI-PBMTILE-01, the principal,
 * 2026-11-21).  Which frequencies a tile can realise is the tile's to state and to refuse (OI-PBMTILE-03). */
#define NP_PBM_FREQ_CW_MHZ          0U
#define NP_PBM_FREQ_RESET_MHZ       40000U  /* the tile's reset value, 40 Hz (NP-FW-HEXTILE-001 s5.2) */
/* np_pbm_drive_map_eeg_freq() returns this when the frequency is to stay as it is. */
#define NP_PBM_FREQ_NO_CHANGE       0xFFFFFFFFU

/* ── Thermal limits (IEC 60601, CLAUDE.md §3) ───────────────────────────────── */

#define NP_PBM_THERMAL_FAULT_C      62U     /* NTC junction — THERMAL register  */
#define NP_PBM_THERMAL_CUTOFF_C     65U     /* immediate all-channel disable    */
#define NP_PBM_THERMAL_RECHECK_MS   5000U   /* ms after throttle before retry  */

/* ── Dose limits (per wavelength, per zone, per session; NP-SES-1064-001) ───── */

#define NP_PBM_DOSE_LIMIT_660_J_CM2        60.0f
#define NP_PBM_DOSE_LIMIT_808_J_CM2        60.0f
#define NP_PBM_DOSE_LIMIT_1064_J_CM2       36.0f   /* conservative; see OI-SES-01 */

/* Aggregate irradiance ceiling (OI-PBM-05 — pending RISK-03 regulatory opinion). */
#define NP_PBM_AGGREGATE_IRRADIANCE_MW_CM2 600.0f

/* ── Dose metering ───────────────────────────────────────────────────────────── */

#define NP_PBM_DOSE_TICK_HZ         10U     /* PD ADC sample + dose integrate  */
#define NP_PBM_DOSE_TICK_MS         (1000U / NP_PBM_DOSE_TICK_HZ)
#define NP_PBM_NTC_POLL_HZ          1U
#define NP_PBM_NTC_POLL_MS          1000U

/* PD2 minimum count to declare it "stable" (not a dead channel) for fouling test.*/
#define NP_PBM_PD2_STABLE_MIN       200U

/* Fouling: ratio drops >20% below nominal (PD2 remains stable). */
#define NP_PBM_FOULING_RATIO_THRESH 0.80f

/* Aging: absolute PD1 count drops below this with ratio stable (% of factory ADC).*/
#define NP_PBM_AGING_PD1_PMIN      0.70f   /* 70% of factory baseline         */

/* EEG-adaptive hysteresis: freq code only updates after N consecutive ticks. */
#define NP_PBM_EEG_HYSTERESIS_TICKS 3U

/* ── Session parameters ──────────────────────────────────────────────────────── */

#define NP_PBM_RAMP_DURATION_S      30U
#define NP_PBM_RAMP_TICK_MS         NP_PBM_DOSE_TICK_MS  /* 100 ms        */
#define NP_PBM_SESSION_DUR_MIN_S    60U
#define NP_PBM_SESSION_DUR_MAX_S    3600U

/* ── Calibration ─────────────────────────────────────────────────────────────── */

#define NP_PBM_WL_COUNT             3U      /* 0=660nm, 1=808nm, 2=1064nm     */

/*
 * NP_PBM_ZONE_COUNT bounds np_pbm_detect_ctx_t (the physical ZONE_ID
 * resistor-ladder debounce state machine) ONLY. It is retained solely to keep
 * that RETIRED-but-still-linked code building (NP-HW-HUB-001 Rev 3 §9.1: UID
 * auto-inventory replaces ZONE_ID detection). Do NOT use it to size any
 * session-descriptor / dose / drive / calibration array — those are bounded
 * by NP_PBM_SESSION_MAX_ACTIVE_SOCKETS below.
 */
#define NP_PBM_ZONE_COUNT           5U      /* ZM-01 through ZM-05 (retired detection path) */

/*
 * ── Session descriptor v5 addressing (NP-SES-1064-001 §1) ───────────────────
 *
 * NP-HEX-ZM-001 replaced the 5 fixed zone-module slots with a hex-tiled
 * lattice of ~30-80 sockets (up to the 128-socket addressing domain). Per
 * NP-HW-HUB-001 Rev 3 §10, the session descriptor's socket targeting reuses
 * NP Hub Protocol v2's NP_PROTO_TARGET_SOCKET_MASK representation — a 16-byte
 * (128-bit), LSB-first, 0-based socket bitmap sized to NP_HEXMAP_MAX_SOCKETS
 * (firmware/hub_control/include/np_hub_config.h) — rather than a per-socket
 * ID list: under inclusive midline zone membership a list can carry a socket
 * twice, and a duplicate means double J/cm² on the same module. A bitmap
 * cannot express the duplicate.
 *
 * NP_PBM_SOCKET_MASK_BYTES is deliberately kept equal in VALUE to
 * hub_control's NP_HUB_SOCKET_MASK_BYTES (both 128 bits / NP_HEXMAP_MAX_SOCKETS)
 * without a #include dependency: firmware/hub_control links firmware/pbm
 * (not the reverse), so pulling in hub_control's header here would invert that
 * edge. The two constants are cross-referenced by comment on both sides;
 * host tests assert the numeric match. Tightening this into a shared header
 * both modules include is flagged as a follow-on, not done here.
 */
#define NP_PBM_SOCKET_MASK_BYTES    16U     /* 128 bits; == hub_control NP_HUB_SOCKET_MASK_BYTES */

/*
 * The socket index domain the HAL is addressed over: 0 .. NP_PBM_SOCKET_DOMAIN-1.
 * Derived from the mask width rather than stated again, so it cannot disagree
 * with it (OI-FWHUB-12).
 */
#define NP_PBM_SOCKET_DOMAIN        (NP_PBM_SOCKET_MASK_BYTES * 8U)

/*
 * ── Module UID length (OI-HUB-C06) ───────────────────────────────────────────
 *
 * Dose-metering calibration is keyed to the MODULE's UID, never to the socket
 * it happens to occupy: K_PD1/K_PD2/K_ratio_nom characterise a particular
 * module's LEDs and photodiodes, measured on that module at manufacture
 * (NP-FW-PBM1064-001 §6.6). Under hex tiling tiles are universal and
 * swappable, so a location-keyed table — 5 zones or 128 sockets, the size is
 * not the point — applies the previous occupant's coefficients after any swap,
 * and does so invisibly because cal_source would still read NP_CAL_FACTORY
 * (NP-HW-HUB-001 Rev 3 §9.5).
 *
 * DECIDED, NOT BUILT (2026-12-30): each module is to store its own calibration,
 * read by the hub at start-up. Today the values come only from the hub's
 * UID-keyed record, through the provider the hub installs
 * (np_pbm_dose_set_cal_provider()), or are the firmware defaults. A module
 * whose own record is missing or bad is to be refused and not lit; today a
 * missing hub record runs on those defaults with NP_CAL_DEFAULT
 * (NP-FW-HUB-001 REQ-FWHUB-147; NP-FW-PBM1064-001 §6.2, §6.6).
 *
 * Kept equal in VALUE to hub_control's NP_HEXMAP_UID_LEN for exactly the same
 * reason NP_PBM_SOCKET_MASK_BYTES is: hub_control links this library, not
 * the reverse, so including np_module_map.h here would invert that edge. Host
 * tests assert the numeric match from the hub_control side, where both headers
 * are visible.
 */
#define NP_PBM_MODULE_UID_LEN       8U      /* == hub_control NP_HEXMAP_UID_LEN */

/*
 * A session descriptor carries a small list of (socket_mask, preset) groups
 * rather than one mask + one preset, because v4's per-zone independence
 * (distinct current/freq/duty per zone — e.g. "Gamma+theta coupled" split-
 * zone protocols, NP-SES-1064-001 §2 preset 0x05) must carry over unchanged
 * (NP-HW-HUB-001 Rev 3 §10). A realistic session needs at most a couple of
 * distinct simultaneous presets; 4 is a generous bound.
 */
#define NP_PBM_SESSION_MAX_PRESET_GROUPS  4U

/*
 * Capacity of the per-session working arrays (drive state, dose state, calibration, UID, NTC, EEG hysteresis)
 * and of the in-RAM session records: ONE ENTRY FOR EVERY ADDRESS THE DESCRIPTOR CAN NAME, which is the whole
 * socket-mask domain (NP_PBM_SOCKET_DOMAIN, 128).  It is the width of the addressing scheme, not an estimate of
 * how many sockets a session usually lights, so no descriptor can address more distinct sockets than there is
 * room for, and a session is never refused for want of capacity (REQ-FWHUB-64: only the helmet's addressable
 * sockets, how many are filled, and power and heat limits determined at runtime may limit how many modules are
 * driven at once).  Until `REQ-FWHUB-64` (NP-FW-HUB-001) this was 32, on the assumption that "a session realistically only
 * touches a handful of sockets"; that assumption refused a drive of 40 of the 80 sockets of the shipped lattice
 * (OI-FWHUB-27, register row UC-119).
 *
 * Cost, measured 2026-11-02 for the structures sized by it: np_pbm_session_ctx_t 5.3 KB at 32 entries and 20.3 KB
 * at 128; np_pbm_session_record_t 0.5 KB and 2.1 KB.  Neither record is serialized as a fixed array (the SHDR
 * summary is "built and never written", np_pbm_types.h; the UHDR socket records are written one per socket), so no
 * stored format depends on it.  np_pbm_session_desc_expand() still takes its capacity as an argument and still
 * refuses a descriptor that exceeds it, fail closed, rather than truncating.
 */
#define NP_PBM_SESSION_MAX_ACTIVE_SOCKETS  NP_PBM_SOCKET_DOMAIN

/* ── TIA gain switch (Vishay DG2788A, Hub PCB Rev B — OI-PBM-HW-01) ────────── */

/*
 * GAIN_SEL GPIO assignment: GPIO_B0_04..08 on the i.MX RT1062 (no STM32N657 pins chosen).
 * LOW  → DG2788A selects Rf_A = 47 kΩ (base module / absent; silicon PD range)
 * HIGH → DG2788A selects Rf_B = 22 kΩ (smart module; InGaAs 2× responsivity)
 *
 * Must be asserted HIGH after ZONE_ID debounce confirms smart module (ADC < 1100)
 * and BEFORE np_pbm_hal_i2c_mux_enable() is called for that slot.
 * Must be deasserted LOW after I2C mux disable on smart module removal.
 * Must be initialized LOW for all slots before zone detection task starts.
 */
#define NP_PBM_TIA_RF_HIGH_OHMS     47000U  /* base / absent — silicon PD     */
#define NP_PBM_TIA_RF_LOW_OHMS      22000U  /* smart module — InGaAs PD       */

/* Minimum hold time (µs) after GAIN_SEL assertion before I2C mux enable.       */
/* DG2788A switch propagation delay < 1 µs; 10 µs provides margin.             */
#define NP_PBM_TIA_GAIN_SETTLE_US   10U

/* ── FreeRTOS task parameters ────────────────────────────────────────────────── */

#define NP_PBM_TASK_STACK_WORDS     768U
#define NP_PBM_TASK_PRIORITY        4U

/* ── T2 combined session (1064nm + 1170nm laser) — NP-SES-1064-001 §6 ─── */

#define NP_T2_COMBINED_VERSION          0x01U

/*
 * 1170nm deep PBM laser (subcortical, T2 only).
 * TEC-stabilized laser diodes; dose metering via integrated monitor PD in T2 laser module.
 * Spec: ≤1000 mW/cm² peak irradiance (CLAUDE.md §3 T2 additions).
 */
#define NP_T2_1170_IRRADIANCE_MAX_MW_CM2    1000.0f
#define NP_T2_1170_DOSE_LIMIT_J_CM2         60.0f   /* conservative first-revision limit */
#define NP_T2_1170_TEC_FAULT_C              45.0f   /* TEC coolant temp — throttle threshold */
#define NP_T2_1170_TEC_CUTOFF_C             50.0f   /* immediate laser disable             */
#define NP_T2_1170_DUTY_MAX_PCT             100U    /* laser duty; duty cycle is TEC-limited */
#define NP_T2_1170_RAMP_DURATION_S          30U     /* parallel with 1064nm ramp           */
#define NP_T2_1170_STATUS_POLL_MS           1000U   /* TEC temp and dose poll rate          */

/*
 * sLORETA target MNI stub coordinates (DLPFC_L default for depression protocol).
 * Real values supplied by np_fw_sloreta module at session start (OI-SES-T2-01).
 */
#define NP_T2_SLORETA_STUB_MNI_X       ((int16_t)(-40))
#define NP_T2_SLORETA_STUB_MNI_Y       ((int16_t)(  40))
#define NP_T2_SLORETA_STUB_MNI_Z       ((int16_t)(  30))

#endif /* NP_PBM_CONFIG_H */
