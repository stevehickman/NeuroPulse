/*
 * NeurOne Hub Control Program — the fleet's module reference and its per-helmet key (REQ-FWHUB-141; OI-PRIV-123 (7))
 * Document: NP-MOD-ID-001 §4.1, §4.3
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * See np_module_ref.h.
 */

#include "np_module_ref.h"

#include <stdbool.h>
#include <string.h>

#include "np_cfg_store.h"

/* The status values common/npps-boot's entry returns (src/module_ref.rs, hub_status). */
_Static_assert((int)NP_HUB_OK == 0, "np_module_ref_derive returns 0 for NP_HUB_OK");
_Static_assert((int)NP_HUB_ERR_INVALID_ARG == -2, "np_module_ref_derive returns -2 for NP_HUB_ERR_INVALID_ARG");

static void wipe(volatile uint8_t *p, size_t n)
{
    while (n-- > 0u) {
        *p++ = 0u;
    }
}

static bool degenerate(const uint8_t *k, size_t n)
{
    for (size_t i = 1u; i < n; i++) {
        if (k[i] != k[0]) {
            return false;
        }
    }
    return true;
}

/* The stored key, or a new one when (and only when) none is stored. */
static np_hub_status_t key_get(uint8_t key[NP_MODULE_REF_KEY_LEN])
{
    np_hub_status_t st = np_cfg_store_replicated_read(NP_CFG_FILE_MODULE_REF_KEY, key, NP_MODULE_REF_KEY_LEN);
    if (st == NP_HUB_OK) {
        return degenerate(key, NP_MODULE_REF_KEY_LEN) ? NP_HUB_ERR_STORE_INTEGRITY : NP_HUB_OK;
    }
    if (st != NP_HUB_ERR_NOT_PRESENT) {
        return st;   /* unknown is not absent: never draw over a key that could not be read */
    }
    if (np_warranty_hal_trng_generate(key, NP_MODULE_REF_KEY_LEN) != NP_HUB_OK ||
        degenerate(key, NP_MODULE_REF_KEY_LEN)) {
        return NP_HUB_ERR_GENERIC;
    }
    if (np_cfg_store_replicated_write(NP_CFG_FILE_MODULE_REF_KEY, key, NP_MODULE_REF_KEY_LEN) != NP_HUB_OK) {
        return NP_HUB_ERR_GENERIC;
    }
    return NP_HUB_OK;
}

np_hub_status_t np_module_ref_of(const uint8_t uid[NP_MODULE_REF_UID_LEN], uint8_t out[NP_MODULE_REF_LEN])
{
    uint8_t key[NP_MODULE_REF_KEY_LEN];

    if (out != NULL) {
        memset(out, 0, NP_MODULE_REF_LEN);
    }
    if (uid == NULL || out == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    np_hub_status_t st = key_get(key);
    if (st == NP_HUB_OK && np_module_ref_derive(key, uid, out) != (int32_t)NP_HUB_OK) {
        st = NP_HUB_ERR_GENERIC;
    }
    wipe(key, sizeof key);
    if (st != NP_HUB_OK) {
        memset(out, 0, NP_MODULE_REF_LEN);
    }
    return st;
}
