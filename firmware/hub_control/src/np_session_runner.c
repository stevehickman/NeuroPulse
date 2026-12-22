/*
 * NeurOne Hub Control Program — Session Runner Implementation
 * Document: NP-FW-HUB-001 Rev 2 §5
 *
 * Execution model:
 *  - Commands in desc.cmds[] are pre-sorted by start_ms (np_protocol_sort_cmds).
 *  - np_runner_run() loops on a NP_RUNNER_TICK_MS schedule, dispatching commands
 *    whose start_ms ≤ elapsed_ms.
 *  - Each command registers a stop event at (start_ms + duration_ms) in
 *    s_ctx.stop_at_ms[slot].  If a new command arrives for the same slot before
 *    the stop fires, the stop time is overwritten.
 *  - A socket-addressed command (NP_PROTO_TARGET_SOCKET_MASK) is routed to the
 *    socket-indexed registry (np_socket_dispatch.c), which tracks its own
 *    per-socket stop times; it never falls back to the slot path.
 *  - Telemetry is requested every NP_RUNNER_TELEM_INTERVAL_MS via a callback
 *    posted to the telemetry task queue.
 *  - Any stop bit (NP_EV_SESSION_ABORT, NP_EV_SAFETY_FAULT, NP_EV_THERMAL_FAULT, NP_EV_EEG_PPX, NP_EV_POWER_FAULT) and, in
 *    the running loop, NP_EV_SESSION_PAUSE end the loop's sleep immediately.  A paused loop keeps its NP_RUNNER_TICK_MS
 *    poll, which is already short and which its pause-limit count assumes.
 */

#include "np_session_runner.h"
#include "np_session_progress.h"
#include "np_session_fitting.h"
#include "np_ppx_policy.h"
#include "np_ppx_detect.h"     /* np_ppx_wipe_signal (REQ-FWHUB-84 (d)) */
#include "np_pause_limit.h"
#include "np_ramp_plan.h"
#include "np_session_lease.h"
#include "np_protocol.h"
#include "np_module_registry.h"
#include "np_socket_dispatch.h"
#include "np_pbm_socket_telem.h"  /* OI-FWHUB-10: socket dose metering */
#include "np_consumables.h"
#include "np_chan_decl.h"
#include "np_stim_xcheck.h"
#include "np_session_log.h"
#include "np_log_backend.h"   /* OI-NVRAM-19: np_log_backend_admits_sessions() */
#include "np_image_floor.h"   /* REQ-SW02-24 (g), (h): np_image_floor_admit() */
#include "np_layout_bind.h"   /* REQ-FWHUB-64: np_layout_admit() */
#include "np_cmd_limits.h"    /* REQ-FWHUB-78: np_cmd_limits_admit() */
#include "np_safety_spi.h"
#include "np_cvns_reenable.h"
#include "np_cvns_config.h"       /* NP_CVNS_STIM_TICK_MS */
#include "FreeRTOS.h"
#include "task.h"
#include "event_groups.h"
#include "semphr.h"
#include <string.h>
#include <limits.h>

#include "np_sw02_platform_hal.h"
#include "np_module_map.h"
#include "np_module_usage.h"
#include "np_work_env.h"      /* REQ-FWHUB-100: the working-environment record is written after a session end */

/*
 * Cervical VNS scheduler wiring (OI-CVNS-HUB-07).  The module driver exposes no
 * per-module header (registry idiom); these are its public entry points
 * (modules/np_mod_cvns.c).  While a CVNS command is active the runner drives
 * np_mod_cvns_tick() every NP_CVNS_STIM_TICK_MS so the cervical-VNS cardiac
 * interlock, enable-bit handoff, and current ramp advance in real time.
 * now_ms/now_s use the CVNS HAL clocks — the SAME free-running ms domain the
 * PPG-ISR seam stamps samples with — not the runner's session-relative clock.
 */
extern bool     np_mod_cvns_active(void);
extern void     np_mod_cvns_tick(uint32_t now_ms, uint32_t now_s);
extern void     np_mod_cvns_suspend(void);
extern void     np_mod_cvns_ramp(uint32_t now_ms, np_ramp_report_t *out);
extern uint32_t np_mod_cvns_ramp_up_ms(void);
extern void     np_mod_cvns_set_block_ms(uint32_t block_ms);   /* REQ-FWHUB-78 (k) */

/* tDCS ramp model (modules/np_mod_stim.c, SWR-SS-05): the driver models the ramp it commanded. */
extern void     np_mod_stim_tick(uint32_t wall_ms);
extern bool     np_mod_stim_tdcs_pause(void);
extern void     np_mod_stim_tdcs_ramp(np_ramp_report_t *out);
extern uint32_t np_mod_stim_tdcs_ramp_up_ms(const void *params, uint16_t len);

/* ── Internal state ───────────────────────────────────────────────────────────── */

static np_runner_ctx_t     s_ctx;
static EventGroupHandle_t  s_events;

/* The session lease's lock (OI-FWHUB-17, np_session_lease.h).  A mutex, not a
 * binary semaphore: the lowest-priority detect task holds it across a probe,
 * and priority inheritance lifts it over a waiting task_protocol_rx. */
static SemaphoreHandle_t   s_lease_mutex;

static void lease_lock(void)   { (void)xSemaphoreTake(s_lease_mutex, portMAX_DELAY); }
static void lease_unlock(void) { (void)xSemaphoreGive(s_lease_mutex); }

/* ── Non-elidable zeroing (REQ-FWHUB-84 (b), OI-PRIV-39) ───────────────────────── */

/* memset_explicit() is C23; the firmware is built -std=c11.  A volatile function
 * pointer the compiler cannot prove dead keeps the clear (firmware/uhdr_key). */
static void *(*const volatile np_runner_memset_fn)(void *, int, size_t) = memset;

/*
 * The parsed protocol and the session's records are UHDR-class plaintext: the
 * commands and their parameters, the session UUID, the record of which
 * modalities ran.  Once a session is over (or a load is refused) none of it is
 * needed, so it is zeroed.  What is kept is what the SESSION_PROGRESS frame
 * reports after the session (SWR-SS-07): the state, the length it ran, the
 * authored length and the end reason.  Caller holds the critical section that
 * np_runner_progress() reads under, so a reader sees the context before or
 * after the clear, never half of it.
 */
static void wipe_session_plaintext(void)
{
    const uint32_t duration_ms = s_ctx.desc.duration_ms;
    np_runner_memset_fn(&s_ctx.desc, 0, sizeof s_ctx.desc);
    s_ctx.desc.duration_ms = duration_ms;
    np_runner_memset_fn(&s_ctx.uhdr, 0, sizeof s_ctx.uhdr);
    np_runner_memset_fn(&s_ctx.shdr, 0, sizeof s_ctx.shdr);
    np_runner_memset_fn(&s_ctx.slots, 0, sizeof s_ctx.slots);
    np_runner_memset_fn(s_ctx.stop_at_ms, 0, sizeof s_ctx.stop_at_ms);
    s_ctx.next_cmd_idx = 0U;
}

/* ── Internal helpers ─────────────────────────────────────────────────────────── */

static uint32_t ticks_to_ms(TickType_t ticks)
{
    return (uint32_t)(ticks * portTICK_PERIOD_MS);
}

static uint32_t clock_now_ms(void)
{
    return ticks_to_ms(xTaskGetTickCount());
}

/* Session time in ms.  It stands still while the session is paused (SWR-SS-05), so a command's absolute start and
 * stop stay valid across a pause and paused time never counts toward dose. */
static uint32_t elapsed_ms_now(void)
{
    return np_session_clock_elapsed(&s_ctx.clock, clock_now_ms());
}

/*
 * slot_mask_to_safety_bit — returns the NP_SAFETY_EN_* bit for the given slot.
 * Returns 0 for audio (not safety-MCU gated).
 */
static uint16_t slot_to_safety_bit(uint8_t slot)
{
    static const uint16_t SLOT_ENABLE_MAP[NP_HUB_SLOT_MAX] = {
        /* Slots 0-4 (the retired zone slots) deliberately have NO entry, so they
         * zero-init to 0 and request no enable.  Cranial PBM is gated by the one
         * NP_SAFETY_EN_PBM_CRANIAL bit (NP-HW-HUB-001 Rev 3 §7.2), and the
         * requester for it is the socket-dispatch path (np_socket_dispatch.c),
         * which owns that bit outright.  Mapping a
         * retired slot to the cranial bit instead would let a stale zone target
         * enable the WHOLE lattice; 0 fails closed.  np_protocol_verify_and_parse
         * already rejects slot_id < NP_HUB_SLOT_FIRST_VALID, so this is the
         * second of two independent barriers, not the only one.               */
        [NP_HUB_SLOT_EEG]        = 0U,  /* EEG is passive — no safety MCU gate */
        [NP_HUB_SLOT_AUDIO]      = NP_SAFETY_EN_AUDIO,
        [NP_HUB_SLOT_VISUAL]     = NP_SAFETY_EN_VISUAL,
        [NP_HUB_SLOT_VNS_HRV]   = NP_SAFETY_EN_VNS_HRV,
        [NP_HUB_SLOT_INTRANASAL] = NP_SAFETY_EN_INTRANASAL,
        [NP_HUB_SLOT_CVNS]       = NP_SAFETY_EN_CVNS,
        [NP_HUB_SLOT_TMS]        = NP_SAFETY_EN_TMS,
        [NP_HUB_SLOT_PBM_1170NM] = NP_SAFETY_EN_PBM_1170NM,
        /* CLIN_TACS and HD_TDCS share the one 21-ch driver, hence one gate. */
        [NP_HUB_SLOT_CLIN_TACS]  = NP_SAFETY_EN_CLIN_STIM,
        [NP_HUB_SLOT_HD_TDCS]    = NP_SAFETY_EN_CLIN_STIM,
        [NP_HUB_SLOT_BES_TACS]   = NP_SAFETY_EN_BES_TACS,
        [NP_HUB_SLOT_TDCS]       = NP_SAFETY_EN_TDCS,
        /* QEEG is passive recording, VIBROTACTILE is not safety-MCU gated. */
    };
    return (slot < NP_HUB_SLOT_MAX) ? SLOT_ENABLE_MAP[slot] : 0U;
}

/*
 * dispatch_command — route a command to the registry its target kind names,
 * and for a slot command request enable from the safety MCU and record the
 * stop time.
 *
 * TWO REGISTRIES, NO FALLBACK (OI-FWHUB-01, RISK-FWHUB-01).
 * ---------------------------------------------------------
 * A SLOT command goes to np_module_registry. A SOCKET_MASK command goes to
 * np_socket_dispatch, which checks placement and power, drives every named
 * socket or none, and owns the one NP_SAFETY_EN_PBM_CRANIAL bit. Neither ever
 * falls through to the other: a socket command dispatched through the slot path
 * would deliver an eleven-socket frontal-left dose to whatever sits in slot 0,
 * and a wrong-site dose is not recoverable where a missed one is.
 *
 * A socket command the registry refuses — placement, power, a driver fault — is
 * logged to SHDR and returns false, so it never enters UHDR's delivered mask.
 * Today every transcranial DRIVE command is refused at np_pbm_power_admit(),
 * whose production definition is closed until the OI-HEXTILE-09 governor
 * exists (OI-FWHUB-09); stops are always admitted.
 *
 * *accepted reports whether the registry took the command (drive or stop), for
 * the UHDR commanded-dose record (OI-FMEA-09).  The return value is narrower:
 * whether the command marks its modality as delivered.
 */
static bool dispatch_command(const np_session_cmd_t *cmd, uint32_t now_ms,
                             bool *accepted)
{
    *accepted = false;
    if (cmd->target_kind == NP_PROTO_TARGET_SOCKET_MASK) {
        np_hub_status_t src = np_sock_disp_command(cmd);
        if (src != NP_HUB_OK) {
            /* Logged against NP_HUB_SLOT_NONE, not slot 0: the command named no
             * slot, and attributing the refusal to the retired zone-0 slot would
             * put a fault in the SHDR device-health log against a module that was
             * never involved. The fault code says which gate refused it. */
            np_log_shdr_fault(NP_HUB_SLOT_NONE, cmd->mod_type,
                              (uint8_t)(-src), now_ms);
            if (s_ctx.abort_reason == NP_ABORT_NONE) {
                s_ctx.abort_reason = NP_ABORT_MOD_FAULT;
            }
            return false;
        }
        *accepted = true;
        /* A stop is dispatched but delivers nothing; only a drive marks the
         * modality as delivered in UHDR. */
        return cmd->params_len > 0U;
    }

    if (cmd->target_kind != NP_PROTO_TARGET_SLOT) {
        /* Unreachable: the parser rejects every other kind. Fail closed. */
        np_log_shdr_fault(NP_HUB_SLOT_NONE, cmd->mod_type,
                          (uint8_t)(-NP_HUB_ERR_INVALID_ARG), now_ms);
        if (s_ctx.abort_reason == NP_ABORT_NONE) {
            s_ctx.abort_reason = NP_ABORT_MOD_FAULT;
        }
        return false;
    }

    /* The parser has already pinned slot_id to a valid, non-retired slot for
     * this target kind, so this is a belt-and-braces bound check on the array
     * index rather than a validation. */
    const uint8_t slot = cmd->slot_id;
    if (slot >= NP_HUB_SLOT_MAX) {
        return false;
    }

    np_mod_entry_t *mod = np_mod_reg_get(slot);
    if (mod == NULL || mod->control == NULL) {
        return false;
    }

    const void *params     = (cmd->params_len > 0U) ? cmd->params : NULL;
    uint16_t    params_len = cmd->params_len;

    /* REQ-FWHUB-78 (k): a cervical VNS block runs for the length the protocol authored.  The length is in the command
     * header, which control() does not receive, so the driver is told it here; it used to assume 120 s. */
    if (slot == NP_HUB_SLOT_CVNS && params != NULL) {
        np_mod_cvns_set_block_ms(np_cmd_authored_ms(cmd, s_ctx.desc.duration_ms));
    }

    np_hub_status_t rc = mod->control(slot, params, params_len);
    if (rc != NP_HUB_OK) {
        /* Module fault — record in session, but continue.
         * Recorded on s_ctx.abort_reason, not directly on s_ctx.uhdr: the
         * session-end block overwrites uhdr.abort_reason from s_ctx.abort_reason
         * unconditionally, so writing the record field here was erased before it
         * was ever logged. The abort reason is UHDR only (REQ-FWHUB-89).
         * Non-fatal: session continues; safety MCU owns hard cutoff. */
        if (s_ctx.abort_reason == NP_ABORT_NONE) {
            s_ctx.abort_reason = NP_ABORT_MOD_FAULT;
        }
        return false;
    }
    *accepted = true;

    /* Request enable from safety MCU for stimulation channels. */
    if (params != NULL) {
        uint16_t bit = slot_to_safety_bit(slot);
        if (bit != 0U) {
            np_safety_spi_request_enable(bit);
        }
    }

    /* Record when this slot should auto-stop. The parser has already rejected a
     * start_ms + duration_ms that would wrap, so this sum cannot land on the
     * "no stop pending" sentinel 0. */
    if (cmd->duration_ms > 0U) {
        s_ctx.stop_at_ms[slot] = cmd->start_ms + cmd->duration_ms;
    }
    return true;
}

/*
 * process_stops — issue stop (control(slot, NULL, 0)) for any slot whose
 * stop_at_ms has been reached and is not overridden by a pending command.
 */
static void process_stops(uint32_t now_ms)
{
    for (uint8_t slot = 0U; slot < NP_HUB_SLOT_MAX; slot++) {
        if (s_ctx.stop_at_ms[slot] == 0U) {
            continue;
        }
        if (now_ms < s_ctx.stop_at_ms[slot]) {
            continue;
        }

        np_mod_entry_t *mod = np_mod_reg_get(slot);
        if (mod != NULL && mod->control != NULL) {
            (void)mod->control(slot, NULL, 0U);
        }
        /* De-request safety MCU enable for this slot. */
        uint16_t bit = slot_to_safety_bit(slot);
        if (bit != 0U) {
            np_safety_spi_request_disable(bit);
        }
        s_ctx.stop_at_ms[slot] = 0U;
        np_slot_track_stopped(&s_ctx.slots, slot);   /* its command ran its course */
        np_mu_slot_off(slot, now_ms);                /* REQ-FWHUB-93 */
    }
}

/*
 * REQ-FWHUB-93 (j): the emitter channels an accessory port is driving now, in np_module_usage.h's port numbering.
 * The intranasal probe's driver says which of its four it lit.  The 1170 nm unit is counted as one channel (UC-220: no hardware document gives its count), driven whenever the
 * slot is.  Every other accessory counts no channel: it is not an emitter, or (the goggles) what its zone bits drive
 * is not yet known (NP-FW-HUB-001 OI-FWHUB-35; NP-FW-NVRAM-001 OI-NVRAM-31), and a channel map is not invented here.
 */
static uint8_t port_lit_channels(np_hub_mod_type_t type)
{
    switch (type) {
    case NP_MOD_INTRANASAL: return np_mod_intranasal_lit_channels();
    case NP_MOD_PBM_1170NM: return 0x01U;
    default:                return 0U;
    }
}

/*
 * dispatch_tracked — dispatch command `idx` and keep the slot tracker in step with what the module now does (a
 * drive accepted: this command drives the slot; a stop accepted: nothing does).  The one place a slot command is
 * dispatched, by the run loop and by a resume alike, so a resume re-dispatches exactly what a pause found running.
 */
static bool dispatch_tracked(uint16_t idx, uint32_t now_ms, bool *accepted)
{
    const np_session_cmd_t *cmd = &s_ctx.desc.cmds[idx];
    const bool marks = dispatch_command(cmd, now_ms, accepted);
    if (*accepted && cmd->target_kind == NP_PROTO_TARGET_SLOT) {
        if (cmd->params_len > 0U) {
            np_slot_track_started(&s_ctx.slots, cmd->slot_id, idx);
            np_mu_slot_on(cmd->slot_id, cmd->mod_type, port_lit_channels(cmd->mod_type), now_ms);   /* REQ-FWHUB-93 */
        } else {
            np_slot_track_stopped(&s_ctx.slots, cmd->slot_id);
            np_mu_slot_off(cmd->slot_id, now_ms);
        }
    }
    return marks;
}

/*
 * REQ-FWHUB-93: what is fitted for this session, for the per-module running
 * totals.  A tile is keyed by the UID it reports; an accessory reports no
 * identity, so its port is the key (np_module_usage.h).  The PBM types are
 * left to the socket map: their legacy zone slots are retired.
 */
static void mark_fitted_modules(void)
{
    const uint16_t n = np_module_map_socket_count();
    for (uint16_t i = 0U; i < n; i++) {
        np_module_uid_t uid;
        if (np_module_map_socket_uid(i, &uid) == NP_HUB_OK && !np_module_uid_is_zero(&uid)) {
            const np_mu_key_t k = np_mu_key_uid(uid.b);
            np_mu_mark_present(&k);
        }
    }
    for (uint8_t slot = 0U; slot < NP_HUB_SLOT_MAX; slot++) {
        const np_mod_entry_t *mod = np_mod_reg_get(slot);
        if (mod != NULL && mod->present &&
            mod->type != NP_MOD_PBM_BASE && mod->type != NP_MOD_PBM_SMART) {
            const np_mu_key_t k = np_mu_key_port(slot, mod->type);
            np_mu_mark_present(&k);
        }
    }
}

/*
 * REQ-FWHUB-93: close the session's totals.  Each tile the dose meter tracked
 * adds the time it was driven, the time each of its channels was lit (one
 * session for each channel lit at all) and one throttle if its thermal
 * throttle tripped, keyed by the UID in its socket now; then every open
 * accessory interval closes at `total_ms` and the tables are written once.
 * Nothing here reaches the SHDR log (np_module_usage.h).  No dose: delivered
 * dose is UHDR and stays in the UHDR session file's socket records (F2); Config
 * may not hold it (NP-FW-NVRAM-001 D-3, OI-NVRAM-23).
 */
static void commit_module_usage(uint32_t total_ms)
{
    for (uint32_t i = 0U; i < NP_PST_MAX_TRACKED; i++) {
        uint16_t socket_id;
        uint32_t on_ms;
        np_module_uid_t uid;
        if (!np_pst_usage(i, &socket_id, &on_ms) ||
            np_module_map_socket_uid(socket_id, &uid) != NP_HUB_OK || np_module_uid_is_zero(&uid)) {
            continue;
        }
        const np_mu_key_t k = np_mu_key_uid(uid.b);
        if (on_ms > 0U) { np_mu_add_used(&k, on_ms); }
        for (uint8_t w = 0U; w < NP_MU_TILE_CH; w++) {
            uint32_t ch_ms;
            if (np_pst_channel_usage(i, w, &ch_ms) && ch_ms > 0U) { np_mu_add_channel_used(&k, w, ch_ms); }
        }
        np_pst_socket_record_t rec;
        if (np_pst_get_record(socket_id, &rec) && (rec.flags & NP_PST_FLAG_THROTTLED) != 0U) {
            np_mu_note_throttle(&k);
        }
    }
    (void)np_mu_session_end(total_ms);
    np_wenv_request_commit();   /* REQ-FWHUB-100 (d): the heartbeat's next poll writes the band totals; nothing is read back */
}


/* ── Ramp gate (SWR-SS-05) ─────────────────────────────────────────────────────
 * When the session starts, or resumes after a pause, with tDCS or cervical VNS in the protocol, the protocol clock is
 * held and nothing else starts until every ramp has finished (np_ramp_plan.h).  The longer ramp starts first and the
 * shorter is timed to end with it.  Then everything else starts at once.  A command that begins later in the protocol
 * keeps its authored time: holding the clock then would slip every modality already running.
 */
#define NO_CMD 0xFFFFU

typedef struct {
    volatile bool open;          /* a gate is open: clock held, others deferred */
    bool          resuming;      /* opened by a resume; else by the session start */
    np_ramp_plan_t plan;
    uint16_t      tdcs_cmd, cvns_cmd;               /* the ramped commands, NO_CMD when none */
    uint16_t      held[NP_HUB_SLOT_MAX];            /* a resume: the other commands to start at release */
    uint8_t       held_n;
    uint16_t      skip_a, skip_b;                   /* a start gate: commands the gate dispatched itself */
    bool          start_checked;                    /* the start gate was considered */
} gate_t;

static gate_t s_gate;

/* Why the session is held now (SESSION_HOLD, np_session_hold.h), and the cause of a halt that is posted and not yet taken. */
static volatile np_hold_cause_t s_hold_cause;
static volatile np_hold_cause_t s_pending_cause;

static void set_hold(np_hold_cause_t c)
{
    if (s_hold_cause != c) {
        s_hold_cause = c;
        np_hold_notify();
    }
}

np_hold_cause_t np_runner_hold_cause(void)
{
    return s_hold_cause;
}

/* A hold the photoparoxysmal detector made (a discharge, or it could not see): its only second step is a stop (REQ-FWHUB-67,
 * REQ-FWHUB-69; the principal, 2026-11-23, OI-PRIV-24 (NP-PRIV-ANALYSIS-004) Q2).  Pairing is not authenticated (OI-SIMFW-72),
 * so "whoever can pair" is not a person who may restart photic stimulation after a detected discharge.  Revisit when an
 * authenticated link exists. */
static bool held_by_detector(void)
{
    const np_hold_cause_t c = s_hold_cause;
    return c == NP_HOLD_DETECTOR_DISCHARGE || c == NP_HOLD_DETECTOR_BLIND;
}

static bool s_panic_from_start;   /* a start gate was closed by a panic: its resume must mark the ramped modalities as used */

static bool is_ramped_start(const np_session_cmd_t *c, uint8_t *which)
{
    if (c->target_kind != NP_PROTO_TARGET_SLOT || c->params_len == 0U) { return false; }
    if (c->slot_id == NP_HUB_SLOT_TDCS) { *which = 1U; return true; }
    if (c->slot_id == NP_HUB_SLOT_CVNS) { *which = 2U; return true; }
    return false;
}

static void gate_reports(np_ramp_report_t *t, np_ramp_report_t *c)
{
    np_mod_stim_tdcs_ramp(t);
    np_mod_cvns_ramp(np_mod_cvns_hal_now_ms(), c);
}

/* The ramp to show the app: the gate's gating ramp, else a tDCS ramp-down, else whichever module is ramping. */
static np_ramp_report_t current_ramp(void)
{
    np_ramp_report_t t, c;
    gate_reports(&t, &c);
    if (s_gate.open) { return np_ramp_plan_gating(&s_gate.plan, &t, &c); }
    if (c.phase == NP_RAMP_PRECHECK) { return c; }
    if (t.phase != NP_RAMP_NONE && (c.phase == NP_RAMP_NONE || t.remaining_ms >= c.remaining_ms)) { return t; }
    return c;
}

static void gate_open(bool resuming, bool want_t, uint16_t t_cmd, bool want_c, uint16_t c_cmd)
{
    s_gate.resuming = resuming;
    s_gate.tdcs_cmd = want_t ? t_cmd : NO_CMD;
    s_gate.cvns_cmd = want_c ? c_cmd : NO_CMD;
    uint32_t t_ms = 0U;
    if (want_t) {
        const np_session_cmd_t *tc = &s_ctx.desc.cmds[t_cmd];
        t_ms = np_mod_stim_tdcs_ramp_up_ms(tc->params, tc->params_len);
    }
    np_ramp_plan_begin(&s_gate.plan, want_t, t_ms, want_c, np_mod_cvns_ramp_up_ms());
    s_gate.open = true;
}

static void gate_release(void)
{
    taskENTER_CRITICAL();
    (void)np_session_clock_resume(&s_ctx.clock, clock_now_ms());
    if (s_gate.resuming) { s_ctx.state = NP_SESSION_RUNNING; }
    taskEXIT_CRITICAL();
    s_gate.open = false;
    s_panic_from_start = false;

    if (s_gate.resuming) {
        const uint32_t now_ms = elapsed_ms_now();
        for (uint8_t i = 0U; i < s_gate.held_n; i++) {
            bool accepted;
            (void)dispatch_tracked(s_gate.held[i], now_ms, &accepted);
            np_log_command(&s_ctx.desc.cmds[s_gate.held[i]], now_ms, accepted);
        }
        const uint16_t unrestored = np_sock_disp_resume();
        if (unrestored != 0U) {
            np_log_shdr_fault(NP_HUB_SLOT_NONE, NP_MOD_PBM_BASE, (uint8_t)(-NP_HUB_ERR_MOD_FAULT), now_ms);
            if (s_ctx.abort_reason == NP_ABORT_NONE) {
                s_ctx.abort_reason = NP_ABORT_MOD_FAULT;
            }
        }
        np_log_session_pause(now_ms, false, unrestored);
        set_hold(NP_HOLD_NONE);   /* running again: nothing is held */
    }
    np_progress_notify();
}

/* Start one ramped command through the ordinary dispatch path; a refusal stops the gate waiting for it. */
static void gate_start(uint16_t idx, bool is_tdcs)
{
    const uint32_t now_ms = elapsed_ms_now();
    const np_session_cmd_t *cmd = &s_ctx.desc.cmds[idx];
    bool accepted;
    const bool marks = dispatch_tracked(idx, now_ms, &accepted);
    if (!s_gate.resuming || s_panic_from_start) {
        if (marks) { s_ctx.uhdr.mods_active_mask |= (1U << (uint8_t)cmd->mod_type); }
    }
    np_log_command(cmd, now_ms, accepted);
    if (!accepted) { np_ramp_plan_refused(&s_gate.plan, is_tdcs, !is_tdcs); }
}

/* The loop's sleep.  It ends when the time is up or when a stop bit (and, for the running loop, a pause request) is set,
 * so a stop or a pause is acted on when it is posted, not when the sleep would have ended.  The bits are not cleared
 * here (the loop reads them at its top), so only a bit the loop consumes may be named in `extra`, else it would spin. */
#define NP_RUNNER_STOP_BITS (NP_EV_SESSION_ABORT | NP_EV_SAFETY_FAULT | NP_EV_THERMAL_FAULT | NP_EV_EEG_PPX | NP_EV_POWER_FAULT | \
                             NP_EV_SESSION_PANIC)

static void loop_wait(uint32_t ms, EventBits_t extra)
{
    (void)xEventGroupWaitBits(s_events, NP_RUNNER_STOP_BITS | extra, pdFALSE, pdFALSE, pdMS_TO_TICKS(ms));
}

/* ── The session signature handed to the safety MCU (REQ-FWHUB-18, NP-FW-HUB-001 §7.3, OI-FWHUB-48) ─────────────────
 * The MCU grants no line until it has verified the descriptor's signature over the SHA-256 of the signed portion, which
 * the app signs and np_protocol_verify_and_parse checked and kept (desc.sig_hash, desc.signature).  The order is
 * required: the MCU marks a session start (SIG_PENDING) on the first heartbeat that carries RUNNING, and resets the
 * channel declarations at the same moment, so the signature and the declarations go after it and every enable request
 * after the verdict.
 *
 * The counts are derived, not chosen.  The MCU stages each reply for the NEXT heartbeat transfer (np_hal_spi_send_reply),
 * and one heartbeat may be in flight when the runner reads the count, so:
 *   - by the third reply after the state turned RUNNING the MCU has processed a RUNNING beat: the first may be the
 *     in-flight one carrying the old state, the second was staged before the MCU saw RUNNING, the third after it;
 *   - its verdict on the signature is in the second reply after the frame: the first was staged before the frame.
 * Each wait is bounded by the MCU's own watchdog (NP_SAFETY_WATCHDOG_MS): replies that have not come in that time mean
 * the link is down, and the MCU has cut every line itself. */
#define NP_SIG_REPLIES_TO_SEE_START 3U
#define NP_SIG_REPLIES_TO_VERDICT   2U

/* Waits until `n` replies have come after `base`.  False if a stop was posted (the loop acts on it) or the MCU's
 * watchdog time passed (*timed_out). */
static bool await_replies(uint32_t base, uint32_t n, bool *timed_out)
{
    uint32_t waited_ms = 0U;
    *timed_out = false;
    while ((uint32_t)(np_safety_spi_get_reply_count() - base) < n) {
        if ((xEventGroupGetBits(s_events) & NP_RUNNER_STOP_BITS) != 0U) { return false; }
        if (waited_ms >= NP_SAFETY_WATCHDOG_MS) { *timed_out = true; return false; }
        loop_wait(NP_SAFETY_HEARTBEAT_MS, 0U);
        waited_ms += NP_SAFETY_HEARTBEAT_MS;
    }
    return true;
}

/* True when the MCU has verified the signature.  On any other outcome the session is aborted (or a stop is already
 * posted) and nothing has been declared or requested. */
static bool session_sig_handshake(void)
{
    bool timed_out = false;
    if (!await_replies(np_safety_spi_get_reply_count(), NP_SIG_REPLIES_TO_SEE_START, &timed_out)) {
        if (timed_out) { np_runner_abort(NP_ABORT_WATCHDOG); }
        return false;
    }
    if ((np_safety_spi_get_status() & NP_SAFETY_STATUS_SIG_PENDING) == 0U) {
        /* The MCU did not mark this session's start, so it would take no signature: fail closed. */
        np_runner_abort(NP_ABORT_SAFETY_MCU);
        return false;
    }
    if (np_safety_spi_send_session_sig(s_ctx.desc.signer_key, s_ctx.desc.sig_hash, s_ctx.desc.signature) != NP_HUB_OK) {
        np_runner_abort(NP_ABORT_SAFETY_MCU);
        return false;
    }
    if (!await_replies(np_safety_spi_get_reply_count(), NP_SIG_REPLIES_TO_VERDICT, &timed_out)) {
        if (timed_out) { np_runner_abort(NP_ABORT_WATCHDOG); }
        return false;
    }
    if ((np_safety_spi_get_status() & NP_SAFETY_STATUS_SIG_PENDING) != 0U) {
        np_runner_abort(NP_ABORT_SAFETY_MCU);   /* refused: §7.3, "abort the session and request no enables" */
        return false;
    }
    return true;
}

/* A gate loop wakes at the cervical VNS tick while that module is up, else at the runner tick. */
static uint32_t gate_sleep_ms(void)
{
    return np_mod_cvns_active() ? NP_CVNS_STIM_TICK_MS : NP_RUNNER_TICK_MS;
}

/* One tick of the gate: advance the modules that need it, start what the plan says, release when every ramp is done. */
static void gate_step(void)
{
    np_mod_stim_tick(clock_now_ms());
    if (np_mod_cvns_active()) {
        np_mod_cvns_tick(np_mod_cvns_hal_now_ms(), np_mod_cvns_hal_now_unix());
    }
    np_ramp_report_t t, c;
    gate_reports(&t, &c);
    const np_ramp_step_t st = np_ramp_plan_step(&s_gate.plan, &t, &c);
    if (st.start_tdcs) { gate_start(s_gate.tdcs_cmd, true); }
    if (st.start_cvns) { gate_start(s_gate.cvns_cmd, false); }
    if (st.release_others) { gate_release(); } else { np_progress_notify(); }
}

/* The start gate: considered once, on the first pass, over the commands due at time 0. */
static void gate_consider_start(uint32_t now_ms)
{
    s_gate.start_checked = true;
    bool want_t = false, want_c = false;
    uint16_t t_cmd = NO_CMD, c_cmd = NO_CMD;
    for (uint16_t i = s_ctx.next_cmd_idx; i < s_ctx.desc.cmd_count && s_ctx.desc.cmds[i].start_ms <= now_ms; i++) {
        uint8_t which;
        if (!is_ramped_start(&s_ctx.desc.cmds[i], &which)) { continue; }
        if (which == 1U && !want_t) { want_t = true; t_cmd = i; }
        if (which == 2U && !want_c) { want_c = true; c_cmd = i; }
    }
    if (!want_t && !want_c) { return; }
    s_gate.skip_a = t_cmd;
    s_gate.skip_b = c_cmd;
    taskENTER_CRITICAL();
    (void)np_session_clock_pause(&s_ctx.clock, clock_now_ms());
    taskEXIT_CRITICAL();
    gate_open(false, want_t, t_cmd, want_c, c_cmd);
}

/*
 * do_pause — SWR-SS-05.  Withdraw every enable request, stop every driven module and every lit socket, and stop the
 * session clock.  The safety MCU is not asked for anything and nothing it holds is changed: with no request pending it
 * withholds every line, and its session stays ACTIVE (np_safety_session_status_bits maps PAUSED to ACTIVE) so its charge
 * accumulator and impedance checks run on across the pause instead of starting again.
 */
static uint32_t s_pause_limit_ms;   /* the limit in force when the current pause began; 0 is none */
static uint32_t s_pause_wall_ms;    /* wall time spent in the current pause */

static void do_pause(uint32_t now_ms)
{
    const uint32_t lim_s = np_pause_limit_seconds();
    s_pause_limit_ms = (lim_s > UINT32_MAX / 1000U) ? UINT32_MAX : lim_s * 1000U;
    s_pause_wall_ms  = 0U;
    uint8_t slots[NP_HUB_SLOT_MAX];
    const uint8_t n = np_slot_track_pause(&s_ctx.slots, slots);
    for (uint8_t i = 0U; i < n; i++) { np_mu_slot_off(slots[i], now_ms); }   /* REQ-FWHUB-93: a pause stops drive time */

    np_mod_stim_tick(clock_now_ms());
    for (uint8_t i = 0U; i < n; i++) {
        const uint8_t slot = slots[i];
        if (slot == NP_HUB_SLOT_TDCS) {
            /* Ramp down at the slope with the enable held; the driver withdraws it when the current reaches zero, and a
             * resume that comes first reverses the ramp (SWR-SS-05). */
            (void)np_mod_stim_tdcs_pause();
            s_ctx.stop_at_ms[slot] = 0U;
            continue;
        }
        if (slot == NP_HUB_SLOT_CVNS) {
            /* Ends this leg of the cervical VNS session without ending it: one session, one record, however many
             * times it is paused.  The checks and the ramp run again on the resume. */
            np_mod_cvns_suspend();
        } else {
            np_mod_entry_t *mod = np_mod_reg_get(slot);
            if (mod != NULL && mod->control != NULL) {
                (void)mod->control(slot, NULL, 0U);
            }
        }
        const uint16_t bit = slot_to_safety_bit(slot);
        if (bit != 0U) {
            np_safety_spi_request_disable(bit);
        }
        s_ctx.stop_at_ms[slot] = 0U;   /* a resume sets it again, from the command */
    }
    np_sock_disp_pause();   /* the lattice, and the cranial enable */

    taskENTER_CRITICAL();
    (void)np_session_clock_pause(&s_ctx.clock, clock_now_ms());
    s_ctx.state = NP_SESSION_PAUSED;
    taskEXIT_CRITICAL();

    np_log_session_pause(now_ms, true, 0U);
    set_hold(NP_HOLD_USER_PAUSE);
    np_progress_notify();
}

/*
 * do_panic — SWR-SS-09 (REQ-FWHUB-72).  Cut everything now and hold the session paused, whatever the runner was doing.
 *
 * Unlike do_pause it (1) is taken while a ramp gate is open, closing it, (2) cuts tDCS at once, with the enable withdrawn
 * as a stop does and no ramp-down, and (3) from PAUSED cuts what an ordinary pause left ramping down.  What a resume must
 * start again is held in the slot tracker: what was running, and what a gate had not yet started (the ramped commands and,
 * for a resume gate, the commands waiting for its release).  A resume is then the ordinary do_resume, a full start-up.
 */
static void hold_for_resume(uint16_t idx)
{
    if (idx == NO_CMD) { return; }
    const np_session_cmd_t *c = &s_ctx.desc.cmds[idx];
    if (c->target_kind == NP_PROTO_TARGET_SLOT) {
        np_slot_track_started(&s_ctx.slots, c->slot_id, idx);
    }
}

static void do_panic(uint32_t now_ms)
{
    const bool was_paused = (s_ctx.state == NP_SESSION_PAUSED);
    const bool gate_was_open = s_gate.open;

    /* Why: the cause the halt carried (the person's panic unless the detector posted it), and a held detector cause is never
     * lowered by a person's. */
    np_hold_cause_t why = s_pending_cause;
    s_pending_cause = NP_HOLD_NONE;
    if (why == NP_HOLD_NONE) { why = NP_HOLD_USER_PANIC; }
    if (!np_hold_outranks(why, s_hold_cause)) { why = s_hold_cause; }

    if (gate_was_open) {
        hold_for_resume(s_gate.tdcs_cmd);
        hold_for_resume(s_gate.cvns_cmd);
        for (uint8_t i = 0U; i < s_gate.held_n; i++) { hold_for_resume(s_gate.held[i]); }
        s_gate.held_n = 0U;
        s_panic_from_start = !s_gate.resuming;
        s_gate.open = false;
    }

    uint8_t slots[NP_HUB_SLOT_MAX];
    const uint8_t n = np_slot_track_pause(&s_ctx.slots, slots);
    for (uint8_t i = 0U; i < n; i++) { np_mu_slot_off(slots[i], now_ms); }   /* REQ-FWHUB-93 */
    bool tdcs_cut = false;
    for (uint8_t i = 0U; i < n; i++) {
        const uint8_t slot = slots[i];
        if (slot == NP_HUB_SLOT_TDCS) { tdcs_cut = true; }
        if (slot == NP_HUB_SLOT_CVNS) {
            np_mod_cvns_suspend();
        } else {
            np_mod_entry_t *mod = np_mod_reg_get(slot);
            if (mod != NULL && mod->control != NULL) {
                (void)mod->control(slot, NULL, 0U);   /* a stop: tDCS included, the enable goes at once */
            }
        }
        const uint16_t bit = slot_to_safety_bit(slot);
        if (bit != 0U) {
            np_safety_spi_request_disable(bit);
        }
        s_ctx.stop_at_ms[slot] = 0U;
    }
    /* A pause left tDCS ramping down with its enable held, and it is in no tracker slot: cut it too. */
    if (!tdcs_cut) {
        np_mod_entry_t *tdcs = np_mod_reg_get(NP_HUB_SLOT_TDCS);
        if (tdcs != NULL && tdcs->control != NULL) {
            (void)tdcs->control(NP_HUB_SLOT_TDCS, NULL, 0U);
        }
        np_safety_spi_request_disable(NP_SAFETY_EN_TDCS);
    }

    if (!was_paused || gate_was_open) {
        /* A new pause, or a resume that a panic put back: the owner's limit counts again from now. */
        const uint32_t lim_s = np_pause_limit_seconds();
        s_pause_limit_ms = (lim_s > UINT32_MAX / 1000U) ? UINT32_MAX : lim_s * 1000U;
        s_pause_wall_ms  = 0U;
    }
    if (!was_paused) {
        np_sock_disp_pause();   /* the lattice, and the cranial enable (a resume gate leaves it paused already) */
        taskENTER_CRITICAL();
        (void)np_session_clock_pause(&s_ctx.clock, clock_now_ms());
        s_ctx.state = NP_SESSION_PAUSED;
        taskEXIT_CRITICAL();
        np_log_session_pause(now_ms, true, 0U);
    }
    set_hold(why);
    np_progress_notify();
}

/*
 * do_resume — SWR-SS-05.  Open a ramp gate over what the pause found running: the ramped modalities start first (the longer
 * ramp first), and when every ramp is done the clock restarts and everything else is dispatched.  Each command goes through
 * dispatch_command as it did the first time, so a module's own start-up (a ramp starts again), the safety MCU's checks
 * and its decision to grant the line are all as for a fresh command: a cervical line held after a cardiac cutoff stays
 * held across a resume because the MCU still holds it.  A command that is refused now (a module taken out, the power
 * governor) is recorded like any refused command and the session continues without it.
 */
static void do_resume(void)
{
    s_pause_limit_ms = 0U;   /* the pause is over: its limit no longer applies while the protocol ramps back up */
    np_mod_stim_tick(clock_now_ms());

    uint16_t cmds[NP_HUB_SLOT_MAX];
    const uint8_t n = np_slot_track_resume(&s_ctx.slots, cmds);
    bool want_t = false, want_c = false;
    uint16_t t_cmd = NO_CMD, c_cmd = NO_CMD;
    s_gate.held_n = 0U;
    for (uint8_t i = 0U; i < n; i++) {
        uint8_t which;
        if (is_ramped_start(&s_ctx.desc.cmds[cmds[i]], &which)) {
            if (which == 1U) { want_t = true; t_cmd = cmds[i]; } else { want_c = true; c_cmd = cmds[i]; }
        } else {
            s_gate.held[s_gate.held_n++] = cmds[i];
        }
    }
    /* The clock stays still, and the state stays PAUSED, until every ramp is done; the gate releases both. */
    gate_open(true, want_t, t_cmd, want_c, c_cmd);
    gate_step();
}

/*
 * ms_until_next_event — returns the number of ms until the next command dispatch
 * or stop event, capped at NP_RUNNER_TELEM_INTERVAL_MS.
 */
static uint32_t ms_until_next_event(uint32_t now_ms)
{
    uint32_t nearest = NP_RUNNER_TELEM_INTERVAL_MS;

    /* Next command */
    if (s_ctx.next_cmd_idx < s_ctx.desc.cmd_count) {
        uint32_t cmd_start = s_ctx.desc.cmds[s_ctx.next_cmd_idx].start_ms;
        if (cmd_start > now_ms) {
            uint32_t delta = cmd_start - now_ms;
            if (delta < nearest) {
                nearest = delta;
            }
        } else {
            return 0U;
        }
    }

    /* Next stop */
    for (uint8_t slot = 0U; slot < NP_HUB_SLOT_MAX; slot++) {
        if (s_ctx.stop_at_ms[slot] > now_ms) {
            uint32_t delta = s_ctx.stop_at_ms[slot] - now_ms;
            if (delta < nearest) {
                nearest = delta;
            }
        }
    }
    {
        uint32_t sock_stop = np_sock_disp_next_stop_ms(now_ms);
        if (sock_stop != 0U && sock_stop - now_ms < nearest) {
            nearest = sock_stop - now_ms;
        }
    }

    if (nearest < NP_RUNNER_TICK_MS) {
        nearest = NP_RUNNER_TICK_MS;
    }
    return nearest;
}

/* ── Public API ───────────────────────────────────────────────────────────────── */

void np_runner_init(EventGroupHandle_t hub_events)
{
    memset(&s_ctx, 0, sizeof(s_ctx));
    s_events = hub_events;
    s_ctx.state = NP_SESSION_IDLE;

    s_lease_mutex = xSemaphoreCreateMutex();
    configASSERT(s_lease_mutex != NULL);
    np_lease_init(lease_lock, lease_unlock);
}

/*
 * np_runner_progress — the SESSION_PROGRESS frame for the session as it is now (SWR-SS-07).  Registered with
 * np_progress_set_source() at bring-up; the GATT read and the runner's own notifications both come here.
 * Elapsed time is the runner's, which is the helmet's: while the session is not running the last value the
 * loop wrote stands, so a finished session reports the length it ran.
 */
void np_runner_progress(uint8_t out[NP_PROGRESS_LEN])
{
    np_progress_in_t in;
    memset(&in, 0, sizeof in);
    /* The ramp is read from the modules before the critical section: it calls into them. */
    if (s_ctx.state == NP_SESSION_RUNNING || s_ctx.state == NP_SESSION_PAUSED) {
        in.ramp = current_ramp();
    }
    taskENTER_CRITICAL();
    in.state      = s_ctx.state;
    in.elapsed_ms = (s_ctx.state == NP_SESSION_RUNNING || s_ctx.state == NP_SESSION_PAUSED)
                    ? elapsed_ms_now() : s_ctx.elapsed_ms;
    in.total_ms   = s_ctx.desc.duration_ms;
    in.cmds       = s_ctx.desc.cmds;
    in.cmd_count  = (uint8_t)s_ctx.desc.cmd_count;
    np_progress_build(&in, out);
    taskEXIT_CRITICAL();
}

np_hub_status_t np_runner_load(const uint8_t *proto_buf, size_t proto_len,
                               const np_upload_challenge_t *challenge)
{
    if (proto_buf == NULL || proto_len == 0U) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    /* OI-NVRAM-19 (principal decision 2026-09-28, option b): a boot whose
     * factory-reset check refused UHDR and SHDR (RESUME_FAILED or UNKNOWN)
     * runs no session, because a session is never run without its records.
     * First, before the lease or the descriptor is touched, so a refused boot
     * leaves no state behind.  Until #340 binds a block device this refuses
     * every protocol on every boot — intended: bring-up fails loudly on a
     * broken Config binding instead of stimulating unlogged. */
    if (!np_log_backend_admits_sessions()) {
        return NP_HUB_ERR_BOOT_REFUSED;
    }
    /* REQ-FWHUB-124 (c) (OI-PRIV-41 point 10, the principal, 2026-12-12): a
     * session was refused since boot because its UHDR ID could not be drawn,
     * so none runs until a restart.  First as well, for the same reason. */
    if (np_log_session_id_refused()) {
        return NP_HUB_ERR_NO_SESSION_ID;
    }
    /* REQ-SW02-24 (g) (docs/human-input/oi-priv-32-normal-boot-floor.md, Q2.2
     * (b), the principal, 2026-12-20): the bootloader handed over an image below
     * the rollback floor, so no stimulation session runs until a current image
     * is installed.  First as well, before the lease or the descriptor. */
    {
        np_hub_status_t img = np_image_floor_admit();   /* REQ-SW02-24 (h) too: a failed trial's image */
        if (img != NP_HUB_OK) {
            return img;
        }
    }
    /* REQ-FWHUB-03 (OI-FWHUB-17): claim the session lease BEFORE touching the
     * descriptor.  It is held from here until np_runner_run() has set the final
     * state, so it also covers the gap between this load and the run, which the
     * old RUNNING/STOPPING check did not: a second blob landing there replaced
     * the loaded descriptor.  The claim waits for a module probe in progress to
     * end, and no probe starts while it is held. */
    if (np_lease_claim() != NP_HUB_OK) {
        return NP_HUB_ERR_SESSION_ACTIVE;
    }

    memset(&s_ctx, 0, sizeof(s_ctx));
    np_sock_disp_reset();
    np_pst_session_reset();   /* OI-FWHUB-10: no dose carries across sessions */
    s_ctx.state = NP_SESSION_LOADING;

    s_ctx.state = NP_SESSION_VERIFYING;
    np_hub_status_t rc = np_protocol_verify_and_parse(proto_buf, proto_len, challenge,
                                                       &s_ctx.desc);
    if (rc != NP_HUB_OK) {
        /* REQ-FWHUB-84 (b): a refused blob may have been parsed part-way. */
        taskENTER_CRITICAL();
        wipe_session_plaintext();
        s_ctx.desc.duration_ms = 0U;
        taskEXIT_CRITICAL();
        s_ctx.state = NP_SESSION_IDLE;
        np_lease_release();
        return rc;
    }

    /* REQ-UPG-01 (OI-UPG-01): a T2 protocol on a unit whose signed tier
     * identity is not T2 is refused here, before anything is requested of the
     * safety MCU — which would withhold the T2 lines anyway — so it reaches the
     * app as F4 and not as a mid-session module fault.  T2-ness comes from the
     * modality set, never from the app-computed NP_PROTO_FLAG_T2_TIER. */
    rc = np_protocol_tier_admit(&s_ctx.desc, np_safety_spi_get_tier());
    if (rc != NP_HUB_OK) {
        memset(&s_ctx.desc, 0, sizeof(s_ctx.desc));
        s_ctx.state = NP_SESSION_IDLE;
        np_lease_release();
        return rc;
    }

    /* SWR-HV-08: a protocol compiled for another hardware version is refused here, beside the tier check and before
     * anything is requested of the safety MCU: a socket address names a place only on a given layout.  The helmet's
     * version is the safety MCU's, from its verified record, and a flag in the protocol or the app changes nothing. */
    rc = np_protocol_hw_version_admit(&s_ctx.desc, np_safety_spi_get_hardware_version(),
                                      np_safety_spi_get_tier_report(NULL, NULL));
    if (rc != NP_HUB_OK) {
        memset(&s_ctx.desc, 0, sizeof(s_ctx.desc));
        s_ctx.state = NP_SESSION_IDLE;
        np_lease_release();
        return rc;
    }

    /* REQ-FWHUB-64 (OI-FWHUB-27): the hub must know which addresses this helmet has.  A helmet whose version has
     * no layout bound refuses the session, so a socket address is never read against another version's lattice. */
    rc = np_layout_admit(np_safety_spi_get_hardware_version());
    if (rc != NP_HUB_OK) {
        memset(&s_ctx.desc, 0, sizeof(s_ctx.desc));
        s_ctx.state = NP_SESSION_IDLE;
        np_lease_release();
        return rc;
    }

    /* OI-HWPROF-01 (1): the electrode areas the hub declares to the safety MCU for the fixed parts are the hardware
     * profile's for this version (np_hw_profiles.h).  A helmet whose version has no profile refuses the session with the
     * layout refusal's status (the firmware does not know this version), so no area is taken from another version's parts. */
    rc = np_chan_decl_admit(np_safety_spi_get_hardware_version());
    if (rc != NP_HUB_OK) {
        memset(&s_ctx.desc, 0, sizeof(s_ctx.desc));
        s_ctx.state = NP_SESSION_IDLE;
        np_lease_release();
        return rc;
    }

    /* REQ-FWHUB-106 (the principal, 2026-12-09): the tDCS pad area a signed descriptor carries is the profile's, as the
     * shared core compiles it (REQ-NPPS-05); REQ-FWHUB-135: every tES site code it carries is one of the profile's sites
     * (REQ-NPPS-65).  One that carries another figure or another site was built against another copy of the profile, so
     * it is refused whole rather than enforced at its own figure or driven at a site nobody chose. */
    rc = np_chan_decl_check_profile(&s_ctx.desc);
    if (rc != NP_HUB_OK) {
        memset(&s_ctx.desc, 0, sizeof(s_ctx.desc));
        s_ctx.state = NP_SESSION_IDLE;
        np_lease_release();
        return rc;
    }

    /* REQ-FWHUB-64: every socket address the protocol names must be one this helmet has.  Checked against the
     * bound layout, so after the admission above, and a protocol that names one that is not is refused whole
     * as an invalid address, not trimmed and not counted. */
    rc = np_layout_check_protocol_addresses(&s_ctx.desc);
    if (rc != NP_HUB_OK) {
        memset(&s_ctx.desc, 0, sizeof(s_ctx.desc));
        s_ctx.state = NP_SESSION_IDLE;
        np_lease_release();
        return rc;
    }

    /* REQ-FWHUB-66 (OI-FWHUB-29, option A): photic driving of the goggles in the photoparoxysmal zone is refused at load,
     * with a status of its own, so the person learns it when they send the protocol and not when the session runs.  The
     * goggles refuse the same drive at dispatch (REQ-FWHUB-65); this is the earlier of the two. */
    rc = np_protocol_photic_admit(&s_ctx.desc, np_ppx_zone_permitted());
    if (rc != NP_HUB_OK) {
        memset(&s_ctx.desc, 0, sizeof(s_ctx.desc));
        s_ctx.state = NP_SESSION_IDLE;
        np_lease_release();
        return rc;
    }

    /* REQ-FWHUB-22 (b): a goggles command that asks for IRLT while it is compiled out refuses the protocol here, whole,
     * with a status of its own.  The goggles used to ignore the flag and run the command's other mode.  The shared core
     * refuses to compile such a block (REQ-NPPS-35); this is the layer for a descriptor that did not come from it.  The
     * goggles refuse the same command at dispatch (REQ-FWHUB-22 (c)). */
    rc = np_protocol_irlt_admit(&s_ctx.desc);
    if (rc != NP_HUB_OK) {
        memset(&s_ctx.desc, 0, sizeof(s_ctx.desc));
        s_ctx.state = NP_SESSION_IDLE;
        np_lease_release();
        return rc;
    }

    /* REQ-FWHUB-78 (g): a command whose value is outside a limit a hub driver holds (BES or tDCS current, the tDCS
     * ramp, auricular VNS current, PBM or intranasal duty) refuses the protocol here, whole, so the person learns it
     * when they send the protocol and not as a refused command mid-session.  The drivers refuse the same command at
     * dispatch with the same predicate (np_cmd_limits_check); this is the earlier of the two.  The status is
     * NP_HUB_ERR_OUTSIDE_LIMIT, reason 40, a status of its own (the principal, 2026-11-11): it was reason 2, which
     * the apps can only call a descriptor built wrongly. */
    rc = np_cmd_limits_admit(&s_ctx.desc);
    if (rc != NP_HUB_OK) {
        memset(&s_ctx.desc, 0, sizeof(s_ctx.desc));
        s_ctx.state = NP_SESSION_IDLE;
        np_lease_release();
        return rc;
    }

    /* REQ-FWHUB-124 (a): the session's UHDR ID is drawn now, the last check, so
     * a session that cannot be named is refused here, where the person is told
     * why (reason 53 in the upload-check frame), and nothing is started.  It is
     * never run without the ID that names its record.  np_log_session_start()
     * takes the ID; a protocol refused before this point drew none. */
    rc = np_log_session_draw_id();
    if (rc != NP_HUB_OK) {
        memset(&s_ctx.desc, 0, sizeof(s_ctx.desc));
        s_ctx.state = NP_SESSION_IDLE;
        np_lease_release();
        return rc;
    }

    /* Initialize stop-tracking to "no stop pending". */
    for (uint8_t i = 0U; i < NP_HUB_SLOT_MAX; i++) {
        s_ctx.stop_at_ms[i] = 0U;
    }

    s_ctx.state        = NP_SESSION_IDLE;
    s_ctx.next_cmd_idx = 0U;

    xEventGroupSetBits(s_events, NP_EV_SESSION_START);
    return NP_HUB_OK;
}

/* Set by np_runner_note_early_stop() when a channel stops before its scheduled end
 * without the session ending (a cervical VNS fault, whatever its reason).  With the
 * safety MCU's grant-withdrawal latch and an abort of the session, it becomes the
 * SHDR session-end record's stopped_early flag: SHDR learns that a stop happened,
 * which changes the hardware's usage, and never which stop or why (REQ-FWHUB-89 (c);
 * the principal's ruling on OI-PRIV-22 (NP-PRIV-ANALYSIS-004), 2026-11-23). */
static volatile bool s_early_stop;

void np_runner_note_early_stop(void)
{
    s_early_stop = true;
}

/* REQ-FWHUB-124 (b): a session that reached its start without a UHDR ID (np_runner_load() drew one, but it named a file
 * in use and no fresh draw named a free one) ends here, before the safety MCU is asked for anything: no signature, declaration or
 * enable, no command, and no record, since np_log_session_start() wrote none.  What every session end does still
 * happens: the outputs are dropped, the protocol and records are wiped (REQ-FWHUB-84), the app is shown the fault state
 * (SWR-SS-07), the hold is cleared and the lease released.  The status lights the fault indicator. */
static np_hub_status_t refuse_unnamed_session(np_hub_status_t rc)
{
    np_session_clock_close(&s_ctx.clock, clock_now_ms());
    np_safety_spi_disable_all();
    taskENTER_CRITICAL();
    wipe_session_plaintext();
    taskEXIT_CRITICAL();
    np_ppx_wipe_signal();
    s_ctx.elapsed_ms = 0U;
    s_ctx.state = NP_SESSION_FAULT;
    np_progress_notify();
    s_pending_cause = NP_HOLD_NONE;
    set_hold(NP_HOLD_NONE);
    np_lease_release();
    return rc;
}

np_hub_status_t np_runner_run(void)
{
    /* OI-CVNS-HUB-01: hard-reset the CVNS re-enable manager at session start —
     * no cutoff/confirmation/assertion state may leak across session
     * boundaries.  (Belt-and-braces: the manager also self-resets on any
     * heartbeat where the session is not RUNNING, and
     * np_safety_spi_disable_all() clears the SPI-level bit on session end.) */
    np_cvns_reenable_session_reset();

    s_early_stop = false;
    (void)np_safety_spi_take_grant_withdrawn();   /* nothing from before this session counts */

    s_ctx.state      = NP_SESSION_RUNNING;
    np_session_clock_start(&s_ctx.clock, clock_now_ms());
    np_slot_track_reset(&s_ctx.slots);
    memset(&s_gate, 0, sizeof s_gate);
    s_gate.tdcs_cmd = s_gate.cvns_cmd = s_gate.skip_a = s_gate.skip_b = NO_CMD;
    s_panic_from_start = false;
    s_hold_cause = NP_HOLD_NONE;
    s_pending_cause = NP_HOLD_NONE;

    /* Populate UHDR session-start record. */
    memcpy(s_ctx.uhdr.session_uuid, s_ctx.desc.session_uuid,
           NP_HUB_PROTO_UUID_LEN);
    s_ctx.uhdr.start_unix      = s_ctx.desc.compiled_at_unix;
    s_ctx.uhdr.mods_active_mask= 0U;
    s_ctx.uhdr.abort_reason    = (uint8_t)NP_ABORT_NONE;

    const np_hub_status_t named = np_log_session_start(&s_ctx.uhdr);
    if (named != NP_HUB_OK) {
        return refuse_unnamed_session(named);
    }

    /* SWR-HV-02, SWR-HV-03: what is actually fitted, the helmet hardware version, and the wavelength rules this
     * descriptor was compiled under, written on the helmet so the record states the hardware that carried the
     * session out and not what the protocol assumed, and how a requested wavelength was mapped to an emitter. */
    {
        uint8_t fitting[NP_FITTING_MAX_LEN];
        const size_t n = np_fitting_build(np_safety_spi_get_hardware_version(), s_ctx.desc.rules_stamp, fitting, sizeof fitting);
        np_log_session_fitting(fitting, n);
    }

    /* REQ-FWHUB-93: the per-module running totals start this session with what is fitted. */
    np_mu_session_begin();
    mark_fitted_modules();

    /* OI-FMEA-09: no envelope, run or latch carries over from a previous
     * session.  Before any dispatch, so every commanded level is this one's. */
    np_stim_xcheck_reset();

    /* REQ-FWHUB-18: the safety MCU verifies the signature before anything is declared or requested.  The handshake takes
     * a few heartbeats, so the session clock starts again after it: no command is late by the time it took. */
    const bool signature_verified = session_sig_handshake();
    if (signature_verified) {
        np_session_clock_start(&s_ctx.clock, clock_now_ms());
    }

    /* ── OI-CHARGE-02 / -04 / OI-MMSOCK-02: deliver electrode geometry ──────── */
    /* The scan itself is np_chan_decl_build() (src/np_chan_decl.c), extracted so
     * it is host-tested; what follows is its rationale, unchanged.             */
    /* Scan the (already-verified) descriptor for the two modalities whose
     * electrode geometry the safety MCU cannot know on its own, and hand it
     * their per-electrode area so its charge monitor enforces the
     * geometry-correct 40µC/cm² limit instead of the 1000µC / 25cm² pad
     * default.  Only the area is sent — the density constant stays on the
     * safety MCU.  Sent during setup, before any enable is requested.
     *
     *   CLIN_STIM (OI-CHARGE-02) — HD-tDCS ring/bilateral 4×1 montages use the
     *     3.5mm electrodes, a fixed area the montage code implies (3.84µC).
     *   TDCS (OI-CHARGE-04) — T1 tDCS pad area travels in the signed descriptor
     *     as np_mod_tdcs_params_t.electrode_area_mcm2.  It is the hardware
     *     profile's TES_PAD_AREA_CM2, compiled in by the shared core
     *     (REQ-NPPS-05), and load has held it equal to this firmware's profile
     *     (REQ-FWHUB-106), so the app pre-flight and this enforcer divide by
     *     the same number.
     *
     * A tDCS command that declares NO area (0) deliberately leaves
     * area_mcm2[TDCS] at 0 — "keep default" to the MCU — while still arming
     * the tDCS geometry gate, so the MCU never grants TDCS at all.  Silently
     * running such a protocol against the 25cm² fallback is the fail-OPEN
     * behaviour OI-CHARGE-03 rejected for CLIN_STIM.
     *
     * With several tDCS commands the SMALLEST declared area wins: the limit is
     * per-channel and the accumulator is shared across the session, so the
     * tightest declared geometry is the only conservative choice.            */
    if (signature_verified) {   /* after the MCU's session-start reset, which would wipe them (OI-SIMFW-74) */
        np_chan_decl_t decl;
        np_chan_decl_build(&s_ctx.desc, &decl);

        /* Arm every required gate FIRST (every heartbeat now carries its bit),
         * then deliver the areas. If the area command is lost, the MCU keeps
         * the gated channel disabled until a retry lands — it never runs at
         * the permissive default. OI-CHARGE-03 (CLIN_STIM), OI-CHARGE-04
         * (TDCS), OI-MMSOCK-02 (BES_TACS): same ordering, own bit each.      */
        if (decl.geom_clin_stim) {
            np_safety_spi_set_geom_required(true);
        }
        if (decl.geom_tdcs) {
            np_safety_spi_set_geom_required_tdcs(true);
        }
        if (decl.geom_bes) {
            np_safety_spi_set_geom_required_bes(true);
        }
        if (decl.send_limits) {
            (void)np_safety_spi_send_channel_limits(decl.area_mcm2,
                                                    NP_SAFETY_MAX_CHANNELS);
        }
        if (decl.send_waveforms) {
            /* OI-CHARGE-05 (b): tell the MCU which ceiling each electrical
             * channel is held to.  No arming bit is needed — the MCU's
             * declaration gate blocks any electrical channel it has heard
             * nothing about, so losing this frame costs the session its
             * electrical modalities rather than their monitoring.            */
            (void)np_safety_spi_send_channel_waveforms(decl.wave_class,
                                                       decl.phase_us,
                                                       NP_SAFETY_MAX_CHANNELS);
        }
    }

    uint32_t last_telem_ms = 0U;

    for (;;) {
        np_mod_stim_tick(clock_now_ms());   /* the tDCS ramp model's clock (SWR-SS-05) */
        uint32_t now_ms = elapsed_ms_now();
        s_ctx.elapsed_ms = now_ms;

        /* Check for abort/fault signals. */
        EventBits_t ev = xEventGroupGetBits(s_events);
        if (ev & (NP_EV_SESSION_ABORT | NP_EV_SAFETY_FAULT |
                  NP_EV_THERMAL_FAULT | NP_EV_EEG_PPX | NP_EV_POWER_FAULT)) {
            if (ev & NP_EV_SAFETY_FAULT)   s_ctx.abort_reason = NP_ABORT_SAFETY_MCU;
            else if (ev & NP_EV_THERMAL_FAULT) s_ctx.abort_reason = NP_ABORT_THERMAL;
            else if (ev & NP_EV_EEG_PPX)   s_ctx.abort_reason = NP_ABORT_EEG_SEIZURE;
            else if (ev & NP_EV_POWER_FAULT) s_ctx.abort_reason = NP_ABORT_POWER;
            else s_ctx.abort_reason = (s_ctx.abort_request != NP_ABORT_NONE) ? s_ctx.abort_request : NP_ABORT_USER;
            break;
        }

        /* SWR-SS-09: panic.  After the abort check (a stop wins), before everything else: it is taken while a ramp gate is
         * open, which a pause is not, and from PAUSED.  A resume or pause posted with it is dropped. */
        if (ev & NP_EV_SESSION_PANIC) {
            xEventGroupClearBits(s_events, NP_EV_SESSION_PANIC | NP_EV_SESSION_PAUSE | NP_EV_SESSION_RESUME);
            do_panic(now_ms);
            continue;
        }

        /* SWR-SS-05: pause and resume.  After the abort check, so a stop wins over either.  While paused nothing is
         * dispatched, no stop is due (the session clock stands still), no dose is polled and no module telemetry is
         * taken; the loop only waits for a resume or an abort. */
        if (s_ctx.state == NP_SESSION_PAUSED) {
            if (s_gate.open) {
                /* Resuming: the protocol is ramping back up.  A pause is refused until it is up (np_runner_pause);
                 * a stop is not (the abort check above). */
                xEventGroupClearBits(s_events, NP_EV_SESSION_RESUME | NP_EV_SESSION_PAUSE);
                gate_step();
                loop_wait(gate_sleep_ms(), 0U);
            } else if (ev & NP_EV_SESSION_RESUME) {
                xEventGroupClearBits(s_events, NP_EV_SESSION_RESUME | NP_EV_SESSION_PAUSE);
                /* Checked again here: a resume posted before a detector halt that the loop takes after it is dropped. */
                if (!held_by_detector()) {
                    do_resume();
                }
            } else {
                static uint32_t paused_ms;
                paused_ms += NP_RUNNER_TICK_MS;
                if (paused_ms >= NP_RUNNER_TELEM_INTERVAL_MS) {
                    paused_ms = 0U;
                    np_progress_notify();
                }
                /* The owner's pause limit, captured when this pause began; 0 is no limit. */
                s_pause_wall_ms += NP_RUNNER_TICK_MS;
                if (s_pause_limit_ms != 0U && s_pause_wall_ms >= s_pause_limit_ms) {
                    s_ctx.abort_reason = NP_ABORT_PAUSE_TIMEOUT;
                    break;
                }
                loop_wait(NP_RUNNER_TICK_MS, 0U);   /* a tick; a panic or a stop ends it at once */
            }
            continue;
        }

        /* SWR-SS-05: the start gate, and the ramps of a protocol coming up.  Considered once, before anything is
         * dispatched; while it is open the clock stands still and the pause request is refused. */
        if (!s_gate.start_checked) {
            gate_consider_start(now_ms);
        }
        if (s_gate.open) {
            xEventGroupClearBits(s_events, NP_EV_SESSION_PAUSE | NP_EV_SESSION_RESUME);
            gate_step();
            loop_wait(gate_sleep_ms(), 0U);
            continue;
        }
        if (ev & NP_EV_SESSION_PAUSE) {
            xEventGroupClearBits(s_events, NP_EV_SESSION_PAUSE | NP_EV_SESSION_RESUME);
            do_pause(now_ms);
            continue;
        }

        /* Session duration exceeded */
        if (s_ctx.desc.duration_ms > 0U && now_ms >= s_ctx.desc.duration_ms) {
            break;
        }

        /* Dispatch all commands whose start_ms ≤ now_ms */
        while (s_ctx.next_cmd_idx < s_ctx.desc.cmd_count &&
               s_ctx.desc.cmds[s_ctx.next_cmd_idx].start_ms <= now_ms) {
            /* Track which module types are active for UHDR record — only when
             * the command was actually dispatched. UHDR is the patient's dose
             * record; a command that was refused (e.g. a socket target the power
             * governor did not admit, OI-FWHUB-09) must not appear in it as
             * delivered. */
            const np_session_cmd_t *cmd = &s_ctx.desc.cmds[s_ctx.next_cmd_idx];
            if (s_ctx.next_cmd_idx == s_gate.skip_a || s_ctx.next_cmd_idx == s_gate.skip_b) {
                s_ctx.next_cmd_idx++;   /* the start gate dispatched and logged it already */
                continue;
            }
            bool accepted;
            if (dispatch_tracked(s_ctx.next_cmd_idx, now_ms, &accepted)) {
                s_ctx.uhdr.mods_active_mask |= (1U << (uint8_t)cmd->mod_type);
            }
            /* OI-FMEA-09: the commanded dose, refused commands included and
             * marked as refused. */
            np_log_command(cmd, now_ms, accepted);
            s_ctx.next_cmd_idx++;
        }

        /* Issue implicit stops for expired commands */
        process_stops(now_ms);
        np_sock_disp_process_stops(now_ms);

        /* OI-FWHUB-10: dose metering and the NTC throttle for every driven
         * lattice socket, at NP_PBM_DOSE_TICK_MS. */
        np_pst_dose_poll(now_ms);

        /* Trigger telemetry snapshot */
        if (now_ms - last_telem_ms >= NP_RUNNER_TELEM_INTERVAL_MS) {
            last_telem_ms = now_ms;
            np_progress_notify();           /* SWR-SS-07: the app's elapsed / remaining / active part */
            np_pst_log_telemetry(now_ms);   /* UHDR only (§6.8) */
            np_telem_record_t rec;
            for (uint8_t slot = 0U; slot < NP_HUB_SLOT_MAX; slot++) {
                np_mod_entry_t *mod = np_mod_reg_get(slot);
                if (mod == NULL || mod->telemetry == NULL) {
                    continue;
                }
                rec.session_ms = now_ms;
                if (mod->telemetry(slot, &rec) == NP_HUB_OK) {
                    np_log_telemetry(&rec);
                    /* OI-FMEA-09 / FMEA-M03-02: delivered current above
                     * commanded is what the safety MCU's commanded-dose
                     * monitor cannot see.  A flag only; the reading stays
                     * in UHDR. */
                    if (np_stim_xcheck_observe(&rec, now_ms)) {
                        np_log_shdr_fault(rec.slot, rec.mod_type,
                                          NP_STIM_SHDR_EV_DELIVERY_DIVERGENCE,
                                          0U /* ts suppressed */);
                    }
                }
            }
        }

        /* ── OI-CVNS-HUB-07: drive the cervical VNS state machine ──────────────
         * While a CVNS command is active, tick the module every
         * NP_CVNS_STIM_TICK_MS so its cardiac interlock, unified-enable handoff,
         * and ramp advance in real time.  now_ms/now_s come from the CVNS HAL
         * clocks (the same free-running ms domain the PPG-ISR seam stamps samples
         * with, which the interlock's R-R timing depends on) — not the runner's
         * session-relative clock.  The tick no-ops once the module reaches a
         * terminal stage and clears active. */
        if (np_mod_cvns_active()) {
            np_mod_cvns_tick(np_mod_cvns_hal_now_ms(), np_mod_cvns_hal_now_unix());
        }

        /* Sleep until the next interesting event, but never past one CVNS tick
         * period while a CVNS session is active (re-read: a terminal tick above
         * may have just cleared active). */
        uint32_t sleep_ms = ms_until_next_event(now_ms);
        if (np_mod_cvns_active() && sleep_ms > NP_CVNS_STIM_TICK_MS) {
            sleep_ms = NP_CVNS_STIM_TICK_MS;
        }
        loop_wait(sleep_ms, NP_EV_SESSION_PAUSE);
    }

    /* ── Graceful shutdown ─────────────────────────────────────────────────────── */

    /* A session ending while paused closes the pause first, so the length it reports is the time it was running. */
    s_gate.open = false;
    np_session_clock_close(&s_ctx.clock, clock_now_ms());
    s_ctx.state = NP_SESSION_STOPPING;
    /* The length the session ran is fixed here, with the clock closed: the shutdown wait below is not session time. */
    const uint32_t total_ms = elapsed_ms_now();
    np_safety_spi_disable_all();

    /* Send stop to all active modules.  Every enable request was withdrawn just above, so the next heartbeat takes every
     * line away whatever a module's stop asks of its hardware: a tDCS stop is a cut, not a ramp (np_mod_stim.c). */
    for (uint8_t slot = 0U; slot < NP_HUB_SLOT_MAX; slot++) {
        np_mod_entry_t *mod = np_mod_reg_get(slot);
        if (mod != NULL && mod->control != NULL) {
            (void)mod->control(slot, NULL, 0U);
        }
    }
    np_sock_disp_stop_all();

    /* Wait NP_RUNNER_SHUTDOWN_MS.  No line is held on through it for a ramp-down: every enable request went first. */
    vTaskDelay(pdMS_TO_TICKS(NP_RUNNER_SHUTDOWN_MS));

    /* Flush all active stops */
    process_stops(UINT32_MAX);

    /* Finalise records */
    s_ctx.uhdr.duration_s   = total_ms / 1000U;
    s_ctx.uhdr.abort_reason = (uint8_t)s_ctx.abort_reason;
    /* The SHDR record gets none of these: duration, abort reason and the
     * modalities that ran are UHDR only (REQ-FWHUB-89, OI-PRIV-21).  It gets one
     * cause-free bit: did the session, or any channel in it, stop before its
     * scheduled end?  An abort for any reason, a cervical VNS fault for any reason
     * and a grant the safety MCU withdrew for any reason all set the same bit
     * (REQ-FWHUB-89 (c), OI-PRIV-22). */
    {
        const bool withdrawn = np_safety_spi_take_grant_withdrawn();
        s_ctx.shdr.stopped_early =
            (s_early_stop || withdrawn || s_ctx.abort_reason != NP_ABORT_NONE) ? 1U : 0U;
    }

    /* OI-FWHUB-10: each lattice socket's final dose into this session's file,
     * and this session's PBM counts to SHDR — every session, PBM or not, so the
     * record's presence says nothing about the modality (§6.8, F13). */
    np_pst_log_telemetry(total_ms);
    {
        np_pst_counts_t pbm_counts;
        np_pst_get_counts(&pbm_counts);
        np_log_shdr_pbm_session_counts(&pbm_counts);
    }

    np_log_session_end(&s_ctx.uhdr, &s_ctx.shdr);
    np_log_flush();

    /* OI-ACC-08: advance the consumable count of every modality this session
     * drove (the mask holds accepted drive commands only), persisted here —
     * not left to the heartbeat — so an unplug straight after the session
     * cannot lose the intranasal sleeve's one-session count. */
    np_cons_on_session_end(s_ctx.uhdr.mods_active_mask);

    /* REQ-FWHUB-93: every fitted and every driven module's running totals,
     * written once, here, before the session's records are wiped. */
    commit_module_usage(total_ms);

    /* REQ-FWHUB-84 (b), (d), OI-PRIV-39: every output is stopped and the records
     * are closed (np_log_session_end zeroed its own buffers, REQ-FWHUB-84 (c)), so
     * the protocol, the session records and the detector's signal state are
     * zeroed here, at every session end, however it ended.  Nothing a running
     * interlock needs is touched: the outputs are off, the detector's latch is
     * kept, and the next session's load and np_ppx_init() start from nothing. */
    taskENTER_CRITICAL();
    wipe_session_plaintext();
    taskEXIT_CRITICAL();
    np_ppx_wipe_signal();

    s_ctx.elapsed_ms = total_ms;
    s_ctx.state = (s_ctx.abort_reason == NP_ABORT_NONE)
                  ? NP_SESSION_COMPLETE
                  : NP_SESSION_FAULT;
    np_progress_notify();   /* SWR-SS-07: the app sees the end state and the length it ran */
    s_pending_cause = NP_HOLD_NONE;
    set_hold(NP_HOLD_NONE); /* SWR-SS-09: a session that is over is held by nothing */

    /* Every output is stopped and the records are closed: module detection may
     * probe again (OI-FWHUB-17). */
    np_lease_release();

    return np_runner_end_status(s_ctx.abort_reason);
}

/* REQ-FWHUB-85 (a)(b), OI-PRIV-37 (NP-PRIV-ANALYSIS-004).  A session the person stopped, or one a pause timed out, is
 * not a fault and must not light the red indicator; it used to return SAFETY_FAULT, as every non-NONE reason did.  The
 * list of non-faults is closed: a reason added to np_abort_reason_t is a fault until someone decides otherwise here. */
np_hub_status_t np_runner_end_status(np_abort_reason_t reason)
{
    switch (reason) {
    case NP_ABORT_NONE:          return NP_HUB_OK;
    case NP_ABORT_USER:          return NP_HUB_ERR_STOPPED;
    case NP_ABORT_PAUSE_TIMEOUT: return NP_HUB_ERR_STOPPED;
    default:                     return NP_HUB_ERR_SAFETY_FAULT;
    }
}

void np_runner_abort(np_abort_reason_t reason)
{
    s_ctx.abort_request = reason;
    xEventGroupSetBits(s_events, NP_EV_SESSION_ABORT);
}

np_hub_status_t np_runner_pause(void)
{
    if (np_runner_get_state() != NP_SESSION_RUNNING) {
        return NP_HUB_ERR_NO_SESSION;
    }
    if (s_gate.open) {
        return NP_HUB_ERR_RAMPING;   /* the protocol is ramping up: a stop is accepted, a pause is not */
    }
    xEventGroupSetBits(s_events, NP_EV_SESSION_PAUSE);
    return NP_HUB_OK;
}

np_hub_status_t np_runner_halt(np_hold_cause_t cause)
{
    const np_session_state_t st = np_runner_get_state();
    if (st != NP_SESSION_RUNNING && st != NP_SESSION_PAUSED) {
        return NP_HUB_ERR_NO_SESSION;
    }
    if (np_hold_outranks(cause, s_pending_cause)) {
        s_pending_cause = cause;       /* a detector cause is not lowered by a person's panic posted in the same tick */
    }
    /* Never refused for a ramp: the gate is closed by the loop (do_panic). */
    xEventGroupSetBits(s_events, NP_EV_SESSION_PANIC);
    return NP_HUB_OK;
}

np_hub_status_t np_runner_panic(void)
{
    return np_runner_halt(NP_HOLD_USER_PANIC);
}

np_hub_status_t np_runner_resume(void)
{
    if (np_runner_get_state() != NP_SESSION_PAUSED) {
        return NP_HUB_ERR_NO_SESSION;
    }
    if (held_by_detector()) {
        return NP_HUB_ERR_PPX_HALT;   /* a detector hold is ended only by a stop */
    }
    if (s_gate.open) {
        return NP_HUB_ERR_RAMPING;   /* already resuming */
    }
    xEventGroupSetBits(s_events, NP_EV_SESSION_RESUME);
    return NP_HUB_OK;
}

np_session_state_t np_runner_get_state(void)
{
    np_session_state_t st;
    taskENTER_CRITICAL();
    st = s_ctx.state;
    taskEXIT_CRITICAL();
    return st;
}

uint32_t np_runner_elapsed_ms(void)
{
    if (s_ctx.state != NP_SESSION_RUNNING && s_ctx.state != NP_SESSION_PAUSED) {
        return 0U;
    }
    return elapsed_ms_now();
}

#ifdef NPTEST_HOST
/* Host-test inspection (REQ-FWHUB-84 (b)): the runner's context as it stands. */
const np_runner_ctx_t *np_runner_test_ctx(void)
{
    return &s_ctx;
}
#endif
