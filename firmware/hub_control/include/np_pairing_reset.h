/*
 * NeurOne Hub Control Program — the physical pairing reset (a long hold of the rear toggle)
 * Document: NP-FW-HUB-001 §2.6 (REQ-FWHUB-103); the pairing table, np_pairing_table.h
 *           (REQ-FWHUB-94 to 96); docs/human-input/oi-simfw-71-secure-channel-design.md §14
 *           (ruling Q8, "a physical reset clears all"; ruling Q3, the rear toggle)
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 *
 * Holding the control hub's rear toggle for NP_PAIRING_RESET_HOLD_MS clears the pairing table
 * (np_pairing_clear_all()) and nothing else: every user's data, the stored settings and the
 * other Config records are untouched.  It is the pairing-only reset the user chose on
 * 2026-12-01, for a lost admin phone or a hub handed to a new owner without erasing it.  The
 * factory reset (§4.7) also empties the table, by zeroing Config; this is the reset that keeps
 * everything else.
 *
 * ── The toggle ───────────────────────────────────────────────────────────────
 * The toggle is read through np_rear_toggle_t, bound at boot.  Its electrical function is not
 * established (docs/reference/hardware-detail.md §4.1 says only "single rear toggle"), so no pin
 * is named and the hub binds NP_REAR_TOGGLE_NONE, a toggle that never has a reading: on a device
 * nothing triggers this reset until the board binds a reader.  A reading that is missing or
 * failed counts as released.
 *
 * ── The rules ────────────────────────────────────────────────────────────────
 *   - A press held without a break for NP_PAIRING_RESET_HOLD_MS clears the table, once.
 *   - Any released or missing reading ends the hold; a shorter hold clears nothing.
 *   - One clear per press: holding on clears nothing more until a released reading.
 *   - Armed only once a released reading has been seen since boot, so a toggle held, stuck or
 *     latched at power-on clears nothing, at that boot or any later one, until it is released.
 *   - A clear the store refuses leaves the table untrusted (np_pairing_table.h, fail closed)
 *     and is not retried until the next press.
 *
 * The 3 s hold that opens pairing (ruling Q3, conditional) is not built.  When it is, a hold
 * released between 3 s and NP_PAIRING_RESET_HOLD_MS opens pairing and a hold that reaches it
 * clears the table; this module claims only the long hold.
 *
 * ── Concurrency ──────────────────────────────────────────────────────────────
 * np_pairing_reset_poll() is called from task_protocol_rx, the pairing table's one task
 * (np_pairing_table.h, not reentrant), between takes from the transport mailbox.  Not reentrant.
 * Pure C, host-testable (np_pairing_reset_tests).
 */

#ifndef NP_PAIRING_RESET_H
#define NP_PAIRING_RESET_H

#include <stdbool.h>
#include <stdint.h>

/* NOT DERIVED: 10 s is the user's choice of 2026-12-01 ("about 10 s"), long enough past the
 * conditional 3 s pairing hold that the two are not confused (UC-245). */
#define NP_PAIRING_RESET_HOLD_MS  10000U

/* NOT DERIVED: how often task_protocol_rx samples the toggle between takes (UC-246).  It bounds
 * how far a clear can lag the hold, and a release shorter than it can be missed. */
#define NP_PAIRING_RESET_POLL_MS  100U

/* The toggle.  read returns true and writes *pressed when there is a reading, and false when
 * there is none (no part, a bus error).  Called from task_protocol_rx; must not block. */
typedef bool np_rear_toggle_read_fn(void *ctx, bool *pressed);
typedef struct {
    np_rear_toggle_read_fn *read;
    void                   *ctx;
} np_rear_toggle_t;

/* A toggle that never has a reading: what the hub binds until a pin is named. */
extern const np_rear_toggle_t NP_REAR_TOGGLE_NONE;

typedef enum {
    NP_PAIRING_RESET_NONE = 0,       /* nothing happened at this poll */
    NP_PAIRING_RESET_CLEARED,        /* the hold reached the threshold and the table is empty */
    NP_PAIRING_RESET_CLEAR_FAILED,   /* it reached the threshold and the store refused the clear */
} np_pairing_reset_event_t;

/* Boot: bind `toggle` (NULL binds NP_REAR_TOGGLE_NONE), disarm, forget any hold. */
void np_pairing_reset_init(const np_rear_toggle_t *toggle);

/* Sample the toggle at `now_ms` (a free-running millisecond clock; it may wrap) and clear the
 * pairing table when a hold reaches NP_PAIRING_RESET_HOLD_MS.  The event is what this poll did. */
np_pairing_reset_event_t np_pairing_reset_poll(uint32_t now_ms);

#endif /* NP_PAIRING_RESET_H */
