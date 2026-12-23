/*
 * NeurOne Hub Control Program — One-Time Upload Challenge (REQ-FWHUB-97, OI-PRIV-31 of NP-PRIV-ANALYSIS-004)
 * Document: NP-FW-HUB-001 §4.2
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * See np_upload_challenge.h.
 *
 * The state is guarded by the transport's critical section (np_transport_hal_enter/exit_critical), because the one
 * consumer of a challenge is the mailbox take in np_transport.c, which already holds it: the GATT read (the BLE host
 * task) and the take (task_protocol_rx) are then serialised, so a read cannot slip between a blob's take and its
 * challenge's consumption.  The TRNG is drawn OUTSIDE the critical section and only the commit is inside it.
 *
 * The TRNG is the hub's one TRNG seam, np_warranty_hal_trng_generate() (np_warranty_token.h): the main processor's TRNG with
 * the NIST SP 800-90B health tests NP-FW-EMMC-002 §A.3 requires, which fails every call until its STM32N657 driver exists (OI-UHDRK-01's
 * silicon).  A second seam over the same silicon would be a second place for the driver to differ.
 */

#include "np_upload_challenge.h"

#include <string.h>

#include "np_transport.h"
#include "np_warranty_token.h"

static uint8_t s_value[NP_UPLOAD_CHALLENGE_LEN];
static bool    s_outstanding;

/* Non-elidable zeroing (REQ-FWHUB-84's pattern): memset through a volatile pointer the compiler cannot prove dead. */
static void *(*const volatile np_challenge_memset_fn)(void *, int, size_t) = memset;

static void wipe(void *dst, size_t len)
{
    np_challenge_memset_fn(dst, 0, len);
}

/* A draw whose bytes are all the same is not a TRNG draw: a stuck or unclocked source reads as all 0 or all 1.  All zero
 * matters most here: it is what a compiler writes for "no challenge", so a stuck-at-zero TRNG would accept every
 * challenge-less descriptor.  The driver's health tests are the real guard (§A.3); this is the warranty token's rule. */
static bool degenerate(const uint8_t *v)
{
    for (size_t i = 1U; i < NP_UPLOAD_CHALLENGE_LEN; i++) {
        if (v[i] != v[0]) {
            return false;
        }
    }
    return true;
}

void np_upload_challenge_init(void)
{
    np_transport_hal_enter_critical();
    wipe(s_value, sizeof s_value);
    s_outstanding = false;
    np_transport_hal_exit_critical();
}

np_hub_status_t np_upload_challenge_issue(uint8_t out[NP_UPLOAD_CHALLENGE_LEN])
{
    if (out == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    uint8_t draw[NP_UPLOAD_CHALLENGE_LEN];
    const bool ok = (np_warranty_hal_trng_generate(draw, sizeof draw) == NP_HUB_OK) && !degenerate(draw);

    np_transport_hal_enter_critical();
    if (ok) {
        memcpy(s_value, draw, sizeof s_value);
        s_outstanding = true;
    } else {
        /* Fail closed: the earlier challenge goes too, so nothing is accepted until a read succeeds. */
        wipe(s_value, sizeof s_value);
        s_outstanding = false;
    }
    np_transport_hal_exit_critical();

    if (ok) {
        memcpy(out, draw, NP_UPLOAD_CHALLENGE_LEN);
    } else {
        wipe(out, NP_UPLOAD_CHALLENGE_LEN);
    }
    wipe(draw, sizeof draw);
    return ok ? NP_HUB_OK : NP_HUB_ERR_GENERIC;
}

void np_upload_challenge_take_locked(np_upload_challenge_t *out)
{
    if (out != NULL) {
        out->held = s_outstanding;
        if (s_outstanding) {
            memcpy(out->value, s_value, sizeof out->value);
        } else {
            wipe(out->value, sizeof out->value);
        }
    }
    wipe(s_value, sizeof s_value);
    s_outstanding = false;
}

void np_upload_challenge_clear(void)
{
    np_transport_hal_enter_critical();
    wipe(s_value, sizeof s_value);
    s_outstanding = false;
    np_transport_hal_exit_critical();
}

void np_upload_challenge_wipe(np_upload_challenge_t *taken)
{
    if (taken != NULL) {
        wipe(taken->value, sizeof taken->value);
        taken->held = false;
    }
}

np_hub_status_t np_upload_challenge_read(uint8_t *buf, size_t cap, size_t *len_out)
{
    if (buf == NULL || len_out == NULL || cap < NP_UPLOAD_CHALLENGE_LEN) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    np_hub_status_t st = np_upload_challenge_issue(buf);
    if (st == NP_HUB_OK) {
        *len_out = NP_UPLOAD_CHALLENGE_LEN;
    }
    return st;
}

#ifdef NPTEST_HOST
bool np_upload_challenge_test_outstanding(void)
{
    return s_outstanding;
}
#endif
