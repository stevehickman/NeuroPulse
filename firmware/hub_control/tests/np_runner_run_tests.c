/*
 * NeurOne Hub Control — np_runner_run() Host Tests
 *
 * The session runner's run loop: command dispatch and the implicit stops, the records it writes, the way a session ends
 * (completion, abort, fault), the graceful shutdown and its order, pause and resume, and the lease it releases last.
 * np_runner_load_tests covers the load step; until this suite nothing ran the loop.
 *
 * The loop is one thread whose only blocking call is vTaskDelay and which reads its events by polling, so it runs
 * deterministically on a VIRTUAL CLOCK: vTaskDelay advances time and fires the events a test scripted for that moment
 * (np_runner_abort(), np_runner_pause(), an event bit).  The wall clock starts well after zero so that a confusion of
 * wall time with session time shows.  Every call the loop makes to a seam is logged with its time, so order is asserted
 * against what happened and not against what the code says.
 *
 * Linked REAL: np_session_runner.c (the unit under test), np_session_lease.c, np_protocol.c, np_session_pause.c,
 * np_ramp_plan.c, np_chan_decl.c.  Doubles: the Ed25519 verifier and serial HAL (as np_protocol_tests.c does), the safety
 * MCU, the boot flag, the event group, the kernel, the module registry, the socket dispatch, the loggers, the dose model,
 * the cross-check, the consumables and the cervical VNS and tDCS ramp models.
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
#include "np_consumables.h"
#include "np_cvns_reenable.h"
#include "np_hub_config.h"
#include "np_hub_types.h"
#include "np_log_backend.h"
#include "np_module_registry.h"
#include "np_pause_limit.h"
#include "np_pbm_socket_telem.h"
#include "np_protocol.h"
#include "np_pairing_table.h"
#include "np_proto_verify.h"
#include "np_ramp_plan.h"
#include "np_safety_spi.h"
#include "np_session_fitting.h"
#include "np_session_lease.h"
#include "np_session_log.h"
#include "np_session_progress.h"
#include "np_crypto.h"
#include "np_session_runner.h"
#include "np_module_usage.h"
#include "np_work_env.h"
#include "np_module_map.h"
#include "np_socket_dispatch.h"
#include "np_stim_xcheck.h"
#include "np_sw02_platform_hal.h"
#include "../../common/include/np_hw_profiles.h"   /* REQ-FWHUB-133: tES sites are the profile's TES_SITES codes */

static int g_failures;

static void check(int cond, const char *name)
{
    if (cond) {
        printf("PASS: %s\n", name);
    } else {
        printf("FAIL: %s\n", name);
        g_failures++;
    }
}

/* ── The virtual clock and the script ─────────────────────────────────────────── */

#define RUN_T0_MS          50000U      /* the wall clock when a session's run begins: never zero */
#define RUN_RUNAWAY_MS     900000U     /* a run that has not ended by here is stuck, and is stopped */
#define RUN_SCRIPT_MAX     8U
#define RUN_EVENT_MAX      1024U

typedef void (*script_fn)(void);

typedef struct {
    uint32_t  at_ms;                    /* session time (wall time minus RUN_T0_MS) */
    script_fn fn;
    bool      fired;
} script_t;

static uint32_t g_now_ms;
static script_t g_script[RUN_SCRIPT_MAX];
static unsigned g_script_n;
static bool     g_runaway;

static EventBits_t g_event_bits;

static void script_at(uint32_t session_ms, script_fn fn)
{
    g_script[g_script_n].at_ms = session_ms;
    g_script[g_script_n].fn    = fn;
    g_script[g_script_n].fired = false;
    g_script_n++;
}

/* The sleep: time passes, and whatever was scripted to happen inside it happens at its own moment, so the loop sees it
 * when it wakes and not before — which is what an event posted from another task is.  A wait on the event group (`wake`
 * non-zero) ends at the moment a scripted callback leaves one of its bits set, as the kernel's does; a plain delay never
 * ends early. */
static void sleep_for(const uint32_t ms, const EventBits_t wake)
{
    const uint32_t target = g_now_ms + ms;
    bool woken = false;
    for (unsigned i = 0U; i < g_script_n && !woken; i++) {
        if (!g_script[i].fired && g_script[i].at_ms + RUN_T0_MS <= target) {
            g_script[i].fired = true;
            if (g_script[i].at_ms + RUN_T0_MS > g_now_ms) {
                g_now_ms = g_script[i].at_ms + RUN_T0_MS;
            }
            g_script[i].fn();
            woken = (g_event_bits & wake) != 0U;
        }
    }
    if (!woken) { g_now_ms = target; }
    if (g_now_ms > RUN_T0_MS + RUN_RUNAWAY_MS && !g_runaway) {
        g_runaway = true;
        g_event_bits |= NP_EV_SESSION_ABORT;      /* end it, so the test fails instead of hanging */
    }
}

void vTaskDelay(const TickType_t ticks) { sleep_for((uint32_t)ticks * portTICK_PERIOD_MS, 0U); }

static unsigned g_waits;           /* waits entered, and those that returned with no time passing */
static unsigned g_waits_instant;

EventBits_t xEventGroupWaitBits(EventGroupHandle_t g, const EventBits_t bits, const BaseType_t clear,
                                const BaseType_t all, const TickType_t ticks)
{
    (void)g; (void)clear; (void)all;           /* the runner passes pdFALSE for both */
    const uint32_t before = g_now_ms;
    g_waits++;
    if ((g_event_bits & bits) == 0U) { sleep_for((uint32_t)ticks * portTICK_PERIOD_MS, bits); }
    if (g_now_ms == before) {
        g_waits_instant++;
        if (g_waits_instant > 1000U) { g_event_bits |= NP_EV_SESSION_ABORT; }   /* a spin: end it so the test fails, not hangs */
    }
    return g_event_bits;
}

TickType_t xTaskGetTickCount(void) { return (TickType_t)g_now_ms; }

void       vPortEnterCritical(void) {}
void       vPortExitCritical(void)  {}

void np_freertos_assert_failed(const char *file, unsigned long line)
{
    printf("FAIL: configASSERT at %s:%lu\n", file, line);
    g_failures++;
}

static int g_mutex_token;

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
    g_event_bits |= bits;
    return g_event_bits;
}

/* xEventGroupGetBits is a macro for xEventGroupClearBits(g, 0), so this is the runner's read as well. */
EventBits_t xEventGroupClearBits(EventGroupHandle_t g, const EventBits_t bits)
{
    (void)g;
    g_event_bits &= ~bits;
    return g_event_bits;
}

/* ── The log of what the loop did ─────────────────────────────────────────────── */

typedef enum {
    RUN_EV_LOG_START,       /* np_log_session_start */
    RUN_EV_LOG_FITTING,     /* np_log_session_fitting */
    RUN_EV_LOG_CMD,         /* a = slot, b = accepted */
    RUN_EV_CONTROL,         /* a = slot, b = params_len (0 is a stop) */
    RUN_EV_ENABLE,          /* a = channel mask requested */
    RUN_EV_DISABLE,         /* a = channel mask withdrawn */
    RUN_EV_DISABLE_ALL,
    RUN_EV_SOCK_CMD,
    RUN_EV_SOCK_STOP_ALL,
    RUN_EV_SOCK_PAUSE,
    RUN_EV_SOCK_RESUME,
    RUN_EV_LOG_END,
    RUN_EV_FLUSH,
    RUN_EV_CONS_END,        /* a = mods_active_mask */
    RUN_EV_PROGRESS,
    RUN_EV_LOG_PAUSE,       /* a = paused */
    RUN_EV_SHDR_FAULT,      /* a = slot, b = fault code */
    RUN_EV_TELEM,           /* a = slot */
    RUN_EV_PST_TELEM,
    RUN_EV_GEOM_BES,
    RUN_EV_GEOM_TDCS,
    RUN_EV_GEOM_CLIN,
    RUN_EV_SEND_LIMITS,
    RUN_EV_SEND_WAVE,
    RUN_EV_SEND_SIG,        /* np_safety_spi_send_session_sig (REQ-FWHUB-18) */
    RUN_EV_HOLD,            /* a = cause (SESSION_HOLD notified) */
    RUN_EV_MU_BEGIN,        /* np_mu_session_begin */
    RUN_EV_MU_PRESENT,      /* a = key kind, b = id[0] | id[1] << 8 */
    RUN_EV_MU_USED,         /* a = id[0] (a tile's first UID byte), b = on_ms */
    RUN_EV_MU_ON,           /* a = slot, b = mod type | lit channels << 8 */
    RUN_EV_MU_OFF,          /* a = slot */
    RUN_EV_MU_END,          /* a = session_ms */
    RUN_EV_MU_CHANNEL,      /* a = id[0] | channel << 8, b = on_ms */
    RUN_EV_MU_THROTTLE,     /* a = id[0] */
    RUN_EV_WENV_COMMIT,     /* np_wenv_request_commit (REQ-FWHUB-100) */
} run_ev_kind_t;

typedef struct {
    run_ev_kind_t kind;
    uint32_t      at_ms;     /* session time */
    uint32_t      a, b;
} run_ev_t;

static run_ev_t g_log[RUN_EVENT_MAX];
static unsigned g_log_n;

static void note(run_ev_kind_t kind, uint32_t a, uint32_t b)
{
    if (g_log_n < RUN_EVENT_MAX) {
        g_log[g_log_n].kind  = kind;
        g_log[g_log_n].at_ms = g_now_ms - RUN_T0_MS;
        g_log[g_log_n].a     = a;
        g_log[g_log_n].b     = b;
        g_log_n++;
    }
}

static unsigned count_of(run_ev_kind_t kind)
{
    unsigned n = 0U;
    for (unsigned i = 0U; i < g_log_n; i++) { if (g_log[i].kind == kind) { n++; } }
    return n;
}

/* The index of the n-th (0-based) event of `kind` whose `a` is `a`, or -1. */
static int find_a(run_ev_kind_t kind, uint32_t a, unsigned n)
{
    for (unsigned i = 0U; i < g_log_n; i++) {
        if (g_log[i].kind == kind && g_log[i].a == a) {
            if (n == 0U) { return (int)i; }
            n--;
        }
    }
    return -1;
}

static int first_of(run_ev_kind_t kind)
{
    for (unsigned i = 0U; i < g_log_n; i++) { if (g_log[i].kind == kind) { return (int)i; } }
    return -1;
}

static int last_of(run_ev_kind_t kind)
{
    for (int i = (int)g_log_n - 1; i >= 0; i--) { if (g_log[i].kind == kind) { return i; } }
    return -1;
}

/* ── What the doubles report, and how they behave ─────────────────────────────── */

static bool    g_admits_sessions;
static uint8_t g_tier;
static uint8_t g_hw_version;
static int     g_verify_result;

static np_hub_status_t g_control_rc[NP_HUB_SLOT_MAX];
static bool            g_present[NP_HUB_SLOT_MAX];
static np_mod_entry_t  g_mods[NP_HUB_SLOT_MAX];
static np_hub_status_t g_sock_rc;
static uint16_t        g_sock_unrestored;
static unsigned        g_diverge_on_call;     /* the np_stim_xcheck_observe() call that reports a divergence; 0 never */
static unsigned        g_observe_calls;
static uint32_t        g_pause_limit_s;

/* What the loop wrote at its end, captured when it was written. */
static np_session_uhdr_record_t g_end_uhdr;
static np_session_shdr_record_t g_end_shdr;
static bool                     g_lease_held_at_end;
static bool                     g_lease_held_at_flush;
static bool                     g_lease_held_at_cons;
static uint32_t                 g_cons_mask;
static np_chan_decl_t           g_unused_decl;

/* The one-time upload challenge the control task took with the blob (REQ-FWHUB-97): blob_begin stamps the same bytes. */
static np_upload_challenge_t g_taken = {
    true, { 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF, 0xD0, 0xD1, 0xD2 } };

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

int np_proto_verify_signature(const uint8_t *pub_key, const uint8_t *msg, uint32_t msg_len,
                      const uint8_t *sig)
{
    (void)msg; (void)msg_len; (void)sig; (void)pub_key;
    return g_verify_result;
}

uint8_t np_safety_spi_get_tier(void)             { return g_tier; }
uint8_t np_safety_spi_get_hardware_version(void) { return g_hw_version; }

bool np_safety_spi_get_tier_report(uint8_t *reason_out, bool *refused_out)
{
    if (reason_out != NULL)  { *reason_out = 0U; }
    if (refused_out != NULL) { *refused_out = false; }
    return true;
}

void np_safety_spi_request_enable(uint16_t channel_mask)  { note(RUN_EV_ENABLE, channel_mask, 0U); }
void np_safety_spi_request_disable(uint16_t channel_mask) { note(RUN_EV_DISABLE, channel_mask, 0U); }
void np_safety_spi_disable_all(void)                      { note(RUN_EV_DISABLE_ALL, 0U, 0U); }
/* REQ-FWHUB-89 (c): the safety SPI's grant-withdrawal latch, set by a test, taken (read and cleared) by the runner. */
static bool g_grant_withdrawn;
bool np_safety_spi_take_grant_withdrawn(void)             { bool w = g_grant_withdrawn; g_grant_withdrawn = false; return w; }
void np_safety_spi_set_geom_required(bool v)              { if (v) { note(RUN_EV_GEOM_CLIN, 0U, 0U); } }
void np_safety_spi_set_geom_required_tdcs(bool v)         { if (v) { note(RUN_EV_GEOM_TDCS, 0U, 0U); } }
void np_safety_spi_set_geom_required_bes(bool v)          { if (v) { note(RUN_EV_GEOM_BES, 0U, 0U); } }

np_hub_status_t np_safety_spi_send_channel_limits(const uint16_t *area_mcm2, uint8_t count)
{
    (void)area_mcm2; (void)count;
    note(RUN_EV_SEND_LIMITS, 0U, 0U);
    return NP_HUB_OK;
}

np_hub_status_t np_safety_spi_send_channel_waveforms(const uint8_t *wave_class, const uint32_t *phase_us, uint8_t count)
{
    (void)wave_class; (void)phase_us; (void)count;
    note(RUN_EV_SEND_WAVE, 0U, 0U);
    return NP_HUB_OK;
}

/* REQ-FWHUB-18: the safety MCU as the session-signature handshake sees it.  PROMPT answers at once (every read of the
 * reply count is three replies on, and a sent signature is verified), so the other tests' timings are unchanged.  The
 * other modes are the ways the handshake must fail closed. */
typedef enum { MCU_PROMPT, MCU_REFUSES, MCU_SILENT, MCU_NO_START, MCU_BEATS } mcu_mode_t;
static mcu_mode_t g_mcu_mode;
static uint32_t   g_replies;
static bool       g_sig_sent;
static uint32_t   g_sig_sent_reply;
static uint8_t    g_sig_hash_seen[NP_SHA256_SIZE];
static uint8_t    g_sig_seen[NP_HUB_PROTO_SIG_LEN];
static uint8_t    g_signer_seen[NP_ED25519_PUBKEY_SIZE];
uint32_t np_safety_spi_get_reply_count(void)
{
    switch (g_mcu_mode) {
    case MCU_SILENT: return g_replies;
    case MCU_BEATS:  return (g_now_ms - RUN_T0_MS) / NP_SAFETY_HEARTBEAT_MS;   /* one reply per heartbeat of virtual time */
    default:         return g_replies += 3U;
    }
}
uint8_t np_safety_spi_get_status(void)
{
    if (g_mcu_mode == MCU_NO_START) { return 0U; }
    if (!g_sig_sent || g_mcu_mode == MCU_REFUSES) { return NP_SAFETY_STATUS_SIG_PENDING; }
    if (g_mcu_mode == MCU_BEATS && np_safety_spi_get_reply_count() - g_sig_sent_reply < 2U) { return NP_SAFETY_STATUS_SIG_PENDING; }
    return 0U;
}
np_hub_status_t np_safety_spi_send_session_sig(const uint8_t *signer, const uint8_t *hash, const uint8_t *sig)
{
    memcpy(g_signer_seen, signer, sizeof g_signer_seen);
    memcpy(g_sig_hash_seen, hash, sizeof g_sig_hash_seen);
    memcpy(g_sig_seen, sig, sizeof g_sig_seen);
    g_sig_sent = true;
    g_sig_sent_reply = (g_mcu_mode == MCU_BEATS) ? np_safety_spi_get_reply_count() : 0U;
    note(RUN_EV_SEND_SIG, 0U, 0U);
    return NP_HUB_OK;
}

bool np_log_backend_admits_sessions(void) { return g_admits_sessions; }
np_hub_status_t np_layout_admit(uint8_t device_hw_version) { (void)device_hw_version; return NP_HUB_OK; }   /* REQ-FWHUB-64: the run tests are not about layouts */
np_hub_status_t np_layout_check_protocol_addresses(const np_session_desc_t *desc) { (void)desc; return NP_HUB_OK; }

/* ── The modules ─────────────────────────────────────────────────────────────── */

/* The tDCS ramp model's state (see the stubs below). */
static uint32_t g_tdcs_ramp_ms;
static uint32_t g_tdcs_t0;
static bool     g_tdcs_on;

static np_hub_status_t mod_control(uint8_t slot, const void *params, uint16_t params_len)
{
    (void)params;
    note(RUN_EV_CONTROL, slot, params_len);
    if (slot == NP_HUB_SLOT_TDCS) {
        g_tdcs_on = (params_len > 0U);
        if (g_tdcs_on) { g_tdcs_t0 = g_now_ms; }
    }
    return g_control_rc[slot];
}

static np_hub_status_t mod_telemetry(uint8_t slot, np_telem_record_t *out)
{
    note(RUN_EV_TELEM, slot, 0U);
    memset(out, 0, sizeof *out);
    out->slot = slot;
    return NP_HUB_OK;
}

np_mod_entry_t *np_mod_reg_get(uint8_t slot)
{
    return (slot < NP_HUB_SLOT_MAX && g_present[slot]) ? &g_mods[slot] : NULL;
}

static void module_present(uint8_t slot)
{
    g_present[slot]         = true;
    g_mods[slot].slot       = slot;
    g_mods[slot].present    = true;
    g_mods[slot].control    = mod_control;
    g_mods[slot].telemetry  = mod_telemetry;
}

/* ── The loggers ─────────────────────────────────────────────────────────────── */

/* REQ-FWHUB-124: the logger refuses a session it could not name (g_log_start_rc), and np_runner_load() draws the ID. */
static np_hub_status_t g_log_start_rc;
np_hub_status_t np_log_session_start(const np_session_uhdr_record_t *rec) { (void)rec; note(RUN_EV_LOG_START, 0U, 0U); return g_log_start_rc; }
np_hub_status_t np_log_session_draw_id(void) { return NP_HUB_OK; }
bool np_log_session_id_refused(void) { return false; }
void np_log_session_fitting(const uint8_t *frame, size_t len)  { (void)frame; (void)len; note(RUN_EV_LOG_FITTING, 0U, 0U); }
static uint8_t g_fitting_stamp[NP_HUB_PROTO_RULES_STAMP_LEN];   /* what the runner passed to np_fitting_build */
static unsigned g_fitting_stamp_calls;
size_t np_fitting_build(uint8_t hw, const uint8_t *stamp, uint8_t *out, size_t cap)
{
    (void)hw; (void)out; (void)cap;
    if (stamp != NULL) { memcpy(g_fitting_stamp, stamp, sizeof g_fitting_stamp); }
    g_fitting_stamp_calls++;
    return 0U;
}

void np_log_command(const np_session_cmd_t *cmd, uint32_t session_ms, bool accepted)
{
    (void)session_ms;
    note(RUN_EV_LOG_CMD, cmd->slot_id, accepted ? 1U : 0U);
}

void np_log_session_pause(uint32_t session_ms, bool paused, uint16_t unrestored)
{
    (void)session_ms; (void)unrestored;
    note(RUN_EV_LOG_PAUSE, paused ? 1U : 0U, 0U);
}

void np_log_session_end(const np_session_uhdr_record_t *u, const np_session_shdr_record_t *s)
{
    g_end_uhdr = *u;
    g_end_shdr = *s;
    g_lease_held_at_end = np_lease_held();
    note(RUN_EV_LOG_END, 0U, 0U);
}

void np_log_flush(void)
{
    g_lease_held_at_flush = np_lease_held();
    note(RUN_EV_FLUSH, 0U, 0U);
}

void np_log_shdr_fault(uint8_t slot, np_hub_mod_type_t type, uint8_t fault_code, uint32_t session_ms)
{
    (void)type; (void)session_ms;
    note(RUN_EV_SHDR_FAULT, slot, fault_code);
}

void np_log_shdr_pbm_session_counts(const np_pst_counts_t *counts) { (void)counts; }
void np_log_telemetry(const np_telem_record_t *rec)               { (void)rec; }

void np_cons_on_session_end(uint32_t mods_active_mask)
{
    g_cons_mask = mods_active_mask;
    g_lease_held_at_cons = np_lease_held();
    note(RUN_EV_CONS_END, mods_active_mask, 0U);
}

/* ── The per-module running totals (REQ-FWHUB-93), recorded ──────────────────── */

static uint8_t  g_fit_uid0[4];   /* first UID byte of each fitted tile; 0 = empty socket */
static uint16_t g_fit_n;
static uint32_t g_pst_on_ms[4];  /* drive time the dose meter reports per fitted tile */
static uint32_t g_pst_ch_ms[4][3]; /* the time each tile's wavelength was lit, ms */
static uint8_t  g_ins_lit;         /* the intranasal driver's lit channels */
static uint8_t  g_pst_flags[4];   /* NP_PST_FLAG_* per tile */

uint16_t np_module_map_socket_count(void) { return g_fit_n; }
np_hub_status_t np_module_map_socket_uid(uint16_t socket_id, np_module_uid_t *uid_out)
{
    if (socket_id >= g_fit_n || g_fit_uid0[socket_id] == 0U) { return NP_HUB_ERR_NOT_PRESENT; }
    memset(uid_out, 0, sizeof *uid_out);
    uid_out->b[0] = g_fit_uid0[socket_id];
    return NP_HUB_OK;
}
bool np_module_uid_is_zero(const np_module_uid_t *a)
{
    for (size_t i = 0U; i < sizeof a->b; i++) { if (a->b[i] != 0U) { return false; } }
    return true;
}
bool np_pst_usage(uint32_t index, uint16_t *socket_id, uint32_t *on_ms)
{
    if (index >= g_fit_n || g_pst_on_ms[index] == 0U) { return false; }
    *socket_id = (uint16_t)index;
    *on_ms = g_pst_on_ms[index];
    return true;
}
np_mu_key_t np_mu_key_uid(const uint8_t uid[NP_MU_ID_LEN])
{
    np_mu_key_t k; memset(&k, 0, sizeof k); k.kind = (uint8_t)NP_MU_KEY_UID; memcpy(k.id, uid, NP_MU_ID_LEN); return k;
}
np_mu_key_t np_mu_key_port(uint8_t slot, np_hub_mod_type_t type)
{
    np_mu_key_t k; memset(&k, 0, sizeof k); k.kind = (uint8_t)NP_MU_KEY_PORT; k.id[0] = slot; k.id[1] = (uint8_t)type; return k;
}
void np_mu_session_begin(void) { note(RUN_EV_MU_BEGIN, 0U, 0U); }
void np_mu_mark_present(const np_mu_key_t *key)
{
    note(RUN_EV_MU_PRESENT, key->kind, (uint32_t)key->id[0] | ((uint32_t)key->id[1] << 8));
}
void np_mu_add_used(const np_mu_key_t *key, uint32_t on_ms) { note(RUN_EV_MU_USED, key->id[0], on_ms); }
void np_mu_add_channel_used(const np_mu_key_t *key, uint8_t ch, uint32_t on_ms)
{
    note(RUN_EV_MU_CHANNEL, (uint32_t)key->id[0] | ((uint32_t)ch << 8), on_ms);
}
void np_mu_note_throttle(const np_mu_key_t *key) { note(RUN_EV_MU_THROTTLE, key->id[0], 0U); }
bool np_pst_channel_usage(uint32_t index, uint8_t wl, uint32_t *on_ms)
{
    if (index >= g_fit_n || wl >= 3U || g_pst_on_ms[index] == 0U) { return false; }
    *on_ms = g_pst_ch_ms[index][wl];
    return true;
}
uint8_t np_mod_intranasal_lit_channels(void) { return g_ins_lit; }
bool np_pst_get_record(uint16_t socket_id, np_pst_socket_record_t *out)
{
    if (socket_id >= g_fit_n) { return false; }
    memset(out, 0, sizeof *out);
    out->socket_id = socket_id;
    out->flags = g_pst_flags[socket_id];
    return true;
}
void np_mu_slot_on(uint8_t slot, np_hub_mod_type_t type, uint8_t ch_mask, uint32_t now_ms)
{
    (void)now_ms;
    note(RUN_EV_MU_ON, slot, (uint32_t)type | ((uint32_t)ch_mask << 8));
}
void np_mu_slot_off(uint8_t slot, uint32_t now_ms) { (void)now_ms; note(RUN_EV_MU_OFF, slot, 0U); }
np_hub_status_t np_mu_session_end(uint32_t session_ms) { note(RUN_EV_MU_END, session_ms, 0U); return NP_HUB_OK; }
void np_wenv_request_commit(void) { note(RUN_EV_WENV_COMMIT, 0U, 0U); }

void np_progress_notify(void) { note(RUN_EV_PROGRESS, 0U, 0U); }
void np_hold_notify(void)     { note(RUN_EV_HOLD, (uint32_t)np_runner_hold_cause(), 0U); }

static np_progress_in_t g_progress;

void np_progress_build(const np_progress_in_t *in, uint8_t out[NP_PROGRESS_LEN])
{
    g_progress = *in;
    memset(out, 0, NP_PROGRESS_LEN);
}

/* ── The socket dispatch, the dose model, the cross-check, the pause limit ───── */

void np_sock_disp_reset(void)   {}
void np_pst_session_reset(void) {}

np_hub_status_t np_sock_disp_command(const np_session_cmd_t *cmd)
{
    (void)cmd;
    note(RUN_EV_SOCK_CMD, 0U, 0U);
    return g_sock_rc;
}

void     np_sock_disp_process_stops(uint32_t now_ms) { (void)now_ms; }
uint32_t np_sock_disp_next_stop_ms(uint32_t now_ms)  { (void)now_ms; return 0U; }
void     np_sock_disp_stop_all(void)                 { note(RUN_EV_SOCK_STOP_ALL, 0U, 0U); }
void     np_sock_disp_pause(void)                    { note(RUN_EV_SOCK_PAUSE, 0U, 0U); }
uint16_t np_sock_disp_resume(void)                   { note(RUN_EV_SOCK_RESUME, 0U, 0U); return g_sock_unrestored; }

void np_pst_dose_poll(uint32_t now_ms)    { (void)now_ms; }
void np_pst_log_telemetry(uint32_t ms)    { (void)ms; note(RUN_EV_PST_TELEM, 0U, 0U); }
void np_pst_get_counts(np_pst_counts_t *out) { memset(out, 0, sizeof *out); }

void np_stim_xcheck_reset(void) { g_observe_calls = 0U; }

bool np_stim_xcheck_observe(const np_telem_record_t *rec, uint32_t now_ms)
{
    (void)rec; (void)now_ms;
    g_observe_calls++;
    return g_diverge_on_call != 0U && g_observe_calls == g_diverge_on_call;
}

uint32_t np_pause_limit_seconds(void) { return g_pause_limit_s; }

void np_cvns_reenable_session_reset(void) {}

/* ── The cervical VNS and tDCS ramp models: idle ─────────────────────────────── */

bool     np_mod_cvns_active(void)                                 { return false; }
void     np_mod_cvns_tick(uint32_t now_ms, uint32_t now_s)        { (void)now_ms; (void)now_s; }
void     np_mod_cvns_suspend(void)                                {}
void     np_mod_cvns_ramp(uint32_t now_ms, np_ramp_report_t *out) { (void)now_ms; memset(out, 0, sizeof *out); }
static uint32_t g_cvns_block_ms;       /* what the runner last told the cervical driver the block's length is */
static unsigned g_cvns_block_calls;
void     np_mod_cvns_set_block_ms(uint32_t block_ms)             { g_cvns_block_ms = block_ms; g_cvns_block_calls++; }
uint32_t np_mod_cvns_ramp_up_ms(void)                             { return 0U; }
uint32_t np_mod_cvns_hal_now_ms(void)                             { return 0U; }
uint32_t np_mod_cvns_hal_now_unix(void)                           { return 0U; }
void     np_mod_stim_tick(uint32_t wall_ms)                       { (void)wall_ms; }
/* The tDCS ramp model: idle unless a test sets g_tdcs_ramp_ms, then a command dispatched to the tDCS slot ramps up for that
 * long (SWR-SS-09: the panic is taken while it ramps, which a pause is not). */

bool     np_mod_stim_tdcs_pause(void)                             { return false; }
void     np_mod_stim_tdcs_ramp(np_ramp_report_t *out)
{
    memset(out, 0, sizeof *out);
    if (g_tdcs_on && g_tdcs_ramp_ms != 0U && g_now_ms - g_tdcs_t0 < g_tdcs_ramp_ms) {
        const uint32_t dt = g_now_ms - g_tdcs_t0;
        out->phase = NP_RAMP_UP;
        out->remaining_ms = g_tdcs_ramp_ms - dt;
        out->pct = (uint8_t)(((uint64_t)dt * 100ULL) / g_tdcs_ramp_ms);
    }
}
uint32_t np_mod_stim_tdcs_ramp_up_ms(const void *p, uint16_t len) { (void)p; (void)len; return g_tdcs_ramp_ms; }

/* ── Blob builder ─────────────────────────────────────────────────────────────
 * Explicit byte offsets, as np_protocol_tests.c does, so a layout change is caught here and not mirrored. */

#define RUN_BLOB_CAP 1024

typedef struct {
    uint8_t buf[RUN_BLOB_CAP];
    size_t  len;
    uint8_t cmd_count;
} blob_t;

static void blob_begin(blob_t *b, uint32_t duration_ms)
{
    memset(b, 0, sizeof *b);
    const uint32_t magic = NP_HUB_PROTO_MAGIC;
    const uint16_t version = NP_HUB_PROTO_VERSION;
    const uint32_t compiled_at = 1700000000UL;
    memcpy(b->buf + 0, &magic, 4);
    memcpy(b->buf + 4, &version, 2);
    memcpy(b->buf + 24, &compiled_at, 4);
    memset(b->buf + 28, 0x5A, NP_GATT_DEVICE_SERIAL_LEN);   /* device_serial: the stub HAL's */
    memcpy(b->buf + 60, &duration_ms, 4);
    b->buf[64] = 1U;                            /* hardware_version; the rules stamp (68..106) is zero: not stated */
    for (size_t i = 0U; i < NP_UPLOAD_CHALLENGE_LEN; i++) { b->buf[107U + i] = (uint8_t)(0xC3U + i); }   /* 107..122: the challenge (v4) */
    b->len = 123U;
}

static void blob_cmd(blob_t *b, uint8_t mod_type, uint8_t slot_id, uint32_t start_ms, uint32_t duration_ms,
                     uint8_t target_kind, const uint8_t *target, uint8_t target_len,
                     const uint8_t *params, uint16_t params_len)
{
    uint8_t *p = b->buf + b->len;
    p[0] = mod_type;
    p[1] = slot_id;
    memcpy(p + 2, &start_ms, 4);
    memcpy(p + 6, &duration_ms, 4);
    memcpy(p + 10, &params_len, 2);
    p[12] = target_kind;
    p[13] = target_len;
    b->len += 14U;
    if (target_len > 0U) { memcpy(b->buf + b->len, target, target_len); b->len += target_len; }
    if (params_len > 0U) { memcpy(b->buf + b->len, params, params_len); b->len += params_len; }
    b->cmd_count++;
}

static void blob_slot(blob_t *b, uint8_t mod_type, uint8_t slot_id, uint32_t start_ms, uint32_t duration_ms,
                      const uint8_t *params, uint16_t params_len)
{
    blob_cmd(b, mod_type, slot_id, start_ms, duration_ms, (uint8_t)NP_PROTO_TARGET_SLOT, NULL, 0U, params, params_len);
}

static size_t blob_finish(blob_t *b)
{
    b->buf[7] = b->cmd_count;
    memset(b->buf + b->len, 0, NP_HUB_PROTO_SIG_LEN);
    b->len += NP_HUB_PROTO_SIG_LEN;
    return b->len;
}

#define RUN_EEG_PARAMS_LEN   5U
#define RUN_GATED_PARAMS_LEN 8U

static const uint8_t RUN_EEG_PARAMS[RUN_EEG_PARAMS_LEN]     = { 0xFF, 6, 2, 0, 3 };
static const uint8_t RUN_GATED_PARAMS[RUN_GATED_PARAMS_LEN] = { 0, 0x90, 0x01, 0xE8, 0x03, 50, 0, 0 };

/* ── Harness ──────────────────────────────────────────────────────────────────── */

static int g_events_token;

static uint32_t       g_post_bits;
static np_hub_status_t g_pause_rc, g_resume_rc, g_panic_rc;
static bool           g_mid_lease;
static np_session_state_t g_mid_state;
static uint32_t       g_mid_elapsed[4];
static unsigned       g_mid_n;

static void fresh(void)
{
    memset(g_fit_uid0, 0, sizeof g_fit_uid0);
    memset(g_pst_on_ms, 0, sizeof g_pst_on_ms);
    memset(g_pst_ch_ms, 0, sizeof g_pst_ch_ms);
    g_ins_lit = 0U;
    memset(g_pst_flags, 0, sizeof g_pst_flags);
    g_fit_n = 0U;
    memset(g_fitting_stamp, 0xEE, sizeof g_fitting_stamp);
    g_fitting_stamp_calls = 0U;
    g_waits = g_waits_instant = 0U;
    g_mid_n = 0U;
    g_mid_lease = false;
    g_mid_state = NP_SESSION_IDLE;
    g_pause_rc = g_resume_rc = NP_HUB_OK;
    g_now_ms = RUN_T0_MS;
    g_script_n = 0U;
    g_runaway = false;
    g_event_bits = 0U;
    g_log_n = 0U;
    g_admits_sessions = true;
    g_tier = NP_TIER_T1;
    g_hw_version = 1U;
    g_verify_result = 0;
    memset(g_present, 0, sizeof g_present);
    memset(g_mods, 0, sizeof g_mods);
    for (unsigned i = 0U; i < NP_HUB_SLOT_MAX; i++) { g_control_rc[i] = NP_HUB_OK; }
    g_sock_rc = NP_HUB_OK;
    g_sock_unrestored = 0U;
    g_diverge_on_call = 0U;
    g_observe_calls = 0U;
    g_pause_limit_s = 0U;
    g_tdcs_ramp_ms = 0U;
    g_tdcs_on = false;
    g_panic_rc = NP_HUB_OK;
    memset(&g_end_uhdr, 0, sizeof g_end_uhdr);
    memset(&g_end_shdr, 0, sizeof g_end_shdr);
    g_grant_withdrawn = false;
    g_log_start_rc = NP_HUB_OK;
    g_mcu_mode = MCU_PROMPT;
    g_replies = 0U;
    g_sig_sent = false;
    g_sig_sent_reply = 0U;
    memset(g_signer_seen, 0, sizeof g_signer_seen);
    g_lease_held_at_end = g_lease_held_at_flush = g_lease_held_at_cons = false;
    g_cons_mask = 0U;
    (void)g_unused_decl;
    np_runner_init((EventGroupHandle_t)&g_events_token);
}

/* Load a protocol and run it, as task_hub_control does: a load posts the start event, the task consumes it, then runs. */
static np_hub_status_t load_and_run(blob_t *b)
{
    const size_t len = blob_finish(b);
    const np_hub_status_t rc = np_runner_load(b->buf, len, &g_taken);
    check(rc == NP_HUB_OK, "setup: the protocol loads");
    g_event_bits &= ~NP_EV_SESSION_START;
    return np_runner_run();
}

/* The session time of the first logged event of this kind and `a`, or UINT32_MAX. */
static uint32_t when_a(run_ev_kind_t kind, uint32_t a, unsigned n)
{
    const int i = find_a(kind, a, n);
    return i < 0 ? UINT32_MAX : g_log[i].at_ms;
}

static bool within(uint32_t t, uint32_t lo, uint32_t slack) { return t != UINT32_MAX && t >= lo && t <= lo + slack; }

#define RUN_SLACK_MS NP_RUNNER_TICK_MS

/* A session of two commands, the common case: EEG from 0 for 4 s, the goggles from 1 s for 2 s, ending at 6 s. (EEG is passive and the
 * goggles are safety-MCU gated; audio is not gated either, NP_SAFETY_EN_AUDIO is 0.) */
static void two_command_session(blob_t *b)
{
    blob_begin(b, 6000U);
    blob_slot(b, NP_MOD_EEG, NP_HUB_SLOT_EEG, 0U, 4000U, RUN_EEG_PARAMS, RUN_EEG_PARAMS_LEN);
    blob_slot(b, NP_MOD_VISUAL, NP_HUB_SLOT_VISUAL, 1000U, 2000U, RUN_GATED_PARAMS, RUN_GATED_PARAMS_LEN);
    module_present(NP_HUB_SLOT_EEG);
    module_present(NP_HUB_SLOT_VISUAL);
}

/* ── Tests ────────────────────────────────────────────────────────────────────── */

/* @verifies SWR-HV-03#c */
static void test_the_fitting_is_given_the_stamp_of_the_descriptor_being_run(void)
{
    /* An owner set over release 1.0: whatever bytes the signed descriptor carries are what the record is built from. */
    fresh();
    blob_t b;
    two_command_session(&b);
    uint8_t want[NP_HUB_PROTO_RULES_STAMP_LEN];
    want[0] = 2U; want[1] = 1U; want[2] = 0U;
    for (size_t k = 3U; k < sizeof want; k++) { want[k] = (uint8_t)(0x40U + k); }
    memcpy(b.buf + 68, want, sizeof want);
    (void)load_and_run(&b);
    check(g_fitting_stamp_calls == 1U && memcmp(g_fitting_stamp, want, sizeof want) == 0,
          "stamp: the fitting is built from the stamp of the descriptor being run, unchanged");

    /* A descriptor that states nothing: the record gets zeros, origin 0, never an invented version. */
    fresh();
    two_command_session(&b);
    (void)load_and_run(&b);
    uint8_t zeros[NP_HUB_PROTO_RULES_STAMP_LEN] = { 0 };
    check(g_fitting_stamp_calls == 1U && memcmp(g_fitting_stamp, zeros, sizeof zeros) == 0,
          "stamp: a descriptor that states no rules reaches the record as not stated (origin 0, zeros)");
}

/* @verifies REQ-FWHUB-39 */
static void test_a_session_runs_to_its_duration_and_completes(void)
{
    fresh();
    blob_t b;
    two_command_session(&b);
    const np_hub_status_t rc = load_and_run(&b);

    check(rc == NP_HUB_OK, "complete: the run returns OK");
    check(np_runner_get_state() == NP_SESSION_COMPLETE, "complete: the final state is COMPLETE");
    check(!g_runaway, "complete: the loop ended by itself");
    check(g_end_uhdr.abort_reason == NP_ABORT_NONE,
          "complete: no abort reason in the UHDR record");

    check(within(when_a(RUN_EV_CONTROL, NP_HUB_SLOT_EEG, 0), 0U, RUN_SLACK_MS), "complete: EEG starts at its start time");
    check(within(when_a(RUN_EV_CONTROL, NP_HUB_SLOT_VISUAL, 0), 1000U, RUN_SLACK_MS), "complete: the goggles start at 1 s");
    check(within(when_a(RUN_EV_CONTROL, NP_HUB_SLOT_VISUAL, 1), 3000U, RUN_SLACK_MS),
          "complete: the goggles' implicit stop comes at start + duration");
    check(within(when_a(RUN_EV_CONTROL, NP_HUB_SLOT_EEG, 1), 4000U, RUN_SLACK_MS), "complete: EEG's implicit stop comes at 4 s");

    check(count_of(RUN_EV_ENABLE) == 1U && find_a(RUN_EV_ENABLE, NP_SAFETY_EN_VISUAL, 0) >= 0,
          "complete: only the goggles ask the safety MCU for an enable (EEG is passive)");
    check(within(when_a(RUN_EV_ENABLE, NP_SAFETY_EN_VISUAL, 0), 1000U, RUN_SLACK_MS)
          && within(when_a(RUN_EV_DISABLE, NP_SAFETY_EN_VISUAL, 0), 3000U, RUN_SLACK_MS),
          "complete: the enable is requested at the start and withdrawn at the stop");

    check(count_of(RUN_EV_LOG_CMD) == 2U && g_log[first_of(RUN_EV_LOG_CMD)].b == 1U, "complete: both commands logged, accepted");
    check(g_end_uhdr.mods_active_mask == ((1U << NP_MOD_EEG) | (1U << NP_MOD_VISUAL)),
          "complete: the delivered mask names EEG and the goggles");
    check(g_cons_mask == g_end_uhdr.mods_active_mask, "complete: the consumables hear the same mask");
    check(count_of(RUN_EV_LOG_END) == 1U && count_of(RUN_EV_FLUSH) == 1U && count_of(RUN_EV_CONS_END) == 1U,
          "complete: the session is closed, flushed and counted once");
}

static void do_pause_now(void);
static void do_resume_now(void);

/* @verifies REQ-FWHUB-93#b */
static void test_the_module_totals_open_with_what_is_fitted_and_follow_each_drive(void)
{
    fresh();
    blob_t b;
    two_command_session(&b);
    g_fit_n = 3U;                       /* three sockets: two fitted tiles and an empty one */
    g_fit_uid0[0] = 0xA1U;
    g_fit_uid0[2] = 0xA3U;
    g_pst_on_ms[2] = 2500U;             /* only the second tile was driven, for 2.5 s */
    (void)load_and_run(&b);

    const int begin = first_of(RUN_EV_MU_BEGIN);
    check(count_of(RUN_EV_MU_BEGIN) == 1U && begin > first_of(RUN_EV_LOG_FITTING) && begin < first_of(RUN_EV_CONTROL),
          "totals: the session's totals open once, after the fitting and before any command");
    check(find_a(RUN_EV_MU_PRESENT, NP_MU_KEY_UID, 0) >= 0 && g_log[find_a(RUN_EV_MU_PRESENT, NP_MU_KEY_UID, 0)].b == 0xA1U
          && g_log[find_a(RUN_EV_MU_PRESENT, NP_MU_KEY_UID, 1)].b == 0xA3U && find_a(RUN_EV_MU_PRESENT, NP_MU_KEY_UID, 2) < 0,
          "totals: each fitted tile is present by its UID; the empty socket is not");
    check(find_a(RUN_EV_MU_PRESENT, NP_MU_KEY_PORT, 0) >= 0 && find_a(RUN_EV_MU_PRESENT, NP_MU_KEY_PORT, 1) >= 0
          && find_a(RUN_EV_MU_PRESENT, NP_MU_KEY_PORT, 2) < 0,
          "totals: each fitted accessory is present by its port");
    check(within(when_a(RUN_EV_MU_ON, NP_HUB_SLOT_EEG, 0), 0U, RUN_SLACK_MS)
          && within(when_a(RUN_EV_MU_OFF, NP_HUB_SLOT_EEG, 0), 4000U, RUN_SLACK_MS),
          "totals: EEG's drive time runs from its start to its implicit stop");
    check(within(when_a(RUN_EV_MU_ON, NP_HUB_SLOT_VISUAL, 0), 1000U, RUN_SLACK_MS)
          && within(when_a(RUN_EV_MU_OFF, NP_HUB_SLOT_VISUAL, 0), 3000U, RUN_SLACK_MS),
          "totals: the goggles' drive time runs from 1 s to 3 s");
    const int used = find_a(RUN_EV_MU_USED, 0xA3U, 0);
    check(used >= 0 && g_log[used].b == 2500U && find_a(RUN_EV_MU_USED, 0xA1U, 0) < 0,
          "totals: the driven tile adds the dose meter's drive time; the undriven tile adds none");
    const int end = first_of(RUN_EV_MU_END);
    check(count_of(RUN_EV_MU_END) == 1U && end > first_of(RUN_EV_CONS_END) && used < end,
          "totals: they are committed once, at session end, after the tiles' time is added");
    check(within(g_log[end].a, 6000U, RUN_SLACK_MS), "totals: with the length the session ran");
}

/* @verifies REQ-FWHUB-100#d */
static void test_a_session_end_asks_for_the_working_environment_record_to_be_written(void)
{
    fresh();
    blob_t b;
    two_command_session(&b);
    (void)load_and_run(&b);
    const int end = first_of(RUN_EV_MU_END);
    const int wenv = first_of(RUN_EV_WENV_COMMIT);
    check(count_of(RUN_EV_WENV_COMMIT) == 1U && wenv > end,
          "work env: a session end asks once, after the module totals, for the band totals to be written");
}

/* @verifies REQ-FWHUB-93#f */
static void test_a_driven_tile_adds_its_throttle_and_no_dose(void)
{
    fresh();
    blob_t b;
    two_command_session(&b);
    g_fit_n = 3U;
    g_fit_uid0[0] = 0xA1U;
    g_fit_uid0[1] = 0xA2U;
    g_fit_uid0[2] = 0xA3U;
    g_pst_on_ms[1] = 1000U;
    g_pst_on_ms[2] = 2500U;
    g_pst_flags[2] = NP_PST_FLAG_THROTTLED;
    (void)load_and_run(&b);

    check(find_a(RUN_EV_MU_THROTTLE, 0xA3U, 0) >= 0 && find_a(RUN_EV_MU_THROTTLE, 0xA3U, 1) < 0
          && find_a(RUN_EV_MU_THROTTLE, 0xA2U, 0) < 0,
          "throttle: the tile whose throttle tripped adds one; the other adds none");
    const int end = first_of(RUN_EV_MU_END);
    check(find_a(RUN_EV_MU_THROTTLE, 0xA3U, 0) < end, "throttle: added before the one commit at session end");
}

/* @verifies REQ-FWHUB-93#j */
static void test_each_tile_channel_adds_the_time_it_was_lit(void)
{
    fresh();
    blob_t b;
    two_command_session(&b);
    g_fit_n = 3U;
    g_fit_uid0[0] = 0xA1U;
    g_fit_uid0[1] = 0xA2U;
    g_fit_uid0[2] = 0xA3U;
    g_pst_on_ms[1] = 1000U;
    g_pst_ch_ms[1][0] = 1000U; g_pst_ch_ms[1][1] = 400U;   /* 660 nm all along, 808 nm for part */
    g_pst_on_ms[2] = 2500U;
    g_pst_ch_ms[2][2] = 2500U;                              /* 1064 nm only */
    (void)load_and_run(&b);

    const int a0 = find_a(RUN_EV_MU_CHANNEL, 0xA2U | (0U << 8), 0);
    const int a1 = find_a(RUN_EV_MU_CHANNEL, 0xA2U | (1U << 8), 0);
    const int c2 = find_a(RUN_EV_MU_CHANNEL, 0xA3U | (2U << 8), 0);
    check(a0 >= 0 && g_log[a0].b == 1000U && a1 >= 0 && g_log[a1].b == 400U && c2 >= 0 && g_log[c2].b == 2500U,
          "channels: each lit wavelength of each driven tile adds the time it was lit");
    check(find_a(RUN_EV_MU_CHANNEL, 0xA2U | (2U << 8), 0) < 0 && find_a(RUN_EV_MU_CHANNEL, 0xA3U | (0U << 8), 0) < 0,
          "channels: a wavelength that was never lit adds nothing, so it counts no session");
    check(find_a(RUN_EV_MU_CHANNEL, 0xA1U, 0) < 0, "channels: a tile the dose meter did not track adds none");
    const int end = first_of(RUN_EV_MU_END);
    check(a0 < end && a1 < end && c2 < end, "channels: added before the one commit at session end");
    const int gog = find_a(RUN_EV_MU_ON, NP_HUB_SLOT_VISUAL, 0);
    check(gog >= 0 && (g_log[gog].b >> 8) == 0U,
          "channels: the goggles count no channel, because what their zone bits drive is not known (OI-FWHUB-35)");
}

/* @verifies REQ-FWHUB-93#j */
static void test_the_intranasal_probe_reports_the_channels_its_driver_lit(void)
{
    static const uint8_t INS_PARAMS[5] = { 0U /* bilateral */, 1U, 0x20U, 10U, 0U /* no 808 nm */ };
    fresh();
    blob_t b;
    blob_begin(&b, 4000U);
    blob_slot(&b, NP_MOD_INTRANASAL, NP_HUB_SLOT_INTRANASAL, 0U, 3000U, INS_PARAMS, sizeof INS_PARAMS);
    module_present(NP_HUB_SLOT_INTRANASAL);
    g_ins_lit = 0x05U;                      /* left 660 and right 660, as the driver reports them */
    (void)load_and_run(&b);

    const int on = find_a(RUN_EV_MU_ON, NP_HUB_SLOT_INTRANASAL, 0);
    check(on >= 0 && (g_log[on].b & 0xFFU) == (uint32_t)NP_MOD_INTRANASAL && (g_log[on].b >> 8) == 0x05U,
          "channels: the probe's drive opens the channels its driver says it lit");
}

/* @verifies REQ-FWHUB-93#b */
static void test_a_pause_stops_a_module_drive_time(void)
{
    fresh();
    blob_t b;
    blob_begin(&b, 10000U);
    blob_slot(&b, NP_MOD_VISUAL, NP_HUB_SLOT_VISUAL, 0U, 8000U, RUN_GATED_PARAMS, RUN_GATED_PARAMS_LEN);
    module_present(NP_HUB_SLOT_VISUAL);
    script_at(2000U, do_pause_now);
    script_at(4000U, do_resume_now);
    (void)load_and_run(&b);

    const int pause_at = find_a(RUN_EV_LOG_PAUSE, 1U, 0);
    const int off = find_a(RUN_EV_MU_OFF, NP_HUB_SLOT_VISUAL, 0);
    check(pause_at >= 0 && off >= 0 && g_log[off].at_ms <= g_log[pause_at].at_ms + RUN_SLACK_MS,
          "pause: the goggles' drive time stops when the pause begins");
    check(find_a(RUN_EV_MU_ON, NP_HUB_SLOT_VISUAL, 1) > off, "pause: and starts again with the resume");
}

/* @verifies REQ-FWHUB-84#b */
static void test_session_end_wipes_the_protocol_and_the_records(void)
{
    fresh();
    blob_t b;
    two_command_session(&b);
    const np_runner_ctx_t *ctx = np_runner_test_ctx();
    const size_t len = blob_finish(&b);
    check(np_runner_load(b.buf, len, &g_taken) == NP_HUB_OK && ctx->desc.cmd_count == 2U,
          "wipe: the loaded descriptor holds the protocol's commands");
    g_event_bits &= ~NP_EV_SESSION_START;
    (void)np_runner_run();

    check(g_end_uhdr.mods_active_mask == ((1U << NP_MOD_EEG) | (1U << NP_MOD_VISUAL)),
          "wipe: the session-end record was written from the context before the clear");

    np_session_desc_t d = ctx->desc;
    check(d.duration_ms == 6000U, "wipe: the authored length is kept, for the progress frame");
    d.duration_ms = 0U;
    const uint8_t *db = (const uint8_t *)&d;
    bool zero = true;
    for (size_t i = 0; i < sizeof d; i++) { if (db[i] != 0U) { zero = false; break; } }
    check(zero, "wipe: every other byte of the parsed protocol is zero after the session");

    const uint8_t *ub = (const uint8_t *)&ctx->uhdr;
    const uint8_t *sb = (const uint8_t *)&ctx->shdr;
    bool rec_zero = true;
    for (size_t i = 0; i < sizeof ctx->uhdr; i++) { if (ub[i] != 0U) { rec_zero = false; } }
    for (size_t i = 0; i < sizeof ctx->shdr; i++) { if (sb[i] != 0U) { rec_zero = false; } }
    check(rec_zero, "wipe: the session's UHDR and SHDR records are zero after the session");

    uint8_t frame[NP_PROGRESS_LEN];
    np_runner_progress(frame);   /* np_progress_build is a double here: it keeps what the runner gave it */
    check(g_progress.state == NP_SESSION_COMPLETE && g_progress.total_ms == 6000U &&
          g_progress.elapsed_ms >= 6000U,
          "wipe: the progress frame is still given the end state, the length run and the authored length");
}

/* @verifies REQ-FWHUB-40 SWR-HV-02 */
static void test_the_session_start_record_and_the_fitting_come_before_any_command(void)
{
    fresh();
    blob_t b;
    two_command_session(&b);
    (void)load_and_run(&b);

    const int start = first_of(RUN_EV_LOG_START);
    const int fitting = first_of(RUN_EV_LOG_FITTING);
    const int cmd = first_of(RUN_EV_LOG_CMD);
    const int ctl = first_of(RUN_EV_CONTROL);
    check(start >= 0 && fitting > start, "start: the session-start record, then the fitting");
    check(cmd > fitting && ctl > fitting, "start: no command is logged or dispatched before the fitting is written");
    check(count_of(RUN_EV_LOG_START) == 1U && count_of(RUN_EV_LOG_FITTING) == 1U, "start: each is written once");
}

/* @verifies REQ-FWHUB-39 */
static void test_a_refused_command_is_logged_refused_and_not_counted_delivered(void)
{
    fresh();
    blob_t b;
    two_command_session(&b);
    g_control_rc[NP_HUB_SLOT_VISUAL] = NP_HUB_ERR_MOD_FAULT;
    const np_hub_status_t rc = load_and_run(&b);

    const int audio = find_a(RUN_EV_LOG_CMD, NP_HUB_SLOT_VISUAL, 0);
    check(audio >= 0 && g_log[audio].b == 0U, "refused: the goggle command is logged, marked refused");
    check(find_a(RUN_EV_ENABLE, NP_SAFETY_EN_VISUAL, 0) < 0, "refused: no enable is requested for a command the module refused");
    check(g_end_uhdr.mods_active_mask == (1U << NP_MOD_EEG), "refused: only EEG is in the delivered mask");
    check(g_end_uhdr.abort_reason == NP_ABORT_MOD_FAULT, "refused: the session records the module fault");
    check(within(when_a(RUN_EV_CONTROL, NP_HUB_SLOT_EEG, 1), 4000U, RUN_SLACK_MS),
          "refused: the session carries on, and EEG still stops on time");
    check(first_of(RUN_EV_DISABLE_ALL) >= 0 && within(g_log[first_of(RUN_EV_DISABLE_ALL)].at_ms, 6000U, RUN_SLACK_MS),
          "refused: and runs to its duration before it shuts down");
    check(rc == NP_HUB_ERR_SAFETY_FAULT && np_runner_get_state() == NP_SESSION_FAULT,
          "refused: it ends as a FAULT, since a reason was recorded");
}


/* @verifies REQ-FWHUB-77#d */
static void test_a_device_local_driver_status_is_never_written_to_the_shdr_fault_log(void)
{
    /* The goggles', probe's and clip's own checks now return their own statuses (REQ-FWHUB-77 a to c).  A slot-addressed command that a
     * module refuses is recorded as the one generic module fault; the status itself reaches the caller and never the SHDR device-health
     * log, so a closed eye or a lost contact is not recorded against the device (CLAUDE.md section 5.1). */
    const np_hub_status_t codes[] = {
        NP_HUB_ERR_PPX_HALT, NP_HUB_ERR_PPX_BLIND, NP_HUB_ERR_GOGGLE_LIFT_UNARMED, NP_HUB_ERR_GOGGLES_NOT_SEATED,
        NP_HUB_ERR_EYE_NOT_OPEN, NP_HUB_ERR_MPE_CHECK, NP_HUB_ERR_SLEEVE_NOT_AUTH, NP_HUB_ERR_CONTACT_NOT_CONFIRMED,
    };
    int leaked = 0, generic = 1;
    for (size_t k = 0U; k < sizeof codes / sizeof codes[0]; k++) {
        fresh();
        blob_t b;
        two_command_session(&b);
        g_control_rc[NP_HUB_SLOT_VISUAL] = codes[k];
        (void)load_and_run(&b);
        for (unsigned i = 0U; i < g_log_n; i++) {
            if (g_log[i].kind == RUN_EV_SHDR_FAULT && g_log[i].b == (uint32_t)(uint8_t)(-codes[k])) { leaked++; }
        }
        if (g_end_uhdr.abort_reason != NP_ABORT_MOD_FAULT) { generic = 0; }
    }
    check(leaked == 0, "shdr: no device-local driver status is written to the SHDR fault log with its own code");
    check(generic, "shdr: each is recorded as the one generic module fault");
}


/* ── More scripted moments ────────────────────────────────────────────────────── */


static void post_bits(void)           { xEventGroupSetBits((EventGroupHandle_t)&g_events_token, g_post_bits); }
static void post_abort_user(void)     { np_runner_abort(NP_ABORT_USER); }
static void post_abort_seizure(void)  { np_runner_abort(NP_ABORT_EEG_SEIZURE); }
static void do_pause_now(void)        { g_pause_rc = np_runner_pause(); }
static void do_resume_now(void)       { g_resume_rc = np_runner_resume(); }
static void try_resume_now(void)      { g_resume_rc = np_runner_resume(); }
static np_hub_status_t g_resume_rc_first;
static void try_resume_first(void)    { g_resume_rc_first = np_runner_resume(); }
static void do_panic_now(void)        { g_panic_rc = np_runner_panic(); }
static void do_halt_discharge_now(void) { g_panic_rc = np_runner_halt(NP_HOLD_DETECTOR_DISCHARGE); }
static void do_halt_blind_now(void)     { g_panic_rc = np_runner_halt(NP_HOLD_DETECTOR_BLIND); }

static void look_midrun(void)
{
    g_mid_lease = np_lease_held();
    g_mid_state = np_runner_get_state();
    if (g_mid_n < 4U) { g_mid_elapsed[g_mid_n++] = np_runner_elapsed_ms(); }
}

/* One long EEG command, for the tests that end a session early. */
static void long_session(blob_t *b, uint32_t duration_ms)
{
    blob_begin(b, duration_ms);
    blob_slot(b, NP_MOD_EEG, NP_HUB_SLOT_EEG, 0U, duration_ms, RUN_EEG_PARAMS, RUN_EEG_PARAMS_LEN);
    module_present(NP_HUB_SLOT_EEG);
}

typedef struct {
    uint32_t           bits;
    np_abort_reason_t  expect;
    const char        *name;
} abort_case_t;

/* @verifies REQ-FWHUB-12 */
static void test_each_stop_event_ends_the_session_with_its_own_reason_and_the_worst_wins(void)
{
    const uint32_t all = NP_EV_SESSION_ABORT | NP_EV_SAFETY_FAULT | NP_EV_THERMAL_FAULT | NP_EV_EEG_PPX | NP_EV_POWER_FAULT;
    const abort_case_t cases[] = {
        { NP_EV_SESSION_ABORT,                                   NP_ABORT_USER,       "user stop" },
        { NP_EV_POWER_FAULT,                                     NP_ABORT_POWER,      "power fault" },
        { NP_EV_EEG_PPX,                                         NP_ABORT_EEG_SEIZURE, "photoparoxysmal" },
        { NP_EV_THERMAL_FAULT,                                   NP_ABORT_THERMAL,    "thermal" },
        { NP_EV_SAFETY_FAULT,                                    NP_ABORT_SAFETY_MCU, "safety MCU" },
        { NP_EV_SESSION_ABORT | NP_EV_POWER_FAULT,               NP_ABORT_POWER,      "power outranks a user stop" },
        { NP_EV_POWER_FAULT | NP_EV_EEG_PPX | NP_EV_SESSION_ABORT, NP_ABORT_EEG_SEIZURE, "seizure outranks power" },
        { all & ~NP_EV_SAFETY_FAULT,                             NP_ABORT_THERMAL,    "thermal outranks seizure" },
        { all,                                                   NP_ABORT_SAFETY_MCU, "safety MCU outranks all" },
    };
    for (size_t i = 0U; i < sizeof cases / sizeof cases[0]; i++) {
        fresh();
        blob_t b;
        long_session(&b, 60000U);
        g_post_bits = cases[i].bits;
        script_at(300U, post_bits);
        const np_hub_status_t rc = load_and_run(&b);
        char name[128];
        snprintf(name, sizeof name, "reasons: %s: recorded in the UHDR record", cases[i].name);
        check(g_end_uhdr.abort_reason == cases[i].expect, name);
        /* REQ-FWHUB-85: a stop by the person is not a fault (NP_HUB_ERR_STOPPED, no red indicator); every fault reason
         * is.  The state stays FAULT for both (OI-PRIV-37 records that as undecided). */
        const np_hub_status_t want = (cases[i].expect == NP_ABORT_USER) ? NP_HUB_ERR_STOPPED : NP_HUB_ERR_SAFETY_FAULT;
        snprintf(name, sizeof name, "reasons: %s: the run reports %s and ends FAULT", cases[i].name,
                 want == NP_HUB_ERR_STOPPED ? "a stop, not a fault," : "a fault");
        check(rc == want && np_runner_get_state() == NP_SESSION_FAULT, name);
        snprintf(name, sizeof name, "reasons: %s: it ended early and shut down once", cases[i].name);
        check(count_of(RUN_EV_DISABLE_ALL) == 1U && !g_runaway && g_log[first_of(RUN_EV_DISABLE_ALL)].at_ms < 60000U, name);
    }
}

/* @verifies REQ-FWHUB-85#a,b */
static void test_only_a_stop_and_a_pause_timeout_end_without_a_fault_status(void)
{
    /* The closed list: every reason in np_abort_reason_t, so a reason added later is caught here as a fault until
     * someone decides it is not. */
    check(np_runner_end_status(NP_ABORT_NONE) == NP_HUB_OK, "end status: a completed session is OK");
    check(np_runner_end_status(NP_ABORT_USER) == NP_HUB_ERR_STOPPED, "end status: a stop by the person is STOPPED, not a fault");
    check(np_runner_end_status(NP_ABORT_PAUSE_TIMEOUT) == NP_HUB_ERR_STOPPED, "end status: a pause timeout is STOPPED, not a fault");
    const np_abort_reason_t faults[] = { NP_ABORT_SAFETY_MCU, NP_ABORT_WATCHDOG, NP_ABORT_THERMAL, NP_ABORT_POWER,
                                         NP_ABORT_EEG_SEIZURE, NP_ABORT_MOD_FAULT, NP_ABORT_LOG_FAIL, (np_abort_reason_t)10,
                                         (np_abort_reason_t)0xFF };
    for (size_t i = 0U; i < sizeof faults / sizeof faults[0]; i++) {
        char name[96];
        snprintf(name, sizeof name, "end status: abort reason %u is a fault", (unsigned)faults[i]);
        check(np_runner_end_status(faults[i]) == NP_HUB_ERR_SAFETY_FAULT, name);
    }
}

/* @verifies REQ-FWHUB-12 */
static void test_an_abort_keeps_the_reason_it_was_given(void)
{
    /* np_mod_visual_ppx_halt() calls np_runner_abort(NP_ABORT_EEG_SEIZURE): the halt that stops the goggles on a
     * photoparoxysmal pattern.  The record must say so, not that the person stopped it. */
    fresh();
    blob_t b;
    long_session(&b, 60000U);
    script_at(300U, post_abort_seizure);
    (void)load_and_run(&b);
    check(g_end_uhdr.abort_reason == NP_ABORT_EEG_SEIZURE,
          "abort: np_runner_abort(EEG_SEIZURE) is recorded as a seizure halt, not as a user stop");

    fresh();
    long_session(&b, 60000U);
    script_at(300U, post_abort_user);
    (void)load_and_run(&b);
    check(g_end_uhdr.abort_reason == NP_ABORT_USER,
          "abort: np_runner_abort(USER) is recorded as a user stop");
}

/* A grant the safety MCU takes away, and a channel the cervical driver stops, set the same moment-free bit. */
static void post_grant_withdrawn(void) { g_grant_withdrawn = true; }
static void post_early_stop(void)      { np_runner_note_early_stop(); }

/* @verifies REQ-FWHUB-89#c */
static void test_shdr_learns_that_a_session_stopped_early_and_never_why(void)
{
    blob_t b;

    fresh();
    two_command_session(&b);
    (void)load_and_run(&b);
    check(g_end_shdr.stopped_early == 0U, "stopped early: a session that runs to its end leaves the flag 0");

    fresh();
    long_session(&b, 60000U);
    script_at(300U, post_abort_user);
    (void)load_and_run(&b);
    const uint8_t by_user = g_end_shdr.stopped_early;
    fresh();
    long_session(&b, 60000U);
    script_at(300U, post_abort_seizure);
    (void)load_and_run(&b);
    const uint8_t by_halt = g_end_shdr.stopped_early;
    check(by_user == 1U && by_halt == 1U, "stopped early: an abort sets it, a person's stop and a halt alike");

    fresh();
    two_command_session(&b);
    script_at(1500U, post_grant_withdrawn);
    (void)load_and_run(&b);
    check(np_runner_get_state() == NP_SESSION_COMPLETE && g_end_shdr.stopped_early == 1U,
          "stopped early: a grant the safety MCU withdrew sets it though the session ran to its end");

    fresh();
    two_command_session(&b);
    script_at(1500U, post_early_stop);
    (void)load_and_run(&b);
    check(g_end_shdr.stopped_early == 1U,
          "stopped early: a channel stopped by its driver (a cervical VNS fault, any reason) sets it");

    fresh();
    g_grant_withdrawn = true;            /* left over from before this session */
    two_command_session(&b);
    (void)load_and_run(&b);
    check(g_end_shdr.stopped_early == 0U, "stopped early: a withdrawal from before the session does not count");

    fresh();
    two_command_session(&b);
    script_at(1500U, post_early_stop);
    (void)load_and_run(&b);
    fresh();
    two_command_session(&b);
    (void)load_and_run(&b);
    check(g_end_shdr.stopped_early == 0U, "stopped early: the flag does not carry into the next session");
}

/* @verifies SWR-SS-06 SWR-SS-05 */
static void test_a_stop_or_a_pause_is_acted_on_when_it_is_posted_not_when_the_sleep_would_have_ended(void)
{
    /* The loop waits on the event group, so a stop bit ends its sleep.  No requirement states a latency: this pins that
     * the sleep, up to NP_RUNNER_TELEM_INTERVAL_MS long, is not what a stop waits for. */
    const uint32_t bits[] = { NP_EV_SESSION_ABORT, NP_EV_SAFETY_FAULT, NP_EV_THERMAL_FAULT, NP_EV_EEG_PPX, NP_EV_POWER_FAULT };
    for (unsigned i = 0U; i < sizeof bits / sizeof bits[0]; i++) {
        fresh();
        blob_t b;
        long_session(&b, 60000U);
        g_post_bits = bits[i];
        script_at(300U, post_bits);
        (void)load_and_run(&b);
        const int dis = first_of(RUN_EV_DISABLE_ALL);
        check(dis >= 0 && g_log[dis].at_ms == 300U, "stop: every stop bit is acted on at the moment it is posted");
        check(np_runner_get_state() == NP_SESSION_FAULT, "stop: and the session has ended");
    }

    fresh();
    blob_t b;
    long_session(&b, 60000U);
    script_at(300U, post_abort_user);
    (void)load_and_run(&b);
    check(g_log[first_of(RUN_EV_DISABLE_ALL)].at_ms == 300U, "stop: np_runner_abort is acted on at the moment it is called");

    fresh();
    long_session(&b, 60000U);
    script_at(2300U, do_pause_now);
    script_at(2800U, do_resume_now);
    (void)load_and_run(&b);
    const int pause_at = find_a(RUN_EV_LOG_PAUSE, 1U, 0);
    check(pause_at >= 0 && g_log[pause_at].at_ms == 2300U, "pause: a pause request is acted on at the moment it is made");
}

/* @verifies SWR-SS-06 */
static void test_waiting_on_the_event_group_does_not_spin(void)
{
    /* A wait that returns with no time passing, again and again, is a loop that burns the CPU: it happens if a bit the
     * loop does not consume is named in the wait.  A session that runs to its end, with a pause in the middle, has none. */
    fresh();
    blob_t b;
    long_session(&b, 8000U);
    script_at(1000U, do_pause_now);
    script_at(3000U, do_resume_now);
    (void)load_and_run(&b);
    check(g_waits > 0U, "spin: the loop waits on the event group");
    check(g_waits_instant == 0U, "spin: and no wait of a whole session returned with no time passing");
}

/* @verifies REQ-FWHUB-63 */
static void test_shutdown_drops_the_enables_first_then_stops_the_modules_then_waits_then_records(void)
{
    fresh();
    blob_t b;
    two_command_session(&b);
    module_present(NP_HUB_SLOT_VNS_HRV);     /* present but never commanded: it is stopped too */
    script_at(500U, post_abort_user);
    (void)load_and_run(&b);

    const int dis = first_of(RUN_EV_DISABLE_ALL);
    const int sock = first_of(RUN_EV_SOCK_STOP_ALL);
    const int end = first_of(RUN_EV_LOG_END);
    check(dis >= 0 && sock > dis && end > sock, "shutdown: enables dropped, then the sockets stopped, then the record closed");
    int stops_between = 0;
    bool all_stopped_after_cut = true;
    for (int i = 0; i < (int)g_log_n; i++) {
        if (g_log[i].kind == RUN_EV_CONTROL && g_log[i].b == 0U && i > dis) { stops_between++; }
        if (g_log[i].kind == RUN_EV_CONTROL && g_log[i].b == 0U && i < dis) { all_stopped_after_cut = false; }
    }
    check(all_stopped_after_cut, "shutdown: no module is stopped before the enables are dropped (decision D-13)");
    check(stops_between >= 3, "shutdown: every present module is told to stop, commanded or not");
    check(find_a(RUN_EV_CONTROL, NP_HUB_SLOT_VNS_HRV, 0) > dis, "shutdown: including one that was never commanded");
    check(g_log[end].at_ms >= g_log[sock].at_ms + NP_RUNNER_SHUTDOWN_MS,
          "shutdown: the modules get NP_RUNNER_SHUTDOWN_MS to ramp down before the record is closed");
    const int flush = first_of(RUN_EV_FLUSH);
    const int cons = first_of(RUN_EV_CONS_END);
    check(end < flush && flush < cons, "shutdown: the record is closed, flushed, then the consumables are counted");
    check(last_of(RUN_EV_PROGRESS) > cons, "shutdown: the app is told the end state last");
}

/* @verifies REQ-FWHUB-03 */
static void test_the_lease_is_held_for_the_whole_run_and_released_after_the_final_state(void)
{
    fresh();
    blob_t b;
    two_command_session(&b);
    script_at(2500U, look_midrun);
    (void)load_and_run(&b);

    check(g_mid_lease && g_mid_state == NP_SESSION_RUNNING, "lease: held while the session runs");
    check(g_lease_held_at_end && g_lease_held_at_flush && g_lease_held_at_cons,
          "lease: still held while the record is closed, flushed and the consumables counted");
    check(!np_lease_held() && np_runner_get_state() == NP_SESSION_COMPLETE, "lease: released once the final state is set");
    blob_t again;
    two_command_session(&again);
    check(np_runner_load(again.buf, blob_finish(&again), &g_taken) == NP_HUB_OK, "lease: the next protocol loads");
}

/* @verifies SWR-SS-07 */
static void test_the_length_a_session_ran_is_the_running_time_in_the_records_and_to_the_app(void)
{
    fresh();
    blob_t b;
    two_command_session(&b);
    script_at(2500U, look_midrun);
    (void)load_and_run(&b);
    check(g_mid_n == 1U && g_mid_elapsed[0] == 2500U, "length: elapsed is the session's own time (the wall clock starts far from zero)");

    uint8_t frame[NP_PROGRESS_LEN];
    np_runner_progress(frame);
    check(g_progress.state == NP_SESSION_COMPLETE && g_progress.total_ms == 6000U, "length: the app is shown a finished 6 s session");
    check(g_progress.elapsed_ms == 6000U,
          "length: and the length it ran is 6 s, not the 6 s plus the shutdown wait");
    check(g_end_uhdr.duration_s == 6U, "length: the UHDR record states the same 6 s");
}

/* @verifies SWR-SS-05 */
static void test_pause_withdraws_the_enables_stops_the_clock_and_resume_redispatches(void)
{
    fresh();
    blob_t b;
    blob_begin(&b, 10000U);
    blob_slot(&b, NP_MOD_EEG, NP_HUB_SLOT_EEG, 0U, 10000U, RUN_EEG_PARAMS, RUN_EEG_PARAMS_LEN);
    blob_slot(&b, NP_MOD_VISUAL, NP_HUB_SLOT_VISUAL, 0U, 8000U, RUN_GATED_PARAMS, RUN_GATED_PARAMS_LEN);
    module_present(NP_HUB_SLOT_EEG);
    module_present(NP_HUB_SLOT_VISUAL);
    script_at(2000U, do_pause_now);
    script_at(3500U, look_midrun);
    script_at(4500U, look_midrun);
    script_at(6000U, do_resume_now);
    (void)load_and_run(&b);

    check(g_pause_rc == NP_HUB_OK && g_resume_rc == NP_HUB_OK, "pause: both requests are accepted");
    const int pause_at = find_a(RUN_EV_LOG_PAUSE, 1U, 0);
    const int resume_at = find_a(RUN_EV_LOG_PAUSE, 0U, 0);
    check(pause_at >= 0 && resume_at > pause_at, "pause: the pause and the resume are both logged, in order");
    check(g_mid_n == 2U && g_mid_state == NP_SESSION_PAUSED, "pause: the state is PAUSED in between");
    check(g_mid_elapsed[0] == g_mid_elapsed[1], "pause: the session clock stands still while paused");

    const uint32_t p = g_log[pause_at].at_ms;
    const uint32_t r = g_log[resume_at].at_ms;
    check(within(when_a(RUN_EV_CONTROL, NP_HUB_SLOT_VISUAL, 1), p, 0U) || when_a(RUN_EV_CONTROL, NP_HUB_SLOT_VISUAL, 1) <= p,
          "pause: the goggles are stopped when the pause begins");
    check(when_a(RUN_EV_DISABLE, NP_SAFETY_EN_VISUAL, 0) <= p, "pause: and their enable is withdrawn");
    check(find_a(RUN_EV_SOCK_PAUSE, 0, 0) < 0 ? count_of(RUN_EV_SOCK_PAUSE) == 1U : true, "pause: the lattice is paused");
    check(count_of(RUN_EV_SOCK_PAUSE) == 1U && count_of(RUN_EV_SOCK_RESUME) == 1U, "pause: the lattice is paused and resumed once each");
    check(when_a(RUN_EV_CONTROL, NP_HUB_SLOT_VISUAL, 2) >= r - RUN_SLACK_MS * 2U
          && find_a(RUN_EV_CONTROL, NP_HUB_SLOT_VISUAL, 2) >= 0,
          "pause: the resume dispatches the goggles' command again");
    check(find_a(RUN_EV_ENABLE, NP_SAFETY_EN_VISUAL, 1) >= 0, "pause: and asks for the enable again");
    /* The goggles' command ends 8 s into the PROTOCOL: paused time does not count. */
    const uint32_t paused_wall = r - p;
    const uint32_t stop2 = when_a(RUN_EV_CONTROL, NP_HUB_SLOT_VISUAL, 3);
    check(stop2 != UINT32_MAX && stop2 >= 8000U + paused_wall - RUN_SLACK_MS * 2U && stop2 <= 8000U + paused_wall + RUN_SLACK_MS * 2U,
          "pause: its stop still comes 8 s into the protocol, the paused time not counted");
    check(g_end_uhdr.mods_active_mask == ((1U << NP_MOD_EEG) | (1U << NP_MOD_VISUAL)), "pause: both modalities are in the delivered mask once");
}

/* @verifies SWR-SS-05 */
static void test_a_pause_that_outlasts_the_owners_limit_ends_the_session(void)
{
    fresh();
    blob_t b;
    long_session(&b, 60000U);
    g_pause_limit_s = 2U;
    script_at(1000U, do_pause_now);
    const np_hub_status_t rc = load_and_run(&b);
    const int pause_at = find_a(RUN_EV_LOG_PAUSE, 1U, 0);
    check(pause_at >= 0, "limit: the session paused");
    check(g_end_uhdr.abort_reason == NP_ABORT_PAUSE_TIMEOUT, "limit: it ended because the pause outlasted the limit");
    check(rc == NP_HUB_ERR_STOPPED && np_runner_get_state() == NP_SESSION_FAULT,
          "limit: and reports a stop, not a fault (REQ-FWHUB-85), in state FAULT");
    const uint32_t ended = g_log[first_of(RUN_EV_DISABLE_ALL)].at_ms;
    const uint32_t p = g_log[pause_at].at_ms;
    check(ended + RUN_SLACK_MS >= p + 2000U && ended <= p + 2000U + RUN_SLACK_MS * 2U, "limit: after the 2 s, measured from the start of the pause");

    fresh();
    long_session(&b, 20000U);
    g_pause_limit_s = 0U;
    script_at(1000U, do_pause_now);
    script_at(61000U, do_resume_now);
    const np_hub_status_t rc2 = load_and_run(&b);
    check(rc2 == NP_HUB_OK && g_end_uhdr.abort_reason == NP_ABORT_NONE, "limit: 0 is no limit: a minute paused, then resumed, completes");
}

/* @verifies SWR-SS-05 */
static void test_pause_and_resume_are_refused_in_the_wrong_state(void)
{
    fresh();
    check(np_runner_pause() == NP_HUB_ERR_NO_SESSION, "refuse: no pause with no session");
    check(np_runner_resume() == NP_HUB_ERR_NO_SESSION, "refuse: no resume with no session");
    blob_t b;
    long_session(&b, 5000U);
    script_at(500U, try_resume_now);        /* running, not paused */
    (void)load_and_run(&b);
    check(g_resume_rc == NP_HUB_ERR_NO_SESSION, "refuse: no resume while running");
    check(np_runner_pause() == NP_HUB_ERR_NO_SESSION, "refuse: no pause once the session has ended");
}

/* @verifies SWR-SS-05 */
static void test_a_session_stopped_while_paused_reports_the_time_it_was_running(void)
{
    fresh();
    blob_t b;
    long_session(&b, 60000U);
    script_at(2000U, do_pause_now);
    script_at(9000U, post_abort_user);
    (void)load_and_run(&b);
    const int pause_at = find_a(RUN_EV_LOG_PAUSE, 1U, 0);
    check(pause_at >= 0, "stopped paused: the session paused");
    const uint32_t ran_s = g_log[pause_at].at_ms / 1000U;
    check(g_end_uhdr.duration_s == ran_s,
          "stopped paused: the UHDR record reports the time it was running, not the seconds it sat paused or shut down");
    check(g_end_uhdr.abort_reason == NP_ABORT_USER, "stopped paused: and that the person stopped it");
}

/* @verifies REQ-FWHUB-41 */
static void test_a_delivery_divergence_is_flagged_once_to_shdr_with_its_own_code(void)
{
    fresh();
    blob_t b;
    two_command_session(&b);
    g_diverge_on_call = 3U;        /* the third reading: the first module's, at the second telemetry pass */
    (void)load_and_run(&b);
    unsigned flags = 0U;
    uint32_t at = 0U;
    for (unsigned i = 0U; i < g_log_n; i++) {
        if (g_log[i].kind == RUN_EV_SHDR_FAULT && g_log[i].b == NP_STIM_SHDR_EV_DELIVERY_DIVERGENCE) { flags++; at = g_log[i].at_ms; }
    }
    check(flags == 1U, "divergence: exactly one SHDR flag, with the divergence code");
    check(at == 2000U, "divergence: raised at the telemetry pass that saw it");
    check(count_of(RUN_EV_TELEM) >= 2U * 5U, "divergence: telemetry is taken from every present module once a second");
    check(g_observe_calls >= 10U, "divergence: and every reading is checked");
}

/* The runner's derived reply counts (np_session_runner.c), restated so a change to either is seen here. */
#define NP_SIG_REPLIES_TO_SEE_START_T 3U
#define NP_SIG_REPLIES_TO_VERDICT_T   2U

/* The BES session the signature tests run: it declares a waveform and a geometry, then requests an enable. */
static void bes_session(blob_t *b)
{
    blob_begin(b, 5000U);
    const uint8_t bes[8] = { NP_HW_V1_TES_SITE_F3, NP_HW_V1_TES_SITE_F4, 0x40, 0x9C, 0xE8, 0x03, 0, 0 };   /* F3-F4, 40 Hz, 1 mA, sinusoidal */
    blob_slot(b, NP_MOD_BES_TACS, NP_HUB_SLOT_BES_TACS, 0U, 3000U, bes, sizeof bes);
    module_present(NP_HUB_SLOT_BES_TACS);
}

static uint32_t at_of(int i) { return (i >= 0) ? g_log[i].at_ms : UINT32_MAX; }

/* @verifies REQ-FWHUB-18 */
static void test_the_session_signature_goes_to_the_safety_mcu_before_any_declaration_or_enable(void)
{
    fresh();
    blob_t b;
    bes_session(&b);
    const size_t len = blob_finish(&b);
    uint8_t digest[NP_SHA256_SIZE];
    np_sha256(b.buf, (uint32_t)(len - NP_HUB_PROTO_SIG_LEN), digest);
    check(np_runner_load(b.buf, len, &g_taken) == NP_HUB_OK, "signature: the protocol loads");
    g_event_bits &= ~NP_EV_SESSION_START;
    (void)np_runner_run();

    const int sig = first_of(RUN_EV_SEND_SIG);
    check(sig >= 0 && count_of(RUN_EV_SEND_SIG) == 1U, "signature: sent to the safety MCU once per session");
    check(sig < first_of(RUN_EV_GEOM_BES) && sig < first_of(RUN_EV_SEND_WAVE) && sig < first_of(RUN_EV_ENABLE),
          "signature: before the declarations (the MCU's session-start reset would wipe them) and before any enable");
    check(memcmp(g_sig_hash_seen, digest, sizeof digest) == 0,
          "signature: the hash is the SHA-256 of the signed portion, the message the app signed (OI-FWHUB-48)");
    check(memcmp(g_sig_seen, b.buf + len - NP_HUB_PROTO_SIG_LEN, NP_HUB_PROTO_SIG_LEN) == 0,
          "signature: and the signature is the descriptor's own");
    uint8_t paired[NP_ED25519_PUBKEY_SIZE];
    memset(paired, 0xA5, sizeof paired);   /* the one paired app's protocol key (the np_pairing_proto_keys stub) */
    check(memcmp(g_signer_seen, paired, sizeof paired) == 0,
          "signature: the signer named is the paired app's protocol key that verified the protocol (OI-FWHUB-49)");
    check(g_end_uhdr.abort_reason == NP_ABORT_NONE, "signature: a verified signature lets the session run to its end");
}

/* @verifies REQ-FWHUB-18 */
static void test_a_signature_the_safety_mcu_refuses_ends_the_session_with_nothing_requested(void)
{
    fresh();
    g_mcu_mode = MCU_REFUSES;
    blob_t b;
    bes_session(&b);
    (void)load_and_run(&b);
    check(first_of(RUN_EV_SEND_SIG) >= 0, "refused signature: it was sent");
    unsigned started = 0U;
    for (unsigned i = 0U; i < g_log_n; i++) { if (g_log[i].kind == RUN_EV_CONTROL && g_log[i].b != 0U) { started++; } }
    check(first_of(RUN_EV_ENABLE) < 0 && started == 0U, "refused signature: no enable is requested and no command is started");
    check(first_of(RUN_EV_SEND_WAVE) < 0 && first_of(RUN_EV_GEOM_BES) < 0, "refused signature: and nothing is declared");
    check(g_end_uhdr.abort_reason == NP_ABORT_SAFETY_MCU, "refused signature: the session ends as a safety-MCU fault");
}

/* @verifies REQ-FWHUB-124#b */
static void test_a_session_that_reaches_its_start_without_an_id_ends_before_anything_is_asked(void)
{
    fresh();
    g_log_start_rc = NP_HUB_ERR_NO_SESSION_ID;     /* the ID drawn at load named a file in use, and a fresh draw failed */
    blob_t b;
    bes_session(&b);
    const np_runner_ctx_t *ctx = np_runner_test_ctx();
    check(load_and_run(&b) == NP_HUB_ERR_NO_SESSION_ID, "no id: the run returns NO_SESSION_ID, so the fault indicator lights");
    check(count_of(RUN_EV_LOG_START) == 1U, "no id: the logger was asked to start the session once");
    check(first_of(RUN_EV_SEND_SIG) < 0 && first_of(RUN_EV_ENABLE) < 0 && first_of(RUN_EV_SEND_WAVE) < 0 &&
          first_of(RUN_EV_SEND_LIMITS) < 0 && first_of(RUN_EV_GEOM_BES) < 0 && first_of(RUN_EV_GEOM_TDCS) < 0 &&
          first_of(RUN_EV_GEOM_CLIN) < 0,
          "no id: no signature, declaration or enable goes to the safety MCU");
    check(first_of(RUN_EV_CONTROL) < 0 && first_of(RUN_EV_SOCK_CMD) < 0 && first_of(RUN_EV_LOG_CMD) < 0,
          "no id: no command is dispatched or logged");
    check(first_of(RUN_EV_LOG_FITTING) < 0 && first_of(RUN_EV_LOG_END) < 0 && first_of(RUN_EV_PST_TELEM) < 0 &&
          first_of(RUN_EV_MU_BEGIN) < 0 && first_of(RUN_EV_CONS_END) < 0 && first_of(RUN_EV_WENV_COMMIT) < 0,
          "no id: no record is written, and no consumable or module total is counted");
    check(first_of(RUN_EV_DISABLE_ALL) >= 0, "no id: every enable is dropped, as at any session end");
    check(np_runner_get_state() == NP_SESSION_FAULT && !np_lease_held(),
          "no id: the session ends in the fault state and the lease is released");
    check(last_of(RUN_EV_PROGRESS) >= 0, "no id: the app is shown the end state (SWR-SS-07)");
    uint8_t frame[NP_PROGRESS_LEN];
    np_runner_progress(frame);
    check(g_progress.state == NP_SESSION_FAULT && g_progress.elapsed_ms == 0U, "no id: the progress frame says fault, and no time ran");
    np_session_desc_t d = ctx->desc;
    d.duration_ms = 0U;
    const uint8_t *db = (const uint8_t *)&d;
    bool zero = true;
    for (size_t i = 0; i < sizeof d; i++) { if (db[i] != 0U) { zero = false; break; } }
    check(zero, "no id: the protocol is wiped, as at every session end (REQ-FWHUB-84)");
}

/* @verifies REQ-FWHUB-18 */
static void test_a_safety_mcu_that_never_marks_the_session_start_takes_no_signature(void)
{
    fresh();
    g_mcu_mode = MCU_NO_START;
    blob_t b;
    bes_session(&b);
    (void)load_and_run(&b);
    check(first_of(RUN_EV_SEND_SIG) < 0, "no start: the signature is not sent to an MCU that did not mark the session");
    check(first_of(RUN_EV_ENABLE) < 0, "no start: no enable is requested");
    check(g_end_uhdr.abort_reason == NP_ABORT_SAFETY_MCU, "no start: the session ends as a safety-MCU fault");
}

/* @verifies REQ-FWHUB-18 */
static void test_a_silent_safety_mcu_ends_the_session_at_its_own_watchdog_time(void)
{
    fresh();
    g_mcu_mode = MCU_SILENT;
    blob_t b;
    bes_session(&b);
    (void)load_and_run(&b);
    check(first_of(RUN_EV_SEND_SIG) < 0 && first_of(RUN_EV_ENABLE) < 0, "silent: nothing is sent or requested without replies");
    check(g_end_uhdr.abort_reason == NP_ABORT_WATCHDOG, "silent: the session ends as a watchdog fault");
    const uint32_t shut = at_of(first_of(RUN_EV_DISABLE_ALL));
    check(shut >= NP_SAFETY_WATCHDOG_MS && shut <= NP_SAFETY_WATCHDOG_MS + NP_SAFETY_HEARTBEAT_MS,
          "silent: it shuts down once the MCU's own watchdog time has passed, not before and within a heartbeat after");
}

/* @verifies REQ-FWHUB-18 */
static void test_with_real_heartbeats_the_signature_waits_for_the_session_start_and_the_enables_for_the_verdict(void)
{
    fresh();
    g_mcu_mode = MCU_BEATS;
    blob_t b;
    bes_session(&b);
    (void)load_and_run(&b);
    const uint32_t sig_at = at_of(first_of(RUN_EV_SEND_SIG));
    const uint32_t en_at = at_of(find_a(RUN_EV_ENABLE, NP_SAFETY_EN_BES_TACS, 0));
    check(sig_at >= NP_SIG_REPLIES_TO_SEE_START_T * NP_SAFETY_HEARTBEAT_MS,
          "beats: the signature waits three replies, until the MCU has certainly seen the session start");
    check(en_at != UINT32_MAX && en_at >= sig_at + NP_SIG_REPLIES_TO_VERDICT_T * NP_SAFETY_HEARTBEAT_MS,
          "beats: the enable waits two more, until the reply that carries the MCU's verdict");
    check(g_end_uhdr.abort_reason == NP_ABORT_NONE, "beats: and the session runs");
}

/* @verifies REQ-FWHUB-36 REQ-FWHUB-37 */
static void test_electrode_geometry_reaches_the_safety_mcu_before_any_enable(void)
{
    fresh();
    blob_t b;
    blob_begin(&b, 5000U);
    const uint8_t bes[8] = { NP_HW_V1_TES_SITE_F3, NP_HW_V1_TES_SITE_F4, 0x40, 0x9C, 0xE8, 0x03, 0, 0 };   /* F3-F4, 40 Hz, 1 mA, sinusoidal */
    blob_slot(&b, NP_MOD_BES_TACS, NP_HUB_SLOT_BES_TACS, 0U, 3000U, bes, sizeof bes);
    module_present(NP_HUB_SLOT_BES_TACS);
    (void)load_and_run(&b);

    const int geom = first_of(RUN_EV_GEOM_BES);
    const int wave = first_of(RUN_EV_SEND_WAVE);
    const int ctl = first_of(RUN_EV_CONTROL);
    const int en = first_of(RUN_EV_ENABLE);
    check(geom >= 0, "geometry: a BES/tACS command arms the BES geometry gate");
    check(wave >= 0, "geometry: and declares its waveform class");
    check(geom < ctl && wave < ctl && geom < en && wave < en,
          "geometry: both are sent before the command is dispatched or any enable is requested");
    check(find_a(RUN_EV_ENABLE, NP_SAFETY_EN_BES_TACS, 0) >= 0, "geometry: and the enable is then requested");
    check(first_of(RUN_EV_GEOM_TDCS) < 0 && first_of(RUN_EV_GEOM_CLIN) < 0, "geometry: no other gate is armed");

    fresh();
    blob_begin(&b, 5000U);
    blob_slot(&b, NP_MOD_EEG, NP_HUB_SLOT_EEG, 0U, 3000U, RUN_EEG_PARAMS, RUN_EEG_PARAMS_LEN);
    module_present(NP_HUB_SLOT_EEG);
    (void)load_and_run(&b);
    check(first_of(RUN_EV_GEOM_BES) < 0 && first_of(RUN_EV_SEND_LIMITS) < 0 && first_of(RUN_EV_SEND_WAVE) < 0,
          "geometry: a session with no electrical channel sends the safety MCU no geometry");
}

/* @verifies REQ-FWHUB-31 */
static void test_a_socket_command_never_reaches_a_slot_module_and_a_slot_command_never_reaches_the_sockets(void)
{
    fresh();
    blob_t b;
    blob_begin(&b, 4000U);
    uint8_t mask[NP_HUB_SOCKET_MASK_BYTES];
    memset(mask, 0, sizeof mask);
    mask[0] = 0x01U;
    const uint8_t pbm[4] = { 1, 2, 3, 4 };
    blob_cmd(&b, NP_MOD_PBM_BASE, NP_HUB_SLOT_NONE, 0U, 2000U, (uint8_t)NP_PROTO_TARGET_SOCKET_MASK,
             mask, sizeof mask, pbm, sizeof pbm);
    blob_slot(&b, NP_MOD_EEG, NP_HUB_SLOT_EEG, 0U, 2000U, RUN_EEG_PARAMS, RUN_EEG_PARAMS_LEN);
    module_present(NP_HUB_SLOT_EEG);
    (void)load_and_run(&b);
    check(count_of(RUN_EV_SOCK_CMD) >= 1U, "routing: the socket command goes to the socket dispatch");
    unsigned slot_controls = 0U;
    for (unsigned i = 0U; i < g_log_n; i++) {
        if (g_log[i].kind == RUN_EV_CONTROL && g_log[i].a != NP_HUB_SLOT_EEG) { slot_controls++; }
    }
    check(slot_controls == 0U, "routing: and to no slot module");
    check(find_a(RUN_EV_CONTROL, NP_HUB_SLOT_EEG, 0) >= 0, "routing: the slot command goes to its slot module");
    check(count_of(RUN_EV_SOCK_CMD) == 1U, "routing: the slot command never reached the socket dispatch (only the socket command did)");
}

/* @verifies REQ-FWHUB-31 */
static void test_a_refused_socket_command_is_logged_against_no_slot_and_is_not_delivered(void)
{
    fresh();
    blob_t b;
    blob_begin(&b, 4000U);
    uint8_t mask[NP_HUB_SOCKET_MASK_BYTES];
    memset(mask, 0, sizeof mask);
    mask[0] = 0x01U;
    const uint8_t pbm[4] = { 1, 2, 3, 4 };
    blob_cmd(&b, NP_MOD_PBM_BASE, NP_HUB_SLOT_NONE, 0U, 2000U, (uint8_t)NP_PROTO_TARGET_SOCKET_MASK,
             mask, sizeof mask, pbm, sizeof pbm);
    g_sock_rc = NP_HUB_ERR_MOD_FAULT;
    (void)load_and_run(&b);
    const int fault = first_of(RUN_EV_SHDR_FAULT);
    check(fault >= 0 && g_log[fault].a == NP_HUB_SLOT_NONE && g_log[fault].b == (uint32_t)(-NP_HUB_ERR_MOD_FAULT),
          "refused socket: an SHDR fault against NP_HUB_SLOT_NONE (not slot 0), carrying the gate's status");
    check((g_end_uhdr.mods_active_mask & (1U << NP_MOD_PBM_BASE)) == 0U, "refused socket: PBM is not in the delivered mask");
    check(g_end_uhdr.abort_reason == NP_ABORT_MOD_FAULT, "refused socket: the session records the module fault");
    const int cmd = find_a(RUN_EV_LOG_CMD, NP_HUB_SLOT_NONE, 0);
    check(cmd >= 0 && g_log[cmd].b == 0U, "refused socket: and the command is logged as refused");
}

/* ── main ─────────────────────────────────────────────────────────────────────── */

/* The tDCS parameter block: anode F3, cathode Fp2, 1 mA, 30 s ramp, a declared pad area (the geometry gate fails closed
 * on 0). */
static void tdcs_params(uint8_t *out)
{
    np_mod_tdcs_params_t p;
    memset(&p, 0, sizeof p);
    p.anode_site = NP_HW_V1_TES_SITE_F3; p.cathode_site = NP_HW_V1_TES_SITE_FP2;
    p.current_ua = 1000U; p.ramp_s = 30U; p.electrode_area_mcm2 = 25000U;
    memcpy(out, &p, sizeof p);
}

/* @verifies SWR-SS-09 */
static void test_panic_is_taken_while_the_protocol_ramps_up_which_a_pause_is_not(void)
{
    fresh();
    g_tdcs_ramp_ms = 5000U;
    blob_t b;
    blob_begin(&b, 12000U);
    uint8_t tp[sizeof(np_mod_tdcs_params_t)];
    tdcs_params(tp);
    blob_slot(&b, NP_MOD_TDCS, NP_HUB_SLOT_TDCS, 0U, 12000U, tp, sizeof tp);
    blob_slot(&b, NP_MOD_EEG, NP_HUB_SLOT_EEG, 0U, 12000U, RUN_EEG_PARAMS, RUN_EEG_PARAMS_LEN);
    module_present(NP_HUB_SLOT_TDCS);
    module_present(NP_HUB_SLOT_EEG);
    script_at(1000U, do_pause_now);      /* ramping up: refused, as SWR-SS-05 has it */
    script_at(2000U, do_panic_now);      /* the panic is not */
    script_at(2500U, look_midrun);
    script_at(3500U, look_midrun);
    script_at(4000U, do_resume_now);
    (void)load_and_run(&b);

    check(g_pause_rc == NP_HUB_ERR_RAMPING, "panic: an ordinary pause is refused while the protocol ramps up");
    check(g_panic_rc == NP_HUB_OK, "panic: the panic is accepted in the same window");
    check(g_mid_n == 2U && g_mid_state == NP_SESSION_PAUSED, "panic: the session is held PAUSED");
    check(g_mid_elapsed[0] == g_mid_elapsed[1], "panic: and the session clock stands still while it is held");
    const int cut = find_a(RUN_EV_CONTROL, NP_HUB_SLOT_TDCS, 1);
    check(cut >= 0 && g_log[cut].b == 0U, "panic: tDCS is stopped (a control with no parameters), not ramped down");
    check(cut >= 0 && g_log[cut].at_ms >= 2000U && g_log[cut].at_ms <= 2000U + RUN_SLACK_MS, "panic: and at once, when it is posted");
    check(find_a(RUN_EV_DISABLE, NP_SAFETY_EN_TDCS, 0) >= 0, "panic: and its enable is withdrawn");
    /* The resume is a full start-up: tDCS ramps from zero again and the rest waits for it. */
    const int again = find_a(RUN_EV_CONTROL, NP_HUB_SLOT_TDCS, 2);
    check(again >= 0 && g_log[again].b > 0U && g_log[again].at_ms >= 4000U, "panic: a resume starts tDCS again");
    check(when_a(RUN_EV_CONTROL, NP_HUB_SLOT_EEG, 0) >= 4000U + 5000U - RUN_SLACK_MS * 2U,
          "panic: and the others wait for its whole ramp again, from zero");
    check(g_end_uhdr.mods_active_mask == ((1U << NP_MOD_TDCS) | (1U << NP_MOD_EEG)),
          "panic: both modalities are in the delivered mask after a panic in the start gate and a resume");
}

/* @verifies SWR-SS-09 */
static void test_panic_while_running_cuts_every_module_at_once_and_stop_ends_the_session(void)
{
    fresh();
    blob_t b;
    blob_begin(&b, 20000U);
    blob_slot(&b, NP_MOD_EEG, NP_HUB_SLOT_EEG, 0U, 20000U, RUN_EEG_PARAMS, RUN_EEG_PARAMS_LEN);
    blob_slot(&b, NP_MOD_VISUAL, NP_HUB_SLOT_VISUAL, 0U, 20000U, RUN_GATED_PARAMS, RUN_GATED_PARAMS_LEN);
    module_present(NP_HUB_SLOT_EEG);
    module_present(NP_HUB_SLOT_VISUAL);
    script_at(3000U, do_panic_now);
    script_at(3500U, look_midrun);
    script_at(6000U, post_abort_user);   /* the second step: Stop */
    (void)load_and_run(&b);

    check(g_panic_rc == NP_HUB_OK && g_mid_state == NP_SESSION_PAUSED, "panic: a running session is held PAUSED");
    const int eeg_cut = find_a(RUN_EV_CONTROL, NP_HUB_SLOT_EEG, 1);
    const int vis_cut = find_a(RUN_EV_CONTROL, NP_HUB_SLOT_VISUAL, 1);
    check(eeg_cut >= 0 && vis_cut >= 0 && g_log[vis_cut].at_ms <= 3000U + RUN_SLACK_MS && g_log[eeg_cut].at_ms <= 3000U + RUN_SLACK_MS,
          "panic: every driven module is stopped at once");
    check(find_a(RUN_EV_DISABLE, NP_SAFETY_EN_VISUAL, 0) >= 0, "panic: and the goggles' enable is withdrawn");
    check(count_of(RUN_EV_SOCK_PAUSE) == 1U, "panic: the lattice is paused too");
    check(count_of(RUN_EV_LOG_END) == 1U, "panic: Stop, the second step, ends the session and the end is recorded");
}

/* @verifies SWR-SS-09 */
static void test_panic_from_paused_cuts_what_a_pause_left_ramping_and_a_resume_starts_clean(void)
{
    fresh();
    blob_t b;
    blob_begin(&b, 30000U);
    blob_slot(&b, NP_MOD_EEG, NP_HUB_SLOT_EEG, 0U, 30000U, RUN_EEG_PARAMS, RUN_EEG_PARAMS_LEN);
    module_present(NP_HUB_SLOT_EEG);
    module_present(NP_HUB_SLOT_TDCS);    /* its ramp-down after a pause is the driver's; the panic must cut it */
    script_at(2000U, do_pause_now);
    script_at(3000U, do_panic_now);
    script_at(5000U, do_resume_now);
    (void)load_and_run(&b);
    check(g_panic_rc == NP_HUB_OK, "panic: accepted while paused");
    const int tdcs_cut = find_a(RUN_EV_CONTROL, NP_HUB_SLOT_TDCS, 0);
    check(tdcs_cut >= 0 && g_log[tdcs_cut].b == 0U && g_log[tdcs_cut].at_ms >= 3000U && g_log[tdcs_cut].at_ms <= 3000U + RUN_SLACK_MS,
          "panic: a stop is sent to tDCS, cutting any ramp-down a pause left");
    check(count_of(RUN_EV_SOCK_PAUSE) == 1U, "panic: the lattice is not paused twice");
    check(find_a(RUN_EV_CONTROL, NP_HUB_SLOT_EEG, 2) >= 0, "panic: a resume after it starts the held command again");
}

/* The times here are short on purpose: the event log has a fixed capacity and every gate tick adds a progress frame. */
/* @verifies SWR-SS-09 */
static void test_panic_during_a_resume_ramp_holds_what_the_gate_had_not_started_for_the_next_resume(void)
{
    fresh();
    g_tdcs_ramp_ms = 1000U;
    blob_t b;
    blob_begin(&b, 20000U);
    uint8_t tp[sizeof(np_mod_tdcs_params_t)];
    tdcs_params(tp);
    blob_slot(&b, NP_MOD_TDCS, NP_HUB_SLOT_TDCS, 0U, 20000U, tp, sizeof tp);
    blob_slot(&b, NP_MOD_EEG, NP_HUB_SLOT_EEG, 0U, 20000U, RUN_EEG_PARAMS, RUN_EEG_PARAMS_LEN);
    module_present(NP_HUB_SLOT_TDCS);
    module_present(NP_HUB_SLOT_EEG);
    script_at(1500U, do_pause_now);      /* the start ramp is over; an ordinary pause */
    script_at(2000U, do_resume_now);     /* a resume gate: tDCS ramps, EEG waits for it */
    script_at(2400U, do_panic_now);     /* panic inside it */
    script_at(2600U, look_midrun);
    script_at(2800U, look_midrun);
    script_at(3000U, do_resume_now);    /* the second step: Resume */
    (void)load_and_run(&b);

    check(g_panic_rc == NP_HUB_OK && g_mid_n == 2U && g_mid_state == NP_SESSION_PAUSED,
          "panic in a resume ramp: accepted, and the session is held PAUSED");
    check(g_mid_elapsed[0] == g_mid_elapsed[1], "panic in a resume ramp: the clock stands still while it is held");
    /* EEG was waiting for the gate; after the second resume it starts once the whole ramp has run again. */
    int eeg_restart = -1;
    for (unsigned n = 0U; n < 8U; n++) {
        const int i = find_a(RUN_EV_CONTROL, NP_HUB_SLOT_EEG, n);
        if (i >= 0 && g_log[i].b > 0U && g_log[i].at_ms >= 3000U) { eeg_restart = i; break; }
    }
    check(eeg_restart >= 0 && g_log[eeg_restart].at_ms >= 3000U + 1000U - RUN_SLACK_MS * 2U,
          "panic in a resume ramp: what the gate had not started is held, and starts after the next resume's whole ramp");
}

/* The sequence of causes SESSION_HOLD was notified with, in order. */
static unsigned hold_seq(uint32_t *out, unsigned cap)
{
    unsigned n = 0U;
    for (unsigned i = 0U; i < g_log_n && n < cap; i++) { if (g_log[i].kind == RUN_EV_HOLD) { out[n++] = g_log[i].a; } }
    return n;
}

/* @verifies SWR-SS-09 */
static void test_the_hold_cause_says_who_held_the_session_and_clears_when_it_runs_again(void)
{
    uint32_t seq[8];
    fresh();
    blob_t b;
    blob_begin(&b, 20000U);
    blob_slot(&b, NP_MOD_EEG, NP_HUB_SLOT_EEG, 0U, 20000U, RUN_EEG_PARAMS, RUN_EEG_PARAMS_LEN);
    module_present(NP_HUB_SLOT_EEG);
    script_at(2000U, do_pause_now);
    script_at(3000U, do_resume_now);
    script_at(5000U, do_panic_now);
    script_at(6000U, do_resume_now);
    script_at(8000U, do_halt_discharge_now);
    script_at(9000U, do_halt_blind_now);        /* blindness outranks a discharge (np_hold_outranks) */
    script_at(12000U, post_abort_user);      /* a detector hold ends only with a stop (REQ-FWHUB-67) */
    (void)load_and_run(&b);
    const unsigned n = hold_seq(seq, 8U);
    check(n == 7U && seq[0] == NP_HOLD_USER_PAUSE && seq[1] == NP_HOLD_NONE &&
          seq[2] == NP_HOLD_USER_PANIC && seq[3] == NP_HOLD_NONE &&
          seq[4] == NP_HOLD_DETECTOR_DISCHARGE && seq[5] == NP_HOLD_DETECTOR_BLIND && seq[6] == NP_HOLD_NONE,
          "hold: a pause, a panic, a detector discharge and a detector blindness each say so, and each clears when the session runs again or ends");
}

/* @verifies SWR-SS-09 */
static void test_a_detector_cause_outranks_a_persons_and_is_never_lowered_by_it(void)
{
    uint32_t seq[8];
    fresh();
    blob_t b;
    blob_begin(&b, 20000U);
    blob_slot(&b, NP_MOD_EEG, NP_HUB_SLOT_EEG, 0U, 20000U, RUN_EEG_PARAMS, RUN_EEG_PARAMS_LEN);
    module_present(NP_HUB_SLOT_EEG);
    script_at(2000U, do_pause_now);              /* the person's pause */
    script_at(3000U, do_halt_discharge_now);     /* the helmet halts on its own while it is held */
    script_at(4000U, do_panic_now);              /* the person then presses panic */
    script_at(6000U, post_abort_user);
    (void)load_and_run(&b);
    const unsigned n = hold_seq(seq, 8U);
    check(n >= 2U && seq[0] == NP_HOLD_USER_PAUSE && seq[1] == NP_HOLD_DETECTOR_DISCHARGE,
          "hold: a detector halt raises a person's pause to the detector's cause");
    bool lowered = false;
    for (unsigned i = 2U; i + 1U < n; i++) { if (seq[i] == NP_HOLD_USER_PANIC) { lowered = true; } }
    check(!lowered, "hold: and a person's panic afterwards does not lower it");
}

/* @verifies REQ-FWHUB-67 REQ-FWHUB-69 */
static void test_a_detector_hold_is_never_resumed_and_ends_only_with_a_stop(void)
{
    static void (*const HALT[2])(void) = { do_halt_discharge_now, do_halt_blind_now };
    static const char *const NAME[2] = { "discharge", "blind" };
    for (unsigned k = 0U; k < 2U; k++) {
        fresh();
        blob_t b;
        blob_begin(&b, 20000U);
        blob_slot(&b, NP_MOD_EEG, NP_HUB_SLOT_EEG, 0U, 20000U, RUN_EEG_PARAMS, RUN_EEG_PARAMS_LEN);
        module_present(NP_HUB_SLOT_EEG);
        script_at(2000U, HALT[k]);
        script_at(3000U, try_resume_first);    /* refused: the detector holds it */
        script_at(3500U, look_midrun);
        script_at(4000U, do_panic_now);        /* a person's panic does not lower the cause ... */
        script_at(5000U, try_resume_now);      /* ... so a resume is still refused */
        script_at(5500U, look_midrun);
        script_at(7000U, post_abort_user);     /* the only second step: Stop */
        (void)load_and_run(&b);
        char msg[160];
        snprintf(msg, sizeof msg, "detector hold (%s): a resume is refused (NP_HUB_ERR_PPX_HALT), before and after a panic", NAME[k]);
        check(g_resume_rc_first == NP_HUB_ERR_PPX_HALT && g_resume_rc == NP_HUB_ERR_PPX_HALT &&
              g_mid_n == 2U && g_mid_state == NP_SESSION_PAUSED, msg);
        snprintf(msg, sizeof msg, "detector hold (%s): nothing is started again while it is held", NAME[k]);
        check(find_a(RUN_EV_CONTROL, NP_HUB_SLOT_EEG, 2) < 0 || when_a(RUN_EV_CONTROL, NP_HUB_SLOT_EEG, 2) >= 7000U, msg);
        snprintf(msg, sizeof msg, "detector hold (%s): Stop ends the session", NAME[k]);
        check(count_of(RUN_EV_LOG_END) == 1U, msg);
    }
}

/* @verifies SWR-SS-09 */
static void test_panic_is_refused_only_with_no_session(void)
{
    fresh();
    check(np_runner_panic() == NP_HUB_ERR_NO_SESSION, "panic: refused with no session");
}

/* The cervical driver assumed 120 s for every command.  The runner now tells it the length the signed command authored,
 * before the start reaches it: the command's own duration, or the rest of the session when the command states none. */
/* @verifies REQ-FWHUB-78#k */
static void test_the_runner_tells_the_cervical_driver_the_authored_block_length(void)
{
    np_mod_cvns_params_t p;
    memset(&p, 0, sizeof p);
    p.freq_mhz = 25000U; p.amplitude_ua = 1500U; p.ramp_s = 10U; p.baseline_req = 1U;

    fresh();
    g_tier = NP_TIER_T2;
    g_cvns_block_ms = 0U; g_cvns_block_calls = 0U;
    blob_t b;
    blob_begin(&b, 400000U);
    blob_slot(&b, NP_MOD_CVNS, NP_HUB_SLOT_CVNS, 1000U, 300000U, (const uint8_t *)&p, (uint16_t)sizeof p);
    module_present(NP_HUB_SLOT_CVNS);
    (void)load_and_run(&b);
    check(g_cvns_block_calls >= 1U && g_cvns_block_ms == 300000U,
          "cervical length: a 5 minute block is given to the driver as 300000 ms, not 120 s");
    check(find_a(RUN_EV_CONTROL, NP_HUB_SLOT_CVNS, 0) >= 0, "cervical length: and the start is dispatched");

    fresh();
    g_tier = NP_TIER_T2;
    g_cvns_block_ms = 0U; g_cvns_block_calls = 0U;
    blob_begin(&b, 400000U);
    blob_slot(&b, NP_MOD_CVNS, NP_HUB_SLOT_CVNS, 1000U, 0U, (const uint8_t *)&p, (uint16_t)sizeof p);
    module_present(NP_HUB_SLOT_CVNS);
    (void)load_and_run(&b);
    check(g_cvns_block_ms == 399000U,
          "cervical length: a command with no duration of its own runs to the session's end, and that length is the one given");
}

int main(void)
{
    test_a_session_runs_to_its_duration_and_completes();
    test_the_module_totals_open_with_what_is_fitted_and_follow_each_drive();
    test_a_session_end_asks_for_the_working_environment_record_to_be_written();
    test_a_driven_tile_adds_its_throttle_and_no_dose();
    test_each_tile_channel_adds_the_time_it_was_lit();
    test_the_intranasal_probe_reports_the_channels_its_driver_lit();
    test_a_pause_stops_a_module_drive_time();
    test_session_end_wipes_the_protocol_and_the_records();
    test_the_session_start_record_and_the_fitting_come_before_any_command();
    test_the_fitting_is_given_the_stamp_of_the_descriptor_being_run();
    test_a_refused_command_is_logged_refused_and_not_counted_delivered();
    test_a_device_local_driver_status_is_never_written_to_the_shdr_fault_log();
    test_each_stop_event_ends_the_session_with_its_own_reason_and_the_worst_wins();
    test_only_a_stop_and_a_pause_timeout_end_without_a_fault_status();
    test_an_abort_keeps_the_reason_it_was_given();
    test_shdr_learns_that_a_session_stopped_early_and_never_why();
    test_a_stop_or_a_pause_is_acted_on_when_it_is_posted_not_when_the_sleep_would_have_ended();
    test_waiting_on_the_event_group_does_not_spin();
    test_shutdown_drops_the_enables_first_then_stops_the_modules_then_waits_then_records();
    test_the_lease_is_held_for_the_whole_run_and_released_after_the_final_state();
    test_the_length_a_session_ran_is_the_running_time_in_the_records_and_to_the_app();
    test_pause_withdraws_the_enables_stops_the_clock_and_resume_redispatches();
    test_a_pause_that_outlasts_the_owners_limit_ends_the_session();
    test_pause_and_resume_are_refused_in_the_wrong_state();
    test_panic_is_taken_while_the_protocol_ramps_up_which_a_pause_is_not();
    test_panic_while_running_cuts_every_module_at_once_and_stop_ends_the_session();
    test_panic_from_paused_cuts_what_a_pause_left_ramping_and_a_resume_starts_clean();
    test_panic_during_a_resume_ramp_holds_what_the_gate_had_not_started_for_the_next_resume();
    test_the_hold_cause_says_who_held_the_session_and_clears_when_it_runs_again();
    test_a_detector_cause_outranks_a_persons_and_is_never_lowered_by_it();
    test_a_detector_hold_is_never_resumed_and_ends_only_with_a_stop();
    test_panic_is_refused_only_with_no_session();
    test_a_session_stopped_while_paused_reports_the_time_it_was_running();
    test_a_delivery_divergence_is_flagged_once_to_shdr_with_its_own_code();
    test_the_session_signature_goes_to_the_safety_mcu_before_any_declaration_or_enable();
    test_a_signature_the_safety_mcu_refuses_ends_the_session_with_nothing_requested();
    test_a_session_that_reaches_its_start_without_an_id_ends_before_anything_is_asked();
    test_a_safety_mcu_that_never_marks_the_session_start_takes_no_signature();
    test_a_silent_safety_mcu_ends_the_session_at_its_own_watchdog_time();
    test_with_real_heartbeats_the_signature_waits_for_the_session_start_and_the_enables_for_the_verdict();
    test_electrode_geometry_reaches_the_safety_mcu_before_any_enable();
    test_a_socket_command_never_reaches_a_slot_module_and_a_slot_command_never_reaches_the_sockets();
    test_the_runner_tells_the_cervical_driver_the_authored_block_length();
    test_a_refused_socket_command_is_logged_against_no_slot_and_is_not_delivered();

    printf("\n%s (%d failure%s)\n", g_failures == 0 ? "ALL PASS" : "FAILED", g_failures, g_failures == 1 ? "" : "s");
    return g_failures == 0 ? 0 : 1;
}
