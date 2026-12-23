/*
 * NeurOne Hub Control — Cervical VNS Module Driver Host Tests
 * Document: NP-FW-HUB-001 Rev 1 §8.8, NP-FW-CVNS-001 Rev 1
 *
 * Host-native tests for the hub ↔ np_cervical_vns integration layer
 * (modules/np_mod_cvns.c).  Focus is on the integration seams this driver owns,
 * NOT the library internals (the cervical_vns FAI tests cover Pan-Tompkins,
 * ramp, and cardiac-cutoff timing):
 *
 *   - Safety-critical descriptor→config validation (np_mod_cvns_build_config):
 *     frequency / current / pulse-width clamping and electrode-side mapping.
 *   - The unified NP_SAFETY_EN_CVNS enable bit is NOT requested at command
 *     start nor during the pre-stimulation stages (impedance / baseline) — only
 *     once the library is in a stimulation-delivery stage.
 *   - A cardiac fault callback drops the unified enable bit AND writes an SHDR
 *     fault record with a SUPPRESSED (0) timestamp (privacy gate).
 *   - stop / shutdown / session-end all release the enable bit.
 *   - detect / init behaviour and the SHDR accessory-auth log.
 *
 * The real np_cervical_vns library sources are linked in; the hub glue
 * (np_safety_spi, np_log_*) and the three HAL stubs are mocked here.
 *
 * IEC 62304 Class B — SW-02 hub control.
 * Build with -DNP_BUILD_TESTS=ON (see firmware/hub_control/CMakeLists.txt).
 */

#include <math.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "../include/np_hub_types.h"
#include "../include/np_log_backend.h"
#include "../include/np_ramp_plan.h"
#include "np_cvns_types.h"
#include "np_cvns_session.h"
#include "np_cvns_interlock.h"
#include "np_cvns_stim.h"

/* The doubles below define symbols declared in np_sw02_platform_hal.h.
 * Including it is what makes drift from the production contract a compile
 * error on the DEFINITION side as well as the caller side (OI-SWCI-40,
 * following OI-SWCI-18 on the SW-01 side). */
#include "np_sw02_platform_hal.h"

/* ── Driver public surface (extern; no per-module header, registry idiom) ────── */

extern np_hub_status_t np_mod_cvns_detect(uint8_t slot, np_hub_mod_type_t *type_out);
extern np_hub_status_t np_mod_cvns_init(uint8_t slot);
extern np_hub_status_t np_mod_cvns_control(uint8_t slot, const void *params, uint16_t len);
extern np_hub_status_t np_mod_cvns_telemetry(uint8_t slot, np_telem_record_t *out);
extern np_hub_status_t np_mod_cvns_shutdown(uint8_t slot);
extern np_hub_status_t np_mod_cvns_build_config(const np_mod_cvns_params_t *p,
                                                np_cvns_session_config_t   *out);
extern void            np_mod_cvns_tick(uint32_t now_ms, uint32_t now_s);
extern void            np_mod_cvns_push_ppg(uint32_t sample, uint32_t timestamp_ms);
extern np_hub_status_t np_mod_cvns_request_reenable(uint32_t now_s);
extern void            np_mod_cvns_set_heartbeat_status(uint16_t granted_mask,
                                                        uint8_t  mcu_status);
extern void            np_mod_cvns_set_mcu_impedance(const float kohm[], bool valid);

/* Test seams (NPTEST_HOST). */
extern np_cvns_session_ctx_t   *np_mod_cvns_test_session(void);
extern void np_mod_cvns_ramp(uint32_t now_ms, np_ramp_report_t *out);
extern void np_mod_cvns_suspend(void);
extern np_cvns_interlock_ctx_t *np_mod_cvns_test_interlock(void);
extern np_cvns_stim_ctx_t      *np_mod_cvns_test_stim(void);
extern bool np_mod_cvns_test_enable_requested(void);
extern bool np_mod_cvns_test_active(void);
extern void np_mod_cvns_test_fire_fault(np_cvns_fault_reason_t reason);
extern void np_mod_cvns_test_apply_heartbeat(uint32_t now_ms);

/* ── Mocked hub glue ─────────────────────────────────────────────────────────── */

static int      g_enable_calls;
static int      g_disable_calls;
static uint16_t g_last_enable_mask;
static uint16_t g_last_disable_mask;

void np_safety_spi_request_enable(uint16_t mask)
{
    g_enable_calls++;
    g_last_enable_mask = mask;
}
void np_safety_spi_request_disable(uint16_t mask)
{
    g_disable_calls++;
    g_last_disable_mask = mask;
}

/* OI-CVNS-14: the heart-rate report to the safety MCU's ±5 BPM cross-check. */
static int      g_hr_report_calls;
static bool     g_hr_report_valid;
static uint8_t  g_hr_report_sens;     /* REQ-CVNS-14: the level the report carried */
static uint8_t  g_cardiac_sens;      /* the hub setting the stub returns */
np_hub_status_t np_safety_spi_send_hr_report(bool valid, uint16_t hr_x10, uint16_t age_ms, uint8_t sens_level)
{
    (void)hr_x10; (void)age_ms;
    g_hr_report_calls++;
    g_hr_report_valid = valid;
    g_hr_report_sens  = sens_level;
    return NP_HUB_OK;
}
uint8_t np_cardiac_sens_level(void) { return g_cardiac_sens; }

/* OI-CHARGE-05 (c): the commanded-current publish that rides beside the enable. */
static uint16_t g_last_chan_ua;
void np_safety_spi_set_channel_current(uint8_t channel, uint32_t current_ua)
{
    (void)channel;
    g_last_chan_ua = current_ua;
}

static int     g_auth_calls;
static bool    g_auth_last_pass;
void np_log_shdr_zone_auth(uint8_t slot, np_hub_mod_type_t type, bool pass)
{
    (void)slot; (void)type;
    g_auth_calls++;
    g_auth_last_pass = pass;
}

static int      g_fault_log_calls;
static uint8_t  g_fault_log_slot;
static uint8_t  g_fault_log_type;
static uint8_t  g_fault_log_code;
static uint32_t g_fault_log_ms;
void np_log_shdr_fault(uint8_t slot, np_hub_mod_type_t type,
                       uint8_t fault_code, uint32_t session_ms)
{
    g_fault_log_calls++;
    g_fault_log_slot = slot;
    g_fault_log_type = (uint8_t)type;
    g_fault_log_code = fault_code;
    g_fault_log_ms   = session_ms;
}

/* The runner's cause-free early-stop flag (REQ-FWHUB-89 (c)). */
static int g_early_stop_calls;
void np_runner_note_early_stop(void)
{
    g_early_stop_calls++;
}

/* ── Mocked HAL stubs ────────────────────────────────────────────────────────── */

static bool     g_accessory_present = true;
static uint32_t g_now_ms;
static uint32_t g_now_unix = 1000000000U;

bool     np_cvns_hal_accessory_present(void) { return g_accessory_present; }
/* Offline-fault summary (NP-SW-FAULTMSG-001 §9.6) and the session's UHDR ID (REQ-FWHUB-122). */
static uint32_t               g_session_count = 100U;
static bool                   g_session_named = true;
static uint8_t                g_session_id[NP_LOG_UHDR_SESSION_ID_LEN];
static int                    g_cvfs_calls;
static uint8_t                g_cvfs_id[NP_LOG_UHDR_SESSION_ID_LEN];
static np_cvns_fault_reason_t g_cvfs_kind;
static uint8_t                g_cvfs_sides;
uint32_t np_log_session_count(void) { return g_session_count; }
/* REQ-FWHUB-122: the module records the logger's current session by its UHDR ID, never by the count. */
bool np_log_session_uhdr_id(uint8_t out[NP_LOG_UHDR_SESSION_ID_LEN])
{
    if (!g_session_named) { return false; }
    memcpy(out, g_session_id, NP_LOG_UHDR_SESSION_ID_LEN);
    return true;
}
np_hub_status_t np_cvfs_record_fault(const uint8_t *session_id,
                                     np_cvns_fault_reason_t kind,
                                     uint8_t side_mask)
{
    g_cvfs_calls++;
    memcpy(g_cvfs_id, session_id, NP_LOG_UHDR_SESSION_ID_LEN);
    g_cvfs_kind    = kind;
    g_cvfs_sides   = side_mask;
    return NP_HUB_OK;
}
uint8_t np_cvfs_pad_side_mask(float left_kohm, float right_kohm)
{
    (void)left_kohm; (void)right_kohm;
    return 0x01U;
}

uint32_t np_mod_cvns_hal_now_ms(void)        { return g_now_ms; }
uint32_t np_mod_cvns_hal_now_unix(void)      { return g_now_unix; }

/* OI-CVNS-HUB-09 advisory per-electrode impedance measurement HAL. */
static int             g_imp_meas_start_calls;
static np_hub_status_t g_imp_meas_start_rc;      /* start() return code           */
static bool            g_imp_meas_complete;      /* poll() completes immediately   */
static float           g_imp_meas_kohm[NP_CVNS_ELECTRODE_COUNT]; /* [0]=L,[1]=R    */

np_hub_status_t np_cvns_hal_impedance_measure_start(void)
{
    g_imp_meas_start_calls++;
    return g_imp_meas_start_rc;
}

bool np_cvns_hal_impedance_measure_poll(float kohm_out[])
{
    if (!g_imp_meas_complete) {
        return false;   /* still measuring — kohm_out untouched */
    }
    for (uint8_t i = 0U; i < NP_CVNS_ELECTRODE_COUNT; i++) {
        kohm_out[i] = g_imp_meas_kohm[i];
    }
    return true;
}

/* ── Harness ─────────────────────────────────────────────────────────────────── */

static int g_failures = 0;

static void check(int cond, const char *name)
{
    if (cond) {
        printf("PASS: %s\n", name);
    } else {
        printf("FAIL: %s\n", name);
        g_failures++;
    }
}

static void reset_mocks(void)
{
    g_early_stop_calls = 0;
    g_enable_calls = g_disable_calls = 0;
    g_last_enable_mask = g_last_disable_mask = 0;
    g_auth_calls = 0; g_auth_last_pass = false;
    g_fault_log_calls = 0; g_fault_log_slot = 0; g_fault_log_type = 0;
    g_fault_log_code = 0; g_fault_log_ms = 0;
    g_accessory_present = true;
    g_now_ms = 0; g_now_unix = 1000000000U;
    /* OI-CVNS-HUB-09 measurement HAL: default = one-shot success, in-window. */
    g_imp_meas_start_calls = 0;
    g_imp_meas_start_rc    = NP_HUB_OK;
    g_imp_meas_complete    = true;
    g_imp_meas_kohm[0]     = 2.0f;
    g_imp_meas_kohm[1]     = 2.0f;
}

extern void np_mod_cvns_set_block_ms(uint32_t block_ms);

/* A start as the runner makes it: the block's authored length from the command header first, then the command.
 * 120 s is this file's test block (the one shipped cervical protocol's 2 minutes), not a limit of the driver. */
#define TEST_BLOCK_MS 120000U
static np_hub_status_t cvns_start(const np_mod_cvns_params_t *p)
{
    np_mod_cvns_set_block_ms(TEST_BLOCK_MS);
    return np_mod_cvns_control(NP_HUB_SLOT_CVNS, p, (uint16_t)sizeof(*p));
}

static np_mod_cvns_params_t make_params(void)
{
    np_mod_cvns_params_t p;
    memset(&p, 0, sizeof(p));
    p.side           = NP_CVNS_SIDE_BILATERAL;
    p.freq_mhz       = 25000U;  /* 25 Hz */
    p.amplitude_ua   = 1000U;   /* 1 mA */
    p.pulse_width_us = 250U;    /* uint8_t field (≤255); see note in current/pw test */
    p.ramp_s         = 10U;
    p.baseline_req   = 1U;
    return p;
}

/* ── Tests ───────────────────────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-59 */
static void test_detect(void)
{
    reset_mocks();
    np_hub_mod_type_t t = NP_MOD_NONE;

    g_accessory_present = true;
    check(np_mod_cvns_detect(NP_HUB_SLOT_CVNS, &t) == NP_HUB_OK &&
          t == NP_MOD_CVNS, "detect: present → NP_MOD_CVNS");

    g_accessory_present = false;
    check(np_mod_cvns_detect(NP_HUB_SLOT_CVNS, &t) == NP_HUB_ERR_NOT_PRESENT,
          "detect: absent → NOT_PRESENT");
}

/* @verifies REQ-FWHUB-59 */
static void test_init(void)
{
    reset_mocks();
    check(np_mod_cvns_init(NP_HUB_SLOT_CVNS) == NP_HUB_OK, "init: returns OK");
    check(g_auth_calls == 1 && g_auth_last_pass, "init: logs SHDR auth pass");
    check(np_cvns_session_stage(np_mod_cvns_test_session()) == NP_CVNS_STAGE_IDLE,
          "init: session stage IDLE");
    check(g_enable_calls == 0, "init: no enable requested");
}

/* An out-of-range value is refused, never reshaped: the status is
 * NP_HUB_ERR_INVALID_ARG and the configuration is zeroed. */
static bool refused(const np_mod_cvns_params_t *p)
{
    np_cvns_session_config_t c;
    memset(&c, 0xA5, sizeof(c));
    const np_hub_status_t rc = np_mod_cvns_build_config(p, &c);
    np_cvns_session_config_t zero;
    memset(&zero, 0, sizeof(zero));
    return rc == NP_HUB_ERR_INVALID_ARG && memcmp(&c, &zero, sizeof(c)) == 0;
}

/* @verifies REQ-FWHUB-59, REQ-NPPS-23 */
static void test_build_config_frequency(void)
{
    np_mod_cvns_params_t p = make_params();
    np_cvns_session_config_t c;

    p.freq_mhz = 25000U;
    check(np_mod_cvns_build_config(&p, &c) == NP_HUB_OK && c.freq_hz == 25U,
          "config: 25000 mHz → 25 Hz");

    p.freq_mhz = 1000U;
    check(np_mod_cvns_build_config(&p, &c) == NP_HUB_OK && c.freq_hz == 1U,
          "config: 1000 mHz → 1 Hz");

    p.freq_mhz = 40000U;  check(refused(&p), "config: 40000 mHz is refused, not clamped to 25 Hz");
    p.freq_mhz = 25001U;  check(refused(&p), "config: 25001 mHz is refused");
    p.freq_mhz = 0U;      check(refused(&p), "config: 0 mHz is refused, not clamped to 1 Hz");
    p.freq_mhz = 999U;    check(refused(&p), "config: 999 mHz is refused");

    p.freq_mhz = 10400U;
    check(np_mod_cvns_build_config(&p, &c) == NP_HUB_OK && c.freq_hz == 10U,
          "config: 10400 mHz rounds to 10 Hz");

    p.freq_mhz = 10500U;
    check(np_mod_cvns_build_config(&p, &c) == NP_HUB_OK && c.freq_hz == 11U,
          "config: 10500 mHz rounds to 11 Hz");
}

/* @verifies REQ-FWHUB-59, REQ-NPPS-23 */
static void test_build_config_current_pw(void)
{
    np_mod_cvns_params_t p = make_params();
    np_cvns_session_config_t c;

    p.amplitude_ua = 5000U; check(refused(&p), "config: 5000 µA is refused, not clamped to 2000 µA");
    p.amplitude_ua = NP_CVNS_CURRENT_UA_MAX + 1U;
    check(refused(&p), "config: 2001 µA is refused");

    p.amplitude_ua = NP_CVNS_CURRENT_UA_MAX;
    check(np_mod_cvns_build_config(&p, &c) == NP_HUB_OK && c.current_ua == NP_CVNS_CURRENT_UA_MAX,
          "config: 2000 µA passes through");

    p.amplitude_ua = 1500U;
    check(np_mod_cvns_build_config(&p, &c) == NP_HUB_OK && c.current_ua == 1500U,
          "config: 1500 µA passes through");

    /* pulse_width_us is uint16_t in the wire protocol — the full clinical
     * 200–1000 µs range is expressible; both ends are refused outside it. */
    p = make_params();
    p.pulse_width_us = 0U;
    check(np_mod_cvns_build_config(&p, &c) == NP_HUB_OK && c.pulse_width_us == 250U,
          "config: pw 0 → 250 µs default");

    p.pulse_width_us = 100U;  check(refused(&p), "config: pw 100 is refused, not clamped to 200 µs");
    p.pulse_width_us = 199U;  check(refused(&p), "config: pw 199 is refused");

    p.pulse_width_us = 600U;
    check(np_mod_cvns_build_config(&p, &c) == NP_HUB_OK && c.pulse_width_us == 600U,
          "config: pw 600 passes through in-range");

    p.pulse_width_us = 1000U;
    check(np_mod_cvns_build_config(&p, &c) == NP_HUB_OK && c.pulse_width_us == 1000U,
          "config: pw 1000 passes through");

    p.pulse_width_us = 1001U; check(refused(&p), "config: pw 1001 is refused");
    p.pulse_width_us = 3000U; check(refused(&p), "config: pw 3000 is refused, not clamped to 1000 µs");

    p = make_params();
    check(np_mod_cvns_build_config(&p, &c) == NP_HUB_OK && c.duration_s == 0U,
          "config: no length is set from the parameter block; it is the command's (REQ-FWHUB-78 (k))");
}

/* The driver gave the library 120 s for every command, so a longer block was cut short with no word.  The block now
 * runs for the length the protocol authored, and a start with no length is refused, never defaulted. */
/* @verifies REQ-FWHUB-78#k */
static void test_a_cervical_block_runs_for_its_authored_length_and_none_is_refused(void)
{
    reset_mocks();
    (void)np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();

    check(np_mod_cvns_control(NP_HUB_SLOT_CVNS, &p, sizeof(p)) == NP_HUB_ERR_INVALID_ARG && !np_mod_cvns_test_active() &&
          np_cvns_session_stage(np_mod_cvns_test_session()) == NP_CVNS_STAGE_IDLE,
          "length: a start with no authored length is refused and starts nothing (it is not given 120 s)");

    np_mod_cvns_set_block_ms(300000U);                 /* 5 minutes: above the retired 120 s */
    check(np_mod_cvns_control(NP_HUB_SLOT_CVNS, &p, sizeof(p)) == NP_HUB_OK &&
          np_mod_cvns_test_session()->config.duration_s == 300U,
          "length: a 5 minute block is accepted and the library is given 300 s, not 120 s");
    (void)np_mod_cvns_control(NP_HUB_SLOT_CVNS, NULL, 0U);

    check(np_mod_cvns_control(NP_HUB_SLOT_CVNS, &p, sizeof(p)) == NP_HUB_ERR_INVALID_ARG,
          "length: the length is consumed by its start; the next start with none told is refused");

    np_mod_cvns_set_block_ms(30000U);                  /* 30 s: below the retired 60 s */
    check(np_mod_cvns_control(NP_HUB_SLOT_CVNS, &p, sizeof(p)) == NP_HUB_OK &&
          np_mod_cvns_test_session()->config.duration_s == 30U,
          "length: a 30 s block is accepted and runs as 30 s (the 60 s minimum is retired)");
    (void)np_mod_cvns_control(NP_HUB_SLOT_CVNS, NULL, 0U);

    np_mod_cvns_set_block_ms(90500U);
    check(np_mod_cvns_control(NP_HUB_SLOT_CVNS, &p, sizeof(p)) == NP_HUB_OK &&
          np_mod_cvns_test_session()->config.duration_s == 91U,
          "length: a part second rounds up, so the library never ends before the runner's stop");
    (void)np_mod_cvns_control(NP_HUB_SLOT_CVNS, NULL, 0U);

    np_mod_cvns_set_block_ms((uint32_t)(NP_CVNS_RAMP_UP_S + NP_CVNS_RAMP_DOWN_S) * 1000U);
    check(np_mod_cvns_control(NP_HUB_SLOT_CVNS, &p, sizeof(p)) == NP_HUB_ERR_INVALID_ARG && !np_mod_cvns_test_active(),
          "length: a block no longer than the two ramps has no active time and is refused, not stretched");
    np_mod_cvns_set_block_ms((uint32_t)(NP_CVNS_RAMP_UP_S + NP_CVNS_RAMP_DOWN_S + 1U) * 1000U);
    check(np_mod_cvns_control(NP_HUB_SLOT_CVNS, &p, sizeof(p)) == NP_HUB_OK, "length: one second more is accepted");
    (void)np_mod_cvns_control(NP_HUB_SLOT_CVNS, NULL, 0U);
}

/* @verifies REQ-FWHUB-59, REQ-NPPS-23 */
static void test_build_config_electrode_map(void)
{
    np_mod_cvns_params_t p = make_params();
    np_cvns_session_config_t c;

    p.side = NP_CVNS_SIDE_BILATERAL;
    check(np_mod_cvns_build_config(&p, &c) == NP_HUB_OK && c.electrode_config == NP_CVNS_ELECTRODES_BILATERAL,
          "config: side bilateral → both electrodes");
    p.side = NP_CVNS_SIDE_LEFT;
    check(np_mod_cvns_build_config(&p, &c) == NP_HUB_OK && c.electrode_config == NP_CVNS_ELECTRODES_LEFT,
          "config: side left → unilateral left");
    p.side = NP_CVNS_SIDE_RIGHT;
    check(np_mod_cvns_build_config(&p, &c) == NP_HUB_OK && c.electrode_config == NP_CVNS_ELECTRODES_RIGHT,
          "config: side right → unilateral right");
    p.side = 9U;
    check(refused(&p), "config: invalid side is refused, not reshaped to bilateral");
}

/* @verifies REQ-FWHUB-59, REQ-NPPS-23 */
static void test_control_refuses_out_of_range_descriptor(void)
{
    np_mod_cvns_params_t p = make_params();
    p.amplitude_ua = 5000U;

    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    check(cvns_start(&p) == NP_HUB_ERR_INVALID_ARG,
          "control: an out-of-range command is refused with INVALID_ARG");
    for (uint32_t t = 0; t < 500U; t += 100U) {
        np_mod_cvns_tick(t, g_now_unix);
    }
    check(np_cvns_session_stage(np_mod_cvns_test_session()) == NP_CVNS_STAGE_IDLE,
          "control: a refused command starts no session");
    check(g_enable_calls == 0, "control: a refused command requests no enable");
}

/* REQ-FWHUB-23: a descriptor that asks to skip the cardiac baseline is
 * ignored. The same command with baseline_req 0 and 1 builds the same
 * configuration, leaves IDLE the same way, and requests no enable before the
 * library reports delivery. */
/* @verifies REQ-FWHUB-23#a,b */
static void test_baseline_is_not_waivable_by_the_descriptor(void)
{
    np_mod_cvns_params_t p0 = make_params();
    np_mod_cvns_params_t p1 = make_params();
    p0.baseline_req = 0U;
    p1.baseline_req = 1U;

    check(NP_CVNS_PPG_SAMPLE_RATE_HZ == 200U,
          "baseline: the PPG rate the Pan-Tompkins constants assume is pinned (and asserted at build)");

    np_cvns_session_config_t c0, c1;
    memset(&c0, 0, sizeof(c0)); memset(&c1, 0, sizeof(c1));
    np_mod_cvns_build_config(&p0, &c0);
    np_mod_cvns_build_config(&p1, &c1);
    check(memcmp(&c0, &c1, sizeof(c0)) == 0,
          "baseline: baseline_req 0 and 1 build the same library configuration");

    np_cvns_stage_t stage[2];
    int enables[2];
    const np_mod_cvns_params_t *ps[2] = { &p0, &p1 };
    for (int i = 0; i < 2; i++) {
        reset_mocks();
        np_mod_cvns_init(NP_HUB_SLOT_CVNS);
        cvns_start(ps[i]);
        for (uint32_t t = 0; t < 500U; t += 100U) {
            np_mod_cvns_tick(t, g_now_unix);
        }
        stage[i]   = np_cvns_session_stage(np_mod_cvns_test_session());
        enables[i] = g_enable_calls;
    }
    check(stage[0] == stage[1], "baseline: the session reaches the same stage either way");
    check(enables[0] == 0 && enables[1] == 0,
          "baseline: neither requests the unified enable before delivery");
}

/* @verifies REQ-FWHUB-59 */
static void test_control_invalid_len(void)
{
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    check(np_mod_cvns_control(NP_HUB_SLOT_CVNS, &p, 2U) == NP_HUB_ERR_INVALID_ARG,
          "control: short params rejected");
    check(g_enable_calls == 0, "control: no enable on rejected command");
}

/* @verifies DI-SAFE-12 */
static void test_control_start_no_immediate_enable(void)
{
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();

    check(cvns_start(&p) == NP_HUB_OK,
          "control: start returns OK");
    check(np_mod_cvns_test_active(), "control: driver marked active");
    /* Library begins with impedance check, not stimulation. */
    check(np_cvns_session_stage(np_mod_cvns_test_session()) != NP_CVNS_STAGE_IDLE,
          "control: session left IDLE (impedance stage)");
    check(g_enable_calls == 0 && !np_mod_cvns_test_enable_requested(),
          "control: NP_SAFETY_EN_CVNS NOT requested before delivery");
}

/* @verifies SWR-SS-05 */
static void test_ramp_report_checks_then_ramp_then_steady(void)
{
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_ramp_report_t r;
    np_mod_cvns_ramp(1000U, &r);
    check(r.phase == NP_RAMP_NONE, "ramp report: nothing running reports no ramp");

    np_mod_cvns_params_t p = make_params();
    (void)cvns_start(&p);
    np_mod_cvns_ramp(1000U, &r);
    check(r.phase == NP_RAMP_PRECHECK && r.remaining_ms == NP_RAMP_UNKNOWN_MS,
          "ramp report: the impedance and baseline checks report PRECHECK with an unknown time");

    np_cvns_session_ctx_t *s = np_mod_cvns_test_session();
    s->stage = NP_CVNS_STAGE_RAMP_UP;
    s->stim_start_ms = 5000U;
    np_mod_cvns_ramp(8000U, &r);
    check(r.phase == NP_RAMP_UP && r.pct == 30U && r.remaining_ms == 7000U,
          "ramp report: 3 s into the 10 s ramp-up is 30% with 7 s left");

    s->stage = NP_CVNS_STAGE_ACTIVE;
    np_mod_cvns_ramp(20000U, &r);
    check(r.phase == NP_RAMP_NONE, "ramp report: steady is not a ramp");
}

/* @verifies DI-SAFE-12 */
static void test_tick_pre_delivery_no_enable(void)
{
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    cvns_start(&p);

    /* Tick through pre-delivery stages (no impedance response injected → stays
     * in impedance/baseline).  Enable must remain un-requested. */
    for (uint32_t t = 0; t < 500U; t += 100U) {
        np_mod_cvns_tick(t, g_now_unix);
    }
    check(g_enable_calls == 0, "tick: no enable while awaiting impedance/baseline");
    check(!np_mod_cvns_test_enable_requested(), "tick: enable bit stays low pre-delivery");
}

/* @verifies REQ-FWHUB-59 */
static void test_enable_asserted_when_delivering(void)
{
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    cvns_start(&p);

    /* White-box: place the library session in a delivery stage.  The library's
     * own tick (invoked inside np_mod_cvns_tick) leaves ACTIVE unchanged when
     * the stim phase has not advanced, so this isolates the driver's
     * stage→enable-bit contract. */
    np_mod_cvns_test_session()->stage = NP_CVNS_STAGE_ACTIVE;
    np_mod_cvns_tick(10U, g_now_unix);

    check(np_mod_cvns_test_enable_requested(), "delivery: enable bit requested");
    check(g_enable_calls == 1 && g_last_enable_mask == NP_SAFETY_EN_CVNS,
          "delivery: enable mask is NP_SAFETY_EN_CVNS");
}

/* OI-CVNS-14: a report goes out at the first tick of a session, then no more
 * often than NP_CVNS_HR_REPORT_PERIOD_MS.  With no beats seen it says "no
 * estimate", which the MCU treats as no report. */
/* @verifies REQ-FWHUB-59 */
static void test_hr_report_paced_and_invalid_without_beats(void)
{
    reset_mocks();
    g_hr_report_calls = 0;
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    cvns_start(&p);

    np_mod_cvns_tick(0U, g_now_unix);
    check(g_hr_report_calls == 1, "hr report: sent at the first tick of the session");
    check(!g_hr_report_valid, "hr report: no estimate before any beat is seen");

    for (uint32_t t = 100U; t < NP_CVNS_HR_REPORT_PERIOD_MS; t += 100U) {
        np_mod_cvns_tick(t, g_now_unix);
    }
    check(g_hr_report_calls == 1, "hr report: not re-sent inside the period");
    np_mod_cvns_tick(NP_CVNS_HR_REPORT_PERIOD_MS, g_now_unix);
    check(g_hr_report_calls == 2, "hr report: re-sent when the period has elapsed");
}

/* @verifies REQ-FWHUB-74 */
static void test_the_report_carries_the_owners_cardiac_sensitivity_level(void)
{
    reset_mocks();
    g_hr_report_calls = 0;
    g_cardiac_sens = 2U;
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    cvns_start(&p);
    np_mod_cvns_tick(0U, g_now_unix);
    check(g_hr_report_calls == 1 && g_hr_report_sens == 2U && !g_hr_report_valid,
          "sens: the first report carries the owner's level even with no heart rate yet");
    g_cardiac_sens = 0U;
    np_mod_cvns_tick(NP_CVNS_HR_REPORT_PERIOD_MS, g_now_unix);
    check(g_hr_report_calls == 2 && g_hr_report_sens == 0U, "sens: and the next carries the level as it is then");
}

/* @verifies REQ-FWHUB-59 */
static void test_terminal_stage_drops_enable(void)
{
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    cvns_start(&p);

    np_mod_cvns_test_session()->stage = NP_CVNS_STAGE_ACTIVE;
    np_mod_cvns_tick(10U, g_now_unix);          /* asserts enable */

    np_mod_cvns_test_session()->stage = NP_CVNS_STAGE_COMPLETE;
    np_mod_cvns_tick(20U, g_now_unix);          /* terminal → drop */

    check(g_disable_calls >= 1 && g_last_disable_mask == NP_SAFETY_EN_CVNS,
          "terminal: enable dropped on COMPLETE");
    check(!np_mod_cvns_test_enable_requested(), "terminal: enable bit cleared");
    check(!np_mod_cvns_test_active(), "terminal: driver released");
}

/* @verifies REQ-FWHUB-59 */
static void test_stop_drops_enable(void)
{
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    cvns_start(&p);

    np_mod_cvns_test_session()->stage = NP_CVNS_STAGE_ACTIVE;
    np_mod_cvns_tick(10U, g_now_unix);          /* asserts enable */

    check(np_mod_cvns_control(NP_HUB_SLOT_CVNS, NULL, 0U) == NP_HUB_OK,
          "stop: returns OK");
    check(g_disable_calls >= 1 && g_last_disable_mask == NP_SAFETY_EN_CVNS,
          "stop: NP_SAFETY_EN_CVNS disabled");
    check(!np_mod_cvns_test_active(), "stop: driver released");
}

/* @verifies REQ-FWHUB-59 */
static void test_fault_cb_disables_and_logs(void)
{
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    cvns_start(&p);

    np_mod_cvns_test_session()->stage = NP_CVNS_STAGE_ACTIVE;
    np_mod_cvns_tick(10U, g_now_unix);          /* asserts enable */
    check(np_mod_cvns_test_enable_requested(), "fault: precondition — enable asserted");

    g_disable_calls = 0;
    np_mod_cvns_test_fire_fault(NP_CVNS_FAULT_HR_CHANGE);

    check(g_disable_calls == 1 && g_last_disable_mask == NP_SAFETY_EN_CVNS,
          "fault: unified enable dropped");
    check(!np_mod_cvns_test_enable_requested(), "fault: enable bit cleared");
}

/* Every cervical VNS fault reason does the same thing to SHDR: nothing of its own, and the one cause-free early-stop
 * note.  A cardiac cutoff therefore cannot be told from a lost signal, a watchdog, an impedance rise or a safety-MCU
 * refusal by anything this driver writes. */
/* @verifies REQ-FWHUB-91#a REQ-FWHUB-89#c */
static void test_every_fault_reason_writes_nothing_to_shdr_and_notes_one_stop(void)
{
    static const np_cvns_fault_reason_t REASONS[] = {
        NP_CVNS_FAULT_HR_CHANGE, NP_CVNS_FAULT_DATA_LOSS, NP_CVNS_FAULT_WATCHDOG,
        NP_CVNS_FAULT_IMPEDANCE, NP_CVNS_FAULT_SAFETY_MCU,
    };
    bool all_silent = true, all_one_note = true;
    for (size_t i = 0U; i < sizeof REASONS / sizeof REASONS[0]; i++) {
        reset_mocks();
        np_mod_cvns_init(NP_HUB_SLOT_CVNS);
        np_mod_cvns_params_t p = make_params();
        cvns_start(&p);
        np_mod_cvns_test_session()->stage = NP_CVNS_STAGE_ACTIVE;
        np_mod_cvns_tick(10U, g_now_unix);
        g_fault_log_calls  = 0;
        g_early_stop_calls = 0;
        np_mod_cvns_test_fire_fault(REASONS[i]);
        if (g_fault_log_calls != 0) { all_silent = false; }
        if (g_early_stop_calls != 1) { all_one_note = false; }
    }
    check(all_silent, "fault: no reason writes an SHDR fault record");
    check(all_one_note, "fault: every reason notes exactly one early stop, the same for all");
}

/* ── NP-SW-FAULTMSG-001 P2 (OI-FAULTMSG-02): the fault KIND in the UHDR record ─
 * np_cvns_session_tick() routes every interlock fault through the cardiac-cutoff
 * path.  The record must still say which fault it was, and set cutoff_occurred
 * only for a real heart-rate-change cutoff — the app explains offline faults
 * from this record, and a lost ear-clip signal is not a cardiac event. */
static void run_to_interlock_fault(np_cvns_fault_reason_t reason)
{
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    cvns_start(&p);
    np_mod_cvns_test_session()->stage = NP_CVNS_STAGE_ACTIVE;
    np_mod_cvns_test_interlock()->state        = NP_CVNS_INTERLOCK_FAULT;
    np_mod_cvns_test_interlock()->fault_reason = reason;
    np_cvns_session_tick(np_mod_cvns_test_session(), 20U, g_now_unix);
}

/* @verifies REQ-FWHUB-55 */
static void test_uhdr_record_distinguishes_fault_kind(void)
{
    const np_cvns_session_record_t *rec;

    run_to_interlock_fault(NP_CVNS_FAULT_DATA_LOSS);
    rec = &np_mod_cvns_test_session()->uhdr_record;
    check(rec->fault_reason == (uint8_t)NP_CVNS_FAULT_DATA_LOSS,
          "P2: R-peak data loss recorded as DATA_LOSS");
    check(rec->cutoff_occurred == 0U,
          "P2: data loss is NOT recorded as a cardiac cutoff");

    run_to_interlock_fault(NP_CVNS_FAULT_SAFETY_MCU);
    rec = &np_mod_cvns_test_session()->uhdr_record;
    check(rec->fault_reason == (uint8_t)NP_CVNS_FAULT_SAFETY_MCU && rec->cutoff_occurred == 0U,
          "P2: safety-MCU fault recorded as SAFETY_MCU, not a cardiac cutoff");

    run_to_interlock_fault(NP_CVNS_FAULT_HR_CHANGE);
    rec = &np_mod_cvns_test_session()->uhdr_record;
    check(rec->fault_reason == (uint8_t)NP_CVNS_FAULT_HR_CHANGE && rec->cutoff_occurred == 1U,
          "P2: heart-rate change recorded as a cardiac cutoff");
}

/* NP-SW-FAULTMSG-001 §9.6: a session that stops on a fault is added to the
 * offline-fault summary with its real kind, named by its UHDR session ID and
 * never by the device session count (REQ-FWHUB-122, OI-PRIV-41 Q1). */
/* @verifies REQ-FWHUB-55 REQ-FWHUB-122#a */
static void test_fault_reaches_offline_summary(void)
{
    for (unsigned i = 0U; i < NP_LOG_UHDR_SESSION_ID_LEN; i++) { g_session_id[i] = (uint8_t)(0x91U + 3U * i); }
    g_session_named = true;
    g_cvfs_calls = 0;
    g_session_count = 4242U;
    memset(g_cvfs_id, 0, sizeof g_cvfs_id);
    run_to_interlock_fault(NP_CVNS_FAULT_HR_CHANGE);
    check(g_cvfs_calls == 1 && g_cvfs_kind == NP_CVNS_FAULT_HR_CHANGE &&
          memcmp(g_cvfs_id, g_session_id, sizeof g_cvfs_id) == 0 && g_cvfs_sides == 0U,
          "summary: a cardiac cutoff is recorded once, named by the session's UHDR ID, with no side");

    g_cvfs_calls = 0;
    run_to_interlock_fault(NP_CVNS_FAULT_DATA_LOSS);
    check(g_cvfs_calls == 1 && g_cvfs_kind == NP_CVNS_FAULT_DATA_LOSS,
          "summary: R-peak data loss is recorded as data loss, not a cardiac cutoff");

    /* Were no ID held (a session whose ID could not be drawn does not run, REQ-FWHUB-124), a fault names nothing: no
     * record, rather than one named by the count or by nothing. */
    g_session_named = false;
    g_cvfs_calls = 0;
    run_to_interlock_fault(NP_CVNS_FAULT_HR_CHANGE);
    check(g_cvfs_calls == 0, "summary: a session with no UHDR ID adds no record");
    g_session_named = true;
}

/* ── OI-CVNS-HUB-08: unified heartbeat → library SPI responses ───────────────── */

/* Advisory impedance step (OI-CVNS-HUB-09): a genuine hub-side per-electrode
 * measurement feeds real kΩ into the library, which then leaves
 * NP_CVNS_STAGE_IMPEDANCE for baseline.  Async HAL: tick 1 starts the
 * measurement, tick 2 polls it complete and advances. */
/* @verifies REQ-CVNS-06 */
static void test_hb_impedance_advances_stage(void)
{
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    cvns_start(&p);

    check(np_cvns_session_stage(np_mod_cvns_test_session()) == NP_CVNS_STAGE_IMPEDANCE,
          "hb-imp: precondition — session at IMPEDANCE stage");
    check(!np_mod_cvns_test_stim()->impedance_ok, "hb-imp: impedance not yet ok");

    g_imp_meas_kohm[0] = 3.3f; g_imp_meas_kohm[1] = 4.1f;   /* both in-window */
    np_mod_cvns_set_heartbeat_status(0U, NP_SAFETY_STATUS_OK);

    np_mod_cvns_tick(100U, g_now_unix);   /* tick 1: start the measurement */
    check(g_imp_meas_start_calls == 1, "hb-imp: measurement started");
    check(!np_mod_cvns_test_stim()->impedance_ok, "hb-imp: not yet ok after start");
    check(np_cvns_session_stage(np_mod_cvns_test_session()) == NP_CVNS_STAGE_IMPEDANCE,
          "hb-imp: still IMPEDANCE while measuring");

    np_mod_cvns_tick(200U, g_now_unix);   /* tick 2: poll complete → feed → advance */
    check(np_mod_cvns_test_stim()->impedance_ok, "hb-imp: impedance_ok set from measurement");
    check(np_mod_cvns_test_stim()->impedance_kohm[0] == 3.3f &&
          np_mod_cvns_test_stim()->impedance_kohm[1] == 4.1f,
          "hb-imp: genuine per-electrode kΩ recorded (not placeholder)");
    check(np_cvns_session_stage(np_mod_cvns_test_session()) == NP_CVNS_STAGE_BASELINE,
          "hb-imp: session advanced IMPEDANCE → BASELINE");
    check(g_imp_meas_start_calls == 1, "hb-imp: measured once (no needless re-measure)");
    check(g_enable_calls == 0, "hb-imp: no enable requested pre-baseline");
}

/* Out-of-window measurement holds the session in IMPEDANCE (fail-closed) and the
 * driver re-measures on the next tick (recovers if contact is corrected). */
/* @verifies REQ-CVNS-06 */
static void test_hb_impedance_out_of_window_holds(void)
{
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    cvns_start(&p);

    g_imp_meas_kohm[0] = 2.0f; g_imp_meas_kohm[1] = 9.0f;   /* right electrode bad */
    np_mod_cvns_set_heartbeat_status(0U, NP_SAFETY_STATUS_OK);

    np_mod_cvns_tick(100U, g_now_unix);   /* start */
    np_mod_cvns_tick(200U, g_now_unix);   /* poll complete, out-of-window → hold + re-arm */

    check(!np_mod_cvns_test_stim()->impedance_ok, "hb-imp-bad: impedance_ok stays false");
    check(np_mod_cvns_test_stim()->impedance_kohm[1] == 9.0f,
          "hb-imp-bad: out-of-window reading recorded");
    check(np_cvns_session_stage(np_mod_cvns_test_session()) == NP_CVNS_STAGE_IMPEDANCE,
          "hb-imp-bad: session held at IMPEDANCE (fail-closed)");

    np_mod_cvns_tick(300U, g_now_unix);   /* re-measures */
    check(g_imp_meas_start_calls == 2, "hb-imp-bad: driver re-measured after a bad reading");
    check(g_enable_calls == 0, "hb-imp-bad: no enable while impedance unresolved");
}

/* When the measurement HAL cannot start, the advisory step falls back to the
 * nominal placeholder so the session still proceeds (liveness preserved — the
 * safety MCU remains the authoritative gate). */
/* @verifies DI-SAFE-12 */
static void test_hb_impedance_start_fail_fallback(void)
{
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    cvns_start(&p);

    g_imp_meas_start_rc = NP_HUB_ERR_MOD_FAULT;   /* no measurement path available */
    np_mod_cvns_set_heartbeat_status(0U, NP_SAFETY_STATUS_OK);

    np_mod_cvns_tick(100U, g_now_unix);   /* start fails → nominal fallback → advance */

    check(g_imp_meas_start_calls == 1, "hb-imp-nostart: start attempted once");
    check(np_mod_cvns_test_stim()->impedance_ok,
          "hb-imp-nostart: nominal fallback lets the session proceed");
    check(np_cvns_session_stage(np_mod_cvns_test_session()) == NP_CVNS_STAGE_BASELINE,
          "hb-imp-nostart: session advanced on fallback");
}

/* A measurement that never completes falls back to nominal after the timeout so
 * a stuck HAL cannot hard-stall the session. */
/* @verifies DI-SAFE-12 */
static void test_hb_impedance_timeout_fallback(void)
{
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    cvns_start(&p);

    g_imp_meas_complete = false;   /* poll never completes */
    np_mod_cvns_set_heartbeat_status(0U, NP_SAFETY_STATUS_OK);

    np_mod_cvns_tick(1000U, g_now_unix);   /* start; measurement clock = 1000 ms */
    np_mod_cvns_tick(2000U, g_now_unix);   /* +1000 ms < timeout → still measuring */
    check(np_cvns_session_stage(np_mod_cvns_test_session()) == NP_CVNS_STAGE_IMPEDANCE,
          "hb-imp-timeout: still IMPEDANCE before timeout");
    check(!np_mod_cvns_test_stim()->impedance_ok, "hb-imp-timeout: not ok before timeout");

    /* Timeout matches the re-enable gate-3 timeout (same measurement hardware). */
    np_mod_cvns_tick(1000U + NP_CVNS_REENABLE_IMP_TIMEOUT_MS, g_now_unix);
    check(np_mod_cvns_test_stim()->impedance_ok,
          "hb-imp-timeout: nominal fallback after timeout");
    check(np_cvns_session_stage(np_mod_cvns_test_session()) == NP_CVNS_STAGE_BASELINE,
          "hb-imp-timeout: session advanced on timeout fallback");
    check(g_imp_meas_start_calls == 1, "hb-imp-timeout: only one measurement attempt");
}

/* ── OI-CVNS-HUB-11: hub-vs-MCU per-electrode impedance cross-validation ─────── */

static void publish_mcu_impedance(float left_kohm, float right_kohm)
{
    float mcu[NP_CVNS_ELECTRODE_COUNT];
    mcu[0] = left_kohm;
    mcu[1] = right_kohm;
    np_mod_cvns_set_mcu_impedance(mcu, true);
}

/* Drive the impedance stage to completion (start tick + poll-complete tick) with
 * the given hub-side per-electrode reading and a published heartbeat snapshot. */
static void run_impedance_measurement(float hub_left, float hub_right)
{
    g_imp_meas_kohm[0] = hub_left;
    g_imp_meas_kohm[1] = hub_right;
    np_mod_cvns_set_heartbeat_status(0U, NP_SAFETY_STATUS_OK);
    np_mod_cvns_tick(100U, g_now_unix);   /* start measurement */
    np_mod_cvns_tick(200U, g_now_unix);   /* poll complete → feed / cross-validate */
}

/* Hub and MCU per-electrode impedances agree within tolerance: the session
 * advances to BASELINE exactly as it would with no cross-check, and nothing is
 * logged. */
/* @verifies REQ-CVNS-06 */
static void test_hb_impedance_crossval_agrees(void)
{
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    cvns_start(&p);

    publish_mcu_impedance(3.4f, 4.0f);      /* MCU report */
    run_impedance_measurement(3.3f, 4.1f);  /* hub within 1.0 kΩ of MCU */

    check(np_mod_cvns_test_stim()->impedance_ok,
          "crossval-agree: impedance accepted");
    check(np_cvns_session_stage(np_mod_cvns_test_session()) == NP_CVNS_STAGE_BASELINE,
          "crossval-agree: session advanced to BASELINE");
    check(g_fault_log_calls == 0, "crossval-agree: no SHDR diagnostic logged");
    check(np_mod_cvns_test_active(), "crossval-agree: session still active");
}

/* Hub and MCU disagree beyond tolerance: fail-closed — the library is faulted,
 * the session never reaches delivery, and SHDR gets only the generic
 * safety-MCU refusal, the same entry a real refusal writes: the divergence is
 * derived from the in-session impedance check, which is UHDR (OI-PRIV-40
 * (NP-PRIV-ANALYSIS-004)); its own code 0xC7 is retired. */
/* @verifies REQ-CVNS-06 REQ-FWHUB-92#a,b */
static void test_hb_impedance_crossval_diverges(void)
{
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    cvns_start(&p);

    publish_mcu_impedance(2.0f, 2.0f);      /* MCU says ~2 kΩ both */
    run_impedance_measurement(2.0f, 4.5f);  /* hub right electrode 2.5 kΩ higher */

    check(!np_mod_cvns_test_stim()->impedance_ok,
          "crossval-diverge: impedance NOT accepted (fail-closed)");
    check(np_cvns_session_stage(np_mod_cvns_test_session()) == NP_CVNS_STAGE_FAULT,
          "crossval-diverge: session advanced to FAULT (blocked before delivery)");
    check(g_fault_log_calls == 0 && g_early_stop_calls == 1,
          "crossval-diverge: nothing to SHDR, no 0xC7; one cause-free early stop, as any fault (REQ-FWHUB-91)");
    check(!np_mod_cvns_test_enable_requested(), "crossval-diverge: enable never requested");
    check(!np_mod_cvns_test_active(), "crossval-diverge: driver released");
}

/* Tolerance boundary: a difference EXACTLY at NP_CVNS_IMPEDANCE_CROSSVAL_KOHM is
 * accepted (strict >); a difference just over it fails closed. */
/* @verifies REQ-CVNS-06 REQ-FWHUB-92#a,b */
static void test_hb_impedance_crossval_boundary(void)
{
    /* Exactly at tolerance (1.0 kΩ): accepted. */
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    cvns_start(&p);
    publish_mcu_impedance(4.0f, 4.0f);
    run_impedance_measurement(3.0f, 3.0f);   /* diff = 1.0 kΩ = tolerance */
    check(np_mod_cvns_test_stim()->impedance_ok &&
          np_cvns_session_stage(np_mod_cvns_test_session()) == NP_CVNS_STAGE_BASELINE,
          "crossval-boundary: diff == tolerance accepted");
    check(g_fault_log_calls == 0 && g_early_stop_calls == 0, "crossval-boundary: no diagnostic and no stop at exact tolerance");

    /* Just over tolerance: fail-closed. */
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    cvns_start(&p);
    publish_mcu_impedance(4.0f, 4.0f);
    run_impedance_measurement(3.0f, 2.99f);  /* right diff = 1.01 kΩ > tolerance */
    check(np_cvns_session_stage(np_mod_cvns_test_session()) == NP_CVNS_STAGE_FAULT,
          "crossval-boundary: diff just over tolerance fails closed");
    check(g_fault_log_calls == 0 && g_early_stop_calls == 1,
          "crossval-boundary: just over tolerance writes nothing to SHDR and notes one early stop");
}

/* What a cross-validation fault leaves on the SHDR side is what a real safety-MCU
 * enable refusal leaves: no record, one cause-free early stop.  SHDR cannot tell
 * the impedance-derived fault from a refusal (OI-PRIV-40, OI-PRIV-22
 * (NP-PRIV-ANALYSIS-004), §5.1 rule 2). */
/* @verifies REQ-FWHUB-92#b */
static void test_hb_impedance_crossval_logs_as_refusal(void)
{
    /* A real refusal: the safety MCU rejects the enable. */
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    cvns_start(&p);
    np_cvns_interlock_spi_response(np_mod_cvns_test_interlock(),
                                   NP_CVNS_SPI_RSP_ENABLE_REJECTED, NULL, 0U);
    int refusal_calls = g_fault_log_calls;
    int refusal_stops = g_early_stop_calls;

    /* A cross-validation fault. */
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    cvns_start(&p);
    publish_mcu_impedance(2.0f, 2.0f);
    run_impedance_measurement(2.0f, 4.5f);

    check(refusal_calls == 0 && refusal_stops == 1,
          "crossval-as-refusal: a real refusal writes no SHDR record and notes one early stop (positive pin)");
    check(g_fault_log_calls == refusal_calls && g_early_stop_calls == refusal_stops,
          "crossval-as-refusal: the cross-validation fault leaves exactly what the refusal leaves");
}

/* When the MCU report is absent, no cross-check is possible and the session
 * proceeds on the hub measurement alone (MCU enable refusal stays authoritative).
 * This preserves the pre-OI-CVNS-HUB-11 behaviour. */
/* @verifies REQ-CVNS-06 */
static void test_hb_impedance_crossval_no_mcu_report(void)
{
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    cvns_start(&p);

    /* No publish_mcu_impedance() — s_hb_mcu_imp_valid stays false. */
    run_impedance_measurement(3.3f, 4.1f);

    check(np_mod_cvns_test_stim()->impedance_ok,
          "crossval-none: impedance accepted without an MCU report");
    check(np_cvns_session_stage(np_mod_cvns_test_session()) == NP_CVNS_STAGE_BASELINE,
          "crossval-none: session advanced (no cross-check possible)");
    check(g_fault_log_calls == 0, "crossval-none: nothing logged");
}

/* An MCU grant of NP_SAFETY_EN_CVNS while the interlock is PRE_SESSION advances
 * it to ENABLED and marks the stim granted (ENABLE_GRANTED translation). */
/* @verifies REQ-FWHUB-59 */
static void test_hb_enable_grant(void)
{
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    cvns_start(&p);

    /* White-box: library has requested enable and is waiting for the MCU grant. */
    np_mod_cvns_test_session()->stage    = NP_CVNS_STAGE_BASELINE;
    np_mod_cvns_test_interlock()->state  = NP_CVNS_INTERLOCK_PRE_SESSION;

    np_mod_cvns_set_heartbeat_status(NP_SAFETY_EN_CVNS, NP_SAFETY_STATUS_OK);
    np_mod_cvns_test_apply_heartbeat(g_now_ms);

    check(np_cvns_interlock_state(np_mod_cvns_test_interlock()) == NP_CVNS_INTERLOCK_ENABLED,
          "hb-grant: interlock PRE_SESSION → ENABLED");
    check(np_mod_cvns_test_stim()->safety_mcu_granted,
          "hb-grant: stim marked safety-MCU granted");
    check(g_fault_log_calls == 0, "hb-grant: no fault logged on a grant");
}

/* A non-cardiac adverse status (impedance fault) while awaiting the grant is an
 * enable rejection: the library faults and the unified enable is dropped. */
/* @verifies DI-SAFE-12 */
static void test_hb_enable_reject_impedance(void)
{
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    cvns_start(&p);

    /* Reach PRE_SESSION with the unified enable actually requested: one tick with
     * the interlock in PRE_SESSION makes the driver request NP_SAFETY_EN_CVNS. */
    np_mod_cvns_test_session()->stage   = NP_CVNS_STAGE_BASELINE;
    np_mod_cvns_test_interlock()->state = NP_CVNS_INTERLOCK_PRE_SESSION;
    np_mod_cvns_set_heartbeat_status(0U, NP_SAFETY_STATUS_OK);   /* no grant yet */
    np_mod_cvns_tick(100U, g_now_unix);
    check(np_mod_cvns_test_enable_requested(), "hb-reject: precondition — enable requested");

    /* MCU now refuses: impedance fault, no grant. */
    g_disable_calls = 0;
    np_mod_cvns_set_heartbeat_status(0U, NP_SAFETY_STATUS_IMPEDANCE);
    np_mod_cvns_test_apply_heartbeat(g_now_ms);

    check(np_cvns_interlock_state(np_mod_cvns_test_interlock()) == NP_CVNS_INTERLOCK_FAULT,
          "hb-reject: interlock faulted on refusal");
    check(np_cvns_interlock_fault_reason(np_mod_cvns_test_interlock()) == NP_CVNS_FAULT_SAFETY_MCU,
          "hb-reject: fault reason is SAFETY_MCU");
    check(g_disable_calls == 1 && g_last_disable_mask == NP_SAFETY_EN_CVNS,
          "hb-reject: unified enable dropped");
    check(g_fault_log_calls == 0 && g_early_stop_calls == 1,
          "hb-reject: no SHDR fault logged, one cause-free early stop noted (REQ-FWHUB-91, -89 (c))");
}

/* A cardiac cutoff observed only via the heartbeat is NOT this bridge's concern:
 * it is owned by np_cvns_reenable + the PPG path, so the library is left intact. */
/* @verifies REQ-FWHUB-59 */
static void test_hb_cardiac_left_to_reenable(void)
{
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    cvns_start(&p);

    /* White-box: stimulation is delivering and the MCU had granted the enable. */
    np_mod_cvns_test_session()->stage        = NP_CVNS_STAGE_ACTIVE;
    np_mod_cvns_test_interlock()->state      = NP_CVNS_INTERLOCK_ENABLED;
    np_mod_cvns_test_stim()->safety_mcu_granted = true;
    np_mod_cvns_tick(100U, g_now_unix);      /* driver requests the enable */
    check(np_mod_cvns_test_enable_requested(), "hb-cardiac: precondition — enable requested");

    /* Cardiac cutoff: CARDIAC set, grant withdrawn. */
    g_fault_log_calls = 0;
    np_mod_cvns_set_heartbeat_status(0U, NP_SAFETY_STATUS_CARDIAC | NP_SAFETY_STATUS_CUTOFF);
    np_mod_cvns_test_apply_heartbeat(g_now_ms);

    check(np_cvns_interlock_state(np_mod_cvns_test_interlock()) == NP_CVNS_INTERLOCK_ENABLED,
          "hb-cardiac: bridge did NOT fault the library (owned by re-enable manager)");
    check(g_fault_log_calls == 0, "hb-cardiac: bridge logged no SHDR fault for cardiac");
}

/* A snapshot published before a session boundary must not advance the next
 * session: control() start clears s_hb_valid. */
/* @verifies REQ-FWHUB-59 */
static void test_hb_snapshot_reset_on_start(void)
{
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    cvns_start(&p);

    /* Publish a grant, then stop — the snapshot must not survive into a restart. */
    np_mod_cvns_set_heartbeat_status(NP_SAFETY_EN_CVNS, NP_SAFETY_STATUS_OK);
    np_mod_cvns_control(NP_HUB_SLOT_CVNS, NULL, 0U);

    /* New session; place interlock in PRE_SESSION but publish NOTHING new. */
    cvns_start(&p);
    np_mod_cvns_test_session()->stage   = NP_CVNS_STAGE_BASELINE;
    np_mod_cvns_test_interlock()->state = NP_CVNS_INTERLOCK_PRE_SESSION;
    np_mod_cvns_test_apply_heartbeat(g_now_ms);   /* stale snapshot invalidated → no-op */

    check(np_cvns_interlock_state(np_mod_cvns_test_interlock()) == NP_CVNS_INTERLOCK_PRE_SESSION,
          "hb-reset: stale grant did not advance the new session");
}

/* @verifies REQ-FWHUB-59 */
static void test_stop_when_inactive_noop(void)
{
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    check(np_mod_cvns_control(NP_HUB_SLOT_CVNS, NULL, 0U) == NP_HUB_OK,
          "stop-inactive: returns OK");
    check(g_disable_calls == 0, "stop-inactive: no spurious disable");
}

/* @verifies REQ-FWHUB-59 */
static void test_control_before_init(void)
{
    /* Fresh translation unit state is not resettable, but init() is idempotent;
     * this exercises the not-ready guard by checking telemetry NULL-guard and
     * the ready gate indirectly via a valid init path first. */
    reset_mocks();
    np_telem_record_t rec;
    check(np_mod_cvns_telemetry(NP_HUB_SLOT_CVNS, NULL) == NP_HUB_ERR_INVALID_ARG,
          "telemetry: NULL out rejected");
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    check(np_mod_cvns_telemetry(NP_HUB_SLOT_CVNS, &rec) == NP_HUB_OK &&
          rec.mod_type == NP_MOD_CVNS && rec.slot == NP_HUB_SLOT_CVNS,
          "telemetry: fills NP_MOD_CVNS record");
}

/* @verifies SWR-SS-05 */
static void test_a_pause_leaves_one_cervical_session_not_several(void)
{
    reset_mocks();
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    cvns_start(&p);
    np_cvns_session_ctx_t *s = np_mod_cvns_test_session();
    const uint32_t first_unix = s->uhdr_record.session_start_unix;
    s->stage = NP_CVNS_STAGE_ACTIVE;
    s->stim_start_ms = 5000U;
    g_now_ms = 25000U;
    np_mod_cvns_tick(10U, g_now_unix);          /* delivering: asserts the enable */
    check(np_mod_cvns_test_enable_requested(), "cervical pause: (setup) the enable is up while delivering");
    np_mod_cvns_suspend();
    check(np_cvns_session_suspended(s) && s->stage == NP_CVNS_STAGE_IDLE && !np_mod_cvns_test_active() &&
          s->carried_stim_ms == 20000U,
          "cervical pause: the leg ends, the session stays open and its 20 s of stimulation are carried");
    check(g_disable_calls >= 1 && !np_mod_cvns_test_enable_requested(), "cervical pause: the enable is withdrawn");

    g_now_unix += 100U;
    check(cvns_start(&p) == NP_HUB_OK &&
          !np_cvns_session_suspended(s) && s->stage != NP_CVNS_STAGE_IDLE &&
          s->uhdr_record.session_start_unix == first_unix,
          "cervical resume: the same session continues (its start time is not renewed) and the checks run again");

    s->stage = NP_CVNS_STAGE_ACTIVE;
    s->stim_start_ms = 40000U;
    g_now_ms = 45000U;
    np_mod_cvns_suspend();
    check(s->carried_stim_ms == 25000U, "cervical pause: a second pause adds its leg to the carried time");

    check(np_mod_cvns_control(NP_HUB_SLOT_CVNS, NULL, 0U) == NP_HUB_OK && !np_cvns_session_suspended(s) &&
          s->uhdr_record.session_duration_s == 25U,
          "cervical stop while paused: closes the one session with all the stimulation time, 25 s");
}

/* ── The real flow: start → impedance → baseline → enable request → grant → ramp (OI-SIMFW-22) ─────────────────────
 * Every test above that wants a delivery stage places the session there white-box.  None drove the baseline to
 * delivery, so a session that faulted one tick after its baseline completed was not seen (NP-SIM-FW-001 §20).  These
 * drive the real driver and the real library with a deterministic pulse train at 200 Hz and a tick every 100 ms. */

static double g_ppg_ms_since_beat;

static uint32_t ppg_sample_70bpm(void)
{
    const double period_ms = 60000.0 / 70.0;
    g_ppg_ms_since_beat += 5.0;                              /* 200 Hz */
    if (g_ppg_ms_since_beat >= period_ms) { g_ppg_ms_since_beat -= period_ms; }
    const double d = (g_ppg_ms_since_beat - 40.0) / 25.0;
    return (uint32_t)(2000.0 + 1500.0 * exp(-d * d));
}

/* Run the driver for `ms` milliseconds of a 70 BPM pulse train, ticking every 100 ms. */
static void run_flow_ms(uint32_t ms)
{
    for (uint32_t t = 0U; t < ms; t += 5U) {
        g_now_ms += 5U;
        if ((g_now_ms % 1000U) == 0U) { g_now_unix++; }
        np_mod_cvns_push_ppg(ppg_sample_70bpm(), g_now_ms);
        if ((g_now_ms % 100U) == 0U) { np_mod_cvns_tick(g_now_ms, g_now_unix); }
    }
}

/* A started session, the safety MCU alive (a heartbeat has arrived) and granting or not as the caller says. */
static void start_flow(uint16_t granted_mask)
{
    reset_mocks();
    g_hr_report_calls = 0;
    g_ppg_ms_since_beat = 0.0;
    np_mod_cvns_init(NP_HUB_SLOT_CVNS);
    np_mod_cvns_params_t p = make_params();
    check(cvns_start(&p) == NP_HUB_OK, "flow: the command is accepted");
    np_mod_cvns_set_heartbeat_status(granted_mask, NP_SAFETY_STATUS_OK);
}

/* A session whose baseline is valid and whose enable the safety MCU has granted reaches ramp-up, then steady
 * stimulation.  It used to fault (abort reason NP_CVNS_ERR_SESSION_ACTIVE) one tick after the baseline completed,
 * because the BASELINE stage asked the interlock for the enable again on every tick while it waited for the grant. */
/* @verifies REQ-FWHUB-87 */
static void test_the_real_flow_reaches_ramp_up_and_steady_stimulation(void)
{
    start_flow(NP_SAFETY_EN_CVNS);
    run_flow_ms(20000U);                                        /* impedance, then 5+ beats, then the grant */
    const np_cvns_stage_t st = np_cvns_session_stage(np_mod_cvns_test_session());
    check(st == NP_CVNS_STAGE_RAMP_UP || st == NP_CVNS_STAGE_ACTIVE,
          "flow: with the grant present the session reaches the ramp");
    check(np_cvns_interlock_state(np_mod_cvns_test_interlock()) == NP_CVNS_INTERLOCK_ENABLED,
          "flow: and the interlock is ENABLED");
    check(g_fault_log_calls == 0 && np_mod_cvns_test_session()->uhdr_record.abort_reason == 0U,
          "flow: no fault was logged and the session record carries no abort reason");
    check(np_mod_cvns_test_enable_requested(), "flow: the unified enable is requested");
    run_flow_ms(12000U);
    check(np_cvns_session_stage(np_mod_cvns_test_session()) == NP_CVNS_STAGE_ACTIVE, "flow: after the 10 s ramp the session is ACTIVE");
}

/* Waiting for the grant is not a fault: the enable is requested once, so the MCU can see it, and the session holds in
 * BASELINE (interlock PRE_SESSION) for as long as the grant takes; when it comes the session goes on. */
/* @verifies REQ-FWHUB-87 */
static void test_a_session_waiting_for_the_grant_is_not_faulted_by_waiting(void)
{
    start_flow(0U);                                             /* alive, not granting */
    run_flow_ms(20000U);
    check(np_cvns_session_stage(np_mod_cvns_test_session()) == NP_CVNS_STAGE_BASELINE &&
          np_cvns_interlock_state(np_mod_cvns_test_interlock()) == NP_CVNS_INTERLOCK_PRE_SESSION,
          "grant wait: with no grant the session holds in BASELINE with the interlock PRE_SESSION");
    check(np_mod_cvns_test_enable_requested() && g_fault_log_calls == 0,
          "grant wait: the enable is requested so the MCU can see it, and nothing is faulted");
    check(g_hr_report_calls > 0, "grant wait: and the hub keeps reporting its heart rate meanwhile");
    np_mod_cvns_set_heartbeat_status(NP_SAFETY_EN_CVNS, NP_SAFETY_STATUS_OK);
    run_flow_ms(1000U);
    check(np_cvns_session_stage(np_mod_cvns_test_session()) == NP_CVNS_STAGE_RAMP_UP, "grant wait: the grant, when it comes, starts the ramp");
}

int main(void)
{
    test_detect();
    test_init();
    test_build_config_frequency();
    test_build_config_current_pw();
    test_build_config_electrode_map();
    test_control_refuses_out_of_range_descriptor();
    test_control_invalid_len();
    test_baseline_is_not_waivable_by_the_descriptor();
    test_control_start_no_immediate_enable();
    test_tick_pre_delivery_no_enable();
    test_enable_asserted_when_delivering();
    test_hr_report_paced_and_invalid_without_beats();
    test_the_report_carries_the_owners_cardiac_sensitivity_level();
    test_terminal_stage_drops_enable();
    test_stop_drops_enable();
    test_ramp_report_checks_then_ramp_then_steady();
    test_a_pause_leaves_one_cervical_session_not_several();
    test_fault_cb_disables_and_logs();
    test_every_fault_reason_writes_nothing_to_shdr_and_notes_one_stop();
    test_hb_impedance_advances_stage();
    test_hb_impedance_out_of_window_holds();
    test_hb_impedance_start_fail_fallback();
    test_hb_impedance_timeout_fallback();
    test_hb_impedance_crossval_agrees();
    test_hb_impedance_crossval_diverges();
    test_hb_impedance_crossval_boundary();
    test_hb_impedance_crossval_logs_as_refusal();
    test_hb_impedance_crossval_no_mcu_report();
    test_hb_enable_grant();
    test_hb_enable_reject_impedance();
    test_hb_cardiac_left_to_reenable();
    test_hb_snapshot_reset_on_start();
    test_stop_when_inactive_noop();
    test_control_before_init();
    test_uhdr_record_distinguishes_fault_kind();
    test_fault_reaches_offline_summary();
    test_the_real_flow_reaches_ramp_up_and_steady_stimulation();
    test_a_cervical_block_runs_for_its_authored_length_and_none_is_refused();
    test_a_session_waiting_for_the_grant_is_not_faulted_by_waiting();

    if (g_failures == 0) {
        printf("ALL TESTS PASSED\n");
        return 0;
    }
    printf("%d TEST(S) FAILED\n", g_failures);
    return 1;
}
