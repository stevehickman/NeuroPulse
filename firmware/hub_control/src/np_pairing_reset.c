/*
 * NeurOne Hub Control Program — the physical pairing reset (NP-FW-HUB-001 §2.6, REQ-FWHUB-103)
 * SW item: SW-02 — IEC 62304 Class B.  See np_pairing_reset.h.
 */

#include <stddef.h>

#include "np_pairing_reset.h"
#include "np_pairing_table.h"

static bool none_read(void *ctx, bool *pressed)
{
    (void)ctx;
    (void)pressed;
    return false;
}

const np_rear_toggle_t NP_REAR_TOGGLE_NONE = { none_read, NULL };

static const np_rear_toggle_t *s_toggle = &NP_REAR_TOGGLE_NONE;
static bool     s_armed;     /* a released reading has been seen since boot (REQ-FWHUB-103 (d)) */
static bool     s_holding;   /* the toggle has read pressed at every poll since s_since       */
static bool     s_fired;     /* this press has already cleared, or tried to (REQ-FWHUB-103 (c)) */
static uint32_t s_since;     /* the poll at which the current press was first seen           */

void np_pairing_reset_init(const np_rear_toggle_t *toggle)
{
    s_toggle  = (toggle != NULL && toggle->read != NULL) ? toggle : &NP_REAR_TOGGLE_NONE;
    s_armed   = false;
    s_holding = false;
    s_fired   = false;
    s_since   = 0U;
}

np_pairing_reset_event_t np_pairing_reset_poll(uint32_t now_ms)
{
    bool pressed = false;
    if (!s_toggle->read(s_toggle->ctx, &pressed)) {
        pressed = false;   /* REQ-FWHUB-103 (b): no reading counts as released */
    }

    if (!pressed) {
        /* REQ-FWHUB-103 (b), (c), (d): a release ends the hold, re-arms the next press, and arms
         * the reset for the first time after boot. */
        s_armed   = true;
        s_holding = false;
        s_fired   = false;
        return NP_PAIRING_RESET_NONE;
    }

    if (!s_armed || s_fired) {
        return NP_PAIRING_RESET_NONE;   /* held since boot, or this press already cleared */
    }
    if (!s_holding) {
        s_holding = true;
        s_since   = now_ms;
        return NP_PAIRING_RESET_NONE;
    }
    if ((uint32_t)(now_ms - s_since) < NP_PAIRING_RESET_HOLD_MS) {   /* unsigned: the clock may wrap */
        return NP_PAIRING_RESET_NONE;
    }

    /* REQ-FWHUB-103 (a): the hold reached the threshold.  Clear the pairings and nothing else;
     * a refused write leaves the table untrusted (np_pairing_table.h) and is not retried until the
     * next press. */
    s_fired = true;
    return (np_pairing_clear_all() == NP_PAIRING_OK) ? NP_PAIRING_RESET_CLEARED
                                                     : NP_PAIRING_RESET_CLEAR_FAILED;
}
