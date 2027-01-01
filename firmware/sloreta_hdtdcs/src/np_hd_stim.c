/*
 * NeurOne HD-tDCS — Stimulation Delivery
 * Document: NP-FW-HD-001 Rev 1 §7
 *
 * Programs the 21-ch tACS driver with independent DC currents for HD-tDCS.
 * Safety MCU owns all enable GPIO.  This module manages the ramp state machine,
 * integrates the charge each electrode carries, stops the session at the DC
 * session ceiling's trip point (§7.4, REQ-FWHD-01), and reports the charge for
 * display and UHDR.
 *
 * Current ramp: linear from 0 → target over NP_HD_RAMP_DURATION_S (30 s),
 * hold, then linear from target → 0 over 30 s.
 */

#include "np_hd_stim.h"
#include "np_hd_montage.h"   /* np_hd_montage_validate(),                        */
                             /* np_hd_electrode_driver_channel() used below      */
#include <string.h>

/* struct np_hd_stim_ctx is defined transparently in np_hd_stim.h so the session  */
/* pool can embed it by value.  The embedder owns the storage.                     */

/* ── Driver HAL stubs (platform team implements for tACS driver IC) ──────────── */

static void platform_driver_set_current(uint8_t driver_channel, int32_t current_ua)
{
    /* Platform HAL: write current_ua to tACS driver channel register.           */
    /* Sign convention: positive = source (anode), negative = sink (cathode).   */
    (void)driver_channel;
    (void)current_ua;
    /* np_platform_tacs_set_current(driver_channel, current_ua); */
}

static void platform_driver_all_off(void)
{
    /* Platform HAL: set all 21 driver channels to 0 in one atomic transaction. */
    /* np_platform_tacs_all_off(); */
}

static void platform_safety_mcu_request_impedance(const uint8_t *driver_channels,
                                                   uint8_t        n_channels)
{
    /* Platform HAL: send SPI command to safety MCU requesting AC impedance     */
    /* measurement on the specified channels.                                   */
    (void)driver_channels;
    (void)n_channels;
}

static void platform_safety_mcu_request_enable(const uint8_t *driver_channels,
                                                const int32_t *currents_ua,
                                                uint8_t        n_channels)
{
    /* Platform HAL: send SPI command to safety MCU requesting stimulation      */
    /* enable.  Safety MCU validates charge density before granting.            */
    (void)driver_channels;
    (void)currents_ua;
    (void)n_channels;
}

static void platform_safety_mcu_disable(void)
{
    /* Platform HAL: send SPI command to safety MCU to withdraw enable.        */
}

/* ── Halt and session charge ─────────────────────────────────────────────────── */

/* Every driver channel off, the enable withdrawn, and the model's currents zero.  The phase is the caller's: a stop
 * that ends a session sets NP_HD_STIM_DONE, a fault leaves NP_HD_STIM_FAULT, which is how np_hd_session tells an abort
 * from a completion.  np_hd_stim_stop() used to be the fault path too, and its DONE overwrote the FAULT, so a charge
 * trip or a refused enable reached the session as a normal end. */
static void hd_halt(np_hd_stim_ctx_t *ctx)
{
    platform_driver_all_off();
    platform_safety_mcu_disable();
    for (uint8_t i = 0U; i < ctx->n_elec; i++) {
        ctx->elec[i].actual_current_ua = 0;
    }
}

/* Bring each electrode's session charge up to now_ms.  The driver has held the current the last tick set since that
 * tick, so the charge over the interval is that current's magnitude times its length: µA × ms = nC, exact in integers
 * as np_charge_monitor.c counts it.  Called in every phase that carries current, the ramps included, because the
 * ceiling is a session total (CLAUDE.md §3). */
static void hd_charge_accumulate(np_hd_stim_ctx_t *ctx, uint32_t now_ms)
{
    uint32_t dt_ms = now_ms - ctx->charge_at_ms;
    for (uint8_t i = 0U; i < ctx->n_elec; i++) {
        int32_t  ua  = ctx->elec[i].actual_current_ua;
        uint32_t mag = (ua < 0) ? (0U - (uint32_t)ua) : (uint32_t)ua;
        ctx->charge_nc[i] += (uint64_t)mag * (uint64_t)dt_ms;
        ctx->elec[i].charge_ua_s = (float)ctx->charge_nc[i] / 1000.0f;   /* nC → µC = µA·s */
    }
    ctx->charge_at_ms = now_ms;
}

/* True once any electrode's session charge has reached the trip point, 95 % of the DC session ceiling on its area
 * (NP_HD_CHARGE_TRIP_NC, np_hd_config.h; the 95 % is UC-381, OI-FMEA-08).  Every electrode is the same 3.5 mm pellet,
 * so one budget serves them all. */
static bool hd_charge_reached_trip(const np_hd_stim_ctx_t *ctx)
{
    for (uint8_t i = 0U; i < ctx->n_elec; i++) {
        if (ctx->charge_nc[i] >= NP_HD_CHARGE_TRIP_NC) {
            return true;
        }
    }
    return false;
}

/* ── Lifecycle ───────────────────────────────────────────────────────────────── */

np_hd_status_t np_hd_stim_init(np_hd_stim_ctx_t         *ctx,
                                 const np_hd_montage_t    *montage,
                                 np_hd_safety_response_cb_t safety_cb)
{
    if (!ctx || !montage || !safety_cb) {
        return NP_HD_ERR_INVALID_ARG;
    }

    np_hd_status_t ret = np_hd_montage_validate(montage);
    if (ret != NP_HD_OK) {
        return ret;
    }

    memset(ctx, 0, sizeof(struct np_hd_stim_ctx));
    ctx->montage    = *montage;
    ctx->safety_cb  = safety_cb;
    ctx->phase      = NP_HD_STIM_IDLE;

    /* Build per-electrode state array: anode at [0], cathodes at [1..4]. */
    ctx->n_elec = 0U;

    /* Electrode → driver channel comes from np_hd_electrode_driver_channel(),  */
    /* the single source of truth in np_hd_montage.c.  This module used to keep  */
    /* its own copy of that table, synchronised only by a comment.               */
    /*                                                                           */
    /* It must not: the montage layer selects and validates electrodes against   */
    /* ITS table, and this is the code that actually programs the driver, so a   */
    /* divergence would stimulate channels nothing ever certified as distinct —  */
    /* a wrong-electrode current path, not cosmetic drift.  That is the same     */
    /* failure mode as the duplicated ring-selection loop which shipped the      */
    /* C4/P4 driver-12 collision on the bilateral right ring.                    */
    /*                                                                           */
    /* There is no np_platform_elec_to_driver() HAL hook and none is planned:    */
    /* the cap wiring is a firmware constant, not a runtime platform property,   */
    /* so this accessor supersedes that idea.                                    */
    /*                                                                           */
    /* np_hd_montage_validate() above already rejected out-of-range electrodes,  */
    /* so NP_HD_DRIVER_CH_NONE cannot appear here.                               */

    ctx->elec[0].label          = montage->center;
    ctx->elec[0].driver_channel = np_hd_electrode_driver_channel(montage->center);
    ctx->elec[0].target_current_ua = (int32_t)0;  /* set in np_hd_stim_start() */
    ctx->n_elec = 1U;

    for (uint8_t k = 0U; k < montage->cathode_count && k < NP_HD_RING_CATHODE_COUNT; k++) {
        ctx->elec[ctx->n_elec].label          = montage->cathodes[k];
        ctx->elec[ctx->n_elec].driver_channel =
            np_hd_electrode_driver_channel(montage->cathodes[k]);
        ctx->elec[ctx->n_elec].target_current_ua = (int32_t)0;
        ctx->n_elec++;
    }

    return NP_HD_OK;
}

void np_hd_stim_deinit(np_hd_stim_ctx_t *ctx)
{
    if (!ctx) {
        return;
    }
    platform_driver_all_off();
    platform_safety_mcu_disable();
    memset(ctx, 0, sizeof(struct np_hd_stim_ctx));
}

/* ── Impedance check ─────────────────────────────────────────────────────────── */

np_hd_status_t np_hd_stim_request_impedance_check(np_hd_stim_ctx_t *ctx)
{
    if (!ctx) {
        return NP_HD_ERR_INVALID_ARG;
    }
    if (ctx->phase != NP_HD_STIM_IDLE) {
        return NP_HD_ERR_SESSION_ACTIVE;
    }

    uint8_t channels[NP_HD_RING_ELECTRODE_COUNT];
    for (uint8_t i = 0U; i < ctx->n_elec; i++) {
        channels[i] = ctx->elec[i].driver_channel;
    }
    platform_safety_mcu_request_impedance(channels, ctx->n_elec);
    return NP_HD_OK;
}

/* ── Stimulation control ──────────────────────────────────────────────────────── */

np_hd_status_t np_hd_stim_start(np_hd_stim_ctx_t *ctx,
                                  uint16_t          anode_current_ua,
                                  uint16_t          duration_s,
                                  uint32_t          now_ms)
{
    if (!ctx) {
        return NP_HD_ERR_INVALID_ARG;
    }
    if (anode_current_ua > NP_HD_MAX_CURRENT_UA) {
        return NP_HD_ERR_INVALID_ARG;
    }
    if (!ctx->impedance_ok) {
        return NP_HD_ERR_IMPEDANCE_HIGH;
    }
    if (ctx->phase != NP_HD_STIM_IDLE) {
        return NP_HD_ERR_SESSION_ACTIVE;
    }

    /* The minimum length is derived from the ramps: a session holds a ramp up and a ramp down, so it needs at least
     * NP_HD_MIN_SESSION_S (np_hd_config.h).  Shorter, the steady phase would end before the ramp up does and
     * total - ramp would wrap below zero, so it is refused before anything is set or requested (OI-UINT16-01).  The
     * 120 to 1,800 s of np_hd_config.h are defaults, not limits, and nothing enforces them. */
    if (duration_s < np_hd_min_session_s(NP_HD_RAMP_DURATION_S)) {
        return NP_HD_ERR_INVALID_ARG;
    }
    uint32_t ramp_ms  = NP_HD_RAMP_MS;
    uint32_t total_ms = (uint32_t)duration_s * 1000U;

    /* Set target currents: anode positive, cathodes split equally (negative).   */
    int32_t cathode_ua = -(int32_t)anode_current_ua / (int32_t)NP_HD_CATHODE_SPLIT_DENOM;

    ctx->elec[0].target_current_ua = (int32_t)anode_current_ua;
    for (uint8_t k = 1U; k < ctx->n_elec; k++) {
        ctx->elec[k].target_current_ua = cathode_ua;
    }

    ctx->target_ua   = anode_current_ua;
    ctx->duration_s  = duration_s;

    /* The session charge starts at zero, from now (§7.4). */
    for (uint8_t i = 0U; i < NP_HD_RING_ELECTRODE_COUNT; i++) {
        ctx->charge_nc[i]        = 0U;
        ctx->elec[i].charge_ua_s = 0.0f;
    }
    ctx->charge_at_ms = now_ms;

    /* Steady phase end time.                                                    */
    ctx->steady_end_ms = now_ms + (total_ms - ramp_ms);

    /* Request safety MCU enable.  Actual current starts in tick() after grant. */
    uint8_t  channels[NP_HD_RING_ELECTRODE_COUNT];
    int32_t  currents[NP_HD_RING_ELECTRODE_COUNT];
    for (uint8_t i = 0U; i < ctx->n_elec; i++) {
        channels[i] = ctx->elec[i].driver_channel;
        currents[i] = ctx->elec[i].target_current_ua;
    }
    platform_safety_mcu_request_enable(channels, currents, ctx->n_elec);

    ctx->phase         = NP_HD_STIM_RAMP_UP;
    ctx->phase_start_ms = now_ms;

    return NP_HD_OK;
}

void np_hd_stim_stop(np_hd_stim_ctx_t *ctx)
{
    if (!ctx) {
        return;
    }
    hd_halt(ctx);
    ctx->phase = NP_HD_STIM_DONE;
}

/* ── Tick — ramp state machine ───────────────────────────────────────────────── */

void np_hd_stim_tick(np_hd_stim_ctx_t *ctx, uint32_t now_ms)
{
    if (!ctx || ctx->phase == NP_HD_STIM_IDLE || ctx->phase == NP_HD_STIM_DONE) {
        return;
    }

    if (ctx->phase == NP_HD_STIM_FAULT) {
        /* Hold the fault: everything off, and the phase left FAULT for np_hd_session to abort on. */
        hd_halt(ctx);
        return;
    }

    /* Guard: if safety MCU grant has not arrived yet, hold at 0. */
    if (!ctx->safety_mcu_granted && ctx->phase == NP_HD_STIM_RAMP_UP) {
        return;
    }

    /* Session charge (§7.4, REQ-FWHD-01): count what flowed since the last tick, in every phase that carries current,
     * then stop at the trip point before the state machine sets the next current.  This replaced a check, in the steady
     * phase only, that took µA × ms ÷ 10⁹ (coulombs) for µC and compared it with the 40 µC/cm² per-phase ceiling. */
    hd_charge_accumulate(ctx, now_ms);
    if (hd_charge_reached_trip(ctx)) {
        hd_halt(ctx);
        ctx->phase = NP_HD_STIM_FAULT;
        ctx->fault = NP_HD_ERR_CHARGE_LIMIT;
        return;
    }

    uint32_t ramp_ms = NP_HD_RAMP_MS;
    uint32_t elapsed = now_ms - ctx->phase_start_ms;

    switch (ctx->phase) {

    case NP_HD_STIM_RAMP_UP: {
        float frac = (elapsed >= ramp_ms)
                     ? 1.0f : (float)elapsed / (float)ramp_ms;

        /* Scale anode current; cathodes follow proportionally (opposite sign). */
        int32_t anode_ua = (int32_t)((float)ctx->target_ua * frac);
        int32_t cath_ua  = -(anode_ua / (int32_t)NP_HD_CATHODE_SPLIT_DENOM);

        ctx->elec[0].actual_current_ua = anode_ua;
        platform_driver_set_current(ctx->elec[0].driver_channel, anode_ua);

        for (uint8_t k = 1U; k < ctx->n_elec; k++) {
            ctx->elec[k].actual_current_ua = cath_ua;
            platform_driver_set_current(ctx->elec[k].driver_channel, cath_ua);
        }

        if (frac >= 1.0f) {
            ctx->phase          = NP_HD_STIM_STEADY;
            ctx->phase_start_ms = now_ms;
        }
        break;
    }

    case NP_HD_STIM_STEADY: {
        /* The current holds at target.  Its charge is counted and checked above, as in every phase; the UHDR total is
         * that same count, no longer target × 0.1 s added per tick, which assumed the 100 ms period and left out the
         * ramps. */
        if (now_ms >= ctx->steady_end_ms) {
            ctx->phase          = NP_HD_STIM_RAMP_DOWN;
            ctx->phase_start_ms = now_ms;
        }
        break;
    }

    case NP_HD_STIM_RAMP_DOWN: {
        float frac = (elapsed >= ramp_ms)
                     ? 0.0f : 1.0f - (float)elapsed / (float)ramp_ms;

        int32_t anode_ua = (int32_t)((float)ctx->target_ua * frac);
        int32_t cath_ua  = -(anode_ua / (int32_t)NP_HD_CATHODE_SPLIT_DENOM);

        ctx->elec[0].actual_current_ua = anode_ua;
        platform_driver_set_current(ctx->elec[0].driver_channel, anode_ua);
        for (uint8_t k = 1U; k < ctx->n_elec; k++) {
            ctx->elec[k].actual_current_ua = cath_ua;
            platform_driver_set_current(ctx->elec[k].driver_channel, cath_ua);
        }

        if (frac <= 0.0f) {
            np_hd_stim_stop(ctx);
        }
        break;
    }

    default:
        break;
    }
}

/* ── Safety MCU response ─────────────────────────────────────────────────────── */

void np_hd_stim_safety_mcu_response(np_hd_stim_ctx_t *ctx,
                                     bool              granted,
                                     const float       impedance_kohm[])
{
    if (!ctx) {
        return;
    }

    if (impedance_kohm) {
        /* Impedance check reply. */
        float sum = 0.0f;
        bool  all_ok = true;
        for (uint8_t i = 0U; i < ctx->n_elec; i++) {
            ctx->elec[i].impedance_kohm = impedance_kohm[i];
            sum += impedance_kohm[i];
            if (impedance_kohm[i] > (float)NP_HD_MAX_IMPEDANCE_KOHM) {
                all_ok = false;
            }
        }
        ctx->mean_impedance_kohm = sum / (float)ctx->n_elec;
        ctx->impedance_ok        = all_ok;
    } else {
        /* Stimulation enable reply. */
        ctx->safety_mcu_granted = granted;
        if (!granted) {
            ctx->phase = NP_HD_STIM_FAULT;
            ctx->fault = NP_HD_ERR_SAFETY_REJECTED;
        }
    }

    if (ctx->safety_cb) {
        ctx->safety_cb(ctx, granted, impedance_kohm);
    }
}

/* ── Diagnostics ─────────────────────────────────────────────────────────────── */

np_hd_stim_phase_t np_hd_stim_phase(const np_hd_stim_ctx_t *ctx)
{
    return ctx ? ctx->phase : NP_HD_STIM_IDLE;
}

float np_hd_stim_anode_charge_ua_s(const np_hd_stim_ctx_t *ctx)
{
    return ctx ? ctx->elec[0].charge_ua_s : 0.0f;
}

float np_hd_stim_charge_density_mc_cm2(const np_hd_stim_ctx_t *ctx)
{
    if (!ctx) {
        return 0.0f;
    }
    /* nC ÷ 10⁶ = mC, over area_mcm2 ÷ 1000 = cm²: charge_nc ÷ (1000 × area_mcm2). */
    return (float)ctx->charge_nc[0] / (1000.0f * (float)NP_HD_ELECTRODE_AREA_MCM2);
}

np_hd_status_t np_hd_stim_get_electrode_states(const np_hd_stim_ctx_t *ctx,
                                                 np_hd_electrode_state_t *out,
                                                 uint8_t                  n)
{
    if (!ctx || !out) {
        return NP_HD_ERR_INVALID_ARG;
    }
    uint8_t copy_n = (n < ctx->n_elec) ? n : ctx->n_elec;
    for (uint8_t i = 0U; i < copy_n; i++) {
        out[i] = ctx->elec[i];
    }
    return NP_HD_OK;
}
