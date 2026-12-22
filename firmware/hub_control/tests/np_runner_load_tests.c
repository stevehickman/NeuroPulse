/*
 * NeurOne Hub Control — np_runner_load() Host Tests
 *
 * The runner's load step is where a protocol is admitted or refused, and the order in which it refuses is part of the
 * safety argument: a refusal must leave NOTHING behind (no lease held, no descriptor installed, no event posted) and must
 * ask nothing of the safety MCU.  Until this suite nothing exercised that order; the admit functions were tested alone and
 * the order was "by inspection only" (NP-SW-001 SWR-HV-08 status, OI-UI-KMP-10).
 *
 * Linked REAL: np_session_runner.c (the unit under test), np_session_lease.c (the lease claim and release),
 * np_protocol.c (verify_and_parse, tier_admit, hw_version_admit), np_session_pause.c, np_ramp_plan.c, np_chan_decl.c.
 * Doubles: the Ed25519 verifier and serial HAL (as np_protocol_tests.c does: a real signature would have to be recomputed
 * per fixture, which tests the fixture builder), the safety MCU (what it reports, and a count of what it is ASKED),
 * the boot-admission flag, the event group, the FreeRTOS kernel calls, and every module/logging seam the run loop uses
 * (np_runner_load() reaches none of them).  What the descriptor holds is read through np_runner_progress(), the runner's
 * public snapshot, so no test reaches into the runner's static context.
 *
 * No hardware.  IEC 62304 Class B — SW-02 hub control.
 * Build with -DNP_BUILD_TESTS=ON (see firmware/hub_control/CMakeLists.txt).
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "FreeRTOS.h"
#include "event_groups.h"
#include "queue.h"
#include "semphr.h"
#include "task.h"

#include "np_chan_decl.h"
#include "../../common/include/np_hw_profiles.h"   /* REQ-FWHUB-104: which versions the hub carries a profile for */
#include "np_cmd_limits.h"
#include "np_consumables.h"
#include "np_cvns_reenable.h"
#include "np_module_registry.h"
#include "np_pause_limit.h"
#include "np_pbm_socket_telem.h"
#include "np_socket_dispatch.h"
#include "np_hub_types.h"
#include "np_log_backend.h"
#include "np_image_floor.h"
#include "np_protocol.h"
#include "np_pairing_table.h"
#include "np_proto_verify.h"
#include "np_ramp_plan.h"
#include "np_safety_spi.h"
#include "np_session_fitting.h"
#include "np_session_lease.h"
#include "np_session_log.h"
#include "np_session_progress.h"
#include "np_session_runner.h"
#include "np_module_usage.h"
#include "np_module_map.h"
#include "np_stim_xcheck.h"
#include "np_sw02_platform_hal.h"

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

/* ── What the doubles report, and what they were asked ───────────────────────── */

static bool    g_admits_sessions;   /* np_log_backend_admits_sessions(): the boot's factory-reset check */
static uint8_t g_tier;              /* the unit's tier as the safety MCU established it */
static uint8_t g_hw_version;        /* the helmet hardware version from the MCU's verified record */
static bool    g_report_received;   /* the MCU has sent a valid tier/version report */
static np_hub_status_t g_layout_rc; /* np_layout_admit(): is a layout bound for this helmet's version (REQ-FWHUB-64) */
static uint8_t g_layout_arg;        /* the version np_runner_load() asked it about */
static np_hub_status_t g_addr_rc;   /* np_layout_check_protocol_addresses(): does the protocol name only valid addresses */
static int     g_addr_calls;
static np_hub_status_t g_draw_id_rc; /* np_log_session_draw_id(): can the session's UHDR ID be drawn (REQ-FWHUB-124 (a)) */
static unsigned g_draw_id_calls;
static bool    g_id_refused;        /* np_log_session_id_refused(): a draw failed since boot (REQ-FWHUB-124 (c)) */

/* Everything np_runner_load() could ASK of the safety MCU or the rest of the hub.  A refusal must leave all of these
 * at zero: "before anything is requested of the safety MCU" is what the code comments promise. */
static unsigned g_spi_asks;
static unsigned g_event_sets;
static EventBits_t g_event_bits;
static unsigned g_sock_resets;
static unsigned g_pst_resets;

static void reset_doubles(void)
{
    g_admits_sessions = true;
    g_tier            = NP_TIER_T1;
    g_hw_version      = 1U;
    g_report_received = true;
    g_layout_rc       = NP_HUB_OK;
    g_layout_arg      = 0U;
    g_addr_rc         = NP_HUB_OK;
    g_addr_calls      = 0;
    g_draw_id_rc      = NP_HUB_OK;
    g_draw_id_calls   = 0U;
    g_id_refused      = false;
    g_spi_asks = g_event_sets = g_sock_resets = g_pst_resets = 0U;
    g_event_bits = 0U;
}

/* ── The one-time upload challenge the control task took with the blob (REQ-FWHUB-97) ─────────────────────────
 * blob_make stamps 0xC3 + i into the header's challenge field and g_taken holds the same, so the challenge check passes and
 * the other tests are about what they name; test_a_load_without_the_challenge_is_refused_and_leaves_nothing drives it. */
static np_upload_challenge_t g_taken = {
    true, { 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF, 0xD0, 0xD1, 0xD2 } };

/* ── The Ed25519 verifier and the serial HAL (np_protocol.c's seams) ─────────── */

np_hub_status_t np_proto_hal_get_device_serial(uint8_t *buf, size_t len)
{
    memset(buf, 0x5A, len);             /* a provisioned serial; blob_begin stamps the same bytes (the guard fails closed, REQ-FWHUB-90) */
    return NP_HUB_OK;
}

/* One paired app, so a protocol reaches the verifier double (np_protocol.c verifies against the paired apps' protocol keys,
 * OI-FWHUB-49).  Its key is a pattern; the double does not check it. */
np_pairing_status_t np_pairing_proto_keys(uint8_t out[][NP_PAIRING_KEY_LEN], size_t cap, size_t *count)
{
    if (count == NULL) { return NP_PAIRING_ERR_INVALID_ARG; }
    *count = 0U;
    if (out == NULL || cap < 1U) { return NP_PAIRING_ERR_INVALID_ARG; }
    memset(out[0], 0xA5, NP_PAIRING_KEY_LEN);
    *count = 1U;
    return NP_PAIRING_OK;
}

static int g_verify_result;             /* 0 accepts, as np_proto_verify_signature does */

int np_proto_verify_signature(const uint8_t *pub_key, const uint8_t *msg, uint32_t msg_len,
                      const uint8_t *sig)
{
    (void)msg; (void)msg_len; (void)sig; (void)pub_key;
    return g_verify_result;
}

/* ── The safety MCU: what it reports ─────────────────────────────────────────── */

uint8_t np_safety_spi_get_tier(void)             { return g_tier; }
/* REQ-FWHUB-18: the run's signature handshake; the load tests do not run a session. */
uint32_t np_safety_spi_get_reply_count(void) { return 0U; }
uint8_t np_safety_spi_get_status(void) { return 0U; }
np_hub_status_t np_safety_spi_send_session_sig(const uint8_t *signer, const uint8_t *hash, const uint8_t *sig) { (void)signer; (void)hash; (void)sig; return NP_HUB_OK; }
uint8_t np_safety_spi_get_hardware_version(void) { return g_hw_version; }

bool np_safety_spi_get_tier_report(uint8_t *reason_out, bool *refused_out)
{
    if (reason_out != NULL)  { *reason_out = 0U; }
    if (refused_out != NULL) { *refused_out = false; }
    return g_report_received;
}

/* ... and what it is asked.  Each is a request or a command, not a read. */
void np_safety_spi_request_enable(uint16_t channel_mask)          { (void)channel_mask; g_spi_asks++; }
void np_safety_spi_request_disable(uint16_t channel_mask)         { (void)channel_mask; g_spi_asks++; }
void np_safety_spi_disable_all(void)                              { g_spi_asks++; }
bool np_safety_spi_take_grant_withdrawn(void)                     { return false; }
void np_safety_spi_set_geom_required(bool v)                      { (void)v; g_spi_asks++; }
void np_safety_spi_set_geom_required_tdcs(bool v)                 { (void)v; g_spi_asks++; }
void np_safety_spi_set_geom_required_bes(bool v)                  { (void)v; g_spi_asks++; }

/* ── The boot admission flag ─────────────────────────────────────────────────── */

bool np_log_backend_admits_sessions(void) { return g_admits_sessions; }
np_hub_status_t np_log_session_draw_id(void) { g_draw_id_calls++; return g_draw_id_rc; }
bool np_log_session_id_refused(void) { return g_id_refused; }
np_hub_status_t np_layout_admit(uint8_t device_hw_version) { g_layout_arg = device_hw_version; return g_layout_rc; }
np_hub_status_t np_layout_check_protocol_addresses(const np_session_desc_t *desc) { (void)desc; g_addr_calls++; return g_addr_rc; }

/* ── The kernel ──────────────────────────────────────────────────────────────── */

void np_freertos_assert_failed(const char *file, unsigned long line)
{
    printf("FAIL: configASSERT at %s:%lu\n", file, line);
    g_failures++;
}

static int g_mutex_token;               /* the lease's lock: held-state is the lease's own, not the kernel's */

QueueHandle_t xQueueCreateMutex(const uint8_t type)           { (void)type; return (QueueHandle_t)&g_mutex_token; }
BaseType_t xQueueSemaphoreTake(QueueHandle_t q, TickType_t t) { (void)q; (void)t; return pdTRUE; }
BaseType_t xQueueGenericSend(QueueHandle_t q, const void *item, TickType_t t, const BaseType_t pos)
{
    (void)q; (void)item; (void)t; (void)pos;
    return pdTRUE;
}

EventBits_t xEventGroupSetBits(EventGroupHandle_t g, const EventBits_t bits)
{
    (void)g;
    g_event_sets++;
    g_event_bits |= bits;
    return g_event_bits;
}

EventBits_t xEventGroupClearBits(EventGroupHandle_t g, const EventBits_t bits)
{
    (void)g;
    g_event_bits &= ~bits;
    return g_event_bits;
}

void       vPortEnterCritical(void) {}
void       vPortExitCritical(void)  {}
void       vTaskDelay(const TickType_t t) { (void)t; }
EventBits_t xEventGroupWaitBits(EventGroupHandle_t g, const EventBits_t bits, const BaseType_t clear,
                                const BaseType_t all, const TickType_t t)
{
    (void)g; (void)bits; (void)clear; (void)all; (void)t;   /* the run loop's sleep: the load never reaches it */
    return 0U;
}
TickType_t xTaskGetTickCount(void)  { return 0U; }

/* ── What np_runner_load() resets, counted ───────────────────────────────────── */

void np_sock_disp_reset(void)   { g_sock_resets++; }
void np_pst_session_reset(void) { g_pst_resets++; }

/* ── np_runner_progress(): the snapshot of the descriptor the runner holds ──── */

static np_progress_in_t g_last_progress;

void np_progress_build(const np_progress_in_t *in, uint8_t out[NP_PROGRESS_LEN])
{
    g_last_progress = *in;
    memset(out, 0, NP_PROGRESS_LEN);
}

/* ── Seams the run loop uses; np_runner_load() reaches none of them ──────────── */
/* Each is defined only so the runner links, and counts a call, because a call from np_runner_load() would be a change in
 * what it does that this suite should notice. */

static unsigned g_unexpected;

#define UNEXPECTED() (g_unexpected++)

void   np_cons_on_session_end(uint32_t mods_active_mask)            { (void)mods_active_mask; UNEXPECTED(); }
/* REQ-FWHUB-93: the per-module running totals belong to the run, not the load. */
uint16_t np_module_map_socket_count(void)                           { UNEXPECTED(); return 0U; }
np_hub_status_t np_module_map_socket_uid(uint16_t s, np_module_uid_t *u) { (void)s; (void)u; UNEXPECTED(); return NP_HUB_ERR_NOT_PRESENT; }
bool   np_module_uid_is_zero(const np_module_uid_t *a)              { (void)a; UNEXPECTED(); return true; }
bool   np_pst_usage(uint32_t i, uint16_t *s, uint32_t *ms)          { (void)i; (void)s; (void)ms; UNEXPECTED(); return false; }
np_mu_key_t np_mu_key_uid(const uint8_t uid[NP_MU_ID_LEN])          { np_mu_key_t k; memset(&k, 0, sizeof k); (void)uid; UNEXPECTED(); return k; }
np_mu_key_t np_mu_key_port(uint8_t slot, np_hub_mod_type_t type)    { np_mu_key_t k; memset(&k, 0, sizeof k); (void)slot; (void)type; UNEXPECTED(); return k; }
void   np_mu_session_begin(void)                                    { UNEXPECTED(); }
void   np_mu_mark_present(const np_mu_key_t *key)                   { (void)key; UNEXPECTED(); }
void   np_mu_add_used(const np_mu_key_t *key, uint32_t on_ms)       { (void)key; (void)on_ms; UNEXPECTED(); }
void   np_mu_slot_on(uint8_t slot, np_hub_mod_type_t type, uint8_t ch, uint32_t now_ms) { (void)slot; (void)type; (void)ch; (void)now_ms; UNEXPECTED(); }
void   np_mu_slot_off(uint8_t slot, uint32_t now_ms)                { (void)slot; (void)now_ms; UNEXPECTED(); }
np_hub_status_t np_mu_session_end(uint32_t session_ms)              { (void)session_ms; UNEXPECTED(); return NP_HUB_OK; }
void   np_wenv_request_commit(void)                                 { UNEXPECTED(); }
void   np_mu_add_channel_used(const np_mu_key_t *key, uint8_t ch, uint32_t ms) { (void)key; (void)ch; (void)ms; UNEXPECTED(); }
void   np_mu_note_throttle(const np_mu_key_t *key)                  { (void)key; UNEXPECTED(); }
bool   np_pst_channel_usage(uint32_t i, uint8_t w, uint32_t *ms)    { (void)i; (void)w; (void)ms; UNEXPECTED(); return false; }
uint8_t np_mod_intranasal_lit_channels(void)                        { UNEXPECTED(); return 0U; }
bool   np_pst_get_record(uint16_t s, np_pst_socket_record_t *out)   { (void)s; (void)out; UNEXPECTED(); return false; }
size_t np_fitting_build(uint8_t hw, const uint8_t *stamp, uint8_t *out, size_t cap) { (void)hw; (void)stamp; (void)out; (void)cap; UNEXPECTED(); return 0U; }
void   np_log_command(const np_session_cmd_t *cmd, uint32_t session_ms, bool accepted)
                                                                    { (void)cmd; (void)session_ms; (void)accepted; UNEXPECTED(); }
void   np_log_flush(void)                                           { UNEXPECTED(); }
void   np_log_session_end(const np_session_uhdr_record_t *u, const np_session_shdr_record_t *s)
                                                                    { (void)u; (void)s; UNEXPECTED(); }
void   np_log_session_fitting(const uint8_t *frame, size_t len)     { (void)frame; (void)len; UNEXPECTED(); }
void   np_log_session_pause(uint32_t session_ms, bool paused, uint16_t unrestored)
                                                                    { (void)session_ms; (void)paused; (void)unrestored; UNEXPECTED(); }
np_hub_status_t np_log_session_start(const np_session_uhdr_record_t *rec) { (void)rec; UNEXPECTED(); return NP_HUB_OK; }
/* A fault record is unexpected except where a test says it expects one (np_image_floor_set, REQ-SW02-24 (g)). */
static bool    g_fault_expected;
static uint32_t g_faults;
static uint8_t g_fault_slot, g_fault_code;
static np_hub_mod_type_t g_fault_type;
void   np_log_shdr_fault(uint8_t slot, np_hub_mod_type_t type, uint8_t fault_code, uint32_t session_ms)
{
    (void)session_ms;
    if (!g_fault_expected) { UNEXPECTED(); return; }
    g_faults++; g_fault_slot = slot; g_fault_type = type; g_fault_code = fault_code;
}
void   np_log_shdr_pbm_session_counts(const np_pst_counts_t *counts) { (void)counts; UNEXPECTED(); }
void   np_log_telemetry(const np_telem_record_t *rec)               { (void)rec; UNEXPECTED(); }
void   np_progress_notify(void)                                     { UNEXPECTED(); }
void   np_hold_notify(void)                                         { UNEXPECTED(); }
void   np_cvns_reenable_session_reset(void)                         { UNEXPECTED(); }
void   np_stim_xcheck_reset(void)                                   { UNEXPECTED(); }
bool   np_stim_xcheck_observe(const np_telem_record_t *rec, uint32_t now_ms) { (void)rec; (void)now_ms; UNEXPECTED(); return false; }
uint32_t np_pause_limit_seconds(void)                               { UNEXPECTED(); return 0U; }
np_mod_entry_t *np_mod_reg_get(uint8_t slot)                        { (void)slot; UNEXPECTED(); return NULL; }
np_hub_status_t np_sock_disp_command(const np_session_cmd_t *cmd)   { (void)cmd; UNEXPECTED(); return NP_HUB_OK; }
void     np_sock_disp_process_stops(uint32_t now_ms)                { (void)now_ms; UNEXPECTED(); }
uint32_t np_sock_disp_next_stop_ms(uint32_t now_ms)                 { (void)now_ms; UNEXPECTED(); return 0U; }
void     np_sock_disp_stop_all(void)                                { UNEXPECTED(); }
void     np_sock_disp_pause(void)                                   { UNEXPECTED(); }
uint16_t np_sock_disp_resume(void)                                  { UNEXPECTED(); return 0U; }
void np_pst_dose_poll(uint32_t now_ms)                              { (void)now_ms; UNEXPECTED(); }
void np_pst_log_telemetry(uint32_t session_ms)                      { (void)session_ms; UNEXPECTED(); }
void np_pst_get_counts(np_pst_counts_t *out)                        { (void)out; UNEXPECTED(); }
np_hub_status_t np_safety_spi_send_channel_limits(const uint16_t *area_mcm2, uint8_t count)
                                                                    { (void)area_mcm2; (void)count; g_spi_asks++; return NP_HUB_OK; }
bool     np_mod_cvns_active(void)                                   { UNEXPECTED(); return false; }
void     np_mod_cvns_tick(uint32_t now_ms, uint32_t now_s)          { (void)now_ms; (void)now_s; UNEXPECTED(); }
void     np_mod_cvns_suspend(void)                                  { UNEXPECTED(); }
void     np_mod_cvns_ramp(uint32_t now_ms, np_ramp_report_t *out)   { (void)now_ms; (void)out; UNEXPECTED(); }
void     np_mod_cvns_set_block_ms(uint32_t block_ms)               { (void)block_ms; UNEXPECTED(); }
uint32_t np_mod_cvns_ramp_up_ms(void)                               { UNEXPECTED(); return 0U; }
uint32_t np_mod_cvns_hal_now_ms(void)                               { UNEXPECTED(); return 0U; }
uint32_t np_mod_cvns_hal_now_unix(void)                             { UNEXPECTED(); return 0U; }
void     np_mod_stim_tick(uint32_t wall_ms)                         { (void)wall_ms; UNEXPECTED(); }
bool     np_mod_stim_tdcs_pause(void)                               { UNEXPECTED(); return false; }
void     np_mod_stim_tdcs_ramp(np_ramp_report_t *out)               { (void)out; UNEXPECTED(); }
uint32_t np_mod_stim_tdcs_ramp_up_ms(const void *params, uint16_t len) { (void)params; (void)len; UNEXPECTED(); return 0U; }
np_hub_status_t np_safety_spi_send_channel_waveforms(const uint8_t *wave_class, const uint32_t *phase_us, uint8_t count)
                                                                    { (void)wave_class; (void)phase_us; (void)count; g_spi_asks++; return NP_HUB_OK; }

/* ── Blob builder ─────────────────────────────────────────────────────────────
 * The same construction np_protocol_tests.c uses, at explicit byte offsets (not through the packed structs), so a change
 * to the layout is caught here and not mirrored. */

#define RUNNER_LOAD_BLOB_CAP 512

typedef struct {
    uint8_t buf[RUNNER_LOAD_BLOB_CAP];
    size_t  len;
} blob_t;

/* One command on a slot target, `mod_type` on `slot_id`.  `params` is a body the parser accepts for the module. */
static void blob_make(blob_t *b, uint8_t hw_version, uint32_t duration_ms, uint8_t mod_type, uint8_t slot_id,
                      const uint8_t *params, uint16_t params_len)
{
    memset(b, 0, sizeof *b);
    const uint32_t magic = NP_HUB_PROTO_MAGIC;
    const uint16_t version = NP_HUB_PROTO_VERSION;
    const uint32_t compiled_at = 1700000000UL;
    memcpy(b->buf + 0, &magic, 4);
    memcpy(b->buf + 4, &version, 2);
    b->buf[7] = 1U;                              /* cmd_count */
    memcpy(b->buf + 24, &compiled_at, 4);
    memset(b->buf + 28, 0x5A, NP_GATT_DEVICE_SERIAL_LEN);   /* device_serial: the stub HAL's */
    memcpy(b->buf + 60, &duration_ms, 4);
    b->buf[64] = hw_version;                     /* 65..67 reserved, zero; 68..106 the rules stamp, zero (not stated) */
    for (size_t i = 0U; i < NP_UPLOAD_CHALLENGE_LEN; i++) { b->buf[107U + i] = (uint8_t)(0xC3U + i); }   /* 107..122: the challenge (v4) */
    b->len = 123U;

    uint8_t *p = b->buf + b->len;
    const uint32_t start_ms = 0U;
    p[0] = mod_type;
    p[1] = slot_id;
    memcpy(p + 2, &start_ms, 4);
    memcpy(p + 6, &duration_ms, 4);
    memcpy(p + 10, &params_len, 2);
    p[12] = (uint8_t)NP_PROTO_TARGET_SLOT;
    p[13] = 0U;                                  /* target_len */
    b->len += 14U;
    memcpy(b->buf + b->len, params, params_len);
    b->len += params_len;
    memset(b->buf + b->len, 0, NP_HUB_PROTO_SIG_LEN);   /* the signature: the verifier double decides */
    b->len += NP_HUB_PROTO_SIG_LEN;
}

static const uint8_t EEG_PARAMS[5] = { 0xFF, 6, 2, 0, 3 };

/* A T1 protocol (EEG) for `hw_version`, `duration_ms` long. */
static void blob_t1(blob_t *b, uint8_t hw_version, uint32_t duration_ms)
{
    blob_make(b, hw_version, duration_ms, NP_MOD_EEG, NP_HUB_SLOT_EEG, EEG_PARAMS, sizeof EEG_PARAMS);
}

/* A protocol that uses a T2 modality (cervical VNS). */
static void blob_t2(blob_t *b, uint8_t hw_version, uint32_t duration_ms)
{
    blob_make(b, hw_version, duration_ms, NP_MOD_CVNS, NP_HUB_SLOT_CVNS, EEG_PARAMS, sizeof EEG_PARAMS);
}

/* ── Harness ──────────────────────────────────────────────────────────────────── */

static int g_events_token;

static void fresh(void)
{
    reset_doubles();
    g_fault_expected = false; g_faults = 0U;
    np_image_floor_set(false, false);   /* the boot's hand-over: a current image (admits) */
    g_verify_result = 0;
    np_runner_init((EventGroupHandle_t)&g_events_token);   /* a loaded session and a held lease are gone */
}

/* The duration of the descriptor the runner holds, through its public snapshot; 0 and no commands if none. */
static uint32_t held_duration_ms(uint8_t *cmds_out)
{
    uint8_t frame[NP_PROGRESS_LEN];
    np_runner_progress(frame);
    if (cmds_out != NULL) { *cmds_out = g_last_progress.cmd_count; }
    return g_last_progress.total_ms;
}

/* A refusal leaves nothing behind: no lease, no descriptor, no state, no event, nothing asked of anyone. */
static void expect_nothing_left_behind(const char *name)
{
    char msg[160];
    uint8_t cmds = 0xAA;
    snprintf(msg, sizeof msg, "%s: the lease is released", name);
    check(!np_lease_held(), msg);
    snprintf(msg, sizeof msg, "%s: no descriptor is installed", name);
    check(held_duration_ms(&cmds) == 0U && cmds == 0U, msg);
    snprintf(msg, sizeof msg, "%s: the runner is idle", name);
    check(np_runner_get_state() == NP_SESSION_IDLE, msg);
    snprintf(msg, sizeof msg, "%s: no session-start event was posted", name);
    check(g_event_sets == 0U && (g_event_bits & NP_EV_SESSION_START) == 0U, msg);
    snprintf(msg, sizeof msg, "%s: nothing was asked of the safety MCU", name);
    check(g_spi_asks == 0U, msg);
}

/* ── Tests ────────────────────────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-03 */
static void test_a_good_protocol_loads_and_holds_the_lease(void)
{
    fresh();
    blob_t b;
    blob_t1(&b, 1U, 60000U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "good: a T1 protocol for this helmet loads");
    check(np_lease_held(), "good: the lease is held from the load until the run ends");
    uint8_t cmds = 0U;
    check(held_duration_ms(&cmds) == 60000U && cmds == 1U, "good: the descriptor is installed");
    check(g_event_sets == 1U && (g_event_bits & NP_EV_SESSION_START) != 0U, "good: session-start is posted once");
    check(g_spi_asks == 0U, "good: loading asks nothing of the safety MCU (the run does)");
    check(g_unexpected == 0U, "good: loading reaches no module, logger or dispatch seam of the run loop");
    check(g_sock_resets == 1U && g_pst_resets == 1U, "good: the socket dispatch and the dose model are reset once");
}

/* @verifies REQ-FWHUB-03 */
static void test_a_second_blob_cannot_replace_a_loaded_descriptor(void)
{
    fresh();
    blob_t a, b;
    blob_t1(&a, 1U, 60000U);
    blob_t1(&b, 1U, 1234U);
    check(np_runner_load(a.buf, a.len, &g_taken) == NP_HUB_OK, "second: the first loads");
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_SESSION_ACTIVE, "second: the next is refused while the lease is held");
    check(held_duration_ms(NULL) == 60000U, "second: the loaded descriptor is the first's, not replaced");
    check(np_lease_held(), "second: the refusal does not release the first's lease");
    check(g_event_sets == 1U, "second: no second session-start event");
}

/* @verifies REQ-FWHUB-03 */
static void test_a_lease_held_by_someone_else_refuses_before_any_state_changes(void)
{
    fresh();
    check(np_lease_claim() == NP_HUB_OK, "held: setup, a session (or a claim) holds the lease");
    blob_t b;
    blob_t1(&b, 1U, 60000U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_SESSION_ACTIVE, "held: the load is refused");
    check(np_lease_held(), "held: the other holder keeps the lease");
    check(g_sock_resets == 0U && g_pst_resets == 0U, "held: the socket dispatch and the dose model are not reset");
    check(held_duration_ms(NULL) == 0U && g_event_sets == 0U && g_spi_asks == 0U, "held: nothing installed, posted or asked");
}

/* @verifies REQ-FWHUB-03 */
static void test_an_empty_or_missing_buffer_is_refused_without_touching_the_lease(void)
{
    fresh();
    blob_t b;
    blob_t1(&b, 1U, 60000U);
    check(np_runner_load(NULL, b.len, &g_taken) == NP_HUB_ERR_INVALID_ARG, "args: a NULL buffer is refused");
    check(np_runner_load(b.buf, 0U, &g_taken) == NP_HUB_ERR_INVALID_ARG, "args: a zero length is refused");
    expect_nothing_left_behind("args");
    check(g_sock_resets == 0U && g_pst_resets == 0U, "args: nothing was reset");
}

/* @verifies REQ-FWHUB-03 */
static void test_a_boot_that_refused_the_records_runs_no_session(void)
{
    fresh();
    g_admits_sessions = false;
    blob_t b;
    blob_t1(&b, 1U, 60000U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_BOOT_REFUSED, "boot: refused with BOOT_REFUSED");
    expect_nothing_left_behind("boot");
    check(g_sock_resets == 0U && g_pst_resets == 0U, "boot: refused before the lease is claimed or anything reset");
    /* Refused FIRST: even with the lease already held the answer is the boot's, not SESSION_ACTIVE. */
    fresh();
    g_admits_sessions = false;
    check(np_lease_claim() == NP_HUB_OK, "boot: setup, the lease is held");
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_BOOT_REFUSED, "boot: the boot refusal comes before the lease check");
}

/* @verifies REQ-FWHUB-124#a */
static void test_a_protocol_whose_session_cannot_be_given_an_id_is_refused_at_load(void)
{
    fresh();
    blob_t b;
    blob_t1(&b, 1U, 60000U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK && g_draw_id_calls == 1U,
          "no id: a protocol that loads has its session's ID drawn once, at load");

    fresh();
    g_draw_id_rc = NP_HUB_ERR_NO_SESSION_ID;      /* the TRNG failed or gave a degenerate draw */
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_NO_SESSION_ID,
          "no id: a protocol whose session cannot be named is refused with NO_SESSION_ID (reason 53)");
    expect_nothing_left_behind("no id");

    fresh();
    g_layout_rc = NP_HUB_ERR_NO_LAYOUT;           /* refused by an earlier check */
    g_draw_id_rc = NP_HUB_ERR_NO_SESSION_ID;
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_NO_LAYOUT && g_draw_id_calls == 0U,
          "no id: the draw is the last check, so a protocol refused before it draws no ID");
}

/* @verifies REQ-FWHUB-124#c */
static void test_once_an_id_could_not_be_drawn_no_protocol_loads_until_a_restart(void)
{
    fresh();
    g_id_refused = true;
    blob_t b;
    blob_t1(&b, 1U, 60000U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_NO_SESSION_ID,
          "until restart: a good protocol is refused while the refusal holds");
    expect_nothing_left_behind("until restart");
    check(g_draw_id_calls == 0U && g_sock_resets == 0U && g_pst_resets == 0U,
          "until restart: refused first, before the lease is claimed, anything is reset or an ID is drawn");
    fresh();
    g_id_refused = true;
    check(np_lease_claim() == NP_HUB_OK, "until restart: setup, the lease is held");
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_NO_SESSION_ID,
          "until restart: the refusal comes before the lease check");
    fresh();
    g_id_refused = true;
    g_admits_sessions = false;
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_BOOT_REFUSED,
          "until restart: a boot that refused its records is still named first");
}

/* @verifies REQ-FWHUB-03 */
static void test_a_bad_signature_is_refused_and_releases_the_lease(void)
{
    fresh();
    g_verify_result = 1;                         /* the verifier rejects */
    blob_t b;
    blob_t1(&b, 1U, 60000U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_BAD_SIGNATURE, "sig: refused with BAD_SIGNATURE");
    expect_nothing_left_behind("sig");
    /* ... and the next, good, protocol loads: the refusal did not wedge the lease. */
    g_verify_result = 0;
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "sig: the next good load is not blocked by the refusal");
}

/* @verifies REQ-FWHUB-03 */
static void test_a_malformed_blob_is_refused_and_releases_the_lease(void)
{
    fresh();
    blob_t b;
    blob_t1(&b, 1U, 60000U);
    b.buf[0] ^= 0xFFU;                           /* the magic */
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_BAD_MAGIC, "bad blob: refused with BAD_MAGIC");
    expect_nothing_left_behind("bad magic");
    check(np_runner_load(b.buf, 10U, &g_taken) != NP_HUB_OK, "bad blob: a buffer shorter than a header is refused");
    expect_nothing_left_behind("short");
}

/* @verifies REQ-UPG-01#c,d */
static void test_a_t2_protocol_on_a_t1_unit_is_refused_f4_and_leaves_nothing(void)
{
    fresh();
    g_tier = NP_TIER_T1;
    blob_t b;
    blob_t2(&b, 1U, 60000U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_TIER_F4, "tier: a T2 protocol on a T1 unit is refused F4");
    expect_nothing_left_behind("tier F4");
    /* The descriptor was installed to be judged and then CLEARED: the snapshot must not show the T2 command. */
    check(held_duration_ms(NULL) == 0U, "tier F4: the refused descriptor is cleared, not left installed");
}

/* @verifies REQ-UPG-01#c,d */
static void test_a_t2_protocol_before_the_tier_is_known_is_unverified_not_f4(void)
{
    fresh();
    g_tier = NP_TIER_UNKNOWN;
    blob_t b;
    blob_t2(&b, 1U, 60000U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_TIER_UNVERIFIED, "tier: before the first report it is UNVERIFIED");
    expect_nothing_left_behind("tier unverified");
}

/* @verifies REQ-UPG-01#c,d */
static void test_a_t2_protocol_on_a_t2_unit_loads(void)
{
    fresh();
    g_tier = NP_TIER_T2;
    blob_t b;
    blob_t2(&b, 1U, 60000U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "tier: a T2 protocol on a T2 unit loads");
    check(np_lease_held(), "tier: and holds the lease");
}

/* @verifies REQ-UPG-01#b */
static void test_a_t1_protocol_loads_on_a_unit_whose_tier_is_not_yet_known(void)
{
    fresh();
    g_tier = NP_TIER_UNKNOWN;
    blob_t b;
    blob_t1(&b, 1U, 60000U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "tier: a T1 protocol needs no tier, so it loads while the tier is unknown");
}

/* @verifies REQ-FWHUB-62 SWR-HV-08 */
static void test_a_protocol_for_another_hardware_version_is_refused_and_leaves_nothing(void)
{
    fresh();
    g_hw_version = 1U;
    blob_t b;
    blob_t1(&b, 2U, 60000U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_HW_VERSION_MISMATCH, "hwver: a stamp of 2 on a helmet of 1 is refused");
    expect_nothing_left_behind("hwver mismatch");
    check(held_duration_ms(NULL) == 0U, "hwver mismatch: the refused descriptor is cleared, not left installed");
    /* Both ways: a stamp of 1 on a helmet of 2. */
    fresh();
    g_hw_version = 2U;
    blob_t1(&b, 1U, 60000U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_HW_VERSION_MISMATCH, "hwver: a stamp of 1 on a helmet of 2 is refused too");
    expect_nothing_left_behind("hwver mismatch, other way");
}

/* @verifies REQ-FWHUB-62 SWR-HV-08 */
static void test_a_matching_hardware_version_loads(void)
{
    /* Every version the hub carries a hardware profile for (np_hw_profiles.h): a stamp that matches the helmet loads. */
    unsigned tried = 0U;
    for (uint8_t v = 1U; v <= 15U; v++) {
        if (np_hw_profile_find(v) == NULL) {
            continue;
        }
        fresh();
        g_hw_version = v;
        blob_t b;
        blob_t1(&b, v, 60000U);
        check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "hwver: a stamp that matches the helmet loads");
        tried++;
    }
    check(tried >= 1U, "hwver: at least one version has a profile to load on");
}

/* REQ-FWHUB-104: a helmet whose version has a socket layout but no hardware profile loads nothing, with the no-layout
 * status, and leaves nothing behind: the hub cannot look up its fixed electrode areas. */
/* @verifies REQ-FWHUB-104 */
static void test_a_helmet_whose_version_has_no_hardware_profile_loads_nothing(void)
{
    uint8_t v = 0U;
    for (uint8_t c = 2U; c <= 15U && v == 0U; c++) {
        if (np_hw_profile_find(c) == NULL) {
            v = c;
        }
    }
    if (v == 0U) {
        check(1, "profile: every version has a profile, so none is refused for the lack of one");
        return;
    }
    fresh();
    g_hw_version = v;                               /* the layout double answers OK: only the profile is missing */
    blob_t b;
    blob_t1(&b, v, 60000U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_NO_LAYOUT,
          "profile: a matching protocol on a helmet whose version has no hardware profile is refused, no-layout status");
    expect_nothing_left_behind("profile refused");
    check(held_duration_ms(NULL) == 0U, "profile refused: the descriptor is cleared, not left installed");
}

/* @verifies REQ-FWHUB-62 SWR-HV-08 */
static void test_before_the_first_report_the_helmet_version_is_unverified_and_nothing_loads(void)
{
    fresh();
    g_report_received = false;
    blob_t b;
    blob_t1(&b, 1U, 60000U);        /* the stamp equals the SWR-HV-07 default the helmet reports before any record */
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_HW_VERSION_UNVERIFIED,
          "hwver: with no report from the safety MCU even a matching stamp is refused UNVERIFIED");
    expect_nothing_left_behind("hwver unverified");
    g_report_received = true;
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "hwver: once the report arrives the same blob loads (a second send can succeed)");
}

/* @verifies REQ-FWHUB-64#a */
static void test_a_helmet_whose_version_has_no_bound_layout_loads_nothing(void)
{
    fresh();
    g_hw_version = 1U;                              /* a version the hub carries a hardware profile for */
    g_layout_rc = NP_HUB_ERR_NO_LAYOUT;             /* but no layout is bound for it */
    blob_t b;
    blob_t1(&b, 1U, 60000U);                        /* the stamp matches the helmet: only the layout is missing */
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_NO_LAYOUT,
          "layout: a protocol that matches the helmet is refused, with the no-layout status, when none is bound for the helmet's version");
    check(NP_HUB_ERR_NO_LAYOUT != NP_HUB_ERR_HW_VERSION_MISMATCH && NP_HUB_ERR_NO_LAYOUT != NP_HUB_ERR_HW_VERSION_UNVERIFIED,
          "layout: the status is its own, neither a protocol mismatch nor a retry");
    check(g_layout_arg == g_hw_version, "layout: the admission asked about the version the safety MCU reports");
    expect_nothing_left_behind("layout refused");
    check(held_duration_ms(NULL) == 0U, "layout refused: the descriptor is cleared, not left installed");
    g_layout_rc = NP_HUB_OK;
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "layout: once a layout is bound the same blob loads");
}

/* @verifies REQ-FWHUB-64#a */
static void test_a_protocol_that_names_an_address_the_helmet_lacks_is_refused_whole(void)
{
    fresh();
    g_addr_rc = NP_HUB_ERR_BAD_ADDRESS;
    blob_t b;
    blob_t1(&b, 1U, 60000U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_BAD_ADDRESS,
          "address: a protocol naming an address the helmet does not have is refused with a status of its own");
    check(g_addr_calls == 1, "address: the check ran once");
    expect_nothing_left_behind("invalid address");
    check(held_duration_ms(NULL) == 0U, "invalid address: the descriptor is cleared, not left installed");
    g_addr_rc = NP_HUB_OK;
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "address: the same blob loads once its addresses are valid");
}

/* @verifies REQ-FWHUB-64#a */
static void test_the_layout_refusal_comes_before_the_address_check(void)
{
    fresh();
    g_layout_rc = NP_HUB_ERR_NO_LAYOUT;
    g_addr_rc = NP_HUB_ERR_INVALID_ARG;
    blob_t b;
    blob_t1(&b, 1U, 60000U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_NO_LAYOUT,
          "order: with no layout bound the refusal is the layout's, because validity has nothing to be checked against");
    check(g_addr_calls == 0, "order: and the address check did not run");
}

/* @verifies REQ-FWHUB-64#a */
static void test_the_unverified_version_refusal_comes_before_the_layout_one(void)
{
    fresh();
    g_report_received = false;
    g_layout_rc = NP_HUB_ERR_NO_LAYOUT;
    blob_t b;
    blob_t1(&b, 1U, 60000U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_HW_VERSION_UNVERIFIED,
          "order: with no report the refusal is UNVERIFIED (retry), not the layout's");
}

/* @verifies REQ-UPG-01#c,d */
static void test_the_tier_refusal_comes_before_the_hardware_version_one(void)
{
    fresh();
    g_tier = NP_TIER_T1;
    g_hw_version = 1U;
    blob_t b;
    blob_t2(&b, 2U, 60000U);        /* wrong for the tier AND for the hardware version */
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_TIER_F4,
          "order: a protocol wrong in both ways is refused for its tier first");
}

/* @verifies REQ-FWHUB-03 */
static void test_a_refusal_after_a_good_load_does_not_disturb_it(void)
{
    fresh();
    blob_t a, bad;
    blob_t1(&a, 1U, 60000U);
    blob_t1(&bad, 2U, 5000U);
    check(np_runner_load(a.buf, a.len, &g_taken) == NP_HUB_OK, "keep: the first loads");
    check(np_runner_load(bad.buf, bad.len, &g_taken) == NP_HUB_ERR_SESSION_ACTIVE,
          "keep: a protocol for another version is refused SESSION_ACTIVE while one is loaded");
    check(held_duration_ms(NULL) == 60000U && np_lease_held(), "keep: the loaded session is untouched");
}

/* The goggles' parameter block for a photic drive at `mode`, `freq_hz`. */
static void blob_visual_emdr(blob_t *b, uint8_t mode, uint8_t freq_hz, uint8_t cadence_dhz)
{
    np_mod_visual_params_t p;
    memset(&p, 0, sizeof p);
    p.mode = mode;
    p.freq_hz = freq_hz;
    p.duty_pct = 50U;
    p.emdr_cadence_dhz = cadence_dhz;
    blob_make(b, 1U, 60000U, NP_MOD_VISUAL, NP_HUB_SLOT_VISUAL, (const uint8_t *)&p, sizeof p);
}

static void blob_visual(blob_t *b, uint8_t hw_version, uint8_t mode, uint8_t freq_hz)
{
    np_mod_visual_params_t p;
    memset(&p, 0, sizeof p);
    p.mode = mode;
    p.freq_hz = freq_hz;
    p.duty_pct = 50U;
    blob_make(b, hw_version, 60000U, NP_MOD_VISUAL, NP_HUB_SLOT_VISUAL, (const uint8_t *)&p, sizeof p);
}

/* REQ-FWHUB-22 (b) (the user, 2026-12-04): a descriptor asking for IRLT (retinal PBM with the IRLT flag) is refused at
 * load while IRLT is compiled out, with a status of its own, and leaves nothing behind.  The shared core never signs one
 * (REQ-NPPS-35); this is the hub's own layer. */
/* @verifies REQ-FWHUB-22#b */
static void test_irlt_is_refused_at_upload_while_compiled_out_and_leaves_nothing(void)
{
    fresh();
    np_mod_visual_params_t p;
    memset(&p, 0, sizeof p);
    p.mode = NP_VISUAL_MODE_RETINAL_PBM;
    p.duty_pct = 50U;
    p.irlt_enable = 1U;
    blob_t b;
    blob_make(&b, 1U, 60000U, NP_MOD_VISUAL, NP_HUB_SLOT_VISUAL, (const uint8_t *)&p, sizeof p);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_IRLT_NOT_CLEARED,
          "irlt: retinal PBM with the IRLT flag is refused at load, with a status of its own");
    expect_nothing_left_behind("irlt");
    fresh();
    p.irlt_enable = 0U;
    blob_make(&b, 1U, 60000U, NP_MOD_VISUAL, NP_HUB_SLOT_VISUAL, (const uint8_t *)&p, sizeof p);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "irlt: the same retinal PBM command without the flag loads");
}

/* @verifies REQ-FWHUB-66 */
static void test_photic_driving_in_the_risk_zone_is_refused_at_upload_and_leaves_nothing(void)
{
    fresh();
    blob_t b;
    blob_visual(&b, 1U, 0U, 20U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_PHOTIC_ZONE,
          "photic: a goggles command at 20 Hz is refused at load, with a status of its own");
    expect_nothing_left_behind("photic");
    blob_visual(&b, 1U, 3U, 1U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_PHOTIC_ZONE, "photic: the combined mode at the lower bound, 1 Hz, is refused (OI-FWHUB-38)");
    expect_nothing_left_behind("photic combined");
    blob_visual(&b, 1U, 0U, 40U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_PHOTIC_ZONE, "photic: 40 Hz, the gamma protocols' frequency, is refused (OI-FWHUB-37)");
    expect_nothing_left_behind("photic gamma");
    blob_visual(&b, 1U, 0U, 61U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_PHOTIC_ZONE, "photic: 61 Hz, above the old 60 Hz edge, is refused (OI-FWHUB-40)");
    expect_nothing_left_behind("photic 61");
    blob_visual(&b, 1U, 0U, 65U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_PHOTIC_ZONE, "photic: the upper bound, 65 Hz, is refused");
    expect_nothing_left_behind("photic upper");
    blob_visual(&b, 1U, 0U, 66U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "photic: 66 Hz loads");
    fresh();
    blob_visual(&b, 1U, 0U, 0U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "photic: 0 Hz is continuous light, below the zone, and loads");
    fresh();
    blob_visual(&b, 1U, 1U, 20U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "photic: EMDR with no alternation does not drive at freq_hz, so it loads");
}

/* @verifies REQ-FWHUB-66 */
static void test_emdr_alternation_in_the_risk_zone_is_refused_at_upload_and_leaves_nothing(void)
{
    /* The descriptor 10-ptsd-emdr-support compiles to: EMDR, 1 Hz written as freq 1 (unused by EMDR), cadence byte 10. */
    fresh();
    blob_t b;
    blob_visual_emdr(&b, 1U, 1U, 10U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_PHOTIC_ZONE,
          "emdr: the shipped PTSD protocol's 1 Hz alternation, two flashes a second across the field, is refused at load");
    expect_nothing_left_behind("emdr 1 Hz");
    blob_visual_emdr(&b, 1U, 0U, 5U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_PHOTIC_ZONE, "emdr: 0.5 Hz, one flash a second across the field, is refused");
    expect_nothing_left_behind("emdr 0.5 Hz");
    blob_visual_emdr(&b, 1U, 0U, 255U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_PHOTIC_ZONE, "emdr: the byte's largest cadence, 25.5 Hz, is refused");
    expect_nothing_left_behind("emdr 25.5 Hz");
    blob_visual_emdr(&b, 3U, 70U, 10U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_PHOTIC_ZONE,
          "emdr: the combined mode is refused for its alternation even when its photic rate is outside the zone");
    expect_nothing_left_behind("emdr combined");
    blob_visual_emdr(&b, 1U, 0U, 4U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "emdr: 0.4 Hz, 0.8 flashes a second across the field, loads");
}

static void blob_tdcs_area(blob_t *b, uint16_t current_ua, uint16_t ramp_s, uint16_t area_mcm2);

/* @verifies REQ-FWHUB-66 */
static void test_every_refusal_np_runner_load_can_give_has_a_reason_the_apps_name(void)
{
    /* The reasons the apps group into a cause of their own (common/npps-core/src/library.rs, helmet_cause).  A status that
     * np_runner_load() can return and that is not here would reach a person as "some other reason". */
    static const int NAMED_REASONS[] = { 2, 4, 5, 6, 7, 8, 9, 13, 19, 20, 25, 27, 28, 29, 30, 31, 45, 51 };
    fresh();
    blob_t b;
    int seen[8]; unsigned n = 0U;
    np_upload_challenge_t none = { false, { 0 } };   /* REQ-FWHUB-97: no challenge outstanding at the take */
    blob_t1(&b, 1U, 60000U);
    seen[n++] = -(int)np_runner_load(b.buf, b.len, &none);
    fresh();
    blob_visual(&b, 1U, 0U, 20U);
    seen[n++] = -(int)np_runner_load(b.buf, b.len, &g_taken);
    fresh(); g_addr_rc = NP_HUB_ERR_BAD_ADDRESS; blob_t1(&b, 1U, 60000U);
    seen[n++] = -(int)np_runner_load(b.buf, b.len, &g_taken);
    fresh(); g_admits_sessions = false; blob_t1(&b, 1U, 60000U);
    seen[n++] = -(int)np_runner_load(b.buf, b.len, &g_taken);
    fresh(); blob_t2(&b, 1U, 60000U);
    seen[n++] = -(int)np_runner_load(b.buf, b.len, &g_taken);
    fresh(); blob_tdcs_area(&b, 2000U, 30U, (uint16_t)(np_hw_profile_find(1U)->tes_pad_area_mcm2 + 1U));
    seen[n++] = -(int)np_runner_load(b.buf, b.len, &g_taken);
    bool all_named = true;
    for (unsigned i = 0U; i < n; i++) {
        bool found = false;
        for (unsigned k = 0U; k < sizeof NAMED_REASONS / sizeof NAMED_REASONS[0]; k++) { if (NAMED_REASONS[k] == seen[i]) { found = true; } }
        if (!found) { all_named = false; }
    }
    check(all_named, "reasons: the refusals np_runner_load gives here are all ones the apps name");
}

/* ── REQ-FWHUB-97 (d): a load without the challenge taken with the blob is refused and leaves nothing ───────────── */

/* @verifies REQ-FWHUB-97#d */
static void test_a_load_without_the_challenge_is_refused_and_leaves_nothing(void)
{
    blob_t b;
    np_upload_challenge_t none = { false, { 0 } };
    fresh(); blob_t1(&b, 1U, 60000U);
    check(np_runner_load(b.buf, b.len, &none) == NP_HUB_ERR_CHALLENGE, "challenge: with none taken, the load is refused with CHALLENGE");
    expect_nothing_left_behind("challenge none");
    fresh(); blob_t1(&b, 1U, 60000U);
    check(np_runner_load(b.buf, b.len, NULL) == NP_HUB_ERR_CHALLENGE, "challenge: a load given no challenge is refused");
    expect_nothing_left_behind("challenge NULL");
    fresh(); blob_t1(&b, 1U, 60000U);
    b.buf[107U + 15U] ^= 0x80U;   /* the last byte of the header's challenge */
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_CHALLENGE, "challenge: a header challenge that is not the one taken is refused");
    expect_nothing_left_behind("challenge stale");
    fresh(); blob_t1(&b, 1U, 60000U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "challenge: the same blob with the challenge taken with it loads");
}

/* ── REQ-FWHUB-78 (g): a value outside a limit a hub driver holds refuses the protocol at load ─────────────────── */

static void blob_bes(blob_t *b, uint16_t amplitude_ua)
{
    np_mod_bes_tacs_params_t p;
    memset(&p, 0, sizeof p);
    p.site_a = NP_HW_V1_TES_SITE_F3; p.site_b = NP_HW_V1_TES_SITE_F4;   /* the montage the core writes for BES (REQ-NPPS-69) */
    p.freq_mhz = 10000U; p.amplitude_ua = amplitude_ua;
    blob_make(b, 1U, 60000U, NP_MOD_BES_TACS, NP_HUB_SLOT_BES_TACS, (const uint8_t *)&p, sizeof p);
}

static void blob_tdcs_sites(blob_t *b, uint8_t anode_site, uint8_t cathode_site, uint16_t current_ua, uint16_t ramp_s,
                            uint16_t area_mcm2)
{
    np_mod_tdcs_params_t p;
    memset(&p, 0, sizeof p);
    p.anode_site = anode_site; p.cathode_site = cathode_site;
    p.current_ua = current_ua; p.ramp_s = ramp_s; p.electrode_area_mcm2 = area_mcm2;
    blob_make(b, 1U, 60000U, NP_MOD_TDCS, NP_HUB_SLOT_TDCS, (const uint8_t *)&p, sizeof p);
}

/* Anode F3, cathode Fp2: the montage of 08-adhd-focus and clinical-29. */
static void blob_tdcs_area(blob_t *b, uint16_t current_ua, uint16_t ramp_s, uint16_t area_mcm2)
{
    blob_tdcs_sites(b, NP_HW_V1_TES_SITE_F3, NP_HW_V1_TES_SITE_FP2, current_ua, ramp_s, area_mcm2);
}

/* A tDCS command as the shared core compiles it for version 1: the profile's pad area (REQ-NPPS-05, REQ-FWHUB-106). */
static void blob_tdcs(blob_t *b, uint16_t current_ua, uint16_t ramp_s)
{
    blob_tdcs_area(b, current_ua, ramp_s, np_hw_profile_find(1U)->tes_pad_area_mcm2);
}

/* @verifies REQ-FWHUB-106 */
static void test_a_tdcs_area_other_than_the_profiles_is_refused_at_upload_and_leaves_nothing(void)
{
    const uint16_t pad = np_hw_profile_find(1U)->tes_pad_area_mcm2;
    blob_t b;
    fresh(); blob_tdcs_area(&b, 2000U, 30U, (uint16_t)(pad + 1U));
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_HW_PROFILE_MISMATCH,
          "tdcs area: a signed tDCS command with an area other than the profile's is refused at load, with a status of its own");
    expect_nothing_left_behind("tdcs area");
    check(held_duration_ms(NULL) == 0U, "tdcs area: the descriptor is cleared, not left installed");
    fresh(); blob_tdcs_area(&b, 2000U, 30U, 35000U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_HW_PROFILE_MISMATCH,
          "tdcs area: a descriptor carrying the 35 cm² every protocol declared before the profile is refused");
    expect_nothing_left_behind("tdcs 35");
    fresh(); blob_tdcs_area(&b, 2000U, 30U, pad);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "tdcs area: the same command with the profile's area loads");
}

static void blob_bes_sites(blob_t *b, uint8_t site_a, uint8_t site_b)
{
    np_mod_bes_tacs_params_t p;
    memset(&p, 0, sizeof p);
    p.site_a = site_a; p.site_b = site_b;
    p.freq_mhz = 10000U; p.amplitude_ua = 500U;
    blob_make(b, 1U, 60000U, NP_MOD_BES_TACS, NP_HUB_SLOT_BES_TACS, (const uint8_t *)&p, sizeof p);
}

/* A site code past the end of the version's TES_SITES was compiled against another site list. */
/* @verifies REQ-FWHUB-135 */
static void test_a_site_the_profile_does_not_have_is_refused_at_upload_and_leaves_nothing(void)
{
    const uint16_t pad = np_hw_profile_find(1U)->tes_pad_area_mcm2;
    const uint8_t n = np_hw_profile_find(1U)->tes_site_count;
    blob_t b;
    fresh(); blob_tdcs_sites(&b, n, NP_HW_V1_TES_SITE_FP2, 2000U, 30U, pad);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_HW_PROFILE_MISMATCH,
          "tes sites: a tDCS anode past the profile's last site is refused at load, as a profile mismatch");
    expect_nothing_left_behind("tdcs site");
    check(held_duration_ms(NULL) == 0U, "tes sites: the descriptor is cleared, not left installed");
    fresh(); blob_bes_sites(&b, NP_HW_V1_TES_SITE_F3, 0xFFU);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_HW_PROFILE_MISMATCH,
          "tes sites: a BES pad at a code the profile does not have is refused at load");
    expect_nothing_left_behind("bes site");
    fresh(); blob_tdcs_sites(&b, (uint8_t)(n - 1U), NP_HW_V1_TES_SITE_FP1, 2000U, 30U, pad);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "tes sites: the profile's first and last sites load");
}

/* Two pads at one site are no pair; an anode and a cathode at one site are no current path.  Load refuses either as a
 * value outside a limit (the drivers' own predicate, which refuses it again at dispatch). */
/* @verifies REQ-FWHUB-136 */
static void test_one_site_twice_is_refused_at_upload_and_leaves_nothing(void)
{
    const uint16_t pad = np_hw_profile_find(1U)->tes_pad_area_mcm2;
    blob_t b;
    fresh(); blob_tdcs_sites(&b, NP_HW_V1_TES_SITE_C3, NP_HW_V1_TES_SITE_C3, 2000U, 30U, pad);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_OUTSIDE_LIMIT,
          "one site: a tDCS command with its anode and its cathode both at C3 is refused at load");
    expect_nothing_left_behind("tdcs one site");
    fresh(); blob_bes_sites(&b, NP_HW_V1_TES_SITE_F4, NP_HW_V1_TES_SITE_F4);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_OUTSIDE_LIMIT,
          "one site: a BES command with both pads at F4 is refused at load");
    expect_nothing_left_behind("bes one site");
    fresh(); blob_tdcs_sites(&b, NP_HW_V1_TES_SITE_FP2, NP_HW_V1_TES_SITE_C3, 2000U, 30U, pad);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "one site: two different sites load");
}

static void blob_vns(blob_t *b, uint16_t amplitude_ua)
{
    np_mod_vns_hrv_params_t p;
    memset(&p, 0, sizeof p);
    p.freq_mhz = 25000U; p.amplitude_ua = amplitude_ua; p.pulse_width_us = 250U;
    blob_make(b, 1U, 60000U, NP_MOD_VNS_HRV, NP_HUB_SLOT_VNS_HRV, (const uint8_t *)&p, sizeof p);
}

static void blob_ins(blob_t *b, uint8_t duty)
{
    np_mod_intranasal_params_t p;
    memset(&p, 0, sizeof p);
    p.freq_code = 40U; p.duty = duty; p.cur_660 = 60U; p.cur_808 = 70U;
    blob_make(b, 1U, 60000U, NP_MOD_INTRANASAL, NP_HUB_SLOT_INTRANASAL, (const uint8_t *)&p, sizeof p);
}

/* @verifies REQ-FWHUB-78#g */
static void test_a_command_outside_a_driver_limit_is_refused_at_upload_and_leaves_nothing(void)
{
    blob_t b;
    fresh(); blob_bes(&b, 1001U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_OUTSIDE_LIMIT, "limits: BES at 1001 uA is refused at load");
    expect_nothing_left_behind("limits BES");
    fresh(); blob_tdcs(&b, 2001U, 30U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_OUTSIDE_LIMIT, "limits: tDCS at 2001 uA is refused at load");
    expect_nothing_left_behind("limits tDCS current");
    fresh(); blob_tdcs(&b, 1000U, 29U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_OUTSIDE_LIMIT, "limits: a tDCS ramp of 29 s is refused at load");
    expect_nothing_left_behind("limits tDCS ramp");
    fresh(); blob_vns(&b, (uint16_t)(NP_VNS_MAX_CURRENT_UA + 1U));
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_OUTSIDE_LIMIT, "limits: auricular VNS at 40001 uA is refused at load");
    expect_nothing_left_behind("limits VNS");
    fresh(); blob_ins(&b, (uint8_t)(INS_DUTY_MAX + 1U));
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_OUTSIDE_LIMIT, "limits: intranasal duty 0x33 is refused at load");
    expect_nothing_left_behind("limits intranasal");
}

/* @verifies REQ-FWHUB-78#g */
static void test_a_command_exactly_at_each_driver_limit_loads(void)
{
    blob_t b;
    fresh(); blob_bes(&b, 1000U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "limits: BES at exactly 1 mA loads");
    fresh(); blob_tdcs(&b, 2000U, 30U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "limits: tDCS at exactly 2 mA with a 30 s ramp loads");
    fresh(); blob_vns(&b, (uint16_t)NP_VNS_MAX_CURRENT_UA);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "limits: auricular VNS at exactly 40 mA loads");
    fresh(); blob_ins(&b, (uint8_t)INS_DUTY_MAX);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "limits: intranasal duty at exactly 0x32 loads");
    /* A stop (an empty parameter block) names no value and is not a refusal. */
    fresh(); blob_make(&b, 1U, 60000U, NP_MOD_BES_TACS, NP_HUB_SLOT_BES_TACS, EEG_PARAMS, 0U);
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "limits: a stop command loads");
}

/* Audio and cervical VNS already refused at dispatch (REQ-AUDIO-19; REQ-NPPS-23 (c)); EEG gain, the BES frequency
 * range and the clinical tACS floor are new.  All are now refused when the protocol is sent. */
static void blob_audio(blob_t *b, uint8_t level_half_db)
{
    np_mod_audio_params_t p;
    memset(&p, 0, sizeof p);
    p.mode = NP_AUDIO_MODE_PINK_NOISE; p.level_half_db = level_half_db;
    blob_make(b, 1U, 60000U, NP_MOD_AUDIO, NP_HUB_SLOT_AUDIO, (const uint8_t *)&p, sizeof p);
}

static void blob_audio_tone(blob_t *b, uint8_t mode, uint16_t carrier_hz, uint16_t beat_mhz)
{
    np_mod_audio_params_t p;
    memset(&p, 0, sizeof p);
    p.mode = mode; p.carrier_hz = carrier_hz; p.beat_mhz = beat_mhz; p.level_half_db = 120U;
    if (mode == NP_AUDIO_MODE_ISOCHRONIC) {   /* a valid pulse shape, so what the test refuses is the tone and nothing else (test inputs, OI-AUDIOHW-18) */
        p.shape_duty_ppm = 500000U; p.shape_curve = NP_AUDIO_SHAPE_CURVE_RAISED_COSINE; p.shape_ramp_unit = NP_AUDIO_SHAPE_RAMP_US;
    }
    blob_make(b, 1U, 60000U, NP_MOD_AUDIO, NP_HUB_SLOT_AUDIO, (const uint8_t *)&p, sizeof p);
}

static void blob_cvns(blob_t *b, uint16_t freq_mhz, uint16_t amplitude_ua, uint16_t pulse_width_us, uint8_t side)
{
    np_mod_cvns_params_t p;
    memset(&p, 0, sizeof p);
    p.side = side; p.freq_mhz = freq_mhz; p.amplitude_ua = amplitude_ua; p.pulse_width_us = pulse_width_us;
    p.ramp_s = 10U; p.baseline_req = 1U;
    blob_make(b, 1U, 60000U, NP_MOD_CVNS, NP_HUB_SLOT_CVNS, (const uint8_t *)&p, sizeof p);
}

static void blob_bes_at(blob_t *b, uint16_t freq_mhz)
{
    np_mod_bes_tacs_params_t p;
    memset(&p, 0, sizeof p);
    p.site_a = NP_HW_V1_TES_SITE_F3; p.site_b = NP_HW_V1_TES_SITE_F4;
    p.freq_mhz = freq_mhz; p.amplitude_ua = 500U;
    blob_make(b, 1U, 60000U, NP_MOD_BES_TACS, NP_HUB_SLOT_BES_TACS, (const uint8_t *)&p, sizeof p);
}

static void blob_eeg_gain(blob_t *b, uint8_t gain)
{
    uint8_t p[sizeof EEG_PARAMS];
    memcpy(p, EEG_PARAMS, sizeof p);
    p[1] = gain;
    blob_make(b, 1U, 60000U, NP_MOD_EEG, NP_HUB_SLOT_EEG, p, sizeof p);
}

static void blob_clin_tacs(blob_t *b, uint32_t freq_mhz)
{
    np_mod_clin_tacs_params_t p;
    memset(&p, 0, sizeof p);
    p.freq_mhz = freq_mhz; p.amplitude_ua = 1000U; p.channel_mask_lo = 1U;
    blob_make(b, 1U, 60000U, NP_MOD_CLIN_TACS, NP_HUB_SLOT_CLIN_TACS, (const uint8_t *)&p, sizeof p);
}

static void expect_refused_at_load(blob_t *b, bool t2, const char *name)
{
    char msg[160];
    fresh();
    if (t2) { g_tier = NP_TIER_T2; }
    snprintf(msg, sizeof msg, "%s is refused at load", name);
    check(np_runner_load(b->buf, b->len, &g_taken) == NP_HUB_ERR_OUTSIDE_LIMIT, msg);
    expect_nothing_left_behind(name);
}

static void expect_loads(blob_t *b, bool t2, const char *name)
{
    char msg[160];
    fresh();
    if (t2) { g_tier = NP_TIER_T2; }
    snprintf(msg, sizeof msg, "%s loads", name);
    check(np_runner_load(b->buf, b->len, &g_taken) == NP_HUB_OK, msg);
}

/* @verifies REQ-FWHUB-78#g REQ-AUDIO-25 */
static void test_audio_and_cervical_vns_outside_their_ranges_are_refused_at_upload(void)
{
    blob_t b;
    blob_audio(&b, (uint8_t)(NP_AUDIO_MAX_LEVEL_HALF_DB + 1U));
    expect_refused_at_load(&b, false, "audio: 85.5 dB SPL");
    blob_audio(&b, (uint8_t)NP_AUDIO_MAX_LEVEL_HALF_DB);
    expect_loads(&b, false, "audio: exactly 85 dB SPL");

    /* REQ-AUDIO-25: a planar tone above 1,000 Hz, the carrier or the carrier plus the beat, is refused; at it, allowed. */
    blob_audio_tone(&b, NP_AUDIO_MODE_ISOCHRONIC, 10000U, 40000U); expect_refused_at_load(&b, false, "audio: a 10 kHz isochronic carrier");
    blob_audio_tone(&b, NP_AUDIO_MODE_BINAURAL, 1001U, 0U);      expect_refused_at_load(&b, false, "audio: a 1001 Hz binaural carrier");
    blob_audio_tone(&b, NP_AUDIO_MODE_BINAURAL, 990U, 10001U);   expect_refused_at_load(&b, false, "audio: 990 Hz plus a 10.001 Hz beat");
    blob_audio_tone(&b, NP_AUDIO_MODE_ISOCHRONIC, 990U, 10001U);   expect_refused_at_load(&b, false, "audio: 990 Hz plus a 10.001 Hz pulse rate");
    blob_audio_tone(&b, NP_AUDIO_MODE_BINAURAL, 990U, 10000U);   expect_loads(&b, false, "audio: exactly 1000 Hz");
    blob_audio_tone(&b, NP_AUDIO_MODE_PINK_NOISE, 5000U, 0U);      expect_loads(&b, false, "audio: noise has no tone frequency");

    blob_cvns(&b, 25001U, 2000U, 250U, 0U);  expect_refused_at_load(&b, true, "cVNS: 25.001 Hz");
    blob_cvns(&b, 999U, 2000U, 250U, 0U);    expect_refused_at_load(&b, true, "cVNS: 0.999 Hz");
    blob_cvns(&b, 25000U, 2001U, 250U, 0U);  expect_refused_at_load(&b, true, "cVNS: 2001 uA");
    blob_cvns(&b, 25000U, 2000U, 199U, 0U);  expect_refused_at_load(&b, true, "cVNS: a 199 us pulse");
    blob_cvns(&b, 25000U, 2000U, 1001U, 0U); expect_refused_at_load(&b, true, "cVNS: a 1001 us pulse");
    blob_cvns(&b, 25000U, 2000U, 250U, 3U);  expect_refused_at_load(&b, true, "cVNS: a side that is not right, left or bilateral");

    blob_cvns(&b, 25000U, 2000U, 1000U, 2U); expect_loads(&b, true, "cVNS: 25 Hz, 2 mA, 1000 us, bilateral (every limit at once)");
    blob_cvns(&b, 1000U, 2000U, 200U, 0U);   expect_loads(&b, true, "cVNS: 1 Hz and a 200 us pulse (the lower edges)");
    blob_cvns(&b, 25000U, 1000U, 0U, 1U);    expect_loads(&b, true, "cVNS: pulse width 0, the 250 us default");
}

/* @verifies REQ-FWHUB-78#g,h,j */
static void test_bes_frequency_eeg_gain_and_the_clinical_tacs_floor_are_refused_at_upload(void)
{
    blob_t b;
    blob_bes_at(&b, 499U);    expect_refused_at_load(&b, false, "BES: 0.499 Hz");
    blob_bes_at(&b, 40001U);  expect_refused_at_load(&b, false, "BES: 40.001 Hz");
    blob_bes_at(&b, 500U);    expect_loads(&b, false, "BES: exactly 0.5 Hz");
    blob_bes_at(&b, 40000U);  expect_loads(&b, false, "BES: exactly 40 Hz");

    blob_eeg_gain(&b, 7U);    expect_refused_at_load(&b, false, "EEG: gain code 7");
    blob_eeg_gain(&b, 6U);    expect_loads(&b, false, "EEG: gain code 6");

    /* The 0.5 Hz floor was an unsourced default (UC-082, 2026-11-20): only 0 Hz, a division by zero, is refused. */
    blob_clin_tacs(&b, 0U);   expect_refused_at_load(&b, true, "clinical tACS: 0 Hz");
    blob_clin_tacs(&b, 499U); expect_loads(&b, true, "clinical tACS: 0.499 Hz");
    blob_clin_tacs(&b, 500U); expect_loads(&b, true, "clinical tACS: exactly 0.5 Hz");
    blob_clin_tacs(&b, 70000U); expect_loads(&b, true, "clinical tACS: 70 Hz, above what 16 bits of mHz could carry");
}

/* REQ-FWHUB-120 (OI-FWHUB-52 (3)): the notch byte of either EEG block must be one of the four values the wire names. */
static void blob_eeg_notch(blob_t *b, uint8_t notch)
{
    uint8_t p[sizeof EEG_PARAMS];
    memcpy(p, EEG_PARAMS, sizeof p);
    p[2] = notch;
    blob_make(b, 1U, 60000U, NP_MOD_EEG, NP_HUB_SLOT_EEG, p, sizeof p);
}

static void blob_qeeg_notch(blob_t *b, uint8_t notch)
{
    np_mod_qeeg_21ch_params_t p;
    memset(&p, 0, sizeof p);
    p.channel_mask = 0x1FFFFFU; p.gain = 6U; p.notch = notch; p.ref_mode = NP_QEEG_REF_LINKED_EAR;
    blob_make(b, 1U, 60000U, NP_MOD_QEEG_21CH, NP_HUB_SLOT_QEEG, (const uint8_t *)&p, sizeof p);
}

/* @verifies REQ-FWHUB-120#b,c,d */
static void test_a_notch_the_wire_does_not_name_is_refused_at_upload_on_both_eeg_blocks(void)
{
    blob_t b;
    blob_eeg_notch(&b, (uint8_t)(NP_EEG_NOTCH_MAINS + 1U));  expect_refused_at_load(&b, false, "EEG: notch 4");
    blob_eeg_notch(&b, 0xFFU);                                expect_refused_at_load(&b, false, "EEG: notch 0xFF");
    blob_qeeg_notch(&b, (uint8_t)(NP_EEG_NOTCH_MAINS + 1U)); expect_refused_at_load(&b, true, "qEEG: notch 4");
    blob_qeeg_notch(&b, 0xFFU);                               expect_refused_at_load(&b, true, "qEEG: notch 0xFF");

    static const uint8_t NAMED[] = { NP_EEG_NOTCH_NONE, NP_EEG_NOTCH_50HZ, NP_EEG_NOTCH_60HZ, NP_EEG_NOTCH_MAINS };
    static const char *const NAME[] = { "none", "50 Hz", "60 Hz", "the measured mains" };
    char msg[96];
    for (unsigned i = 0U; i < (unsigned)sizeof NAMED; i++) {
        snprintf(msg, sizeof msg, "EEG: notch %s", NAME[i]);
        blob_eeg_notch(&b, NAMED[i]);  expect_loads(&b, false, msg);
        snprintf(msg, sizeof msg, "qEEG: notch %s", NAME[i]);
        blob_qeeg_notch(&b, NAMED[i]); expect_loads(&b, true, msg);
    }
}

/* The predicate itself, for the commands a slot-target blob cannot carry (socket-addressed PBM) and for one bad
 * command among good ones.  The drivers call the same function at dispatch. */
/* @verifies REQ-FWHUB-78#e,g */
static void test_the_limit_predicate_refuses_pbm_duty_and_any_one_bad_command(void)
{
    np_mod_pbm_base_params_t base = { .freq_mhz = 40000U, .duty = NP_PBM_DUTY_MAX_REG, .cur_a = 1U, .cur_b = 1U };
    np_mod_pbm_smart_params_t smart = { .freq_mhz = 40000U, .duty = NP_PBM_DUTY_MAX_REG, .cur_a = 1U, .cur_b = 1U,
                                        .cur_c = 1U, .ch_mask = NP_PBM_CH_ALL };
    check(np_cmd_limits_check(NP_MOD_PBM_BASE, &base, sizeof base) == NP_HUB_OK &&
          np_cmd_limits_check(NP_MOD_PBM_SMART, &smart, sizeof smart) == NP_HUB_OK,
          "predicate: PBM duty at exactly 0x32 is inside the limit");
    base.duty = (uint8_t)(NP_PBM_DUTY_MAX_REG + 1U); smart.duty = 0xC8U;
    check(np_cmd_limits_check(NP_MOD_PBM_BASE, &base, sizeof base) == NP_HUB_ERR_INVALID_ARG &&
          np_cmd_limits_check(NP_MOD_PBM_SMART, &smart, sizeof smart) == NP_HUB_ERR_INVALID_ARG,
          "predicate: PBM duty above 0x32 is refused, base and smart");
    check(np_cmd_limits_check(NP_MOD_PBM_BASE, NULL, 0U) == NP_HUB_OK &&
          np_cmd_limits_check(NP_MOD_EEG, EEG_PARAMS, sizeof EEG_PARAMS) == NP_HUB_OK,
          "predicate: a stop, and a modality with no limit here, pass");

    static np_session_desc_t d;                   /* static: the descriptor is large */
    memset(&d, 0, sizeof d);
    d.cmd_count = 3U;
    d.cmds[0].mod_type = NP_MOD_EEG;      d.cmds[0].params_len = sizeof EEG_PARAMS;
    memcpy(d.cmds[0].params, EEG_PARAMS, sizeof EEG_PARAMS);
    base.duty = 0x20U;
    d.cmds[1].mod_type = NP_MOD_PBM_BASE; d.cmds[1].params_len = sizeof base;
    memcpy(d.cmds[1].params, &base, sizeof base);
    d.cmds[2].mod_type = NP_MOD_PBM_SMART; d.cmds[2].params_len = sizeof smart;
    memcpy(d.cmds[2].params, &smart, sizeof smart);            /* duty 0xC8 */
    check(np_cmd_limits_admit(&d) == NP_HUB_ERR_OUTSIDE_LIMIT, "admit: one command above a limit refuses the whole descriptor, with the status of its own");
    smart.duty = NP_PBM_DUTY_MAX_REG;
    memcpy(d.cmds[2].params, &smart, sizeof smart);
    check(np_cmd_limits_admit(&d) == NP_HUB_OK, "admit: with every command inside its limit the descriptor is admitted");
    check(np_cmd_limits_admit(NULL) == NP_HUB_ERR_INVALID_ARG, "admit: no descriptor is refused");
}

/* The length of a cervical block is the protocol's (the 60..120 s firmware bounds are retired: the principal, 2026-11-11).
 * A block that cannot be run as authored is refused when the protocol is sent; nothing is shortened or defaulted. */
static void set_cmd_and_session_ms(blob_t *b, uint32_t cmd_ms, uint32_t session_ms)
{
    memcpy(b->buf + 60, &session_ms, 4);        /* header: session_duration_ms */
    memcpy(b->buf + 123 + 6, &cmd_ms, 4);        /* first command header: duration_ms */
}

/* @verifies REQ-FWHUB-78#k */
static void test_a_cervical_block_of_any_authored_length_loads_and_one_that_cannot_run_is_refused(void)
{
    blob_t b;
    blob_cvns(&b, 25000U, 1500U, 250U, 0U); set_cmd_and_session_ms(&b, 300000U, 400000U);
    expect_loads(&b, true, "cVNS length: a 5 minute block (above the retired 120 s)");
    blob_cvns(&b, 25000U, 1500U, 250U, 0U); set_cmd_and_session_ms(&b, 30000U, 400000U);
    expect_loads(&b, true, "cVNS length: a 30 s block (below the retired 60 s)");
    blob_cvns(&b, 25000U, 1500U, 250U, 0U); set_cmd_and_session_ms(&b, 0U, 600000U);
    expect_loads(&b, true, "cVNS length: a block with no duration of its own, which runs to the end of a 10 minute session");

    /* The two structural checks, each with a status of its own (reasons 41 and 42), not the limit status. */
    blob_cvns(&b, 25000U, 1500U, 250U, 0U);
    set_cmd_and_session_ms(&b, (uint32_t)(NP_CVNS_RAMP_UP_S + NP_CVNS_RAMP_DOWN_S) * 1000U, 400000U);
    fresh(); g_tier = NP_TIER_T2;
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_CVNS_BLOCK_TOO_SHORT && -(int)NP_HUB_ERR_CVNS_BLOCK_TOO_SHORT == 41,
          "cVNS length: a block no longer than its two ramps is refused as TOO_SHORT (reason 41)");
    expect_nothing_left_behind("cVNS too short");

    blob_cvns(&b, 25000U, 1500U, 250U, 0U);
    set_cmd_and_session_ms(&b, 65536000U, 70000000U);          /* 65,536 s: one more than the seconds field carries */
    fresh(); g_tier = NP_TIER_T2;
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_CVNS_BLOCK_TOO_LONG && -(int)NP_HUB_ERR_CVNS_BLOCK_TOO_LONG == 42,
          "cVNS length: a block of 65,536 s is refused as TOO_LONG (reason 42)");
    expect_nothing_left_behind("cVNS too long");
    blob_cvns(&b, 25000U, 1500U, 250U, 0U);
    set_cmd_and_session_ms(&b, 65535000U, 70000000U);
    expect_loads(&b, true, "cVNS length: a block of exactly 65,535 s");
    blob_cvns(&b, 25000U, 1500U, 250U, 0U);
    set_cmd_and_session_ms(&b, (uint32_t)(NP_CVNS_RAMP_UP_S + NP_CVNS_RAMP_DOWN_S + 1U) * 1000U, 400000U);
    expect_loads(&b, true, "cVNS length: one second longer than the two ramps");
}

/* The goggles' zone mask is 12 bits; the upper four bits of zone_mask_hi are reserved and must be zero. */
static void blob_visual_mask(blob_t *b, uint8_t lo, uint8_t hi)
{
    np_mod_visual_params_t p;
    memset(&p, 0, sizeof p);
    p.mode = NP_VISUAL_MODE_PHOTIC; p.freq_hz = 70U; p.duty_pct = 50U; p.zone_mask_lo = lo; p.zone_mask_hi = hi;
    blob_make(b, 1U, 60000U, NP_MOD_VISUAL, NP_HUB_SLOT_VISUAL, (const uint8_t *)&p, sizeof p);
}

/* @verifies REQ-FWHUB-78#l */
static void test_a_reserved_zone_mask_bit_is_refused_at_upload(void)
{
    blob_t b;
    blob_visual_mask(&b, 0xFFU, 0x1FU); expect_refused_at_load(&b, false, "zone mask: bit 4 of zone_mask_hi");
    blob_visual_mask(&b, 0x00U, 0x80U); expect_refused_at_load(&b, false, "zone mask: bit 7 of zone_mask_hi");
    blob_visual_mask(&b, 0xFFU, 0x0FU); expect_loads(&b, false, "zone mask: 0xFF 0x0F, what the shared core writes");
    blob_visual_mask(&b, 0x01U, 0x00U); expect_loads(&b, false, "zone mask: 0x00 in the hi byte");
}

/* The goggles accept photic driving, EMDR and retinal PBM; the combined photic and EMDR mode (no defined light) and every
 * value the wire does not name are
 * refused at upload (the principal, 2026-12-08, OI-FWHUB-46).  Each command is outside the photic zone, so only the
 * mode can refuse it. */
static void blob_visual_mode(blob_t *b, uint8_t mode)
{
    np_mod_visual_params_t p;
    memset(&p, 0, sizeof p);
    p.mode = mode; p.freq_hz = 70U; p.duty_pct = 50U; p.zone_mask_lo = 0xFFU; p.zone_mask_hi = 0x0FU;
    blob_make(b, 1U, 60000U, NP_MOD_VISUAL, NP_HUB_SLOT_VISUAL, (const uint8_t *)&p, sizeof p);
}

/* @verifies REQ-FWHUB-78#m */
static void test_a_goggles_mode_the_hub_does_not_define_is_refused_at_upload(void)
{
    blob_t b;
    blob_visual_mode(&b, NP_VISUAL_MODE_COMBINED);   expect_refused_at_load(&b, false, "visual mode: combined photic and EMDR");
    blob_visual_mode(&b, 4U);   expect_refused_at_load(&b, false, "visual mode: a value the wire does not name (4)");
    blob_visual_mode(&b, 255U); expect_refused_at_load(&b, false, "visual mode: a value the wire does not name (255)");
    blob_visual_mode(&b, NP_VISUAL_MODE_PHOTIC);   expect_loads(&b, false, "visual mode: photic driving");
    blob_visual_mode(&b, NP_VISUAL_MODE_EMDR);   expect_loads(&b, false, "visual mode: EMDR");
    blob_visual_mode(&b, NP_VISUAL_MODE_RETINAL_PBM);   expect_loads(&b, false, "visual mode: retinal PBM");
}

/* The load-time refusal has a status of its own (the principal, 2026-11-11).  It is not the status a descriptor
 * built wrongly gets, and it is the one number the header gives it, which the upload-check frame carries as 40. */
/* @verifies REQ-FWHUB-78#g */
static void test_the_load_time_limit_refusal_has_a_status_of_its_own(void)
{
    blob_t b;
    fresh(); blob_bes(&b, 1001U);
    const np_hub_status_t rc = np_runner_load(b.buf, b.len, &g_taken);
    check(rc == NP_HUB_ERR_OUTSIDE_LIMIT && rc != NP_HUB_ERR_INVALID_ARG, "status: a value outside a limit is refused as OUTSIDE_LIMIT, not INVALID_ARG");
    check(-(int)rc == 40, "status: the upload-check frame carries it as reason 40");
    /* A descriptor that is malformed, not over a limit, keeps the status it had. */
    fresh();
    check(np_runner_load(NULL, b.len, &g_taken) == NP_HUB_ERR_INVALID_ARG, "status: a missing buffer is still INVALID_ARG");
    /* The driver-level predicate is unchanged: one command outside a limit is INVALID_ARG there. */
    np_mod_bes_tacs_params_t p;
    memset(&p, 0, sizeof p);
    p.site_a = NP_HW_V1_TES_SITE_F3; p.site_b = NP_HW_V1_TES_SITE_F4;
    p.freq_mhz = 10000U; p.amplitude_ua = 1001U;
    check(np_cmd_limits_check(NP_MOD_BES_TACS, &p, sizeof p) == NP_HUB_ERR_INVALID_ARG,
          "status: the predicate the drivers call at dispatch still answers INVALID_ARG");
}

/* @verifies REQ-SW02-24#g */
static void test_an_image_below_the_floor_runs_no_session(void)
{
    blob_t b;
    blob_t1(&b, 1U, 60000U);

    fresh();
    g_fault_expected = true;
    np_image_floor_set(true, false);
    check(g_faults == 1U, "floor: a boot below the floor writes one SHDR fault record");
    check(g_fault_slot == NP_HUB_SLOT_NONE && g_fault_type == NP_MOD_NONE &&
          g_fault_code == (uint8_t)(-NP_HUB_ERR_IMAGE_BELOW_FLOOR),
          "floor: against no slot and no module, coded with the refusal's reason (58)");
    check(np_image_floor_admit() == NP_HUB_ERR_IMAGE_BELOW_FLOOR, "floor: sessions are not admitted");
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_IMAGE_BELOW_FLOOR,
          "floor: the protocol is refused with IMAGE_BELOW_FLOOR");
    expect_nothing_left_behind("floor");
    check(g_sock_resets == 0U && g_pst_resets == 0U, "floor: refused before the lease is claimed or anything reset");
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_IMAGE_BELOW_FLOOR,
          "floor: and every later protocol, until a restart");
    check(g_faults == 1U, "floor: the refusals write no further fault record");

    /* Refused before the lease: the answer is the floor's, not SESSION_ACTIVE. */
    check(np_lease_claim() == NP_HUB_OK, "floor: setup, the lease is held");
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_IMAGE_BELOW_FLOOR,
          "floor: the refusal comes before the lease check");
}

/* @verifies REQ-SW02-24#g */
static void test_an_image_not_below_the_floor_runs_sessions(void)
{
    blob_t b;
    blob_t1(&b, 1U, 60000U);

    /* At or above the floor, and unknown (an unreadable floor, Q2.1 (a), or no
     * sealed block), both read "not below" (np_image_floor_read_handoff). */
    fresh();
    np_image_floor_set(false, false);
    check(np_image_floor_admit() == NP_HUB_OK && g_faults == 0U, "not below: admitted, no fault record");
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_OK, "not below: a protocol loads");

    /* A later bring-up on a current image clears it (the state is the boot's). */
    fresh();
    g_fault_expected = true;
    np_image_floor_set(true, false);
    np_image_floor_set(false, false);
    check(np_image_floor_admit() == NP_HUB_OK, "restart on a current image: admitted again");

    /* The order of the boot refusals: the records' refusal is reported first. */
    fresh();
    g_fault_expected = true;
    np_image_floor_set(true, false);
    g_admits_sessions = false;
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_BOOT_REFUSED,
          "both: a boot that refused its records reports that first");
}

/* @verifies REQ-SW02-24#h */
static void test_a_failed_trials_image_runs_no_session(void)
{
    blob_t b;
    blob_t1(&b, 1U, 60000U);

    fresh();
    g_fault_expected = true;
    np_image_floor_set(false, true);
    check(g_faults == 1U && g_fault_slot == NP_HUB_SLOT_NONE && g_fault_type == NP_MOD_NONE &&
          g_fault_code == (uint8_t)(-NP_HUB_ERR_IMAGE_TRIAL_FAILED),
          "trial failed: one SHDR fault record, no slot, no module, code 59");
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_IMAGE_TRIAL_FAILED,
          "trial failed: the protocol is refused with IMAGE_TRIAL_FAILED (the last-resort image)");
    expect_nothing_left_behind("trial failed");

    fresh();
    g_fault_expected = true;
    np_image_floor_set(true, true);
    check(g_faults == 2U, "both: one fault record for each condition");
    check(np_runner_load(b.buf, b.len, &g_taken) == NP_HUB_ERR_IMAGE_BELOW_FLOOR,
          "both: the boot below the floor is the refusal reported first");
}

int main(void)
{
    test_a_good_protocol_loads_and_holds_the_lease();
    test_a_second_blob_cannot_replace_a_loaded_descriptor();
    test_a_lease_held_by_someone_else_refuses_before_any_state_changes();
    test_an_empty_or_missing_buffer_is_refused_without_touching_the_lease();
    test_a_boot_that_refused_the_records_runs_no_session();
    test_an_image_below_the_floor_runs_no_session();
    test_an_image_not_below_the_floor_runs_sessions();
    test_a_failed_trials_image_runs_no_session();
    test_a_protocol_whose_session_cannot_be_given_an_id_is_refused_at_load();
    test_once_an_id_could_not_be_drawn_no_protocol_loads_until_a_restart();
    test_a_bad_signature_is_refused_and_releases_the_lease();
    test_a_malformed_blob_is_refused_and_releases_the_lease();
    test_a_t2_protocol_on_a_t1_unit_is_refused_f4_and_leaves_nothing();
    test_a_t2_protocol_before_the_tier_is_known_is_unverified_not_f4();
    test_a_t2_protocol_on_a_t2_unit_loads();
    test_a_t1_protocol_loads_on_a_unit_whose_tier_is_not_yet_known();
    test_a_protocol_for_another_hardware_version_is_refused_and_leaves_nothing();
    test_a_matching_hardware_version_loads();
    test_a_helmet_whose_version_has_no_hardware_profile_loads_nothing();
    test_before_the_first_report_the_helmet_version_is_unverified_and_nothing_loads();
    test_a_helmet_whose_version_has_no_bound_layout_loads_nothing();
    test_a_protocol_that_names_an_address_the_helmet_lacks_is_refused_whole();
    test_the_layout_refusal_comes_before_the_address_check();
    test_the_unverified_version_refusal_comes_before_the_layout_one();
    test_the_tier_refusal_comes_before_the_hardware_version_one();
    test_a_refusal_after_a_good_load_does_not_disturb_it();
    test_photic_driving_in_the_risk_zone_is_refused_at_upload_and_leaves_nothing();
    test_emdr_alternation_in_the_risk_zone_is_refused_at_upload_and_leaves_nothing();
    test_irlt_is_refused_at_upload_while_compiled_out_and_leaves_nothing();
    test_every_refusal_np_runner_load_can_give_has_a_reason_the_apps_name();
    test_a_load_without_the_challenge_is_refused_and_leaves_nothing();
    test_a_command_outside_a_driver_limit_is_refused_at_upload_and_leaves_nothing();
    test_a_command_exactly_at_each_driver_limit_loads();
    test_the_limit_predicate_refuses_pbm_duty_and_any_one_bad_command();
    test_audio_and_cervical_vns_outside_their_ranges_are_refused_at_upload();
    test_bes_frequency_eeg_gain_and_the_clinical_tacs_floor_are_refused_at_upload();
    test_a_notch_the_wire_does_not_name_is_refused_at_upload_on_both_eeg_blocks();
    test_the_load_time_limit_refusal_has_a_status_of_its_own();
    test_a_cervical_block_of_any_authored_length_loads_and_one_that_cannot_run_is_refused();
    test_a_goggles_mode_the_hub_does_not_define_is_refused_at_upload();
    test_a_reserved_zone_mask_bit_is_refused_at_upload();
    test_a_tdcs_area_other_than_the_profiles_is_refused_at_upload_and_leaves_nothing();
    test_a_site_the_profile_does_not_have_is_refused_at_upload_and_leaves_nothing();
    test_one_site_twice_is_refused_at_upload_and_leaves_nothing();

    if (g_unexpected != 0U) {
        printf("FAIL: np_runner_load() reached %u run-loop seam call(s)\n", g_unexpected);
        g_failures++;
    }
    printf("\n%s (%d failure%s)\n", g_failures == 0 ? "ALL PASS" : "FAILED", g_failures, g_failures == 1 ? "" : "s");
    return g_failures == 0 ? 0 : 1;
}
