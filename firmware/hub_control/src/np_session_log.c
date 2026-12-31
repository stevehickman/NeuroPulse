/*
 * NeurOne Hub Control Program — Session Logger (UHDR / SHDR)
 * Document: NP-FW-HUB-001 Rev 1 §6
 *
 * All writes are buffered; np_log_flush() triggers eMMC writes.  A buffer is
 * always appended before it is synced (§6.5).
 * EEG sample blocks bypass the main buffer and go directly to HAL to avoid
 * copying 12 KB/s through a small intermediate buffer — after the buffered
 * UHDR records ahead of them, so a session file stays in time order.
 *
 * Data routing follows NP-FW-EMMC-001 Rev 1 §12:
 *  UHDR: session UUID+timestamps, dose, HRV waveforms, coherence, impedance,
 *        EEG band power, EEG waveforms, eye state, protocol parameters used.
 *        Commanded dose: every dispatched command (OI-FMEA-09).
 *  SHDR: device health metrics only — no HR values, no EEG amplitudes,
 *        no timestamps (only unsigned session count).  Session open/end
 *        markers pair by count to expose an unclean end (OI-FMEA-09).  The
 *        end record is {count, firmware version} only, and no SHDR record is
 *        written per telemetry tick (REQ-FWHUB-89, OI-PRIV-21).
 *
 * CONCURRENCY (OI-FWHUB-19, NP-FW-HUB-001 §6.7).  Four tasks call this logger.
 * Every entry point that touches logger state runs under one recursive lock
 * (a FreeRTOS recursive mutex on target, injected by np_log_set_lock()), so a
 * record is never torn and no buffered byte is lost to an interleaving.  The
 * one exception is np_log_shdr_fault(): the safety heartbeat calls it, and the
 * heartbeat must never wait behind an eMMC sync (REQ-FWHUB-02).  It copies the
 * record into a fixed queue under a short critical section and returns; the
 * next caller to take the lock moves the queue into s_shdr_buf.
 */

#include "np_session_log.h"
#include "np_adaptation_log.h"
#include "np_log_backend.h"    /* per-session UHDR files (OI-LFS-11) */
#include "np_log_hrv.h"        /* HRV session record (OI-HRV-03) */
#include "np_session_fitting.h"   /* the fitting frame layout (SWR-HV-02, SWR-HV-03) */
#include "np_module_usage.h"
#include "np_fault_state.h"    /* the faults as latest state (REQ-FWHUB-148) */
#include "np_port_auth.h"      /* each slot's latest verdict for the fleet (REQ-FWHUB-142) */
#include "np_warranty_token.h"  /* np_warranty_hal_trng_generate(): the hub's one TRNG seam (REQ-FWHUB-121) */
#include <string.h>

/* ── Internal buffers (flushed to eMMC by HAL) ───────────────────────────────── */

#define LOG_BUF_SIZE 4096U

static uint8_t  s_uhdr_buf[LOG_BUF_SIZE];
static size_t   s_uhdr_pos = 0U;

static uint8_t  s_shdr_buf[LOG_BUF_SIZE];
static size_t   s_shdr_pos = 0U;

/* memset_explicit() is C23; the firmware is built -std=c11.  A volatile function
 * pointer the compiler cannot prove dead keeps the clear of a buffer that is not
 * read again (firmware/uhdr_key).  REQ-FWHUB-84, OI-PRIV-39. */
static void *(*const volatile np_log_memset_fn)(void *, int, size_t) = memset;

static uint32_t s_device_session_count = 0U;

/* REQ-FWHUB-121 (OI-PRIV-41 Q1): the random ID of the current (or last) session, and whether it has one.  It names the
 * session's UHDR file, or, when that file could not be created, the session all the same (REQ-FWHUB-121 (f)).  Kept
 * until the next session starts, as the count is, so a cervical fault reported after the session's end still names it.
 * Never written to SHDR. */
static uint8_t s_uhdr_session_id[NP_LOG_UHDR_SESSION_ID_LEN];
static bool    s_uhdr_session_has_id = false;

/* REQ-FWHUB-124 (a): the ID np_log_session_draw_id() drew when np_runner_load() admitted a protocol, until
 * np_log_session_start() takes it for that protocol's session.  Touched only under the logger lock.  Not reported by
 * np_log_session_uhdr_id(): no session has it until it starts. */
static uint8_t s_next_id[NP_LOG_UHDR_SESSION_ID_LEN];
static bool    s_next_has_id = false;

/* REQ-FWHUB-124 (c) (OI-PRIV-41 point 10, the principal, 2026-12-12): set when a session's ID could not be drawn, and
 * cleared only by np_log_init(), at boot.  While it holds, no session is given an ID, so none runs until a restart.
 * Written under the critical section, so np_log_session_id_refused() reads it whole from another task. */
static bool    s_id_refused = false;

/* ── The logger lock (OI-FWHUB-19) ────────────────────────────────────────────── */

static np_log_lock_fn s_lock;
static np_log_lock_fn s_unlock;
static unsigned       s_depth;          /* nesting; touched only by the holder */

static void fault_queue_drain(void);

/* Take the lock.  The outermost take also moves any queued SHDR faults into
 * s_shdr_buf, so they are drained at the runner's tick rate during a session
 * and ahead of whatever record the caller is about to write. */
static void take(void)
{
    if (s_lock != NULL) { s_lock(); }
    if (++s_depth == 1U) {
        fault_queue_drain();
    }
}

static void give(void)
{
    s_depth--;
    if (s_unlock != NULL) { s_unlock(); }
}

void np_log_set_lock(np_log_lock_fn lock, np_log_lock_fn unlock)
{
    s_lock   = lock;
    s_unlock = unlock;
}

void np_log_lock(void)   { take(); }
void np_log_unlock(void) { give(); }

/* ── The SHDR fault queue (OI-FWHUB-19) ──────────────────────────────────────── */

typedef struct {
    uint32_t count;       /* the session count in force when the fault was logged */
    uint8_t  slot;
    uint8_t  type;
    uint8_t  code;
} fault_entry_t;

static fault_entry_t s_fq[NP_LOG_FAULT_QUEUE_MAX];
static uint32_t      s_fq_head;
static uint32_t      s_fq_len;
static uint32_t      s_fq_dropped;

static np_log_crit_enter_fn s_crit_enter;
static np_log_crit_exit_fn  s_crit_exit;

static uint32_t crit_enter(void) { return (s_crit_enter != NULL) ? s_crit_enter() : 0U; }
static void     crit_exit(uint32_t saved) { if (s_crit_exit != NULL) { s_crit_exit(saved); } }

void np_log_set_fault_crit(np_log_crit_enter_fn enter, np_log_crit_exit_fn exit_fn)
{
    s_crit_enter = enter;
    s_crit_exit  = exit_fn;
}

uint32_t np_log_shdr_fault_dropped(void)
{
    uint32_t saved = crit_enter();
    uint32_t n = s_fq_dropped;
    crit_exit(saved);
    return n;
}

/* ── Buffer hand-down ─────────────────────────────────────────────────────────── */

/* Hand everything buffered to the HAL, append only — no sync.  Used where
 * order matters but durability is not the point (the EEG direct path). */
static void uhdr_append_buffered(void)
{
    if (s_uhdr_pos > 0U) {
        np_log_hal_uhdr_append(s_uhdr_buf, s_uhdr_pos);
        s_uhdr_pos = 0U;
    }
}

static void shdr_append_buffered(void)
{
    if (s_shdr_pos > 0U) {
        np_log_hal_shdr_append(s_shdr_buf, s_shdr_pos);
        s_shdr_pos = 0U;
    }
}

/* Append, THEN sync: the sync covers the bytes just handed down (§6.5).  The
 * one path by which buffered records become durable — never sync first.
 * UHDR: also called at both session boundaries, so no record crosses into the
 * wrong session's file (OI-LFS-11). */
static void uhdr_drain(void)
{
    uhdr_append_buffered();
    np_log_hal_uhdr_flush();
}

static void shdr_drain(void)
{
    shdr_append_buffered();
    np_log_hal_shdr_flush();
}

/* ── Serialization helpers ────────────────────────────────────────────────────── */

static bool uhdr_write(const void *data, size_t len)
{
    if (len > LOG_BUF_SIZE) {
        return false;
    }
    if (s_uhdr_pos + len > LOG_BUF_SIZE) {
        uhdr_drain();
    }
    memcpy(s_uhdr_buf + s_uhdr_pos, data, len);
    s_uhdr_pos += len;
    return true;
}

static bool shdr_write(const void *data, size_t len)
{
    if (len > LOG_BUF_SIZE) {
        return false;
    }
    if (s_shdr_pos + len > LOG_BUF_SIZE) {
        shdr_drain();
    }
    memcpy(s_shdr_buf + s_shdr_pos, data, len);
    s_shdr_pos += len;
    return true;
}

static void uhdr_u8(uint8_t tag) { uhdr_write(&tag, 1U); }
static void shdr_u8(uint8_t tag) { shdr_write(&tag, 1U); }

/* REQ-FWHUB-121: a UHDR session's name, from the TRNG.  A draw whose bytes are all the same is not a TRNG draw (a stuck
 * or unclocked source reads as all 0 or all 1), and is refused as np_upload_challenge.c and np_warranty_token.c refuse
 * one. */
static bool draw_uhdr_session_id(uint8_t id[NP_LOG_UHDR_SESSION_ID_LEN])
{
    if (np_warranty_hal_trng_generate(id, NP_LOG_UHDR_SESSION_ID_LEN) != NP_HUB_OK) {
        return false;
    }
    for (size_t i = 1U; i < NP_LOG_UHDR_SESSION_ID_LEN; i++) {
        if (id[i] != id[0]) {
            return true;
        }
    }
    return false;
}

/* ── Public API ───────────────────────────────────────────────────────────────── */

static np_log_count_commit_fn s_count_commit;    /* OI-LFS-12 */

uint32_t np_log_session_count(void)
{
    return s_device_session_count;
}

bool np_log_session_uhdr_id(uint8_t out[NP_LOG_UHDR_SESSION_ID_LEN])
{
    if (out == NULL) { return false; }
    const uint32_t saved = crit_enter();
    const bool has_id = s_uhdr_session_has_id;
    if (has_id) {
        memcpy(out, s_uhdr_session_id, NP_LOG_UHDR_SESSION_ID_LEN);
    }
    crit_exit(saved);
    return has_id;
}

void np_log_set_count_commit(np_log_count_commit_fn fn)
{
    s_count_commit = fn;
}

void np_log_init(uint32_t device_session_count)
{
    take();
    s_uhdr_pos             = 0U;
    s_shdr_pos             = 0U;
    /* REQ-FWHUB-123 (b): the count in force is the larger of the Config record's and the copy beside the SHDR log.
     * A Config commit that failed before a restart leaves the copy ahead; a lost Config record seeds 0.  A copy that
     * cannot be read adds nothing. */
    uint32_t copy = 0U;
    if ((np_log_backend_count_load(&copy) == NP_HUB_OK) && (copy > device_session_count)) {
        device_session_count = copy;
    }
    s_device_session_count = device_session_count;
    uint32_t saved = crit_enter();
    s_fq_head    = 0U;
    s_fq_len     = 0U;
    s_fq_dropped = 0U;
    np_log_memset_fn(s_uhdr_session_id, 0, sizeof s_uhdr_session_id);   /* no session since boot names nothing */
    s_uhdr_session_has_id = false;
    s_id_refused          = false;   /* REQ-FWHUB-124 (c): only a restart clears the refusal */
    crit_exit(saved);
    np_log_memset_fn(s_next_id, 0, sizeof s_next_id);
    s_next_has_id = false;
    give();
}

/* REQ-FWHUB-124 (c): latch the refusal.  Caller holds the logger lock. */
static void refuse_session_ids(void)
{
    const uint32_t saved = crit_enter();
    s_id_refused = true;
    crit_exit(saved);
    np_log_memset_fn(s_next_id, 0, sizeof s_next_id);
    s_next_has_id = false;
}

bool np_log_session_id_refused(void)
{
    const uint32_t saved = crit_enter();
    const bool refused = s_id_refused;
    crit_exit(saved);
    return refused;
}

np_hub_status_t np_log_session_draw_id(void)
{
    take();
    uint8_t id[NP_LOG_UHDR_SESSION_ID_LEN];
    const bool drawn = !np_log_session_id_refused() && draw_uhdr_session_id(id);
    if (drawn) {
        memcpy(s_next_id, id, sizeof s_next_id);   /* a draw for a protocol that never started is replaced, not kept */
        s_next_has_id = true;
    } else {
        refuse_session_ids();
    }
    np_log_memset_fn(id, 0, sizeof id);
    give();
    return drawn ? NP_HUB_OK : NP_HUB_ERR_NO_SESSION_ID;
}

/* REQ-FWHUB-124 (b), (c): refuse the session that could not be named, and every later one until a restart.  The
 * previous session's file is ended and none is opened, so the UHDR stream fails closed (np_log_backend_session_begin()
 * with no name); nothing is written, to UHDR or SHDR; and the last session's ID stays published, since no session
 * started (REQ-FWHUB-121 (d)).  Caller holds the logger lock, which this gives back. */
static np_hub_status_t refuse_session(uint8_t id[NP_LOG_UHDR_SESSION_ID_LEN])
{
    np_log_memset_fn(id, 0, NP_LOG_UHDR_SESSION_ID_LEN);
    refuse_session_ids();
    (void)np_log_backend_session_begin(NULL);
    give();
    return NP_HUB_ERR_NO_SESSION_ID;
}

np_hub_status_t np_log_session_start(const np_session_uhdr_record_t *rec)
{
    if (rec == NULL) { return NP_HUB_ERR_INVALID_ARG; }
    take();

    /* Anything still buffered belongs to the previous session's file. */
    uhdr_drain();

    /* REQ-FWHUB-124 (a), (b): the ID np_runner_load() drew when it admitted this session's protocol, or, for a caller
     * that drew none, one drawn now.  With none, the session is refused before anything is counted or written. */
    uint8_t id[NP_LOG_UHDR_SESSION_ID_LEN];
    bool    has_id;
    if (s_next_has_id) {
        memcpy(id, s_next_id, sizeof id);
        np_log_memset_fn(s_next_id, 0, sizeof s_next_id);
        s_next_has_id = false;
        has_id = true;
    } else {
        has_id = !np_log_session_id_refused() && draw_uhdr_session_id(id);
    }
    if (!has_id) {
        return refuse_session(id);
    }

    /* EMMC-SHDR-09: the count increments at session start, and is saved first
     * (OI-LFS-12).  It is SHDR only: it no longer names the UHDR file
     * (REQ-FWHUB-121; OI-PRIV-41 Q1, the principal, 2026-11-23), so no file
     * name steps it past a count already used.  It is saved twice, to Config
     * and beside the SHDR log, and np_log_init() starts from the larger at the
     * next boot (REQ-FWHUB-123 (a), (b)).  A failed save does not stop the
     * session; it is recorded below, after the SESSION_OPEN marker. */
    s_device_session_count++;
    uint8_t unsaved = 0U;
    if ((s_count_commit != NULL) && (s_count_commit(s_device_session_count) != NP_HUB_OK)) {
        unsaved |= NP_LOG_COUNT_UNSAVED_CONFIG;
    }
    if (np_log_backend_count_save(s_device_session_count) != NP_HUB_OK) {
        unsaved |= NP_LOG_COUNT_UNSAVED_COPY;
    }

    /* REQ-FWHUB-121: this session's UHDR file is named by its random 128-bit
     * ID.  A file that already has the name gets a fresh draw, never a reopen
     * (OI-LFS-11).  A re-draw that fails or is degenerate names nothing, and so
     * does an ID that named an existing file on every try (it is another
     * session's): the session is refused (REQ-FWHUB-124 (b)), after the count
     * was saved, so that count names no session.  A drawn ID whose file could
     * not be created for another reason (UHDR not mounted, full, an I/O error)
     * still names the session: no file has it, so it joins to nothing, and a
     * cervical fault in the session is still recorded under it (REQ-FWHUB-121
     * (f), REQ-FWHUB-122 (a)). */
    bool named = false;
    for (uint32_t probe = 0U; probe < NP_LOG_SESSION_PROBE_MAX; probe++) {
        if ((probe > 0U) && !draw_uhdr_session_id(id)) {
            break;
        }
        if (np_log_backend_session_begin(id) != NP_HUB_ERR_LOG_EXISTS) {
            named = true;
            break;
        }
    }
    if (!named) {
        return refuse_session(id);
    }
    {
        /* Published whole under the critical section: a cervical fault reported from another task reads the previous
         * session's ID or this one's, never a mix (np_log_session_uhdr_id()). */
        const uint32_t saved = crit_enter();
        memcpy(s_uhdr_session_id, id, sizeof s_uhdr_session_id);
        s_uhdr_session_has_id = true;
        crit_exit(saved);
        np_log_memset_fn(id, 0, sizeof id);
    }

    /* UHDR: session start record */
    uhdr_u8(NP_LOG_TAG_UHDR_SESSION_START);
    uhdr_write(rec->session_uuid, NP_HUB_PROTO_UUID_LEN);
    uhdr_write(&rec->start_unix,  sizeof(rec->start_unix));
    uhdr_write(&rec->mods_active_mask, sizeof(rec->mods_active_mask));

    /* SHDR: the dirty-session marker (OI-FMEA-09).  The count only. */
    shdr_u8(NP_LOG_TAG_SHDR_SESSION_OPEN);
    shdr_write(&s_device_session_count, sizeof(s_device_session_count));

    /* REQ-FWHUB-123 (c): a save of the count that failed, so service sees it.
     * The count and which save failed: nothing about the person or the session. */
    if (unsaved != 0U) {
        shdr_u8(NP_LOG_TAG_SHDR_COUNT_UNSAVED);
        shdr_write(&s_device_session_count, sizeof(s_device_session_count));
        shdr_u8(unsaved);
    }

    /* Both durable before the caller starts stimulating: a marker that could
     * be lost with the session it marks would mark nothing. */
    uhdr_drain();
    shdr_drain();
    give();
    return NP_HUB_OK;
}

void np_log_command(const np_session_cmd_t *cmd, uint32_t session_ms,
                    bool accepted)
{
    if (cmd == NULL || cmd->params_len > NP_HUB_PROTO_PARAMS_MAX) { return; }
    take();

    const uint8_t mod_type = (uint8_t)cmd->mod_type;
    const uint8_t acc      = accepted ? 1U : 0U;

    uhdr_u8(NP_LOG_TAG_UHDR_COMMAND);
    uhdr_write(&session_ms,        sizeof(session_ms));
    uhdr_write(&mod_type,          1U);
    uhdr_write(&cmd->target_kind,  1U);
    uhdr_write(&cmd->slot_id,      1U);
    uhdr_write(&acc,               1U);
    uhdr_write(&cmd->params_len,   sizeof(cmd->params_len));
    if (cmd->params_len > 0U) {
        uhdr_write(cmd->params, cmd->params_len);
    }
    if (cmd->target_kind == NP_PROTO_TARGET_SOCKET_MASK) {
        uhdr_write(cmd->socket_mask, NP_HUB_SOCKET_MASK_BYTES);
    }
    give();
}

void np_log_session_end(const np_session_uhdr_record_t *uhdr_rec,
                         const np_session_shdr_record_t *shdr_rec)
{
    /* Adaptation events still in the ring belong to this session: move them
     * into the buffer while its file is open, ahead of the session-end record.
     * Left for the caller's np_log_flush(), they would reach a closed file and
     * no file at all (OI-FWHUB-15).  The lock is taken first, which also moves
     * any queued SHDR fault into the buffer ahead of the session-end record. */
    take();
    np_adapt_log_flush();

    if (uhdr_rec != NULL) {
        uhdr_u8(NP_LOG_TAG_UHDR_SESSION_END);
        uhdr_write(uhdr_rec->session_uuid, NP_HUB_PROTO_UUID_LEN);
        uhdr_write(&uhdr_rec->duration_s,    sizeof(uhdr_rec->duration_s));
        uhdr_write(&uhdr_rec->abort_reason,  sizeof(uhdr_rec->abort_reason));
        uhdr_write(&uhdr_rec->mods_active_mask, sizeof(uhdr_rec->mods_active_mask));
    }

    if (shdr_rec != NULL) {
        /* SHDR: the session count, the firmware version and the cause-free
         * stopped-early flag, and nothing else (REQ-FWHUB-89).  Duration, abort
         * reason, the modalities that ran and the cause of any stop describe the
         * session and stay in the UHDR record above (§5.1).  The flag is written
         * as 0 or 1 in every record, so its presence says nothing. */
        const uint8_t stopped_early = (shdr_rec->stopped_early != 0U) ? 1U : 0U;
        shdr_u8(NP_LOG_TAG_SHDR_SESSION_END);
        shdr_write(&s_device_session_count,  sizeof(s_device_session_count));
        shdr_write(shdr_rec->firmware_version, sizeof(shdr_rec->firmware_version));
        shdr_write(&stopped_early, 1U);
    }

    /* The session-end record is the last thing in this session's file. */
    uhdr_drain();
    (void)np_log_backend_session_end();
    if (s_shdr_pos > 0U) {
        shdr_drain();
    }

    /* REQ-FWHUB-84 (c), OI-PRIV-39: the session's records are in its file (or
     * were refused by it); none of them stays in RAM.  The record buffer is
     * zeroed whole, not only the bytes last written, because earlier drains
     * leave their bytes behind until overwritten, and the adaptation ring is
     * zeroed after it was drained above.  Every session end, whatever it held,
     * so the clear says nothing about what the session did (CLAUDE.md §5.1). */
    np_log_memset_fn(s_uhdr_buf, 0, sizeof s_uhdr_buf);
    s_uhdr_pos = 0U;
    np_adapt_log_wipe();
    give();
}

void np_log_telemetry(const np_telem_record_t *rec)
{
    if (rec == NULL) { return; }
    take();

    switch (rec->mod_type) {

    case NP_MOD_PBM_BASE:
    case NP_MOD_PBM_SMART: {
        const np_telem_pbm_t *p = &rec->data.pbm;
        /* UHDR: dose per zone — reveals treatment received. */
        uhdr_u8(NP_LOG_TAG_UHDR_PBM_DOSE);
        uhdr_write(&rec->session_ms,       sizeof(rec->session_ms));
        uhdr_write(&rec->slot,             sizeof(rec->slot));
        uhdr_write(p->dose_J_cm2,          sizeof(p->dose_J_cm2));
        uhdr_write(&p->irradiance_mW_cm2,  sizeof(p->irradiance_mW_cm2));
        /* Nothing to SHDR from session telemetry (REQ-FWHUB-89 (b)): the
         * PD ratio trend comes only from the idle latest-state record, never
         * from session data (F9, 2026-09-27), and a per-tick record would
         * count the session's seconds and mark that PBM ran. */
        break;
    }

    case NP_MOD_EEG: {
        const np_telem_eeg_t *e = &rec->data.eeg;
        /* UHDR: impedance per channel and band power — user physiology. */
        uhdr_u8(NP_LOG_TAG_UHDR_EEG_IMPEDANCE);
        uhdr_write(&rec->session_ms,        sizeof(rec->session_ms));
        uhdr_write(e->impedance_kohm,       sizeof(e->impedance_kohm));
        uhdr_u8(NP_LOG_TAG_UHDR_EEG_BAND);
        uhdr_write(&rec->session_ms,        sizeof(rec->session_ms));
        uhdr_write(&e->dominant_band,       sizeof(e->dominant_band));
        uhdr_write(e->band_power_db,        sizeof(e->band_power_db));
        /* Nothing to SHDR (REQ-FWHUB-89 (b)): a record per tick carried no
         * calibration data, and its count per session was the session's
         * length in seconds. */
        break;
    }

    case NP_MOD_VNS_HRV: {
        const np_telem_vns_hrv_t *h = &rec->data.vns_hrv;
        /* UHDR: HRV time series, coherence, HR, impedance — user physiology. */
        uhdr_u8(NP_LOG_TAG_UHDR_VNS_HRV);
        uhdr_write(&rec->session_ms,        sizeof(rec->session_ms));
        uhdr_write(&h->rmssd_ms,            sizeof(h->rmssd_ms));
        uhdr_write(&h->coherence_score,     sizeof(h->coherence_score));
        uhdr_write(&h->hr_bpm,              sizeof(h->hr_bpm));
        uhdr_write(&h->impedance_ohm,       sizeof(h->impedance_ohm));
        /* Nothing to SHDR, contact_confirmed included: the flag is derived from the
         * contact impedance check, which measures through the wearer, so it is UHDR
         * like the reading itself (OI-PRIV-40, NP-PRIV-ANALYSIS-004;
         * data-architecture-detail.md §5.1).  The UHDR record above does not
         * write it today, and no SHDR record carries it, on disconnect or
         * otherwise. */
        break;
    }

    case NP_MOD_BES_TACS:
    case NP_MOD_TDCS: {
        const np_telem_stim_t *s = &rec->data.stim;
        /* UHDR: delivered current and charge — treatment parameters received. */
        uhdr_u8(NP_LOG_TAG_UHDR_STIM);
        uhdr_write(&rec->session_ms,        sizeof(rec->session_ms));
        uhdr_write(&rec->slot,              sizeof(rec->slot));
        uhdr_write(&s->current_ua,          sizeof(s->current_ua));
        uhdr_write(&s->charge_uC,           sizeof(s->charge_uC));
        uhdr_write(&s->impedance_kohm,      sizeof(s->impedance_kohm));
        break;
    }

    case NP_MOD_VISUAL: {
        const np_telem_visual_t *v = &rec->data.visual;
        /* UHDR: eye_open state and the photoparoxysmal halt — both are about the person. The halt is a
         * byte in every visual record, set or clear, so the record's presence and length never depend on it.
         * Nothing about the halt goes to SHDR: a record written only when a photoparoxysmal discharge was
         * detected would publish that neurological event (CLAUDE.md §5.1 rule 2; REQ-FWHUB-88; OI-PRIV-22,
         * NP-PRIV-ANALYSIS-004). */
        const uint8_t ppx_halt = v->ppx_halt ? 1U : 0U;
        uhdr_u8(NP_LOG_TAG_UHDR_VISUAL);
        uhdr_write(&rec->session_ms,        sizeof(rec->session_ms));
        uhdr_write(&v->eye_open,            sizeof(v->eye_open));
        uhdr_write(&ppx_halt,               1U);
        break;
    }

    default:
        break;
    }
    give();
}

/* ── HRV session record (OI-HRV-03, NP-FW-HRV-001 §8.1) ───────────────────── */

void np_log_hrv_session(const np_hrv_session_record_t *rec,
                        np_hrv_status_t                reason)
{
    if (rec == NULL) { return; }
    take();
    const int8_t r = (int8_t)reason;
    uhdr_u8(NP_LOG_TAG_UHDR_HRV_SESSION);
    uhdr_write(&r,                     1U);
    uhdr_write(&rec->duration_s,       sizeof(rec->duration_s));
    uhdr_write(&rec->protocol,         sizeof(rec->protocol));
    uhdr_write(&rec->target_rate_bpm,  sizeof(rec->target_rate_bpm));
    uhdr_write(&rec->mean_coherence,   sizeof(rec->mean_coherence));
    uhdr_write(&rec->min_coherence,    sizeof(rec->min_coherence));
    uhdr_write(&rec->max_coherence,    sizeof(rec->max_coherence));
    uhdr_write(&rec->mean_rmssd_ms,    sizeof(rec->mean_rmssd_ms));
    uhdr_write(&rec->rr_sample_count,  sizeof(rec->rr_sample_count));
    uhdr_write(&rec->tavns_stim_count, sizeof(rec->tavns_stim_count));
    give();
}

/* ── Socket-path PBM (OI-FWHUB-10, NP-FW-HUB-001 §6.8) ─────────────────────── */

void np_log_session_fitting(const uint8_t *frame, size_t len)
{
    /* format (1), hardware version (1), rules stamp (39), n (1), n bytes (np_session_fitting.h): a frame that is not
     * this format, disagrees with its own count, or carries a stamp no writer produces (an origin above 2, or origin 0
     * with anything after it) is not a record. */
    if (frame == NULL || len < NP_FITTING_HDR_LEN || frame[0] != NP_FITTING_FORMAT ||
        (size_t)frame[NP_FITTING_IDX_COUNT] + NP_FITTING_HDR_LEN != len || frame[NP_FITTING_IDX_COUNT] == 0U) { return; }
    if (frame[NP_FITTING_IDX_STAMP] > 2U) { return; }
    if (frame[NP_FITTING_IDX_STAMP] == 0U) {
        for (size_t k = 1U; k < NP_HUB_PROTO_RULES_STAMP_LEN; k++) {
            if (frame[NP_FITTING_IDX_STAMP + k] != 0U) { return; }
        }
    }
    take();
    uhdr_u8(NP_LOG_TAG_UHDR_FITTING);
    uhdr_write(frame, len);
    uhdr_drain();   /* durable before the first command is dispatched */
    give();
}

void np_log_session_pause(uint32_t session_ms, bool paused, uint16_t unrestored)
{
    const uint8_t ev = paused ? 1U : 0U;
    take();
    uhdr_u8(NP_LOG_TAG_UHDR_PAUSE);
    uhdr_write(&session_ms, sizeof(session_ms));
    uhdr_write(&ev,         1U);
    uhdr_write(&unrestored, sizeof(unrestored));
    give();
}

void np_log_pbm_socket(const np_pst_socket_record_t *rec, uint32_t session_ms)
{
    if (rec == NULL || rec->socket_id >= (NP_HUB_SOCKET_MASK_BYTES * 8U)) { return; }
    take();
    const uint8_t sock = (uint8_t)rec->socket_id;
    uhdr_u8(NP_LOG_TAG_UHDR_PBM_SOCKET);
    uhdr_write(&session_ms,             sizeof(session_ms));
    uhdr_write(&sock,                   1U);
    uhdr_write(&rec->mod_type,          1U);
    uhdr_write(&rec->flags,             1U);
    uhdr_write(&rec->ntc_c,             sizeof(rec->ntc_c));
    uhdr_write(&rec->ntc_peak_c,        sizeof(rec->ntc_peak_c));
    uhdr_write(rec->dose_J_cm2,         sizeof(rec->dose_J_cm2));
    uhdr_write(rec->irradiance_mW_cm2,  sizeof(rec->irradiance_mW_cm2));
    give();
}

void np_log_shdr_pbm_socket_health(const np_pst_health_record_t *rec)
{
    if (rec == NULL || rec->socket_id >= (NP_HUB_SOCKET_MASK_BYTES * 8U)) { return; }
    take();
    const uint8_t sock = (uint8_t)rec->socket_id;
    shdr_u8(NP_LOG_TAG_SHDR_PBM_TILE_HEALTH);
    shdr_write(&sock,                   1U);
    shdr_write(&rec->mod_type,          1U);
    shdr_write(&rec->health_flags,      1U);
    shdr_write(rec->verdict,            sizeof(rec->verdict));
    shdr_write(&rec->cal_source,        1U);
    shdr_write(rec->pd1_pct,            sizeof(rec->pd1_pct));
    give();
}

void np_log_shdr_pbm_session_counts(const np_pst_counts_t *counts)
{
    np_pst_counts_t zero = { 0U, 0U, 0U };
    const np_pst_counts_t *c = (counts != NULL) ? counts : &zero;
    take();
    shdr_u8(NP_LOG_TAG_SHDR_PBM_COUNTS);
    shdr_write(&s_device_session_count, sizeof(s_device_session_count));
    shdr_write(&c->throttle_events,     sizeof(c->throttle_events));
    shdr_write(&c->predrive_refusals,   sizeof(c->predrive_refusals));
    shdr_write(&c->drive_faults,        sizeof(c->drive_faults));
    give();
}

static np_log_in_isr_fn s_in_isr;    /* OI-FWHUB-14 */

void np_log_set_isr_check(np_log_in_isr_fn fn)
{
    s_in_isr = fn;
}

np_hub_status_t np_log_eeg_sample_block(const uint8_t *samples,
                                         uint16_t       n_samples,
                                         uint32_t       session_ms)
{
    /* OI-FWHUB-14: refused from an ISR before anything is touched.  The ring,
     * s_uhdr_buf and the backend staging below are unsynchronized state the
     * task-side logger may be part-way through; the DMA ISR queues the block
     * to a task instead (§8.2). */
    if (s_in_isr != NULL && s_in_isr()) { return NP_HUB_ERR_GENERIC; }
    if (samples == NULL || n_samples == 0U) { return NP_HUB_ERR_INVALID_ARG; }
    take();

    /* Every UHDR record logged before this block goes to the file before it —
     * the adaptation ring first, since its events reach s_uhdr_buf only when
     * drained — so a session file stays in time order.  Append only: order,
     * not durability, is what this path owes, and a sync here would cost one
     * per block. */
    np_adapt_log_flush();
    uhdr_append_buffered();

    /* The samples themselves bypass the buffer — avoids a 12 KB/s copy. */
    uint8_t hdr[7];
    hdr[0] = 0xEEU; /* EEG raw sample block tag */
    hdr[1] = (uint8_t)(session_ms >> 24);
    hdr[2] = (uint8_t)(session_ms >> 16);
    hdr[3] = (uint8_t)(session_ms >> 8);
    hdr[4] = (uint8_t)(session_ms);
    hdr[5] = (uint8_t)(n_samples >> 8);
    hdr[6] = (uint8_t)(n_samples);
    np_log_hal_uhdr_append(hdr, sizeof(hdr));
    np_log_hal_uhdr_append(samples,
                           (size_t)n_samples * NP_EEG_CHANNELS * NP_EEG_SAMPLE_BYTES);
    give();
    return NP_HUB_OK;
}

void np_log_shdr_zone_auth(uint8_t slot, np_hub_mod_type_t type, bool pass)
{
    /* No session count (OI-PRIV-38 (NP-PRIV-ANALYSIS-004) part 3, REQ-NASAL-16).
     * The record is written once per insertion of an authenticating accessory,
     * and the intranasal probe is inserted for every intranasal session, so a
     * count in each record made a per-session timeline of that modality's use:
     * the shape the principal's F14 ruling forbids for tiles.  The record is
     * the same four bytes for every caller and every result.
     * The slot's latest verdict for the fleet (REQ-FWHUB-142) is noted first, in RAM, so it and this record agree. */
    np_port_auth_note(slot, pass);
    take();
    shdr_u8(NP_LOG_TAG_SHDR_ZONE_AUTH);
    shdr_write(&slot, 1U);
    uint8_t t = (uint8_t)type;
    shdr_write(&t, 1U);
    uint8_t p = pass ? 1U : 0U;
    shdr_write(&p, 1U);
    give();
}

void np_log_shdr_fault(uint8_t slot, np_hub_mod_type_t type,
                        uint8_t fault_code, uint32_t session_ms)
{
    /* session_ms is NOT written to SHDR — SHDR never contains timestamps.
     * Only the session count (monotonic device state) is logged. */
    (void)session_ms;

    /* Never takes the logger lock (OI-FWHUB-19): the heartbeat calls this, and
     * the lock can be held across an eMMC sync.  The record is queued under a
     * critical section a few stores long, with the session count in force now,
     * and written by the next take().  A full queue keeps the faults already in
     * it — the first of a burst is the diagnostic one — and counts the rest. */
    fault_entry_t e;
    e.count = s_device_session_count;
    e.slot  = slot;
    e.type  = (uint8_t)type;
    e.code  = fault_code;

    uint32_t saved = crit_enter();
    if (s_fq_len < NP_LOG_FAULT_QUEUE_MAX) {
        s_fq[(s_fq_head + s_fq_len) % NP_LOG_FAULT_QUEUE_MAX] = e;
        s_fq_len++;
    } else {
        s_fq_dropped++;
    }
    crit_exit(saved);

    /* REQ-FWHUB-93: the module's running fault totals, outside the queue's
     * critical section.  A fault with no slot belongs to no module. */
    np_mu_note_fault(slot, (uint8_t)type, fault_code);
}

/* Called with the lock held, by the outermost take() only.  Each entry leaves
 * the queue under the critical section and is serialized outside it, so a
 * fault logged mid-drain is queued, not lost; the record layout is unchanged. */
static void fault_queue_drain(void)
{
    for (;;) {
        fault_entry_t e;
        uint32_t saved = crit_enter();
        if (s_fq_len == 0U) {
            crit_exit(saved);
            return;
        }
        e = s_fq[s_fq_head];
        s_fq_head = (s_fq_head + 1U) % NP_LOG_FAULT_QUEUE_MAX;
        s_fq_len--;
        crit_exit(saved);

        np_fault_state_note(e.type, e.code);   /* REQ-FWHUB-148 (a): the table and this log agree */
        shdr_u8(NP_LOG_TAG_SHDR_FAULT);
        shdr_write(&e.count, sizeof(e.count));
        shdr_write(&e.slot, 1U);
        shdr_write(&e.type, 1U);
        shdr_write(&e.code, 1U);
    }
}

void np_log_adapt_event(const np_adaptation_event_t *event)
{
    if (event == NULL) { return; }
    take();
    /* UHDR only — no SHDR routing for adaptation events (NP-PRIV-REM-001 STEP-33). */
    uhdr_u8(NP_LOG_TAG_UHDR_ADAPT_EVENT);
    uhdr_write(event, sizeof(np_adaptation_event_t));
    give();
}

#ifdef NPTEST_HOST
const uint8_t *np_log_test_uhdr_buf(size_t *len_out)
{
    if (len_out != NULL) { *len_out = sizeof s_uhdr_buf; }
    return s_uhdr_buf;
}
#endif

void np_log_flush(void)
{
    take();                 /* also moves queued SHDR faults into the buffer */
    np_adapt_log_flush();   /* drain the adaptation ring buffer first */
    /* UHDR syncs whether or not s_uhdr_buf holds anything: EEG sample blocks
     * reach the HAL without passing through it, so an empty buffer does not
     * mean nothing is waiting to be made durable (§6.5). */
    uhdr_drain();
    if (s_shdr_pos > 0U) {
        shdr_drain();
    }
    /* REQ-FWHUB-148 (c): a Config write only when a new kind of fault was noted.  A failed one is tried again at the
     * next flush. */
    (void)np_fault_state_sync();
    give();
}
