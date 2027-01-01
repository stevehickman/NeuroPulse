/*
 * NeurOne 1064nm Smart Zone Module — T2 Combined Session
 * Document: NP-FW-PBM1064-001 Rev 1 §8 / NP-SES-1064-001 §6
 *
 * Three-tier penetration stack:
 *   660nm (surface, CH_A) → 1064nm (cortical, CH_C) → 1170nm (subcortical, TEC laser)
 *
 * Thermal throttle priority:
 *   1. 1170nm laser  2. 1064nm CH_C  3. 808nm CH_B  4. 660nm CH_A
 *
 * Combined ramp: both subsystems ramp in parallel from a single safety MCU enable.
 * UHDR: per-zone 1064nm dose + 1170nm dose + sLORETA MNI target.
 * SHDR: device health metrics only (no user biology).
 */

#include "np_pbm_t2_combined.h"
#include "np_pbm_hal.h"
#include "np_pbm_drive.h"
#include "np_pbm_dose.h"
#include <string.h>

/* ── Internal helpers ───────────────────────────────────────────────────────── */

static void laser_1170_shutdown(np_pbm_t2_ctx_t *ctx)
{
    np_pbm_hal_t2_1170_set_duty(0U);
    np_pbm_hal_t2_1170_enable(false);
    np_pbm_hal_t2_throttle_request(0U);
    ctx->t2_1170_active     = false;
    ctx->t2_1170_duty_pct   = 0U;
}

static void read_final_1170_dose(np_pbm_t2_ctx_t *ctx)
{
    float dose = 0.0f;
    if (np_pbm_hal_t2_1170_get_dose(&dose) == NP_PBM_OK) {
        ctx->combined_record.dose_1170_J_cm2 = dose;
    }
}

/* The SHDR TEC throttle count holds every count the UHDR record does, so the
 * copy below never narrows it (OI-UINT16-01: a counter does not saturate
 * without a reason written beside it).  It was a uint8_t held at 255. */
_Static_assert(sizeof(((np_t2_combined_shdr_summary_t *)0)->tec_throttle_events) ==
               sizeof(((np_t2_combined_uhdr_record_t *)0)->throttle_events_1170),
               "the SHDR TEC throttle count is as wide as the UHDR count it copies");

/* No duration and no abort reason (OI-PRIV-40, NP-PRIV-ANALYSIS-004): session
 * duration is UHDR ("session timestamps and duration", CLAUDE.md §5.1), and the
 * old pattern (full duration on completion, 0 on a fault) disclosed the outcome
 * a second time.  Both stay in the UHDR combined record. */
void np_pbm_t2_build_shdr_summary(const np_pbm_t2_ctx_t         *ctx,
                                  np_pbm_fault_t                 fault_reason,
                                  np_t2_combined_shdr_summary_t *out)
{
    if (ctx == NULL || out == NULL) { return; }

    memset(out, 0, sizeof(*out));

    /* 1064nm device health (inner session summary). */
    out->pbm1064_shdr.active_socket_count = ctx->pbm1064.active_socket_count;
    out->pbm1064_shdr.fault_reason        = (uint8_t)fault_reason;
    for (uint8_t i = 0; i < ctx->pbm1064.active_socket_count; i++) {
        out->pbm1064_shdr.sockets[i].socket_id      = ctx->pbm1064.active_socket_id[i];
        out->pbm1064_shdr.sockets[i].i2c_probe_pass = ctx->pbm1064.drv[i].initialized ? 1U : 0U;
        /* Per-socket calibration provenance, carried through from the inner
         * 1064nm session's UID-keyed load (OI-HUB-C06) — not a session-wide
         * NP_CAL_DEFAULT constant, which would misreport a FACTORY tile. */
        out->pbm1064_shdr.sockets[i].cal_source     = ctx->pbm1064.active_cal_source[i];
    }

    /* 1170nm device health (no user biology).  The count is copied whole. */
    out->tec_throttle_events  = ctx->combined_record.throttle_events_1170;
    out->laser_fault_flag     = (fault_reason != NP_PBM_FAULT_NONE) ? 1U : 0U;
    out->sloreta_session_flag = ctx->sloreta_valid ? 1U : 0U;
}

/* The socket list the inner summary still carries is not SHDR-writable as
 * shaped (OI-FWHUB-21), so the write stays omitted. */
static void write_combined_shdr(const np_pbm_t2_ctx_t *ctx,
                                 np_pbm_fault_t fault_reason)
{
    np_t2_combined_shdr_summary_t shdr;
    np_pbm_t2_build_shdr_summary(ctx, fault_reason, &shdr);

    /* SHDR write — stub: real HAL writes to SHDR LittleFS file. */
    (void)shdr;
}

/* ── Public API ─────────────────────────────────────────────────────────────── */

void np_pbm_t2_init(np_pbm_t2_ctx_t         *ctx,
                          np_pbm_session_end_cb_t  end_cb,
                          np_pbm_fault_cb_t        fault_cb,
                          uint32_t                     device_session_count)
{
    memset(ctx, 0, sizeof(*ctx));
    ctx->session_end_cb      = end_cb;
    ctx->fault_cb            = fault_cb;
    ctx->t2_1170_duty_pct    = 0U;
    ctx->t2_1170_tec_temp_c  = 0.0f;
    ctx->stage               = NP_T2_STAGE_IDLE;

    np_pbm_session_init(&ctx->pbm1064,
                              end_cb, fault_cb,
                              NULL,
                              device_session_count);
}

np_pbm_status_t np_pbm_t2_start_combined(
    np_pbm_t2_ctx_t           *ctx,
    const np_t2_combined_desc_t   *desc)
{
    if (ctx->stage != NP_T2_STAGE_IDLE) {
        return NP_PBM_ERR_SESSION_ACTIVE;
    }
    if (!desc || desc->version != NP_T2_COMBINED_VERSION) {
        return NP_PBM_ERR_SIG_INVALID;
    }
    if (desc->pbm1064_hdr.group_count > NP_PBM_SESSION_MAX_PRESET_GROUPS) {
        return NP_PBM_ERR_INVALID_ARG;
    }

    ctx->stage = NP_T2_STAGE_PREFLIGHT;

    /* Reset throttle cascade flags. */
    ctx->throttle_1170_applied = false;
    ctx->throttle_ch_c_applied = false;
    ctx->throttle_ch_b_applied = false;
    ctx->throttle_ch_a_applied = false;

    /* Zero combined UHDR record. */
    memset(&ctx->combined_record, 0, sizeof(ctx->combined_record));

    /* Read sLORETA MNI target before session starts (OI-SES-T2-01). */
    ctx->sloreta_valid = false;
    if (desc->sloreta_enable) {
        bool valid = false;
        np_pbm_hal_t2_sloreta_get_target(&ctx->sloreta_mni_x,
                                               &ctx->sloreta_mni_y,
                                               &ctx->sloreta_mni_z,
                                               &valid);
        ctx->sloreta_valid = valid;
    }

    /* Log sLORETA target into UHDR record. */
    ctx->combined_record.sloreta_mni_x = ctx->sloreta_mni_x;
    ctx->combined_record.sloreta_mni_y = ctx->sloreta_mni_y;
    ctx->combined_record.sloreta_mni_z = ctx->sloreta_mni_z;
    ctx->combined_record.sloreta_valid  = ctx->sloreta_valid ? 1U : 0U;

    /*
     * Build a standalone np_pbm_session_desc_t from the inlined
     * pbm1064_hdr + pbm1064_groups (np_t2_combined_desc_t carries no nested
     * signature — see the struct comment in np_pbm_types.h). The
     * signature field is left zeroed: only the OUTER combined descriptor's
     * signature is ever verified for a T2 session.
     */
    np_pbm_session_desc_t pbm1064_desc;
    memset(&pbm1064_desc, 0, sizeof(pbm1064_desc));
    pbm1064_desc.hdr = desc->pbm1064_hdr;
    memcpy(pbm1064_desc.groups, desc->pbm1064_groups,
           (size_t)desc->pbm1064_hdr.group_count * sizeof(np_pbm_preset_group_t));

    /* Start 1064nm inner session (preflight + ramp). */
    np_pbm_status_t rc = np_pbm_session_start(&ctx->pbm1064,
                                                         &pbm1064_desc);
    if (rc != NP_PBM_OK) {
        ctx->stage = NP_T2_STAGE_FAULT;
        return rc;
    }

    /* Enable and ramp 1170nm laser in parallel if requested. */
    if (desc->t2_combined_enable) {
        rc = np_pbm_hal_t2_1170_enable(true);
        if (rc != NP_PBM_OK) {
            np_pbm_session_abort(&ctx->pbm1064, NP_PBM_FAULT_SAFETY_MCU);
            ctx->stage = NP_T2_STAGE_FAULT;
            return rc;
        }
        ctx->t2_1170_target_duty_pct = desc->laser1170.duty_pct > 100U ?
                                        100U : desc->laser1170.duty_pct;
        /* Ramp starts at 0%; session_tick drives the ramp. */
        np_pbm_hal_t2_1170_set_duty(0U);
        ctx->t2_1170_active   = true;
        ctx->t2_1170_duty_pct = 0U;

        /* Legacy throttle request API — signal full-power intent to T2 module. */
        np_pbm_hal_t2_throttle_request(ctx->t2_1170_target_duty_pct);
    }

    ctx->session_start_ms    = np_pbm_hal_now_ms();
    ctx->t2_1170_tec_poll_ms = ctx->session_start_ms;
    ctx->stage = NP_T2_STAGE_RAMP_UP;

    return NP_PBM_OK;
}

np_pbm_status_t np_pbm_t2_start(
    np_pbm_t2_ctx_t               *ctx,
    const np_pbm_session_desc_t   *desc_1064)
{
    if (ctx->stage != NP_T2_STAGE_IDLE) {
        return NP_PBM_ERR_SESSION_ACTIVE;
    }

    ctx->stage = NP_T2_STAGE_PREFLIGHT;

    ctx->throttle_1170_applied = false;
    ctx->throttle_ch_c_applied = false;
    ctx->throttle_ch_b_applied = false;
    ctx->throttle_ch_a_applied = false;

    memset(&ctx->combined_record, 0, sizeof(ctx->combined_record));
    ctx->sloreta_valid = false;

    np_pbm_status_t rc = np_pbm_session_start(&ctx->pbm1064, desc_1064);
    if (rc != NP_PBM_OK) {
        ctx->stage = NP_T2_STAGE_FAULT;
        return rc;
    }

    /* Legacy start: activate 1170nm at 100% target. */
    np_pbm_hal_t2_throttle_request(100U);
    ctx->t2_1170_active          = true;
    ctx->t2_1170_duty_pct        = 0U;
    ctx->t2_1170_target_duty_pct = 100U;

    ctx->session_start_ms    = np_pbm_hal_now_ms();
    ctx->t2_1170_tec_poll_ms = ctx->session_start_ms;
    ctx->stage = NP_T2_STAGE_RAMP_UP;

    return NP_PBM_OK;
}

np_pbm_status_t np_pbm_t2_tick(np_pbm_t2_ctx_t *ctx,
                                          uint32_t now_ms)
{
    if (ctx->stage == NP_T2_STAGE_IDLE    ||
        ctx->stage == NP_T2_STAGE_COMPLETE ||
        ctx->stage == NP_T2_STAGE_FAULT) {
        return NP_PBM_ERR_NO_SESSION;
    }

    /* ── 1170nm ramp tracking (parallel with 1064nm ramp) ─────────────────── */
    if (ctx->t2_1170_active &&
        (ctx->stage == NP_T2_STAGE_RAMP_UP ||
         ctx->stage == NP_T2_STAGE_ACTIVE)) {

        uint32_t elapsed_ms = now_ms - ctx->session_start_ms;
        uint32_t ramp_ms    = NP_T2_1170_RAMP_DURATION_S * 1000U;

        if (elapsed_ms < ramp_ms) {
            /* Linear ramp 0 → target_duty over 30 s. */
            uint8_t ramp_duty = (uint8_t)(
                (float)ctx->t2_1170_target_duty_pct *
                ((float)elapsed_ms / (float)ramp_ms));
            if (ramp_duty != ctx->t2_1170_duty_pct) {
                np_pbm_hal_t2_1170_set_duty(ramp_duty);
                ctx->t2_1170_duty_pct = ramp_duty;
            }
        } else if (ctx->t2_1170_duty_pct != ctx->t2_1170_target_duty_pct) {
            /* Ramp complete — set full target duty. */
            np_pbm_hal_t2_1170_set_duty(ctx->t2_1170_target_duty_pct);
            ctx->t2_1170_duty_pct = ctx->t2_1170_target_duty_pct;
        }
    }

    /* ── 1170nm ramp-down when inner session enters RAMP_DOWN ─────────────── */
    if (ctx->t2_1170_active &&
        ctx->stage == NP_T2_STAGE_RAMP_DOWN) {
        np_pbm_stage_t inner = np_pbm_session_stage(&ctx->pbm1064);
        if (inner == NP_PBM_STAGE_RAMP_DOWN) {
            /* Mirror ramp-down: reduce 1170nm duty symmetrically. */
            uint8_t rd = (uint8_t)((float)ctx->t2_1170_duty_pct * 0.9f);
            np_pbm_hal_t2_1170_set_duty(rd);
            ctx->t2_1170_duty_pct = rd;
        }
    }

    /* ── TEC temperature poll (1 Hz) ──────────────────────────────────────── */
    if (ctx->t2_1170_active &&
        (now_ms - ctx->t2_1170_tec_poll_ms >= NP_T2_1170_STATUS_POLL_MS)) {

        ctx->t2_1170_tec_poll_ms = now_ms;

        float tec_temp = 0.0f;
        if (np_pbm_hal_t2_1170_get_temp(&tec_temp) == NP_PBM_OK) {
            ctx->t2_1170_tec_temp_c = tec_temp;

            if (tec_temp >= (float)NP_T2_1170_TEC_CUTOFF_C) {
                /* TEC over-temperature: abort combined session. */
                np_pbm_t2_abort(ctx, NP_PBM_FAULT_THERMAL);
                return NP_PBM_ERR_THERMAL;
            } else if (tec_temp >= (float)NP_T2_1170_TEC_FAULT_C) {
                /* TEC approaching limit: throttle 1170nm first (priority step 1). */
                np_pbm_t2_apply_thermal_throttle(ctx, 0.25f);
                ctx->combined_record.throttle_events_1170++;
            }
        }
    }

    /* ── Delegate dose and ramp to inner 1064nm session ───────────────────── */
    np_pbm_status_t rc = np_pbm_session_tick(&ctx->pbm1064, now_ms);

    if (rc == NP_PBM_ERR_THERMAL) {
        np_pbm_t2_abort(ctx, NP_PBM_FAULT_THERMAL);
        return rc;
    }

    /* ── Track inner session stage → update T2 combined stage ─────────────── */
    np_pbm_stage_t inner = np_pbm_session_stage(&ctx->pbm1064);

    switch (inner) {
    case NP_PBM_STAGE_RAMP_UP:
        ctx->stage = NP_T2_STAGE_RAMP_UP;
        break;

    case NP_PBM_STAGE_ACTIVE:
        ctx->stage = NP_T2_STAGE_ACTIVE;
        break;

    case NP_PBM_STAGE_RAMP_DOWN:
        ctx->stage = NP_T2_STAGE_RAMP_DOWN;
        break;

    case NP_PBM_STAGE_COMPLETE: {
        /* Inner 1064nm session complete: shut down 1170nm and write records. */
        read_final_1170_dose(ctx);
        laser_1170_shutdown(ctx);

        /* Populate combined UHDR record from inner session record. */
        ctx->combined_record.pbm1064_record   = ctx->pbm1064.record;
        ctx->combined_record.abort_reason     = 0U;
        ctx->combined_record.duration_s       = ctx->pbm1064.desc.hdr.duration_s;

        write_combined_shdr(ctx, NP_PBM_FAULT_NONE);

        ctx->stage = NP_T2_STAGE_COMPLETE;
        break;
    }

    case NP_PBM_STAGE_FAULT:
        read_final_1170_dose(ctx);
        laser_1170_shutdown(ctx);
        ctx->combined_record.abort_reason = ctx->pbm1064.record.abort_reason;
        write_combined_shdr(ctx,
            (np_pbm_fault_t)ctx->pbm1064.record.abort_reason);
        ctx->stage = NP_T2_STAGE_FAULT;
        break;

    default:
        break;
    }

    return NP_PBM_OK;
}

void np_pbm_t2_apply_thermal_throttle(np_pbm_t2_ctx_t *ctx,
                                             float throttle_fraction)
{
    if (throttle_fraction <= 0.0f || throttle_fraction > 1.0f) { return; }

    /*
     * Priority cascade — each call applies the next unthrottled step.
     *
     * Step 1: 1170nm laser (deepest; highest subcortical heat deposition).
     */
    if (!ctx->throttle_1170_applied) {
        if (ctx->t2_1170_active) {
            float new_pct = (float)ctx->t2_1170_duty_pct * (1.0f - throttle_fraction);
            uint8_t duty = (uint8_t)(new_pct < 0.0f ? 0.0f : new_pct);
            np_pbm_hal_t2_1170_set_duty(duty);
            ctx->t2_1170_duty_pct = duty;
            np_pbm_hal_t2_throttle_request(duty);
        }
        ctx->throttle_1170_applied = true;
        return;
    }

    /*
     * Step 2: 1064nm CH_C (deepest smart zone channel).
     */
    if (!ctx->throttle_ch_c_applied) {
        for (uint8_t i = 0; i < ctx->pbm1064.active_socket_count; i++) {
            if (!(ctx->pbm1064.drv[i].ch_enable & NP_PBM_CH_C_EN)) { continue; }
            uint8_t duty = ctx->pbm1064.drv[i].duty[2];
            uint8_t new_duty = (uint8_t)((float)duty * (1.0f - throttle_fraction));
            np_pbm_drive_set_duty(ctx->pbm1064.active_socket_id[i], &ctx->pbm1064.drv[i],
                                       NP_PBM_CH_C_EN, new_duty);
            ctx->combined_record.throttle_events_ch_c++;
        }
        ctx->throttle_ch_c_applied = true;
        return;
    }

    /*
     * Step 3: 808nm CH_B.
     */
    if (!ctx->throttle_ch_b_applied) {
        for (uint8_t i = 0; i < ctx->pbm1064.active_socket_count; i++) {
            if (!(ctx->pbm1064.drv[i].ch_enable & NP_PBM_CH_B_EN)) { continue; }
            uint8_t duty = ctx->pbm1064.drv[i].duty[1];
            uint8_t new_duty = (uint8_t)((float)duty * (1.0f - throttle_fraction));
            np_pbm_drive_set_duty(ctx->pbm1064.active_socket_id[i], &ctx->pbm1064.drv[i],
                                       NP_PBM_CH_B_EN, new_duty);
        }
        ctx->throttle_ch_b_applied = true;
        return;
    }

    /*
     * Step 4: 660nm CH_A (shallowest — last resort).
     */
    if (!ctx->throttle_ch_a_applied) {
        for (uint8_t i = 0; i < ctx->pbm1064.active_socket_count; i++) {
            if (!(ctx->pbm1064.drv[i].ch_enable & NP_PBM_CH_A_EN)) { continue; }
            uint8_t duty = ctx->pbm1064.drv[i].duty[0];
            uint8_t new_duty = (uint8_t)((float)duty * (1.0f - throttle_fraction));
            np_pbm_drive_set_duty(ctx->pbm1064.active_socket_id[i], &ctx->pbm1064.drv[i],
                                       NP_PBM_CH_A_EN, new_duty);
        }
        ctx->throttle_ch_a_applied = true;
    }
    /* All steps exhausted — no further throttle action available. */
}

np_pbm_status_t np_pbm_t2_abort(np_pbm_t2_ctx_t *ctx,
                                           np_pbm_fault_t   reason)
{
    if (ctx->stage == NP_T2_STAGE_IDLE) {
        return NP_PBM_ERR_NO_SESSION;
    }

    /* Abort inner 1064nm session (disables all smart module channels). */
    np_pbm_session_abort(&ctx->pbm1064, reason);

    /* Disable 1170nm laser immediately. */
    read_final_1170_dose(ctx);
    laser_1170_shutdown(ctx);

    ctx->combined_record.abort_reason = (uint8_t)reason;
    write_combined_shdr(ctx, reason);

    ctx->stage = NP_T2_STAGE_FAULT;

    if (ctx->fault_cb) {
        ctx->fault_cb(0xFFU, reason);
    }

    return NP_PBM_OK;
}

np_t2_stage_t np_pbm_t2_stage(const np_pbm_t2_ctx_t *ctx)
{
    return ctx->stage;
}

const np_t2_combined_uhdr_record_t *np_pbm_t2_get_combined_record(
    const np_pbm_t2_ctx_t *ctx)
{
    return &ctx->combined_record;
}

/* ── T2 combined descriptor wire encode/decode ───────────────────────────────
 * Layout: [version+t2_combined_enable+sloreta_enable+reserved: 4B]
 *         [pbm1064_hdr: 8B] [pbm1064_groups: group_count * 22B]
 *         [laser1170: 4B] [signature: 64B]
 * Mirrors np_pbm_session_desc_{wire_len,signed_len,serialize,parse} in
 * np_pbm_session.c — see that file's comments for the rationale. */

#define NP_T2_COMBINED_FIXED_HDR_BYTES  4U  /* version + enable + sloreta_enable + reserved */

size_t np_pbm_t2_combined_desc_wire_len(uint8_t pbm1064_group_count)
{
    if (pbm1064_group_count > NP_PBM_SESSION_MAX_PRESET_GROUPS) { return 0U; }
    return NP_T2_COMBINED_FIXED_HDR_BYTES +
           sizeof(np_pbm_session_desc_hdr_t) +
           (size_t)pbm1064_group_count * sizeof(np_pbm_preset_group_t) +
           sizeof(np_t2_1170_preset_t) +
           64U;
}

size_t np_pbm_t2_combined_desc_signed_len(uint8_t pbm1064_group_count)
{
    size_t wire_len = np_pbm_t2_combined_desc_wire_len(pbm1064_group_count);
    return (wire_len == 0U) ? 0U : (wire_len - 64U);
}

size_t np_pbm_t2_combined_desc_serialize(const np_t2_combined_desc_t *desc,
                                              uint8_t *out, size_t out_cap)
{
    if (!desc || !out) { return 0U; }

    uint8_t group_count = desc->pbm1064_hdr.group_count;
    size_t  wire_len     = np_pbm_t2_combined_desc_wire_len(group_count);
    if (wire_len == 0U || out_cap < wire_len) { return 0U; }

    size_t off = 0U;
    out[off++] = desc->version;
    out[off++] = desc->t2_combined_enable;
    out[off++] = desc->sloreta_enable;
    out[off++] = desc->reserved;

    memcpy(out + off, &desc->pbm1064_hdr, sizeof(desc->pbm1064_hdr));
    off += sizeof(desc->pbm1064_hdr);

    memcpy(out + off, desc->pbm1064_groups,
           (size_t)group_count * sizeof(np_pbm_preset_group_t));
    off += (size_t)group_count * sizeof(np_pbm_preset_group_t);

    memcpy(out + off, &desc->laser1170, sizeof(desc->laser1170));
    off += sizeof(desc->laser1170);

    memcpy(out + off, desc->signature, sizeof(desc->signature));
    off += sizeof(desc->signature);

    return off;
}

np_pbm_status_t np_pbm_t2_combined_desc_parse(const uint8_t *in, size_t in_len,
                                                        np_t2_combined_desc_t *desc_out)
{
    if (!in || !desc_out ||
        in_len < NP_T2_COMBINED_FIXED_HDR_BYTES + sizeof(np_pbm_session_desc_hdr_t)) {
        return NP_PBM_ERR_INVALID_ARG;
    }

    memset(desc_out, 0, sizeof(*desc_out));

    size_t off = 0U;
    desc_out->version            = in[off++];
    desc_out->t2_combined_enable = in[off++];
    desc_out->sloreta_enable     = in[off++];
    desc_out->reserved           = in[off++];

    memcpy(&desc_out->pbm1064_hdr, in + off, sizeof(desc_out->pbm1064_hdr));
    off += sizeof(desc_out->pbm1064_hdr);

    uint8_t group_count = desc_out->pbm1064_hdr.group_count;
    if (group_count > NP_PBM_SESSION_MAX_PRESET_GROUPS) {
        return NP_PBM_ERR_INVALID_ARG;
    }

    size_t expected_len = np_pbm_t2_combined_desc_wire_len(group_count);
    if (in_len != expected_len) {
        /* Reject rather than truncate/zero-extend — see
         * np_pbm_session_desc_parse()'s identical rationale. */
        return NP_PBM_ERR_INVALID_ARG;
    }

    memcpy(desc_out->pbm1064_groups, in + off,
           (size_t)group_count * sizeof(np_pbm_preset_group_t));
    off += (size_t)group_count * sizeof(np_pbm_preset_group_t);

    memcpy(&desc_out->laser1170, in + off, sizeof(desc_out->laser1170));
    off += sizeof(desc_out->laser1170);

    memcpy(desc_out->signature, in + off, sizeof(desc_out->signature));

    return NP_PBM_OK;
}
