/*
 * NeurOne Hub Control Program — the fleet's predicted faults, kept on the helmet (REQ-FWHUB-150; OI-PRIV-126)
 * Document: NP-FW-HUB-001 §6.14
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * See np_prediction_store.h.
 */

#include "np_prediction_store.h"

#include <string.h>

#include "../../common/include/np_app_wire_constants.h"

#define KIND_HELMET  1u
#define KIND_SOCKET  2u
#define KIND_PORT    3u
#define KIND_MODULE  4u

/* The served set: 'N' 'P' 'H' 'F', the format, held, [the module count, the resolutions], and then the list. */
#define SET_FORMAT       1u
#define SET_NONE_LEN     6u
#define SET_HEAD_MAX     (SET_NONE_LEN + 1u + NP_PRED_MAX_ENTRIES * NP_PRED_RESOLUTION_LEN)
#define PAGE_HEADER_LEN  8u

_Static_assert(NP_GATT_PREDICTED_FAULTS_LEN == PAGE_HEADER_LEN + NP_GATT_PREDICTED_FAULTS_PAGE_BYTES,
               "a page's value is its header and its bytes");
_Static_assert(SET_HEAD_MAX + NP_PRED_LIST_MAX <= 0xFFFFu, "the served set's length travels as a uint16");

typedef enum { SET_UNKNOWN = 0, SET_NONE, SET_HELD } set_state_t;

static set_state_t         s_state;
static bool                s_permitted;                /* this boot may touch the SHDR partition */
static uint8_t             s_rec[NP_PRED_STORE_MAX];   /* the stored form: the CRC, then the list */
static size_t              s_list_len;
static np_pred_resolver_fn s_resolver;

static uint8_t  s_head[SET_HEAD_MAX];   /* what is served before the list, as page 0's selection built it */
static size_t   s_head_len;
static uint32_t s_set_crc;
static uint16_t s_page;
static bool     s_built;

static uint8_t *list(void) { return &s_rec[4]; }

static uint32_t get32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

/* CRC-32 (IEEE 802.3, reflected), continued from `crc`; start at 0xFFFFFFFF and complement the end. */
static uint32_t crc_on(uint32_t crc, const uint8_t *p, size_t n)
{
    for (size_t i = 0u; i < n; i++) {
        crc ^= p[i];
        for (unsigned b = 0u; b < 8u; b++) {
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
    }
    return crc;
}

static uint32_t crc_of(const uint8_t *p, size_t n) { return ~crc_on(0xFFFFFFFFu, p, n); }

/* ── The list's form ─────────────────────────────────────────────────────────────────────────────────────────────── */

/* A length byte, 1 to `max`, and that many bytes of printable ASCII at `at`: the offset after them, or 0. */
static size_t text_end(const uint8_t *l, size_t len, size_t at, size_t max)
{
    if (at >= len) {
        return 0u;
    }
    const size_t n = l[at];
    if (n == 0u || n > max || n > len - at - 1u) {
        return 0u;
    }
    for (size_t i = 0u; i < n; i++) {
        const uint8_t c = l[at + 1u + i];
        if (c < 0x20u || c > 0x7Eu) {
            return 0u;
        }
    }
    return at + 1u + n;
}

/* The entry at `at`: where its key ends (*key_end) and where it ends, or 0 when it is not one. */
static size_t entry_end(const uint8_t *l, size_t len, size_t at, size_t *key_end)
{
    if (at >= len) {
        return 0u;
    }
    const uint8_t kind = l[at];
    size_t p = at + 1u;
    if (kind == KIND_SOCKET || kind == KIND_PORT) {
        if (len - p < 2u) {
            return 0u;
        }
        const uint32_t n = ((uint32_t)l[p] << 8) | l[p + 1u];
        if ((kind == KIND_SOCKET) ? (n == 0u || n > NP_PRED_SOCKET_MAX) : (n > NP_PRED_SLOT_MAX)) {
            return 0u;
        }
        p += 2u;
    } else if (kind == KIND_MODULE) {
        if (len - p < NP_PRED_REF_LEN) {
            return 0u;
        }
        p += NP_PRED_REF_LEN;
    } else if (kind != KIND_HELMET) {
        return 0u;
    }
    p = text_end(l, len, p, NP_PRED_PART_TYPE_MAX);
    p = (p != 0u) ? text_end(l, len, p, NP_PRED_FAULT_TYPE_MAX) : 0u;
    if (p == 0u) {
        return 0u;
    }
    *key_end = p;
    return text_end(l, len, p, NP_PRED_MODEL_MAX);
}

/* Is key a (a_len bytes) strictly before key b?  Byte order, and a prefix before what it starts. */
static bool key_before(const uint8_t *a, size_t a_len, const uint8_t *b, size_t b_len)
{
    const int c = memcmp(a, b, (a_len < b_len) ? a_len : b_len);
    return (c != 0) ? (c < 0) : (a_len < b_len);
}

np_hub_status_t np_pred_list_check(const uint8_t *l, size_t len)
{
    if (l == NULL || len < NP_PRED_HEADER_LEN) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    if (l[0] != 'N' || l[1] != 'P' || l[2] != 'P' || l[3] != 'F') {
        return NP_HUB_ERR_BAD_MAGIC;
    }
    if (l[4] != NP_PRED_FORMAT) {
        return NP_HUB_ERR_BAD_VERSION;
    }
    size_t at = NP_PRED_HEADER_LEN, last = 0u, last_len = 0u;
    for (uint8_t i = 0u; i < l[5]; i++) {
        size_t key_end = 0u;
        const size_t end = entry_end(l, len, at, &key_end);
        if (end == 0u || (i > 0u && !key_before(&l[last], last_len, &l[at], key_end - at))) {
            return NP_HUB_ERR_INVALID_ARG;
        }
        last = at;
        last_len = key_end - at;
        at = end;
    }
    return (at == len) ? NP_HUB_OK : NP_HUB_ERR_INVALID_ARG;
}

/* ── The store ───────────────────────────────────────────────────────────────────────────────────────────────────── */

np_hub_status_t np_pred_boot(bool shdr_permitted)
{
    s_state = SET_UNKNOWN;
    s_permitted = shdr_permitted;
    s_list_len = 0u;
    np_pred_link_ended();
    if (!shdr_permitted) {
        return NP_HUB_ERR_STORE_IO;
    }
    size_t n = 0u;
    const np_hub_status_t st = np_pred_hal_read(s_rec, sizeof s_rec, &n);
    if (st == NP_HUB_ERR_NOT_PRESENT) {
        s_state = SET_NONE;
        return st;
    }
    if (st != NP_HUB_OK) {
        return st;
    }
    if (n < 4u || n > sizeof s_rec || get32(s_rec) != crc_of(list(), n - 4u) ||
        np_pred_list_check(list(), n - 4u) != NP_HUB_OK) {
        return NP_HUB_ERR_STORE_INTEGRITY;
    }
    s_list_len = n - 4u;
    s_state = SET_HELD;
    return NP_HUB_OK;
}

np_hub_status_t np_pred_replace(np_transport_src_t src, np_pairing_role_t role, const uint8_t *l, size_t len)
{
    if (src != NP_TRANSPORT_SRC_BLE_ENCRYPTED || role != NP_PAIRING_ROLE_ADMIN) {
        return NP_HUB_ERR_TRANSPORT_REFUSED;
    }
    np_hub_status_t st = np_pred_list_check(l, len);
    if (st != NP_HUB_OK) {
        return st;
    }
    if (!s_permitted) {
        return NP_HUB_ERR_STORE_IO;
    }
    if (s_state == SET_HELD && s_list_len == len && memcmp(list(), l, len) == 0) {
        return NP_HUB_OK;   /* most uploads bring the set the helmet has: no write for those */
    }
    /* The form bounds the length (np_pred_list_check), so it fits.  The new record is staged apart from the one served:
     * a write that fails must leave the old one, and the old one is in s_rec. */
    static uint8_t next[NP_PRED_STORE_MAX];
    put32(next, crc_of(l, len));
    memcpy(&next[4], l, len);
    st = np_pred_hal_write(next, 4u + len);
    if (st != NP_HUB_OK) {
        return st;
    }
    memcpy(s_rec, next, 4u + len);
    s_list_len = len;
    s_state = SET_HELD;
    s_built = false;   /* a reader part way through the old set sees another CRC and starts again */
    return NP_HUB_OK;
}

void np_pred_set_resolver(np_pred_resolver_fn fn)
{
    s_resolver = fn;
}

/* ── The served set ──────────────────────────────────────────────────────────────────────────────────────────────── */

static size_t set_len(void)
{
    return s_head_len + ((s_state == SET_HELD) ? s_list_len : 0u);
}

static uint8_t set_byte(size_t i)
{
    return (i < s_head_len) ? s_head[i] : list()[i - s_head_len];
}

static void build(void)
{
    s_head[0] = 'N'; s_head[1] = 'P'; s_head[2] = 'H'; s_head[3] = 'F';
    s_head[4] = SET_FORMAT;
    s_head[5] = (s_state == SET_HELD) ? 1u : 0u;
    s_head_len = SET_NONE_LEN;
    if (s_state == SET_HELD) {
        uint8_t modules = 0u;
        const uint8_t *l = list();
        s_head_len = SET_NONE_LEN + 1u;
        size_t at = NP_PRED_HEADER_LEN;
        for (uint8_t i = 0u; i < l[5]; i++) {
            size_t key_end = 0u;
            if (l[at] == KIND_MODULE) {
                uint8_t *r = &s_head[s_head_len];
                np_pred_module_t what = NP_PRED_MODULE_UNKNOWN;
                memset(r, 0, NP_PRED_RESOLUTION_LEN);
                if (s_resolver != NULL) {
                    what = s_resolver(&l[at + 1u], &r[1]);
                }
                if (what == NP_PRED_MODULE_UNKNOWN) {
                    memset(&r[1], 0, NP_PRED_UID_LEN);
                }
                r[0] = (uint8_t)what;
                s_head_len += NP_PRED_RESOLUTION_LEN;
                modules++;
            }
            at = entry_end(l, s_list_len, at, &key_end);   /* the held list passed np_pred_list_check() */
        }
        s_head[SET_NONE_LEN] = modules;
    }
    s_set_crc = ~crc_on(crc_on(0xFFFFFFFFu, s_head, s_head_len), list(), set_len() - s_head_len);
    s_page = 0u;
    s_built = true;
}

np_hub_status_t np_pred_select_page(const uint8_t *data, size_t len)
{
    if (data == NULL || len != NP_GATT_PREDICTED_FAULTS_SELECT_LEN) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    if (s_state == SET_UNKNOWN) {
        return NP_HUB_ERR_STORE_IO;
    }
    const uint16_t page = (uint16_t)(data[0] | ((uint16_t)data[1] << 8));
    if (page == 0u || !s_built) {
        build();
    }
    if ((size_t)page * NP_GATT_PREDICTED_FAULTS_PAGE_BYTES >= set_len()) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    s_page = page;
    return NP_HUB_OK;
}

np_hub_status_t np_pred_read_page(uint8_t *buf, size_t cap, size_t *len_out)
{
    if (buf == NULL || len_out == NULL || cap < NP_GATT_PREDICTED_FAULTS_LEN) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    if (s_state == SET_UNKNOWN) {
        return NP_HUB_ERR_STORE_IO;
    }
    if (!s_built) {
        build();
    }
    const size_t total = set_len();
    const size_t from = (size_t)s_page * NP_GATT_PREDICTED_FAULTS_PAGE_BYTES;
    size_t n = total - from;   /* the selected page is inside the set it was selected from, and that set is this one */
    if (n > NP_GATT_PREDICTED_FAULTS_PAGE_BYTES) {
        n = NP_GATT_PREDICTED_FAULTS_PAGE_BYTES;
    }
    put32(buf, s_set_crc);
    buf[4] = (uint8_t)total;  buf[5] = (uint8_t)(total >> 8);
    buf[6] = (uint8_t)s_page; buf[7] = (uint8_t)(s_page >> 8);
    for (size_t i = 0u; i < n; i++) {
        buf[PAGE_HEADER_LEN + i] = set_byte(from + i);
    }
    *len_out = PAGE_HEADER_LEN + n;
    return NP_HUB_OK;
}

void np_pred_link_ended(void)
{
    s_page = 0u;
    s_built = false;
}
