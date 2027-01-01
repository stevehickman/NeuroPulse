/*
 * NeurOne Hub Control Program — the retained store: what a factory reset leaves alone (REQ-FWHUB-148; OI-PRIV-127)
 * Document: NP-FW-NVRAM-001 §3.6
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * See np_retained_store.h.
 */

#include "np_retained_store.h"

#include <stdbool.h>
#include <string.h>

#include "np_transfer_secret.h"

/* The one list of what outlives a factory reset, and each record's exact length. */
static const uint16_t RECORD_LEN[NP_RETAINED_COUNT] = {
    [NP_RETAINED_TRANSFER_SECRET] = NP_XFER_RECORD_LEN,
};

_Static_assert(NP_XFER_RECORD_LEN <= NP_RETAINED_PAYLOAD_MAX, "the transfer secret's record fits a slot");

#define RT_OFF_FORMAT  4u
#define RT_OFF_ID      5u
#define RT_OFF_LEN     6u
#define RT_OFF_GEN     8u

typedef enum {
    SLOT_BLANK = 0,     /* never written: all zeros or all ones */
    SLOT_VALID,
    SLOT_BAD,           /* read, and refused */
    SLOT_UNREADABLE     /* the medium failed, or the key is not available */
} slot_state_t;

typedef struct {
    slot_state_t state;
    uint32_t     gen;
    uint8_t      payload[NP_RETAINED_PAYLOAD_MAX];
} slot_t;

static void wipe(void *p, size_t n)
{
    volatile uint8_t *v = (volatile uint8_t *)p;
    while (n-- > 0u) {
        *v++ = 0u;
    }
}

static bool known(np_retained_id_t id, size_t len)
{
    return (unsigned)id < (unsigned)NP_RETAINED_COUNT && len == RECORD_LEN[id];
}

static void put_header(uint8_t h[NP_RETAINED_HEADER_LEN], np_retained_id_t id, size_t len, uint32_t gen)
{
    h[0] = 'N'; h[1] = 'P'; h[2] = 'R'; h[3] = 'T';
    h[RT_OFF_FORMAT]   = NP_RETAINED_FORMAT;
    h[RT_OFF_ID]       = (uint8_t)id;
    h[RT_OFF_LEN]      = (uint8_t)len;
    h[RT_OFF_LEN + 1u] = (uint8_t)(len >> 8);
    for (unsigned i = 0u; i < 4u; i++) {
        h[RT_OFF_GEN + i] = (uint8_t)(gen >> (8u * i));
    }
}

static uint32_t get_gen(const uint8_t *h)
{
    return (uint32_t)h[RT_OFF_GEN] | ((uint32_t)h[RT_OFF_GEN + 1u] << 8) | ((uint32_t)h[RT_OFF_GEN + 2u] << 16) |
           ((uint32_t)h[RT_OFF_GEN + 3u] << 24);
}

static bool is_blank(const uint8_t *raw)
{
    if (raw[0] != 0x00u && raw[0] != 0xFFu) {
        return false;
    }
    for (size_t i = 1u; i < NP_RETAINED_SLOT_LEN; i++) {
        if (raw[i] != raw[0]) {
            return false;
        }
    }
    return true;
}

static void read_slot(np_retained_id_t id, unsigned slot, slot_t *out)
{
    uint8_t      raw[NP_RETAINED_SLOT_LEN];
    uint8_t      want[NP_RETAINED_HEADER_LEN];
    const size_t len = RECORD_LEN[id];
    const size_t end = NP_RETAINED_HEADER_LEN + len + NP_RETAINED_SEAL_OVERHEAD;

    memset(out, 0, sizeof *out);
    if (np_retained_hal_slot_read(id, slot, raw) != NP_HUB_OK) {
        out->state = SLOT_UNREADABLE;
        return;
    }
    if (is_blank(raw)) {
        out->state = SLOT_BLANK;
        return;
    }
    out->state = SLOT_BAD;
    out->gen = get_gen(raw);
    put_header(want, id, len, out->gen);
    if (memcmp(raw, want, sizeof want) != 0) {
        return;
    }
    for (size_t i = end; i < NP_RETAINED_SLOT_LEN; i++) {
        if (raw[i] != 0u) {
            return;
        }
    }
    np_hub_status_t st = np_retained_hal_open(want, &raw[NP_RETAINED_HEADER_LEN], len, out->payload);
    if (st == NP_HUB_OK) {
        out->state = SLOT_VALID;
        return;
    }
    wipe(out->payload, sizeof out->payload);
    if (st != NP_HUB_ERR_STORE_INTEGRITY) {
        out->state = SLOT_UNREADABLE;
    }
}

/* Write one slot and read it back: NP_HUB_OK only when it opens to the same payload at the same generation. */
static np_hub_status_t write_slot(np_retained_id_t id, unsigned slot, const uint8_t *payload, uint32_t gen)
{
    uint8_t      raw[NP_RETAINED_SLOT_LEN];
    const size_t len = RECORD_LEN[id];
    slot_t       back;

    memset(raw, 0, sizeof raw);
    put_header(raw, id, len, gen);
    np_hub_status_t st = np_retained_hal_seal(raw, payload, len, &raw[NP_RETAINED_HEADER_LEN]);
    if (st == NP_HUB_OK) {
        st = np_retained_hal_slot_write(id, slot, raw);
    }
    if (st == NP_HUB_OK) {
        read_slot(id, slot, &back);
        if (back.state != SLOT_VALID || back.gen != gen || memcmp(back.payload, payload, len) != 0) {
            st = back.state == SLOT_UNREADABLE ? NP_HUB_ERR_STORE_IO : NP_HUB_ERR_STORE_INTEGRITY;
        }
        wipe(&back, sizeof back);
    }
    return st;
}

/* Both slots, and which one holds the record: NP_HUB_OK with *best, or why there is none. */
static np_hub_status_t read_both(np_retained_id_t id, slot_t s[NP_RETAINED_SLOTS], unsigned *best)
{
    read_slot(id, 0u, &s[0]);
    read_slot(id, 1u, &s[1]);
    const bool v0 = s[0].state == SLOT_VALID;
    const bool v1 = s[1].state == SLOT_VALID;
    if (v0 || v1) {
        *best = (v0 && (!v1 || s[0].gen >= s[1].gen)) ? 0u : 1u;
        return NP_HUB_OK;
    }
    if (s[0].state == SLOT_UNREADABLE || s[1].state == SLOT_UNREADABLE) {
        return NP_HUB_ERR_STORE_IO;
    }
    if (s[0].state == SLOT_BLANK || s[1].state == SLOT_BLANK) {
        return NP_HUB_ERR_NOT_PRESENT;
    }
    return NP_HUB_ERR_STORE_INTEGRITY;
}

np_hub_status_t np_retained_read(np_retained_id_t id, uint8_t *buf, size_t len)
{
    slot_t   s[NP_RETAINED_SLOTS];
    unsigned best = 0u;

    if (buf == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    memset(buf, 0, len);
    if (!known(id, len)) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    np_hub_status_t st = read_both(id, s, &best);
    if (st == NP_HUB_OK) {
        const slot_t *other = &s[1u - best];
        memcpy(buf, s[best].payload, len);
        if (other->state != SLOT_VALID || other->gen != s[best].gen) {
            (void)write_slot(id, 1u - best, s[best].payload, s[best].gen);
        }
    }
    wipe(s, sizeof s);
    return st;
}

np_hub_status_t np_retained_write(np_retained_id_t id, const uint8_t *buf, size_t len)
{
    slot_t   s[NP_RETAINED_SLOTS];
    unsigned best = 1u;         /* with no record yet, slot 0 is written first */
    uint32_t gen = 1u;

    if (buf == NULL || !known(id, len)) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    np_hub_status_t st = read_both(id, s, &best);
    if (st == NP_HUB_OK) {
        gen = s[best].gen + 1u;
        /* What an unreadable slot holds is unknown: it may be a later, unfinished write at the generation this one
         * would take, so nothing is written until a read has repaired it. */
        if (s[1u - best].state == SLOT_UNREADABLE) {
            st = NP_HUB_ERR_STORE_IO;
        }
    }
    wipe(s, sizeof s);
    if ((st != NP_HUB_OK && st != NP_HUB_ERR_NOT_PRESENT) || gen == 0u) {     /* 0: the count is spent */
        return st == NP_HUB_OK ? NP_HUB_ERR_STORE_INTEGRITY : st;
    }
    st = write_slot(id, 1u - best, buf, gen);
    if (st == NP_HUB_OK) {
        st = write_slot(id, best, buf, gen);
    }
    return st;
}

np_hub_status_t np_retained_discard(np_retained_id_t id)
{
    static const uint8_t BLANK[NP_RETAINED_SLOT_LEN];
    slot_t   s[NP_RETAINED_SLOTS];
    unsigned best = 0u;

    if ((unsigned)id >= (unsigned)NP_RETAINED_COUNT) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    np_hub_status_t st = read_both(id, s, &best);
    wipe(s, sizeof s);
    if (st != NP_HUB_ERR_STORE_INTEGRITY) {
        return st == NP_HUB_ERR_STORE_IO ? st : NP_HUB_ERR_INVALID_ARG;
    }
    for (unsigned slot = 0u; slot < NP_RETAINED_SLOTS; slot++) {
        st = np_retained_hal_slot_write(id, slot, BLANK);
        if (st != NP_HUB_OK) {
            return st;
        }
        read_slot(id, slot, &s[slot]);
        if (s[slot].state != SLOT_BLANK) {
            return NP_HUB_ERR_STORE_IO;
        }
    }
    return NP_HUB_OK;
}

/* ── The transfer secret's seams (np_transfer_secret.h) ───────────────────────── */

np_hub_status_t np_xfer_hal_store_read(uint8_t *buf, size_t len)
{
    return np_retained_read(NP_RETAINED_TRANSFER_SECRET, buf, len);
}

np_hub_status_t np_xfer_hal_store_write(const uint8_t *buf, size_t len)
{
    return np_retained_write(NP_RETAINED_TRANSFER_SECRET, buf, len);
}

np_hub_status_t np_xfer_hal_store_discard(void)
{
    return np_retained_discard(NP_RETAINED_TRANSFER_SECRET);
}
