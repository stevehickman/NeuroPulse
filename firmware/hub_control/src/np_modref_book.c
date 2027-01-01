/*
 * NeurOne Hub Control Program — the helmet's own table from module_ref to module UID (REQ-FWHUB-143; OI-PRIV-123 (8))
 * Document: NP-FW-HUB-001 §6.12
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * See np_modref_book.h.  Stored form: "MRB" and version 1 (4 bytes), the count (2 bytes LE), two zero bytes, then
 * NP_MODREF_BOOK_ENTRIES slots of (module_ref 16, UID 8, order u32 LE), the first `count` used and the rest zero.
 */

#include "np_modref_book.h"

#include <stdbool.h>
#include <string.h>

#include "np_cfg_store.h"

_Static_assert(NP_MODREF_BOOK_BYTES <= NP_CFG_REPLICA_TABLE_MAX_PAYLOAD, "the table must fit one replicated record");

typedef struct {
    uint8_t  ref[NP_MODULE_REF_LEN];
    uint8_t  uid[NP_MODULE_REF_UID_LEN];
    uint32_t order;
} entry_t;

static entry_t  s_e[NP_MODREF_BOOK_ENTRIES];
static uint16_t s_count;
static uint32_t s_next;     /* the order the next added entry takes; one per new module, so 2^32 is not reached */
static bool     s_known;
static bool     s_dirty;
static uint8_t  s_buf[NP_MODREF_BOOK_BYTES];   /* the stored form; static, never on a task's stack */

static void forget(void)
{
    memset(s_e, 0, sizeof s_e);
    s_count = 0u;
    s_next = 0u;
    s_known = false;
    s_dirty = false;
}

static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

static uint32_t get32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static np_hub_status_t write_table(void)
{
    memset(s_buf, 0, sizeof s_buf);
    s_buf[0] = 'M'; s_buf[1] = 'R'; s_buf[2] = 'B'; s_buf[3] = 1u;
    s_buf[4] = (uint8_t)s_count; s_buf[5] = (uint8_t)(s_count >> 8);
    for (uint16_t i = 0u; i < s_count; i++) {
        uint8_t *p = &s_buf[8u + (size_t)i * NP_MODREF_BOOK_ENTRY_LEN];
        memcpy(p, s_e[i].ref, NP_MODULE_REF_LEN);
        memcpy(p + NP_MODULE_REF_LEN, s_e[i].uid, NP_MODULE_REF_UID_LEN);
        put32(p + NP_MODULE_REF_LEN + NP_MODULE_REF_UID_LEN, s_e[i].order);
    }
    np_hub_status_t st = np_cfg_store_replicated_write(NP_CFG_FILE_MODREF_BOOK, s_buf, sizeof s_buf);
    if (st == NP_HUB_OK) {
        s_dirty = false;
    }
    return st;
}

np_hub_status_t np_modref_book_boot(void)
{
    forget();
    np_hub_status_t st = np_cfg_store_replicated_read(NP_CFG_FILE_MODREF_BOOK, s_buf, sizeof s_buf);
    if (st == NP_HUB_ERR_NOT_PRESENT) {
        s_known = true;
        return st;
    }
    if (st != NP_HUB_OK) {
        return st;
    }
    const uint16_t n = (uint16_t)(s_buf[4] | (s_buf[5] << 8));
    if (s_buf[0] != 'M' || s_buf[1] != 'R' || s_buf[2] != 'B' || s_buf[3] != 1u || s_buf[6] != 0u || s_buf[7] != 0u ||
        n > NP_MODREF_BOOK_ENTRIES) {
        return NP_HUB_ERR_STORE_INTEGRITY;
    }
    for (size_t i = 8u + (size_t)n * NP_MODREF_BOOK_ENTRY_LEN; i < sizeof s_buf; i++) {
        if (s_buf[i] != 0u) {
            return NP_HUB_ERR_STORE_INTEGRITY;
        }
    }
    for (uint16_t i = 0u; i < n; i++) {
        const uint8_t *p = &s_buf[8u + (size_t)i * NP_MODREF_BOOK_ENTRY_LEN];
        memcpy(s_e[i].ref, p, NP_MODULE_REF_LEN);
        memcpy(s_e[i].uid, p + NP_MODULE_REF_LEN, NP_MODULE_REF_UID_LEN);
        s_e[i].order = get32(p + NP_MODULE_REF_LEN + NP_MODULE_REF_UID_LEN);
        for (uint16_t j = 0u; j < i; j++) {
            if (memcmp(s_e[j].ref, s_e[i].ref, NP_MODULE_REF_LEN) == 0) {
                forget();
                return NP_HUB_ERR_STORE_INTEGRITY;   /* one reference, one entry */
            }
        }
        if (s_e[i].order >= s_next) {
            s_next = s_e[i].order + 1u;
        }
    }
    s_count = n;
    s_known = true;
    return NP_HUB_OK;
}

np_hub_status_t np_modref_book_note(const uint8_t uid[NP_MODULE_REF_UID_LEN], uint8_t ref_out[NP_MODULE_REF_LEN])
{
    uint8_t ref[NP_MODULE_REF_LEN];

    if (ref_out != NULL) {
        memset(ref_out, 0, NP_MODULE_REF_LEN);
    }
    if (uid == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    np_hub_status_t st = np_module_ref_of(uid, ref);
    if (st != NP_HUB_OK) {
        return st;
    }
    if (ref_out != NULL) {
        memcpy(ref_out, ref, sizeof ref);
    }
    if (!s_known) {
        return NP_HUB_ERR_NOT_PRESENT;
    }
    for (uint16_t i = 0u; i < s_count; i++) {
        if (memcmp(s_e[i].ref, ref, sizeof ref) == 0) {
            return s_dirty ? write_table() : NP_HUB_OK;   /* already held: nothing new, but a pending write is tried */
        }
    }
    uint16_t at = s_count;
    if (s_count == NP_MODREF_BOOK_ENTRIES) {
        at = 0u;   /* full: replace the entry first noted longest ago */
        for (uint16_t i = 1u; i < s_count; i++) {
            if (s_e[i].order < s_e[at].order) {
                at = i;
            }
        }
    } else {
        s_count++;
    }
    memcpy(s_e[at].ref, ref, sizeof ref);
    memcpy(s_e[at].uid, uid, NP_MODULE_REF_UID_LEN);
    s_e[at].order = s_next++;
    s_dirty = true;
    return write_table();
}

np_hub_status_t np_modref_book_lookup(const uint8_t ref[NP_MODULE_REF_LEN], uint8_t uid_out[NP_MODULE_REF_UID_LEN])
{
    if (uid_out != NULL) {
        memset(uid_out, 0, NP_MODULE_REF_UID_LEN);
    }
    if (ref == NULL || uid_out == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    if (!s_known) {
        return NP_HUB_ERR_NOT_PRESENT;
    }
    for (uint16_t i = 0u; i < s_count; i++) {
        if (memcmp(s_e[i].ref, ref, NP_MODULE_REF_LEN) == 0) {
            memcpy(uid_out, s_e[i].uid, NP_MODULE_REF_UID_LEN);
            return NP_HUB_OK;
        }
    }
    return NP_HUB_ERR_NOT_PRESENT;
}

np_hub_status_t np_modref_book_clear(void)
{
    forget();
    s_known = true;
    np_hub_status_t st = write_table();
    if (st != NP_HUB_OK) {
        s_known = false;   /* the store may still hold the old table: RAM must not claim it is empty */
    }
    return st;
}

#ifdef NPTEST_HOST
void np_modref_book_test_forget(void)
{
    forget();
}
#endif
