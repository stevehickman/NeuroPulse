/*
 * NeurOne Per-Person UHDR Keys — the export receipts
 * Document: NP-FW-EMMC-002 §C.8.8; NP-FW-HUB-001 §4.7.4 "What the hub keeps" (OI-PRIV-34, OI-PRIV-27; NP-PRIV-ANALYSIS-004)
 * IEC 62304 Class: SW-02 Class B (main processor)
 *
 * The receipt table of np_uhdr_export.h, in a file of its own: {profile id, SHA-256} of each export completed on this
 * link, at most NP_UHDR_EXPORT_RECEIPTS_MAX, RAM only.  The exporter records into it (np_uhdr_export_finish), the
 * factory-reset verifier reads it (np_reset_cmd.c, step 10), and the link layer clears it at disconnect
 * (np_gatt_on_disconnect, REQ-FWHUB-102 (k)).  Moved out of np_uhdr_export.c unchanged in behaviour so the GATT server,
 * which clears it, does not have to link the exporter, the key store and the sealing it depends on.
 */

#include "np_uhdr_export.h"

#include <string.h>

static np_uhdr_export_receipt_t g_receipts[NP_UHDR_EXPORT_RECEIPTS_MAX];
static uint8_t g_receipt_count;

/* A clear of a table that is not read again must not be removed by the compiler: memset through a volatile function
 * pointer, as np_transport.c and np_uhdr_key.c do (C11 has no memset_explicit). */
static void *(*const volatile receipts_memset_fn)(void *, int, size_t) = memset;

static bool ct_equal(const uint8_t *a, const uint8_t *b, size_t n)
{
    uint8_t acc = 0U;
    for (size_t i = 0; i < n; i++) { acc |= (uint8_t)(a[i] ^ b[i]); }
    return acc == 0U;
}

np_uhdr_status_t np_uhdr_export_receipt_record(const np_uhdr_export_receipt_t *r)
{
    if (r == NULL) {
        return NP_UHDR_ERR_INVALID;
    }
    for (uint8_t i = 0U; i < g_receipt_count; i++) {
        if (memcmp(g_receipts[i].profile_id, r->profile_id, NP_UHDR_PROFILE_ID_LEN) == 0) {
            memcpy(&g_receipts[i], r, sizeof(*r));   /* the latest export counts */
            return NP_UHDR_OK;
        }
    }
    if (g_receipt_count >= NP_UHDR_EXPORT_RECEIPTS_MAX) {
        return NP_UHDR_ERR_STATE;            /* fail closed: no receipt, no reset */
    }
    memcpy(&g_receipts[g_receipt_count], r, sizeof(*r));
    g_receipt_count++;
    return NP_UHDR_OK;
}

bool np_uhdr_export_receipt_matches(const uint8_t profile_id[NP_UHDR_PROFILE_ID_LEN],
                                    const uint8_t sha256[NP_SHA256_SIZE])
{
    if (profile_id == NULL || sha256 == NULL) {
        return false;
    }
    for (uint8_t i = 0U; i < g_receipt_count; i++) {
        if (memcmp(g_receipts[i].profile_id, profile_id, NP_UHDR_PROFILE_ID_LEN) == 0) {
            return ct_equal(g_receipts[i].sha256, sha256, NP_SHA256_SIZE);
        }
    }
    return false;
}

void np_uhdr_export_receipts_clear(void)
{
    receipts_memset_fn(g_receipts, 0, sizeof(g_receipts));
    g_receipt_count = 0U;
}

uint8_t np_uhdr_export_receipt_count(void)
{
    return g_receipt_count;
}
