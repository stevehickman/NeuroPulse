/*
 * NeurOne Hub Control Program — each accessory slot's latest authentication verdict (REQ-FWHUB-142; OI-PRIV-123 (6))
 * Document: NP-FW-HUB-001 §6.12
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * See np_port_auth.h.
 */

#include "np_port_auth.h"

#include <stddef.h>

#include "np_cfg_store.h"
#include "np_hub_config.h"

#define NP_PORT_AUTH_BYTES 4u
#define NP_PORT_AUTH_VALID ((uint32_t)((1u << NP_HUB_SLOT_MAX) - 1u))

_Static_assert(NP_HUB_SLOT_MAX <= 32u, "one bit per slot in a 32-bit mask");

static uint32_t s_failed;    /* bit s: slot s's last authentication failed */
static bool     s_known;     /* false until a boot read the store, or a reset wrote it */
static bool     s_dirty;     /* s_failed differs from what was last written */

np_hub_status_t np_port_auth_boot(void)
{
    uint8_t buf[NP_PORT_AUTH_BYTES];

    s_failed = 0u;
    s_dirty = false;
    s_known = false;
    np_hub_status_t st = np_cfg_store_replicated_read(NP_CFG_FILE_PORT_AUTH, buf, sizeof buf);
    if (st == NP_HUB_ERR_NOT_PRESENT) {
        s_known = true;   /* never written: a new helmet, or one just reset, where no slot has failed */
        return st;
    }
    if (st != NP_HUB_OK) {
        return st;
    }
    const uint32_t m = (uint32_t)buf[0] | ((uint32_t)buf[1] << 8) | ((uint32_t)buf[2] << 16) | ((uint32_t)buf[3] << 24);
    if ((m & ~NP_PORT_AUTH_VALID) != 0u) {
        return NP_HUB_ERR_STORE_INTEGRITY;
    }
    s_failed = m;
    s_known = true;
    return NP_HUB_OK;
}

void np_port_auth_note(uint8_t slot, bool pass)
{
    if (slot >= NP_HUB_SLOT_MAX) {
        return;
    }
    const uint32_t bit = 1u << slot;
    const uint32_t next = pass ? (s_failed & ~bit) : (s_failed | bit);
    if (next != s_failed) {
        s_failed = next;
        s_dirty = true;
    }
}

np_hub_status_t np_port_auth_get(uint32_t *failed_mask)
{
    if (failed_mask == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    *failed_mask = 0u;
    if (!s_known) {
        return NP_HUB_ERR_NOT_PRESENT;
    }
    *failed_mask = s_failed;
    return NP_HUB_OK;
}

static np_hub_status_t write_mask(uint32_t m)
{
    const uint8_t buf[NP_PORT_AUTH_BYTES] = {
        (uint8_t)(m & 0xFFu), (uint8_t)((m >> 8) & 0xFFu), (uint8_t)((m >> 16) & 0xFFu), (uint8_t)(m >> 24),
    };
    return np_cfg_store_replicated_write(NP_CFG_FILE_PORT_AUTH, buf, sizeof buf);
}

np_hub_status_t np_port_auth_sync(void)
{
    if (!s_known || !s_dirty) {
        return NP_HUB_OK;   /* unknown is never written over: only a reset may replace it */
    }
    const uint32_t m = s_failed;
    np_hub_status_t st = write_mask(m);
    if (st == NP_HUB_OK && m == s_failed) {
        s_dirty = false;
    }
    return st;
}

np_hub_status_t np_port_auth_reset(void)
{
    np_hub_status_t st = write_mask(0u);
    if (st == NP_HUB_OK) {
        s_failed = 0u;
        s_dirty = false;
        s_known = true;
    }
    return st;
}

#ifdef NPTEST_HOST
void np_port_auth_test_forget(void)
{
    s_failed = 0u;
    s_known = false;
    s_dirty = false;
}
#endif
