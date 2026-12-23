/*
 * NeurOne sLORETA-guided HD-tDCS — Session Orchestration
 * Document: NP-FW-HD-001 Rev 1 §8
 *
 * Drives the 5-stage workflow:
 *   EEG_ACQUIRE → SLORETA → MONTAGE → STIMULATION → COMPLETE
 *
 * UHDR and SHDR data routing follows NP-FW-EMMC-001 Rev 1 §12 classification.
 * UHDR data (user biology) is returned to caller via end_cb for encrypted write.
 * The session keeps no SHDR summary (OI-PRIV-75, NP-FW-HD-001 §8.2): every
 * field it held (montage, anode electrode, current, duration, mean impedance,
 * the impedance check's result, abort reason) is UHDR.  Device faults reach
 * SHDR through the hub's fault log, not from here.
 */

#include "np_hd_session.h"
#include <string.h>

/* ── Source power buffer ─────────────────────────────────────────────────────
 *
 * 2447 voxels x float32 = 9,788 B.  An ordinary static, so it lands in .bss,
 * which the application linker script puts in AXISRAM1 (NP-SW-CI-001 §4.16).
 * The figures below are the i.MX RT1062 image's, as measured then.
 *
 * ── WHY IT IS NOT IN EXTERNAL SDRAM ANY MORE.  NP-SW-CI-001 §4.13 ────────────
 *
 * This array used to carry __attribute__((section(".lpsdr4"))), and the comment
 * here used to say that ".lpsdr4" "names a region in the ARM linker script".
 * It did not, in any linker script in this repository: §4.12.2 found that no
 * SDRAM region and no address at 0x80000000 was declared anywhere, and that
 * nothing configures the SEMC controller that would make an external part
 * answer at all.  Measured with --gc-sections off, ld orphan-placed the array
 * at VMA 0x20000554 — inside DTCM, with a load address nothing copies from and
 * no zeroing — so it would have become 9,788 B of stale DTCM the moment
 * np_hd_session became reachable.  §4.12.2 made the link refuse rather than
 * mis-place, and raised establishing SDRAM as OI-SWCI-46.
 *
 * OI-SWCI-46 is closed by DELETING THE DEMAND, not by building the supply.
 * Three measured facts, in the order that decides it:
 *
 *   1. There is no part.  No BOM line, no schematic, no pinout, no timings — so
 *      a SEMC initialisation sequence written now would be invented register
 *      values for silicon nobody has run, which is the trade
 *      firmware/vendor/mcux_sdk/VERSION already refuses on the clock sequence.
 *   2. The demand fits on-chip several times over.  This array plus the ~205 KB
 *      weight matrix NP_HD_WEIGHT_MATRIX_BYTES describes is 215,336 B.  The
 *      staging region had 312,716 B unallocated as measured on the phase-10
 *      image (2026-09-03, arm-none-eabi-gcc 13.2.1), and the established DTCM
 *      a further ~439 KB.  A 32 MB external part would have been carrying
 *      0.64 % of itself.
 *   3. So the external memory is not load-bearing for sLORETA, and the only
 *      thing the .lpsdr4 attribute bought was a link that could not succeed.
 *
 * DTCM was NOT chosen, deliberately.  §4.12.3's rule stands: ucHeap earns DTCM
 * without a profiler because every task stack is cut from it, and that is a
 * property of the calling convention.  Which OTHER buffers are hot is a
 * question about a workload, this image cannot be profiled, and sLORETA has no
 * better claim than the rest of .bss.  It goes where the rest of .bss goes and
 * moves when there is a bench measurement to move it on.
 *
 * The linker script keeps a .lpsdr4 output section asserted empty, now with
 * KEEP() so that --gc-sections cannot hide a new one: adding any .lpsdr4 buffer
 * fails the link immediately rather than when it first becomes reachable.
 */

static float s_source_power[NP_HD_SLORETA_N_VOXELS];

/* ── Internal context ────────────────────────────────────────────────────────── */

struct np_hd_session {
    bool                     allocated;
    np_hd_stage_t            stage;
    np_hd_session_config_t   config;
    uint32_t                 stage_start_ms;

    /* sLORETA subsystem. */
    np_sloreta_ctx_t         sloreta;
    np_hd_sloreta_result_t   sloreta_result;

    /* Montage and stimulation. */
    np_hd_montage_t          montage;
    np_hd_stim_ctx_t         stim;

    /* Session record for UHDR (user biology — never transmitted by NeurOne). */
    np_hd_session_record_t   record;

    /* Display state. */
    np_hd_display_state_t    display;

    /* Callbacks. */
    np_hd_display_cb_t       display_cb;
    np_hd_session_end_cb_t   end_cb;
};

static struct np_hd_session s_session_pool;

/* memset_explicit() is C23; the firmware is built -std=c11.  A volatile function
 * pointer the compiler cannot prove dead keeps the clear (firmware/uhdr_key). */
static void *(*const volatile np_hd_memset_fn)(void *, int, size_t) = memset;

/*
 * REQ-FWHUB-84 (f), OI-PRIV-39: once the session record has gone to end_cb, the
 * person's EEG statistics (the sLORETA covariances and spectra) and the source
 * power map are zeroed.  Stimulation is already stopped on every path that calls
 * this.  The sLORETA result (the peak the montage was chosen from) is kept for
 * np_hd_session_get_sloreta_result() until np_hd_session_destroy() zeroes the
 * whole session.
 */
static void wipe_session_signals(np_hd_session_t *sess)
{
    np_sloreta_wipe(&sess->sloreta);
    np_hd_memset_fn(s_source_power, 0, sizeof s_source_power);
}

/* ── Safety MCU reply ─────────────────────────────────────────────────────────────
 *
 * A reply reaches a session through np_hd_session_safety_mcu_response(), which hands it to
 * np_hd_stim_safety_mcu_response() once.  The stim module applies it (the impedance result, the grant, or the FAULT a
 * refusal sets) and then calls the callback np_hd_session_check_impedance() installed, this one, which records the
 * session's part of it and returns.  A refusal needs nothing here: it is the stim module's FAULT, which
 * np_hd_session_tick() aborts on.
 *
 * This callback used to hand the reply back to np_hd_session_safety_mcu_response(), which handed it to the stim module
 * again, which called this again: every reply to a session recursed until the stack overflowed (OI-HD-08,
 * NP-FW-HD-001 §7.3).
 */
static void stim_safety_cb(np_hd_stim_ctx_t *stim_ctx,
                             bool              granted,
                             const float       impedance_kohm[])
{
    (void)granted;
    np_hd_session_t *sess = &s_session_pool;
    if (stim_ctx != &sess->stim || !impedance_kohm) {
        return;
    }
    /* Record impedance in UHDR only: the in-session check measures
     * through the wearer (data-architecture-detail.md §5.1). */
    /* The stim module's mean, over the montage's own electrodes (n_elec).  This used to average all
     * NP_HD_RING_ELECTRODE_COUNT entries, three of which the 2-electrode montage does not use. */
    sess->record.mean_impedance_kohm  = stim_ctx->mean_impedance_kohm;
    sess->display.mean_impedance_kohm = stim_ctx->mean_impedance_kohm;
}

/* ── Platform HAL stubs ──────────────────────────────────────────────────────── */

static void platform_ads1299_start(void)
{
    /* OI-HD-01: configure ADS1299 for 21-ch acquisition at 500 Hz,              */
    /* enable DMA, route EEG data to np_hd_session_push_eeg().                  */
    /* np_platform_ads1299_start(); */
}

static void platform_ads1299_stop(void)
{
    /* np_platform_ads1299_stop(); */
}

/* OI-HD-02 stub: not yet wired — callers currently pass now_ms explicitly.       */
static uint32_t platform_now_ms(void) __attribute__((unused));
static uint32_t platform_now_ms(void)
{
    /* OI-HD-02: return FreeRTOS tick count in ms.                               */
    /* return (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);              */
    return 0U;
}

/* ── Lifecycle ───────────────────────────────────────────────────────────────── */

np_hd_session_t *np_hd_session_create(const float               *weight_matrix,
                                        const np_hd_mni_t         *voxel_mni,
                                        const np_hd_session_config_t *config,
                                        np_hd_display_cb_t         display_cb,
                                        np_hd_session_end_cb_t     end_cb)
{
    if (!end_cb || !weight_matrix || !voxel_mni || !config) {
        return NULL;
    }
    if (s_session_pool.allocated) {
        return &s_session_pool;
    }

    memset(&s_session_pool, 0, sizeof(s_session_pool));
    s_session_pool.allocated  = true;
    s_session_pool.stage      = NP_HD_STAGE_IDLE;
    s_session_pool.config     = *config;
    s_session_pool.display_cb = display_cb;
    s_session_pool.end_cb     = end_cb;

    np_sloreta_init(&s_session_pool.sloreta, weight_matrix, voxel_mni,
                    NP_HD_SLORETA_N_VOXELS);

    return &s_session_pool;
}

void np_hd_session_destroy(np_hd_session_t *sess)
{
    if (sess) {
        platform_ads1299_stop();
        np_hd_stim_deinit(&sess->stim);
        wipe_session_signals(sess);
        np_hd_memset_fn(sess, 0, sizeof(*sess));
    }
}

/* ── Stage 1: EEG acquisition ────────────────────────────────────────────────── */

np_hd_status_t np_hd_session_start_eeg(np_hd_session_t *sess, uint32_t now_ms)
{
    if (!sess || !sess->allocated) {
        return NP_HD_ERR_INVALID_ARG;
    }
    if (sess->stage != NP_HD_STAGE_IDLE) {
        return NP_HD_ERR_SESSION_ACTIVE;
    }

    np_sloreta_reset(&sess->sloreta);
    sess->stage          = NP_HD_STAGE_EEG_ACQUIRE;
    sess->stage_start_ms = now_ms;
    sess->record.session_start_unix = now_ms / 1000U;  /* placeholder: use RTC */

    platform_ads1299_start();

    sess->display.stage = NP_HD_STAGE_EEG_ACQUIRE;
    if (sess->display_cb) {
        sess->display_cb(&sess->display);
    }

    return NP_HD_OK;
}

void np_hd_session_push_eeg(np_hd_session_t *sess,
                              const float      samples[][NP_HD_SLORETA_FFT_SIZE],
                              uint16_t         n_samples,
                              uint32_t         timestamp_ms)
{
    (void)timestamp_ms;
    if (!sess || sess->stage != NP_HD_STAGE_EEG_ACQUIRE) {
        return;
    }
    np_sloreta_push_epoch(&sess->sloreta, samples, n_samples);
}

/* ── Stage 2: sLORETA computation ───────────────────────────────────────────── */

np_hd_status_t np_hd_session_compute_sloreta(np_hd_session_t *sess, uint32_t now_ms)
{
    if (!sess || !sess->allocated) {
        return NP_HD_ERR_INVALID_ARG;
    }
    if (np_sloreta_epoch_count(&sess->sloreta) < NP_HD_SLORETA_EPOCHS) {
        return NP_HD_ERR_NOT_READY;
    }

    sess->stage          = NP_HD_STAGE_SLORETA;
    sess->stage_start_ms = now_ms;

    platform_ads1299_stop();

    np_hd_status_t ret = np_sloreta_compute_map(&sess->sloreta,
                                                  s_source_power,
                                                  NP_HD_SLORETA_N_VOXELS);
    if (ret != NP_HD_OK) {
        np_hd_session_abort(sess, ret, now_ms);
        return ret;
    }

    ret = np_sloreta_find_peak(&sess->sloreta, s_source_power,
                                NP_HD_SLORETA_N_VOXELS, &sess->sloreta_result);
    if (ret != NP_HD_OK) {
        np_hd_session_abort(sess, ret, now_ms);
        return ret;
    }

    /* Store sLORETA peak in UHDR record. */
    sess->record.peak_source_power = sess->sloreta_result.peak_source_power;
    sess->record.target_mni_x      = sess->sloreta_result.peak_mni.x;
    sess->record.target_mni_y      = sess->sloreta_result.peak_mni.y;
    sess->record.target_mni_z      = sess->sloreta_result.peak_mni.z;
    sess->record.eeg_duration_s    = (uint32_t)((now_ms - sess->stage_start_ms)
                                                  / 1000U + NP_HD_RESTING_DURATION_S);

    sess->stage = NP_HD_STAGE_MONTAGE;
    sess->display.stage   = NP_HD_STAGE_SLORETA;
    sess->display.sloreta = sess->sloreta_result;
    if (sess->display_cb) {
        sess->display_cb(&sess->display);
    }

    return NP_HD_OK;
}

np_hd_status_t np_hd_session_get_sloreta_result(const np_hd_session_t  *sess,
                                                  np_hd_sloreta_result_t *out)
{
    if (!sess || !out) {
        return NP_HD_ERR_INVALID_ARG;
    }
    if (!sess->sloreta_result.valid) {
        return NP_HD_ERR_NOT_READY;
    }
    *out = sess->sloreta_result;
    return NP_HD_OK;
}

/* ── Stage 3: Montage selection ──────────────────────────────────────────────── */

np_hd_status_t np_hd_session_select_montage(np_hd_session_t *sess, uint32_t now_ms)
{
    if (!sess || sess->stage != NP_HD_STAGE_MONTAGE) {
        return NP_HD_ERR_INVALID_ARG;
    }

    np_hd_mni_t target;
    if (sess->config.target == NP_HD_TARGET_CUSTOM) {
        target = sess->config.custom_target_mni;
    } else {
        np_hd_status_t ret = np_hd_clinical_target_mni(sess->config.target, &target);
        if (ret != NP_HD_OK) {
            np_hd_session_abort(sess, ret, now_ms);
            return ret;
        }
    }

    np_hd_status_t ret = np_hd_montage_from_mni(&target,
                                                   sess->config.montage_type,
                                                   &sess->montage);
    if (ret != NP_HD_OK) {
        np_hd_session_abort(sess, ret, now_ms);
        return ret;
    }

    sess->montage.anode_current_ua = sess->config.stim_current_ua
                                     ? sess->config.stim_current_ua
                                     : NP_HD_DEFAULT_CURRENT_UA;

    /* Populate UHDR record with montage details. */
    sess->record.montage_type      = (uint8_t)sess->montage.type;
    sess->record.center_electrode  = (uint8_t)sess->montage.center;
    sess->record.target_mni_x      = target.x;
    sess->record.target_mni_y      = target.y;
    sess->record.target_mni_z      = target.z;
    sess->record.anode_current_ua  = sess->montage.anode_current_ua;
    for (uint8_t k = 0U; k < NP_HD_RING_CATHODE_COUNT; k++) {
        sess->record.cathode_electrodes[k] = (uint8_t)sess->montage.cathodes[k];
    }

    sess->display.montage = sess->montage;
    sess->display.stage   = NP_HD_STAGE_MONTAGE;
    if (sess->display_cb) {
        sess->display_cb(&sess->display);
    }

    return NP_HD_OK;
}

np_hd_status_t np_hd_session_override_target(np_hd_session_t   *sess,
                                               const np_hd_mni_t *target_mni)
{
    if (!sess || !target_mni || sess->stage != NP_HD_STAGE_MONTAGE) {
        return NP_HD_ERR_INVALID_ARG;
    }
    sess->config.target            = NP_HD_TARGET_CUSTOM;
    sess->config.custom_target_mni = *target_mni;
    return NP_HD_OK;
}

np_hd_status_t np_hd_session_check_impedance(np_hd_session_t *sess, uint32_t now_ms)
{
    (void)now_ms;
    if (!sess || sess->stage != NP_HD_STAGE_MONTAGE) {
        return NP_HD_ERR_INVALID_ARG;
    }

    np_hd_status_t ret = np_hd_stim_init(&sess->stim, &sess->montage, stim_safety_cb);
    if (ret != NP_HD_OK) {
        return ret;
    }

    return np_hd_stim_request_impedance_check(&sess->stim);
}

/* ── Stage 4: Stimulation ────────────────────────────────────────────────────── */

np_hd_status_t np_hd_session_start_stim(np_hd_session_t *sess, uint32_t now_ms)
{
    if (!sess || sess->stage != NP_HD_STAGE_MONTAGE) {
        return NP_HD_ERR_INVALID_ARG;
    }

    uint16_t current_ua = sess->montage.anode_current_ua;
    uint16_t duration_s = sess->config.stim_duration_s
                          ? sess->config.stim_duration_s : NP_HD_DEFAULT_SESSION_MIN_S;

    np_hd_status_t ret = np_hd_stim_start(&sess->stim, current_ua, duration_s, now_ms);
    if (ret != NP_HD_OK) {
        return ret;
    }

    sess->stage          = NP_HD_STAGE_STIMULATION;
    sess->stage_start_ms = now_ms;
    sess->display.stage  = NP_HD_STAGE_STIMULATION;
    return NP_HD_OK;
}

void np_hd_session_safety_mcu_response(np_hd_session_t *sess,
                                        bool             granted,
                                        const float      impedance_kohm[])
{
    if (!sess) {
        return;
    }
    /* Once: the stim module applies the reply and calls stim_safety_cb(), which records the session's part. */
    np_hd_stim_safety_mcu_response(&sess->stim, granted, impedance_kohm);
}

/* ── Main tick ───────────────────────────────────────────────────────────────── */

void np_hd_session_tick(np_hd_session_t *sess, uint32_t now_ms)
{
    if (!sess || !sess->allocated) {
        return;
    }

    if (sess->stage == NP_HD_STAGE_EEG_ACQUIRE) {
        /* Auto-advance after resting-state duration. */
        uint32_t elapsed = now_ms - sess->stage_start_ms;
        if (elapsed >= (uint32_t)NP_HD_RESTING_DURATION_S * 1000U) {
            if (np_sloreta_epoch_count(&sess->sloreta) >= NP_HD_SLORETA_EPOCHS) {
                np_hd_session_compute_sloreta(sess, now_ms);
            }
        }
        return;
    }

    if (sess->stage == NP_HD_STAGE_STIMULATION) {
        np_hd_stim_tick(&sess->stim, now_ms);

        np_hd_stim_phase_t sp = np_hd_stim_phase(&sess->stim);

        /* Update display state. */
        uint32_t ramp_ms  = NP_HD_RAMP_MS;
        uint32_t total_ms = (uint32_t)sess->config.stim_duration_s * 1000U;
        uint32_t elapsed  = now_ms - sess->stage_start_ms;
        float progress    = (total_ms > 0U)
                            ? (float)elapsed / (float)total_ms * 100.0f : 0.0f;

        sess->display.stim_phase        = sp;
        sess->display.stim_progress_pct = (progress > 100.0f) ? 100.0f : progress;
        sess->display.anode_current_ua  = (float)sess->stim.elec[0].actual_current_ua;

        if (sess->display_cb) {
            sess->display_cb(&sess->display);
        }

        if (sp == NP_HD_STIM_DONE) {
            /* Stimulation complete: build UHDR record and call end_cb. */
            sess->record.stim_duration_s =
                (uint32_t)((now_ms - sess->stage_start_ms) / 1000U);
            sess->record.total_charge_ua_s =
                np_hd_stim_anode_charge_ua_s(&sess->stim);
            sess->record.abort_reason = 0U;

            sess->stage = NP_HD_STAGE_COMPLETE;
            if (sess->end_cb) {
                sess->end_cb(&sess->record, NP_HD_OK);
            }
            wipe_session_signals(sess);
            sess->allocated = false;

        } else if (sp == NP_HD_STIM_FAULT) {
            /* The stim module's reason: a charge trip or a refused enable.  A FAULT with none recorded still aborts,
             * and never with NP_HD_OK, which the record would read as a normal end. */
            np_hd_status_t why = sess->stim.fault;
            np_hd_session_abort(sess, (why != NP_HD_OK) ? why : NP_HD_ERR_SAFETY_REJECTED, now_ms);
        }

        /* Safety timeout: abort if stimulation stalls for > 5 s. */
        if (sp == NP_HD_STIM_RAMP_UP && elapsed < ramp_ms &&
            !sess->stim.safety_mcu_granted &&
            elapsed > 5000U) {
            np_hd_session_abort(sess, NP_HD_ERR_SAFETY_REJECTED, now_ms);
        }
    }
}

/* ── Abort ───────────────────────────────────────────────────────────────────── */

void np_hd_session_abort(np_hd_session_t *sess,
                           np_hd_status_t   reason,
                           uint32_t         now_ms)
{
    if (!sess || !sess->allocated) {
        return;
    }
    np_hd_stim_stop(&sess->stim);
    platform_ads1299_stop();

    sess->record.abort_reason     = (uint8_t)(-(int8_t)reason);
    /* Stimulation time on the clock a completed session uses, the stimulation stage's start, and only when current
     * could flow: the stage reached and the enable granted.  It used to count from whichever stage was current, so a
     * session aborted during EEG acquisition recorded stimulation it never had. */
    sess->record.stim_duration_s  =
        (sess->stage == NP_HD_STAGE_STIMULATION && sess->stim.safety_mcu_granted)
            ? (uint32_t)((now_ms - sess->stage_start_ms) / 1000U) : 0U;
    /* The charge delivered before the abort, as a completed session records it (REQ-FWHD-02 (b), NP-FW-HD-001 §8.2):
     * the anode's count, which np_hd_stim_stop() keeps.  It is counted to the last tick, so an abort between ticks
     * leaves out at most one tick period of the current that tick set.  Zero for a session that never stimulated. */
    sess->record.total_charge_ua_s = np_hd_stim_anode_charge_ua_s(&sess->stim);

    sess->stage = NP_HD_STAGE_ABORTED;
    if (sess->end_cb) {
        sess->end_cb(&sess->record, reason);
    }
    wipe_session_signals(sess);
    sess->allocated = false;
}

/* ── Queries ─────────────────────────────────────────────────────────────────── */

np_hd_stage_t np_hd_session_stage(const np_hd_session_t *sess)
{
    return sess ? sess->stage : NP_HD_STAGE_IDLE;
}

const np_hd_montage_t *np_hd_session_montage(const np_hd_session_t *sess)
{
    return sess ? &sess->montage : NULL;
}

#ifdef NPTEST_HOST
/* Host-test inspection (REQ-FWHUB-84 (f)). */
bool np_hd_session_test_signals_are_zero(const np_hd_session_t *sess)
{
    for (size_t i = 0; i < NP_HD_SLORETA_N_VOXELS; i++) {
        if (s_source_power[i] != 0.0f) { return false; }
    }
    const unsigned char *b = (const unsigned char *)sess->sloreta.cov;
    for (size_t i = 0; i < sizeof sess->sloreta.cov; i++) { if (b[i] != 0U) { return false; } }
    b = (const unsigned char *)sess->sloreta.cov_band;
    for (size_t i = 0; i < sizeof sess->sloreta.cov_band; i++) { if (b[i] != 0U) { return false; } }
    b = (const unsigned char *)sess->sloreta.ch_mean;
    for (size_t i = 0; i < sizeof sess->sloreta.ch_mean; i++) { if (b[i] != 0U) { return false; } }
    return sess->sloreta.epoch_count == 0U && sess->sloreta.spectral_epochs == 0U;
}
#endif
