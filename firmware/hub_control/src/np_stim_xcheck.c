/*
 * NeurOne Hub Control Program — Commanded-versus-Delivered Stimulation Cross-Check
 * Document: NP-FW-HUB-001 Rev 9 §8.3.1; NP-FMEA-001 §3.3 FMEA-M03-02 (OI-FMEA-09)
 *
 * See np_stim_xcheck.h.  IEC 62304 Class B — SW-02 hub control.
 */

#include "np_stim_xcheck.h"

#include <math.h>
#include <string.h>

typedef struct {
    uint16_t level_ua;      /* the current commanded now                          */
    uint16_t held_ua;       /* a higher previous level, still ramping down or not yet cut */
    uint32_t hold_ms;       /* hold duration still to start (pending)              */
    uint32_t hold_until_ms; /* held_ua is the bound until this session time        */
    bool     hold_pending;  /* hold_ms has not been anchored to an observation yet */
    bool     cut_pending;   /* a stop cut a hold already anchored: at the next observation it ends at the cut, if sooner */
    uint8_t  excess_run;    /* consecutive observations over the bound             */
    bool     latched;       /* flag already raised this session                    */
} np_xcheck_chan_t;

static np_xcheck_chan_t s_chan[NP_SAFETY_MAX_CHANNELS];

/* No hold outlives a session (np_stim_xcheck_reset()).  The runner's shutdown withdraws every enable request before it stops
 * any module, so every line is cut at the next heartbeat, and then it waits NP_RUNNER_SHUTDOWN_MS.  That wait is longer
 * than a cut hold, and longer than the one telemetry interval by which a hold anchored at a snapshot can outlast a
 * ramp-down that ended before the shutdown began. */
_Static_assert(NP_STIM_XCHECK_CUT_HOLD_MS < NP_RUNNER_SHUTDOWN_MS, "a stop's hold ends within the runner's shutdown wait");
_Static_assert(NP_RUNNER_TELEM_INTERVAL_MS < NP_RUNNER_SHUTDOWN_MS, "a ramp hold's anchoring slack ends within the shutdown wait");

/*
 * True for a finite float.  Tested on the bits, not with isfinite(): the hub is
 * built with -ffast-math (CMakeLists.txt), which makes the compiler assume no
 * NaN or infinity and folds isfinite() away (arm-none-eabi-gcc 13.2.1 emits no
 * test for it), and a NaN comparison has no defined outcome.  An all-ones
 * exponent field is NaN or infinity.  Same test as np_mod_vns.c (OI-SIMFW-17);
 * a shared header is OI-SIMFW-31's follow-up.
 */
static bool xcheck_float_is_finite(float v)
{
    uint32_t bits;
    memcpy(&bits, &v, sizeof(bits));
    return (bits & 0x7F800000UL) != 0x7F800000UL;
}

/* The modalities whose telemetry carries a DELIVERED current read, and the
 * safety-MCU channel each one's commanded current is published on.  Every
 * other modality returns NP_SAFETY_MAX_CHANNELS and is not cross-checked. */
static uint8_t channel_for(np_hub_mod_type_t type)
{
    switch (type) {
        case NP_MOD_BES_TACS: return NP_SAFETY_CH_BES_TACS;
        case NP_MOD_TDCS:     return NP_SAFETY_CH_TDCS;
        default:              return NP_SAFETY_MAX_CHANNELS;
    }
}

void np_stim_xcheck_reset(void)
{
    /* The latch and the run are per session, and so is every hold: none can still be in force when a session starts (the
     * assertions above), so none is carried into it.  The commanded level is kept, because it is the driver's state; after
     * the runner's shutdown it is zero on every channel this check covers.  A running hold used to be re-anchored here
     * for its full duration again.  A stop's hold was then 30 s long, for a ramp the stop never runs, so a channel still
     * delivering after a stop went unflagged through the next session's first 30 s as well. */
    for (uint8_t ch = 0U; ch < NP_SAFETY_MAX_CHANNELS; ch++) {
        np_xcheck_chan_t *c = &s_chan[ch];
        c->excess_run   = 0U;
        c->latched      = false;
        c->held_ua      = 0U;
        c->hold_pending = false;
        c->cut_pending  = false;
    }
}

void np_stim_xcheck_clear(void)
{
    memset(s_chan, 0, sizeof(s_chan));
}

void np_stim_xcheck_commanded(uint8_t safety_ch, uint16_t commanded_ua,
                              uint32_t ramp_down_ms)
{
    if (safety_ch >= NP_SAFETY_MAX_CHANNELS) {
        return;
    }
    np_xcheck_chan_t *c = &s_chan[safety_ch];

    if (commanded_ua < c->level_ua && ramp_down_ms > 0U) {
        /* A decrease the driver ramps through: the old level stays the bound
         * while the ramp runs.  If a hold is already running and is higher, the
         * higher of the two is kept.  The ramp starts from wherever delivery
         * is now, which is never above either level. */
        uint16_t prev = c->level_ua;
        if (c->held_ua > prev) {
            prev = c->held_ua;
        }
        c->held_ua      = prev;
        c->hold_ms      = ramp_down_ms;
        c->hold_pending = true;
    }
    c->level_ua = commanded_ua;
}

void np_stim_xcheck_cut(uint8_t safety_ch)
{
    if (safety_ch >= NP_SAFETY_MAX_CHANNELS) {
        return;
    }
    np_xcheck_chan_t *c = &s_chan[safety_ch];

    /* The most the channel can be delivering as its request goes: its commanded level, or a higher one a running hold
     * still allows (a pause's ramp-down).  That stays the bound until the line is cut, then the bound is zero. */
    const bool     held = (c->held_ua > c->level_ua);
    const uint16_t prev = held ? c->held_ua : c->level_ua;
    c->level_ua = 0U;
    if (prev == 0U) {
        c->held_ua      = 0U;
        c->hold_pending = false;
        c->cut_pending  = false;
        return;
    }
    c->held_ua = prev;
    if (held && !c->hold_pending) {
        /* A hold already anchored keeps its end, and the next observation brings it forward to the cut if that is sooner.
         * A cut never lengthens a hold. */
        c->cut_pending = true;
    } else {
        /* No hold, or a ramp-down's not yet anchored: the cut replaces it, and is never the longer of the two. */
        if (!held || c->hold_ms > NP_STIM_XCHECK_CUT_HOLD_MS) {
            c->hold_ms = NP_STIM_XCHECK_CUT_HOLD_MS;
        }
        c->hold_pending = true;
        c->cut_pending  = false;
    }
}

/* The highest current the channel may be delivering at now_ms. */
static uint16_t bound_at(np_xcheck_chan_t *c, uint32_t now_ms)
{
    if (c->hold_pending) {
        c->hold_until_ms = now_ms + c->hold_ms;
        c->hold_pending  = false;
    } else if (c->cut_pending && now_ms + NP_STIM_XCHECK_CUT_HOLD_MS < c->hold_until_ms) {
        c->hold_until_ms = now_ms + NP_STIM_XCHECK_CUT_HOLD_MS;
    }
    c->cut_pending = false;
    if (c->held_ua > c->level_ua && now_ms < c->hold_until_ms) {
        return c->held_ua;
    }
    c->held_ua = 0U;
    return c->level_ua;
}

bool np_stim_xcheck_observe(const np_telem_record_t *rec, uint32_t now_ms)
{
    if (rec == NULL) {
        return false;
    }
    uint8_t ch = channel_for(rec->mod_type);
    if (ch >= NP_SAFETY_MAX_CHANNELS) {
        return false;
    }
    np_xcheck_chan_t *c = &s_chan[ch];

    const float bound = (float)bound_at(c, now_ms);
    float margin = bound * (float)NP_STIM_XCHECK_TOL_PCT / 100.0f;
    if (margin < (float)NP_STIM_XCHECK_FLOOR_UA) {
        margin = (float)NP_STIM_XCHECK_FLOOR_UA;
    }

    /* Magnitude: DC polarity may read back negative.  A non-finite reading
     * cannot show delivery is within bounds, so it counts against it.  The
     * finiteness test is on the bits (xcheck_float_is_finite), because under
     * -ffast-math isfinite() is dead code and the NaN outcome of the magnitude
     * comparison below is whatever condition code the compiler chose
     * (OI-SIMFW-31, REQ-FWHUB-41). */
    const float delivered = rec->data.stim.current_ua;
    const bool  excess    = !xcheck_float_is_finite(delivered) ||
                            fabsf(delivered) > bound + margin;

    if (!excess) {
        c->excess_run = 0U;
        return false;
    }
    if (c->excess_run < NP_STIM_XCHECK_CONSECUTIVE) {
        c->excess_run++;
    }
    if (c->excess_run >= NP_STIM_XCHECK_CONSECUTIVE && !c->latched) {
        c->latched = true;
        return true;
    }
    return false;
}

bool np_stim_xcheck_latched(uint8_t safety_ch)
{
    return (safety_ch < NP_SAFETY_MAX_CHANNELS) && s_chan[safety_ch].latched;
}
