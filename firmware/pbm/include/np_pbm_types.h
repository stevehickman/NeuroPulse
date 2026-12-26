/*
 * NeurOne 1064nm Smart Zone Module — Type Definitions
 * Document: NP-FW-PBM1064-001 Rev 1 §4
 */

#ifndef NP_PBM_TYPES_H
#define NP_PBM_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "np_pbm_config.h"

/* ── Status codes ───────────────────────────────────────────────────────────── */

typedef enum {
    NP_PBM_OK                   =  0,
    NP_PBM_ERR_INVALID_ARG      = -1,
    NP_PBM_ERR_NOT_SMART        = -2,  /* ADC reading is base module range     */
    NP_PBM_ERR_DEBOUNCE_FAIL    = -3,  /* < 2/3 ADC reads agreed              */
    NP_PBM_ERR_I2C_PROBE_FAIL   = -4,  /* no ACK from driver IC at 0x30       */
    NP_PBM_ERR_I2C_WRITE        = -5,
    NP_PBM_ERR_I2C_READ         = -6,
    NP_PBM_ERR_DRIVER_FAULT     = -7,  /* STATUS.FAULT set on driver IC       */
    NP_PBM_ERR_THERMAL          = -8,
    NP_PBM_ERR_OCP              = -9,  /* over-current protection triggered   */
    NP_PBM_ERR_DOSE_LIMIT       = -10, /* per-wavelength dose limit reached   */
    NP_PBM_ERR_IRRADIANCE_LIMIT = -11, /* aggregate irradiance ceiling        */
    NP_PBM_ERR_SESSION_ACTIVE   = -12,
    NP_PBM_ERR_NO_SESSION       = -13,
    NP_PBM_ERR_SIG_INVALID      = -14, /* Ed25519 session descriptor failed   */
    NP_PBM_ERR_ADC_TIMEOUT      = -15,
    NP_PBM_ERR_SAFETY_REJECTED  = -16, /* safety MCU denied enable            */
    NP_PBM_ERR_INVALID_ADDRESS  = -17, /* a descriptor names a socket the helmet does not have (REQ-FWHUB-64) */
    NP_PBM_ERR_FREQ_REFUSED     = -18, /* the tile did not keep the frequency written: it reads back another (OI-PBMTILE-01) */
} np_pbm_status_t;

/* ── Slot type (result of ZONE_ID ADC classification) ───────────────────────── */

typedef enum {
    NP_SLOT_ABSENT      = 0,   /* ADC ≥ NP_PBM_ADC_NO_MODULE_MIN            */
    NP_SLOT_SMART       = 1,   /* ADC < NP_PBM_ADC_SMART_MAX; I2C driver IC  */
    NP_SLOT_BASE_MODULE = 2,   /* ADC in base ladder range; standard 2-LED zone  */
} np_slot_type_t;

/* ── Wavelength index (used for coefficient arrays) ─────────────────────────── */

typedef enum {
    NP_WL_660NM  = 0,
    NP_WL_808NM  = 1,
    NP_WL_1064NM = 2,
} np_wl_idx_t;

/* ── TIA gain setting (Vishay DG2788A, Hub PCB Rev B — OI-PBM-HW-01) ────────── */

typedef enum {
    NP_TIA_GAIN_HIGH = 0,  /* GAIN_SEL LOW  → Rf = 47 kΩ (default; base / absent) */
    NP_TIA_GAIN_LOW  = 1,  /* GAIN_SEL HIGH → Rf = 22 kΩ (smart module; InGaAs)   */
} np_tia_gain_t;

/* ── Smart module detection state machine ───────────────────────────────────── */

typedef enum {
    NP_SM_IDLE        = 0,   /* polling for insertion                              */
    NP_SM_SETTLING    = 1,   /* contact settle delay                               */
    NP_SM_DEBOUNCING  = 2,   /* 3 ADC reads in progress                           */
    NP_SM_I2C_PROBING = 3,   /* sending I2C address probe                         */
    NP_SM_ANNOUNCING  = 4,   /* bone conduction announcement via np_za            */
    NP_SM_ACTIVE      = 5,   /* module confirmed, I2C operational                 */
    NP_SM_REMOVING    = 6,   /* removal debounce in progress                      */
} np_sm_state_t;

/* ── Per-slot detection context ─────────────────────────────────────────────── */

typedef struct {
    np_sm_state_t  state;
    np_slot_type_t slot_type;        /* confirmed type after debounce              */
    np_tia_gain_t  tia_gain;         /* current DG2788A gain setting for this slot */
    uint16_t       adc_reads[NP_PBM_DEBOUNCE_READS];
    uint8_t        read_count;
    uint32_t       next_read_ms;
    uint32_t       settle_until_ms;
    uint32_t       removal_since_ms;
    bool           removal_debounce_active;
    bool           i2c_probed;
} np_sm_slot_ctx_t;

/* ── Module UID (component identifier — SHDR class) ─────────────────────────── */

/*
 * Mirrors hub_control's np_module_uid_t byte-for-byte without including
 * np_module_map.h (link direction: hub_control links this library, not the
 * reverse — see NP_PBM_MODULE_UID_LEN in np_pbm_config.h).
 *
 * An all-zero UID means "empty socket / unknown module", identically to
 * np_module_uid_is_zero() on the hub side. It is never a valid calibration key.
 */
typedef struct {
    uint8_t b[NP_PBM_MODULE_UID_LEN];
} np_pbm_module_uid_t;

typedef char _np_pbm_uid_len_check[
    (sizeof(np_pbm_module_uid_t) == 8U) ? 1 : -1];

/* ── Per-MODULE, per-wavelength calibration coefficients ────────────────────────
 *
 * Keyed by module UID, not by zone or socket (OI-HUB-C06). These describe the
 * physical module and travel with it when it is moved to another socket.
 * ─────────────────────────────────────────────────────────────────────────── */

typedef struct {
    float K_PD1;          /* irradiance per ADC count from PD1                    */
    float K_PD2;          /* irradiance per ADC count from PD2                    */
    float K_ratio_nom;    /* factory-nominal PD1/PD2 ratio for this module+wl     */
    bool  valid;          /* false → use firmware defaults (SHDR: cal_source=DEF) */
} np_pbm_cal_t;

/* ── Calibration source flag (SHDR) ─────────────────────────────────────────── */

typedef enum {
    NP_CAL_DEFAULT     = 0,  /* built-in flash constants; no factory cal present  */
    NP_CAL_FACTORY     = 1,  /* loaded from Config partition (integrating sphere)  */
} np_cal_source_t;

/* ── Per-zone dose state ─────────────────────────────────────────────────────── */

typedef struct {
    float dose_J_cm2[NP_PBM_WL_COUNT];        /* cumulative dose per wl       */
    float irradiance_mW_cm2[NP_PBM_WL_COUNT]; /* current irradiance per wl    */
    float pd1_counts[NP_PBM_WL_COUNT];         /* last ADC reading, PD1        */
    float pd2_counts[NP_PBM_WL_COUNT];         /* last ADC reading, PD2        */
    float ratio_current;    /* PD1/PD2 for most recent dose tick                  */
    bool  dose_limit_hit[NP_PBM_WL_COUNT]; /* channel disabled on limit        */
    /* True iff the most recent tick read both PDs for this wavelength. False
     * means "not measured", never zero dose: a PD that cannot be read (no
     * cluster frame yet, or OI-HEXTILE-26's non-responding part) must not be
     * recorded as darkness (NP-FW-HUB-001 §6.8, OI-FWHUB-10). */
    bool  pd_valid[NP_PBM_WL_COUNT];
} np_pbm_dose_state_t;

/* ── Per-zone preset (from session descriptor) ───────────────────────────────── */

/* Packed: it is the wire layout of a v5 preset (little-endian, 9 bytes). */
typedef struct __attribute__((packed)) {
    uint8_t cur_a;          /* CUR_A register value (660nm)                       */
    uint8_t cur_b;          /* CUR_B register value (808nm)                       */
    uint8_t cur_c;          /* CUR_C register value (1064nm)                      */
    uint32_t freq_mhz;      /* pulse frequency, millihertz; 0 = CW (v5 carried a one-byte whole-Hz field) */
    uint8_t duty;           /* duty value (≤ NP_PBM_DUTY_MAX_REG)            */
    uint8_t channel_mask;   /* which channels to enable (CH_A/B/C bits)           */
} np_pbm_preset_t;

/* ── Session descriptor v5 (from signed app protocol) ─────────────────────────
 *
 * Supersedes v4's 8-bit smart_module_mask + fixed zone[NP_PBM_ZONE_COUNT]
 * array, neither of which can name more than 5-8 of the ~30-128 sockets
 * NP-HEX-ZM-001's hex lattice actually has. Per NP-HW-HUB-001 Rev 3 §10, the
 * replacement reuses NP Hub Protocol v2's socket-bitmap representation (a
 * list of socket IDs is rejected: under inclusive midline zone membership a
 * list can carry the same socket twice, and a duplicate means double J/cm²
 * on the same module — a bitmap cannot express the duplicate). Per-socket
 * field independence (distinct current/freq/duty per socket — e.g.
 * "Gamma+theta coupled" split-zone protocols, NP-SES-1064-001 §2 preset
 * 0x05) carries over unchanged via multiple (mask, preset) groups.
 * ────────────────────────────────────────────────────────────────────────── */

#define NP_SES1064_VERSION  0x05U   /* the preset's frequency is 32-bit millihertz (OI-PBMTILE-01); not bumped: no v5 descriptor has shipped and none has a producer */

/*
 * One preset applied to every socket set in mask. mask is 128-bit,
 * LSB-first, 0-based: socket S is byte S/8, bit S%8 — identical convention
 * to NP_PROTO_TARGET_SOCKET_MASK (np_hub_types.h).
 */
typedef struct {
    uint8_t              mask[NP_PBM_SOCKET_MASK_BYTES];
    np_pbm_preset_t  preset;
} np_pbm_preset_group_t;

typedef char _np_pbm_group_size_check[
    (sizeof(np_pbm_preset_group_t) == NP_PBM_SOCKET_MASK_BYTES + 9U) ? 1 : -1];

/* Fixed-size wire header — 8 bytes, unchanged from v4's header size.
 * group_count replaces smart_module_mask: a plain count instead of an 8-bit
 * bitmask that could name at most 8 sockets. */
typedef struct {
    uint8_t  version;              /* NP_SES1064_VERSION                         */
    uint8_t  eeg_adaptive_mode;    /* 0=uniform, 1=gradient (OI-SES-02)          */
    uint8_t  group_count;          /* 0..NP_PBM_SESSION_MAX_PRESET_GROUPS entries follow on the wire */
    uint8_t  reserved0;
    uint16_t duration_s;
    uint16_t reserved1;
} np_pbm_session_desc_hdr_t;

typedef char _np_pbm_hdr_size_check[
    (sizeof(np_pbm_session_desc_hdr_t) == 8U) ? 1 : -1];

/*
 * In-RAM parsed session descriptor. `groups` is a fixed capacity
 * (NP_PBM_SESSION_MAX_PRESET_GROUPS) so firmware can hold a parsed
 * descriptor without dynamic allocation — it is NOT the wire format. Only
 * the first hdr.group_count entries are meaningful; np_pbm_session_desc_parse()
 * zeroes the rest, and callers must never read past group_count.
 *
 * The WIRE format (what is transmitted and what the Ed25519 signature
 * covers) is variable-length: hdr (8B) + hdr.group_count * sizeof(group),
 * then the 64-byte signature — NOT hdr + MAX_PRESET_GROUPS * sizeof(group).
 * See np_pbm_session_desc_wire_len() / _signed_len() / _serialize() /
 * _parse() in np_pbm_session.h. Signing the unused group capacity would
 * let bytes from one descriptor's padding be spliced into another's signed
 * range — the wire encoding must track group_count exactly, not sizeof(this
 * struct).
 */
typedef struct {
    np_pbm_session_desc_hdr_t hdr;
    np_pbm_preset_group_t     groups[NP_PBM_SESSION_MAX_PRESET_GROUPS];
    uint8_t  signature[64];        /* Ed25519; see np_pbm_session_desc_signed_len() */
} np_pbm_session_desc_t;

/* ── Session stage ───────────────────────────────────────────────────────────── */

typedef enum {
    NP_PBM_STAGE_IDLE        = 0,
    NP_PBM_STAGE_PREFLIGHT   = 1,
    NP_PBM_STAGE_RAMP_UP     = 2,
    NP_PBM_STAGE_ACTIVE      = 3,
    NP_PBM_STAGE_RAMP_DOWN   = 4,
    NP_PBM_STAGE_COMPLETE    = 5,
    NP_PBM_STAGE_FAULT       = 6,
} np_pbm_stage_t;

/* ── EEG-adaptive frequency (the dominant frequency, millihertz) ─────────────────────── */

typedef enum {
    NP_EEG_BAND_DELTA  = 0,   /* 0.5–4 Hz  → 2 Hz code                          */
    NP_EEG_BAND_THETA  = 1,   /* 4–8 Hz    → 6 Hz code                           */
    NP_EEG_BAND_ALPHA  = 2,   /* 8–12 Hz   → 10 Hz code                          */
    NP_EEG_BAND_BETA   = 3,   /* 12–30 Hz  → 20 Hz code                          */
    NP_EEG_BAND_GAMMA  = 4,   /* >30 Hz    → 40 Hz code                          */
} np_eeg_band_t;

/* ── Fault reason codes (SHDR safe) ─────────────────────────────────────────── */

typedef enum {
    NP_PBM_FAULT_NONE        = 0,
    NP_PBM_FAULT_THERMAL     = 1,
    NP_PBM_FAULT_OCP_A       = 2,
    NP_PBM_FAULT_OCP_B       = 3,
    NP_PBM_FAULT_OCP_C       = 4,
    NP_PBM_FAULT_I2C_LOST    = 5,
    NP_PBM_FAULT_SAFETY_MCU  = 6,
    NP_PBM_FAULT_DOSE_LIMIT  = 7,
} np_pbm_fault_t;

/* ── UHDR session record ─────────────────────────────────────────────────────── */

/*
 * Per-socket dose record. Array position i corresponds to the i-th entry of
 * the session's expanded active-socket list (np_pbm_session_desc_expand()),
 * NOT array-index == socket_id — a session may address any subset of the
 * 128-socket domain, not just the lowest-numbered ones, so socket_id is
 * carried explicitly per entry.
 */
typedef struct {
    uint8_t socket_id;
    float   dose_J_cm2[NP_PBM_WL_COUNT];
} np_pbm_socket_dose_record_t;

typedef struct {
    uint32_t session_start_unix;
    uint32_t duration_s;
    uint8_t  active_socket_count;    /* populated entries in `sockets`            */
    uint8_t  eeg_adaptive_mode;
    uint8_t  abort_reason;           /* 0=normal; else np_pbm_status_t        */
    uint8_t  reserved;
    np_pbm_socket_dose_record_t sockets[NP_PBM_SESSION_MAX_ACTIVE_SOCKETS];
    uint32_t eeg_adapt_event_count;  /* number of freq code changes during session; 32-bit, never saturates (OI-UINT16-01) */
} np_pbm_session_record_t;

/* ── Session summary — NOT SHDR-WRITABLE AS SHAPED (OI-FWHUB-21) ─────────────────
 *
 * Built by np_pbm_session_build_shdr_summary() and never written: the SHDR call
 * is omitted in write_shdr_summary(). It must not be written as it stands. The
 * principal's rulings of 2026-09-27 (NP-FW-HUB-001 §6.8) make its per-session
 * list of ACTIVE sockets (socket_id per entry, active_socket_count) UHDR: the
 * set of sockets lit in a session is the wearer's treatment montage (F1, F13b).
 * The mean PD1/PD2 ratio it used to carry is UHDR too, because PD2 is scalp
 * backscatter (F9); the field is removed. What SHDR may carry from a session is
 * counts with no location (F13) and faults with no socket (F11); per-socket
 * probe, calibration source and LED health come from the idle health pass over
 * EVERY occupied socket (F10, F11b, F12), in np_pbm_socket_telem.c. */

typedef struct {
    uint8_t socket_id;
    uint8_t i2c_probe_pass;    /* 1 = probe ACKed at session preflight             */
    /*
     * np_cal_source_t for the module that occupied this socket during this
     * session. Per-socket, not session-uniform (OI-HUB-C06): calibration is
     * keyed to module UID, so two sockets in one session legitimately differ —
     * a tile whose UID the hub has a factory record for reports FACTORY while
     * the tile beside it reports DEFAULT. A single session-wide byte cannot
     * express that, and cannot populate the fleet schema's per-row cal_source
     * column (ci/shdr/shdr_fleet_schema.sql, pbm_module_telemetry, removed in schema Rev H), which is
     * keyed (socket_number, module_uid, wavelength_nm) and already assumes
     * "calibration travels WITH the module".
     */
    uint8_t cal_source;
} np_pbm_socket_shdr_t;

typedef struct {
    uint8_t  active_socket_count;    /* populated entries in `sockets`            */
    /* duration_s and abort_reason were here; removed 2026-11-23 (OI-PRIV-40,
     * NP-PRIV-ANALYSIS-004): session duration is UHDR (CLAUDE.md §5.1,
     * "session timestamps and duration").  They stay in np_pbm_session_record_t. */
    uint8_t  fault_reason;           /* np_pbm_fault_t                        */
    /*
     * cal_source moved into np_pbm_socket_shdr_t below when OI-HUB-C06's
     * UID keying landed. It was a single session-uniform byte only while the
     * loader ignored which module it was loading for; once calibration is
     * keyed to module UID it genuinely varies socket-to-socket within one
     * session, and a session-wide byte would have to report the optimistic
     * value for all of them.
     */
    np_pbm_socket_shdr_t sockets[NP_PBM_SESSION_MAX_ACTIVE_SOCKETS];
    uint8_t  ocp_event_count;
    uint8_t  thermal_event_count;
} np_pbm_shdr_summary_t;

/* ── SHDR fault log entry ─────────────────────────────────────────────────────── */

typedef struct {
    uint32_t device_session_count;   /* unsigned; no timestamp                    */
    uint8_t  socket_id;
    uint8_t  channel;                /* 0=A, 1=B, 2=C, 0xFF=all                  */
    uint8_t  fault_reason;           /* np_pbm_fault_t                        */
    uint8_t  status_reg_value;       /* STATUS register at time of fault          */
} np_pbm_shdr_fault_entry_t;

/* ── Display state (app receives live session updates) ───────────────────────── */

typedef struct {
    np_pbm_stage_t stage;
    float              stim_progress_pct;   /* 0–100                              */
    float              dose_J_cm2_total;    /* sum across all zones and wl        */
    float              irradiance_mW_cm2;   /* current aggregate                  */
    float              ntc_temp_c;          /* warmest zone NTC                   */
    np_pbm_fault_t fault_reason;
    uint8_t            ch_enable_mask;      /* current CH_ENABLE state            */
} np_pbm_display_state_t;

/* ── T2 combined session status ──────────────────────────────────────────────── */

typedef enum {
    NP_T2_STAGE_IDLE        = 0,
    NP_T2_STAGE_PREFLIGHT   = 1,
    NP_T2_STAGE_RAMP_UP     = 2,
    NP_T2_STAGE_ACTIVE      = 3,
    NP_T2_STAGE_RAMP_DOWN   = 4,
    NP_T2_STAGE_COMPLETE    = 5,
    NP_T2_STAGE_FAULT       = 6,
} np_t2_stage_t;

/* ── Callbacks ───────────────────────────────────────────────────────────────── */

typedef void (*np_pbm_session_end_cb_t)(
    const np_pbm_session_record_t *record,
    np_pbm_status_t                result);

typedef void (*np_pbm_fault_cb_t)(
    uint8_t slot, np_pbm_fault_t reason);

typedef void (*np_pbm_display_cb_t)(
    const np_pbm_display_state_t *state);

typedef void (*np_pbm_remove_cb_t)(uint8_t slot);

/* ── FAI test result ─────────────────────────────────────────────────────────── */

typedef struct {
    const char *test_id;
    const char *description;
    bool        passed;
    const char *details;
} np_pbm_fai_result_t;

/* ═══════════════════════════════════════════════════════════════════════════════
 * T2 combined session types — NP-SES-1064-001 §6
 * ═══════════════════════════════════════════════════════════════════════════════ */

/* ── T2 1170nm laser preset ──────────────────────────────────────────────────── */

typedef struct {
    uint8_t  duty_pct;     /* laser drive power 0–100%; TEC-limited in firmware    */
    uint8_t  freq_hz;      /* 0 = CW; else pulsed at freq_hz (session presets use CW); whole hertz, no tile takes it (no driver, OI-PBMTILE-03) */
    uint16_t duration_s;   /* active duration (may differ from 1064nm duration)    */
} np_t2_1170_preset_t;

/* ── T2 combined session descriptor ─────────────────────────────────────────── */

/*
 * Signed by the app Ed25519 key.  Hub firmware verifies the signature before
 * any laser enable.  Carries the 1064nm sub-descriptor's header + preset
 * groups (NOT a nested np_pbm_session_desc_t) plus 1170nm laser params
 * and optional sLORETA coordination flags.
 *
 * The 1064nm fields are inlined rather than embedding np_pbm_session_desc_t
 * by value so there is exactly ONE signature field in this struct: v4 embedded
 * the sub-descriptor (including ITS OWN unused signature[64] field) by value,
 * which read as if the inner descriptor could be independently verified when
 * only the outer signature ever was. np_pbm_t2_start_combined() builds a
 * standalone np_pbm_session_desc_t from pbm1064_hdr + pbm1064_groups to
 * hand to np_pbm_session_start().
 */
typedef struct {
    uint8_t  version;              /* NP_T2_COMBINED_VERSION (0x01)                */
    uint8_t  t2_combined_enable;   /* 1 = activate 1170nm laser                    */
    uint8_t  sloreta_enable;       /* 1 = read sLORETA MNI target at session start  */
    uint8_t  reserved;
    np_pbm_session_desc_hdr_t pbm1064_hdr;
    np_pbm_preset_group_t     pbm1064_groups[NP_PBM_SESSION_MAX_PRESET_GROUPS];
    np_t2_1170_preset_t           laser1170;
    uint8_t  signature[64];        /* Ed25519 over all preceding fields, up to
                                     * pbm1064_hdr.group_count groups — see
                                     * np_pbm_t2_combined_desc_signed_len() */
} np_t2_combined_desc_t;

/* ── T2 combined UHDR session record ─────────────────────────────────────────── */

typedef struct {
    np_pbm_session_record_t pbm1064_record; /* 1064nm per-zone, per-wl dose     */

    /* 1170nm deep laser metrics */
    float    dose_1170_J_cm2;           /* total subcortical dose this session       */
    float    irradiance_1170_peak_mW_cm2; /* peak irradiance observed               */
    uint32_t throttle_events_1170;      /* TEC thermal throttle events (count)       */
    uint32_t throttle_events_ch_c;      /* 1064nm CH_C throttle events from T2 load */

    /* sLORETA coordination target (OI-SES-T2-01; stub pending T2 prototype) */
    int16_t  sloreta_mni_x;            /* MNI X coordinate (mm)                     */
    int16_t  sloreta_mni_y;            /* MNI Y coordinate (mm)                     */
    int16_t  sloreta_mni_z;            /* MNI Z coordinate (mm)                     */
    uint8_t  sloreta_valid;            /* 1 = coordinates were read from sLORETA     */
    uint8_t  abort_reason;             /* 0 = normal; else np_pbm_fault_t       */
    uint32_t duration_s;               /* actual session duration                   */
} np_t2_combined_uhdr_record_t;

/* ── T2 combined SHDR session summary (no user biology) ─────────────────────── */

typedef struct {
    np_pbm_shdr_summary_t pbm1064_shdr; /* 1064nm device health metrics        */

    /* 1170nm device health metrics (device condition — no user biology) */
    uint32_t tec_throttle_events;       /* count of TEC temp threshold crossings; 32-bit, never saturates (OI-UINT16-01) */
    uint8_t  laser_fault_flag;          /* 1 = 1170nm module reported a fault       */
    uint8_t  sloreta_session_flag;      /* 1 = sLORETA target was read at start      */
    /* abort_reason and duration_s removed 2026-11-23 (OI-PRIV-40,
     * NP-PRIV-ANALYSIS-004): UHDR, kept in np_t2_combined_uhdr_record_t. */
} np_t2_combined_shdr_summary_t;

/* ── T2 combined stage (mirrors np_t2_stage_t; aliased for clarity) ──────────── */
/* np_t2_stage_t defined above is reused for the combined session. */

#endif /* NP_PBM_TYPES_H */
