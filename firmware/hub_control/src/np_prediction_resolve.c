/*
 * NeurOne Hub Control Program — which module a prediction names (REQ-FWHUB-150 (e), REQ-FWHUB-143; OI-PRIV-126)
 * Document: NP-FW-HUB-001 §6.14
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * See np_prediction_resolve.h.
 */

#include "np_prediction_resolve.h"

#include <string.h>

#include "np_modref_book.h"
#include "np_module_map.h"

_Static_assert(NP_PRED_REF_LEN == NP_MODULE_REF_LEN, "one module reference");
_Static_assert(NP_PRED_UID_LEN == NP_MODULE_REF_UID_LEN && NP_PRED_UID_LEN == NP_HEXMAP_UID_LEN, "one module UID");

/* The reference derived for the module in each socket; good while the socket holds that UID. */
static struct {
    uint8_t uid[NP_PRED_UID_LEN];   /* all zero: none derived (no module has a zero UID) */
    uint8_t ref[NP_PRED_REF_LEN];
} s_fitted[NP_HEXMAP_MAX_SOCKETS];

static np_pred_module_t fitted_in(uint16_t index, uint8_t value[NP_PRED_UID_LEN])
{
    const uint16_t number = (uint16_t)(index + 1u);   /* the fleet and the app number sockets from 1 (NUMBER-1) */
    memset(value, 0, NP_PRED_UID_LEN);
    value[0] = (uint8_t)(number >> 8);
    value[1] = (uint8_t)number;
    return NP_PRED_MODULE_FITTED;
}

np_pred_module_t np_pred_resolve(const uint8_t ref[NP_PRED_REF_LEN], uint8_t value[NP_PRED_UID_LEN])
{
    uint8_t uid[NP_PRED_UID_LEN];
    const uint16_t sockets = np_module_map_socket_count();
    const bool in_book = np_modref_book_lookup(ref, uid) == NP_HUB_OK;

    for (uint16_t i = 0u; i < sockets; i++) {
        np_module_uid_t here;
        if (np_module_map_socket_uid(i, &here) != NP_HUB_OK) {
            continue;
        }
        if (in_book) {
            if (memcmp(here.b, uid, sizeof uid) == 0) {
                return fitted_in(i, value);
            }
            continue;
        }
        if (memcmp(s_fitted[i].uid, here.b, sizeof here.b) != 0) {
            memset(&s_fitted[i], 0, sizeof s_fitted[i]);
            if (np_module_ref_of(here.b, s_fitted[i].ref) != NP_HUB_OK) {
                continue;
            }
            memcpy(s_fitted[i].uid, here.b, sizeof here.b);
        }
        if (memcmp(s_fitted[i].ref, ref, NP_PRED_REF_LEN) == 0) {
            return fitted_in(i, value);
        }
    }
    if (!in_book) {
        return NP_PRED_MODULE_UNKNOWN;
    }
    memcpy(value, uid, sizeof uid);
    return NP_PRED_MODULE_NOT_FITTED;
}

void np_pred_resolve_install(void)
{
    np_pred_set_resolver(np_pred_resolve);
}
