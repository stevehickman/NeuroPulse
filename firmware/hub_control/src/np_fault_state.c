/*
 * NeurOne Hub Control Program — the helmet's faults as latest state (REQ-FWHUB-148; OI-PRIV-123 (6))
 * Document: NP-FW-HUB-001 §6.12
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * See np_fault_state.h.
 */

#include "np_fault_state.h"

#include <string.h>

#include "np_cfg_store.h"

_Static_assert(NP_FAULT_STATE_RECORD_MAX == NP_CFG_REPLICA_MAX_PAYLOAD, "as many entries as one replicated record holds");
_Static_assert(NP_FAULT_STATE_ENTRIES <= 255u, "the entry count is one byte");

static np_fault_state_entry_t s_e[NP_FAULT_STATE_ENTRIES];   /* ascending fault_seq */
static size_t   s_n;
static uint32_t s_next;    /* the next new entry's fault_seq; above NP_FAULT_STATE_SEQ_MAX: none left */
static bool     s_known;   /* false until a boot read the store */
static bool     s_dirty;   /* RAM differs from what was last written */

static uint32_t get32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)(v >> 24);
}

static void forget(void)
{
    memset(s_e, 0, sizeof s_e);
    s_n = 0u;
    s_next = 0u;
    s_known = false;
    s_dirty = false;
}

/* The stored table into RAM; false for one this build did not write. */
static bool decode(const uint8_t buf[NP_FAULT_STATE_BYTES])
{
    const size_t n = buf[1];
    const uint32_t next = get32(&buf[4]);

    if (buf[0] != NP_FAULT_STATE_FORMAT || buf[2] != 0u || buf[3] != 0u || n > NP_FAULT_STATE_ENTRIES ||
        next > NP_FAULT_STATE_SEQ_MAX + 1u) {
        return false;
    }
    for (size_t i = 0u; i < n; i++) {
        const uint8_t *p = &buf[NP_FAULT_STATE_HDR_LEN + i * NP_FAULT_STATE_ENTRY_LEN];
        s_e[i].fault_seq = get32(p);
        s_e[i].mod_type  = p[4];
        s_e[i].code      = p[5];
        s_e[i].cleared   = p[6] == 1u;
        if (p[6] > 1u || s_e[i].fault_seq >= next || (i > 0u && s_e[i].fault_seq <= s_e[i - 1u].fault_seq)) {
            return false;
        }
    }
    s_n = n;
    s_next = next;
    return true;
}

np_hub_status_t np_fault_state_boot(void)
{
    uint8_t buf[NP_FAULT_STATE_BYTES];

    forget();
    np_hub_status_t st = np_cfg_store_replicated_read(NP_CFG_FILE_FAULT_STATE, buf, sizeof buf);
    if (st == NP_HUB_ERR_NOT_PRESENT) {
        s_known = true;   /* never written: a new helmet, or one just reset, where nothing has failed */
        return st;
    }
    if (st != NP_HUB_OK) {
        return st;
    }
    if (!decode(buf)) {
        forget();
        return NP_HUB_ERR_STORE_INTEGRITY;
    }
    s_known = true;
    return NP_HUB_OK;
}

/* The standing entry of this kind, or s_n. */
static size_t standing(uint8_t mod_type, uint8_t code)
{
    for (size_t i = 0u; i < s_n; i++) {
        if (!s_e[i].cleared && s_e[i].mod_type == mod_type && s_e[i].code == code) {
            return i;
        }
    }
    return s_n;
}

void np_fault_state_note(uint8_t mod_type, uint8_t code)
{
    if (!s_known || s_next > NP_FAULT_STATE_SEQ_MAX || standing(mod_type, code) < s_n) {
        return;
    }
    if (s_n == NP_FAULT_STATE_ENTRIES) {
        size_t out = 0u;   /* the entries ascend by fault_seq, so the first of a kind has the lowest */
        for (size_t i = 0u; i < s_n; i++) {
            if (s_e[i].cleared) {
                out = i;
                break;
            }
        }
        memmove(&s_e[out], &s_e[out + 1u], (s_n - out - 1u) * sizeof s_e[0]);
        s_n--;
    }
    s_e[s_n++] = (np_fault_state_entry_t){ .fault_seq = s_next++, .mod_type = mod_type, .code = code, .cleared = false };
    s_dirty = true;
}

np_hub_status_t np_fault_state_get(np_fault_state_entry_t *out, size_t max, size_t *n_out)
{
    if (out == NULL || n_out == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    *n_out = 0u;
    if (!s_known) {
        return NP_HUB_ERR_NOT_PRESENT;
    }
    memcpy(out, s_e, (s_n < max ? s_n : max) * sizeof s_e[0]);
    *n_out = s_n;
    return NP_HUB_OK;
}

np_hub_status_t np_fault_state_sync(void)
{
    uint8_t buf[NP_FAULT_STATE_BYTES] = { NP_FAULT_STATE_FORMAT };

    if (!s_known || !s_dirty) {
        return NP_HUB_OK;   /* unknown is never written over */
    }
    buf[1] = (uint8_t)s_n;
    put32(&buf[4], s_next);
    for (size_t i = 0u; i < s_n; i++) {
        uint8_t *p = &buf[NP_FAULT_STATE_HDR_LEN + i * NP_FAULT_STATE_ENTRY_LEN];
        put32(p, s_e[i].fault_seq);
        p[4] = s_e[i].mod_type;
        p[5] = s_e[i].code;
        p[6] = s_e[i].cleared ? 1u : 0u;
    }
    np_hub_status_t st = np_cfg_store_replicated_write(NP_CFG_FILE_FAULT_STATE, buf, sizeof buf);
    if (st == NP_HUB_OK) {
        s_dirty = false;
    }
    return st;
}

np_hub_status_t np_fault_state_clear(uint8_t mod_type, uint8_t code)
{
    const size_t i = standing(mod_type, code);

    if (!s_known || i == s_n) {
        return NP_HUB_ERR_NOT_PRESENT;
    }
    s_e[i].cleared = true;
    s_dirty = true;
    return np_fault_state_sync();
}

#ifdef NPTEST_HOST
void np_fault_state_test_forget(void)
{
    forget();
}
#endif
