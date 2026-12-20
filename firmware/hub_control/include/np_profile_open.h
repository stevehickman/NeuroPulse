/*
 * NeurOne Hub Control Program — the open profile (REQ-FWHUB-139 (d) to (f); OI-PRIV-34 of NP-PRIV-ANALYSIS-004)
 * Document: NP-FW-HUB-001 §4.9.5; NP-FW-EMMC-002 §C.8.2, §C.8.3
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 *
 * The one profile the hub holds open: its key, in SRAM, for the link that opened it.  The profile-unlock command
 * (np_profile_cmd.c) opens and closes it; the link layer closes it when the link ends (np_gatt_on_disconnect).  Kept
 * apart from the command so the link layer reaches it without the key store.
 *
 * Every read and write is inside np_transport_hal_enter_critical(), the mailbox's critical section, the same one
 * np_transport_reset() takes at a disconnect: that is what orders an open against a link's end (§4.9.5).
 */

#ifndef NP_PROFILE_OPEN_H
#define NP_PROFILE_OPEN_H

#include <stdbool.h>
#include <stdint.h>

#include "np_uhdr_profile.h"

/*
 * Make `opened` the open profile, if and only if the blob lent by np_transport_take() came over the link that is still up
 * (np_transport_lent_link_current_locked(), REQ-FWHUB-139 (f)); the check and the copy are one critical section.
 * Returns whether it was committed.  `opened` is not changed: the caller zeroes its own copy either way.
 */
bool np_profile_open_commit(const np_uhdr_profile_ctx_t *opened);

/* Close the open profile, if any: its key is zeroed.  Safe with nothing open and from any task. */
void np_profile_open_close(void);

/* Whether a profile is open; copies its opaque id to `id_out` (may be NULL) when one is.  Never exposes the key. */
bool np_profile_open_id(uint8_t id_out[NP_UHDR_PROFILE_ID_LEN]);

#endif /* NP_PROFILE_OPEN_H */
