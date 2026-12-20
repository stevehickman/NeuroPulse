/*
 * NeurOne Hub Control Program — the open profile (REQ-FWHUB-139 (d) to (f); OI-PRIV-34 of NP-PRIV-ANALYSIS-004)
 * Document: NP-FW-HUB-001 §4.9.5
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 *
 * See np_profile_open.h.
 */

#include "np_profile_open.h"

#include <string.h>

#include "np_transport.h"

/* The open profile.  Its key lives here and nowhere else on the hub. */
static np_uhdr_profile_ctx_t s_open;

/* Non-elidable zeroing (REQ-FWHUB-84's pattern; -std=c11 has no memset_explicit). */
static void *(*const volatile np_profile_open_memset_fn)(void *, int, size_t) = memset;

bool np_profile_open_commit(const np_uhdr_profile_ctx_t *opened)
{
    if (opened == NULL || !opened->open) {
        return false;
    }
    bool committed = false;
    np_transport_hal_enter_critical();
    if (np_transport_lent_link_current_locked()) {
        s_open    = *opened;
        committed = true;
    }
    np_transport_hal_exit_critical();
    return committed;
}

void np_profile_open_close(void)
{
    np_transport_hal_enter_critical();
    np_profile_open_memset_fn(&s_open, 0, sizeof s_open);   /* the key, the id and `open` */
    np_transport_hal_exit_critical();
}

bool np_profile_open_id(uint8_t id_out[NP_UHDR_PROFILE_ID_LEN])
{
    np_transport_hal_enter_critical();
    const bool open = s_open.open;
    if (open && id_out != NULL) {
        memcpy(id_out, s_open.profile_id, NP_UHDR_PROFILE_ID_LEN);
    }
    np_transport_hal_exit_critical();
    return open;
}
