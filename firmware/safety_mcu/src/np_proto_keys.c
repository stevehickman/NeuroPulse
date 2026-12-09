/*
 * NeurOne Safety MCU — SW01-M12: Protocol-Key List
 * Document: NP-FW-HUB-001 §7.3; the principal's ruling of 2026-12-09
 *           (OI-FWHUB-48); built under OI-FWHUB-49
 *
 * WHY THIS MODULE EXISTS
 * ----------------------
 * A session protocol is signed by the paired app that uploads it, with a key that
 * app keeps on its own device (NP-FW-HUB-001 §7.3).  The hub checks that
 * signature against its pairing table; this module is what lets the safety MCU
 * check it too WITHOUT taking the hub's word for which keys are good.  The MCU
 * keeps its own list, in its own flash, and the hub can add to it only during a
 * window that a physical action at the helmet opens, sensed on an input wired to
 * the MCU itself (np_hal_proto_key_action()).  Until OI-FWHUB-49 the MCU checked
 * the signature against the OTP root key, which no app could sign with.
 *
 * THE RULES (ruling 2026-12-09; OI-FWHUB-49's decisions of the same day)
 * ---------------------------------------------------------------------
 *   ENROL   only while the window is open; ONE key per window: the window closes
 *           at the first key accepted (a key already held counts) or after
 *           NP_PROTO_KEY_ENROL_WINDOW_MS.  The window opens on a RISING edge of
 *           the action, and the edge detector starts as if the input were already
 *           high, so an input stuck high from power-on never opens it.
 *   REMOVE  on the hub's word, no action: removing a key only narrows what the MCU
 *           trusts, so the worst a misbehaving hub can do with it is refuse
 *           sessions, which fails closed.
 *   CLEAR   on the hub's word too (the physical reset clears the hub's table and
 *           sends this): also narrowing only.  Allowed over an untrusted list,
 *           because it keeps nothing.
 *   Every op is refused while a session is active or any line is granted: a flash
 *   write stalls the core for up to 40 ms (np_safety_hal.h).
 * Accepted limit (ruling 2026-12-09): during the window a misbehaving hub could
 * pass its own key in place of the app's.  The action narrows the window; it does
 * not close it.
 *
 * SNAPSHOT FORMAT — two pages, A/B
 * --------------------------------
 * Each 2 KB page (NP_PKEY_*) holds one whole snapshot in its first 35 double-words:
 *   dw0       lo = NP_PKEY_MAGIC                 hi = version | count << 8
 *   dw1       lo = seq                           hi = ~seq
 *   dw2..33   the NP_PROTO_KEY_CAPACITY key slots, 4 double-words each, byte
 *             order as stored; slots at and after `count` all zero
 *   dw34      lo = CRC-32 of dw0..dw33           hi = ~CRC      (programmed LAST)
 * A write erases the page NOT holding the live snapshot, programs dw0..dw33, then
 * dw34, then reads the page back.  A power loss anywhere before dw34 lands leaves
 * that page invalid and the other page live, so the list is the old one or the new
 * one, never a mixture.  Load takes the valid page with the higher seq.
 *
 * FAIL CLOSED
 * -----------
 * The list is TRUSTED only after a load found a valid page, or found both pages
 * blank (a new part: an empty list), or after a write that read back as written.
 * Otherwise (no valid page and not both blank, two valid pages with one seq, a
 * write that failed, or a RAM copy that no longer matches its CRC) it is
 * UNTRUSTED: no key matches (the session gate reports KEY_CRC), ENROL and REMOVE
 * are refused, and only CLEAR (or a power cycle onto good flash) restores it.
 * The RAM copy is re-checked against its CRC before every lookup used for a
 * verification (FMEA-M07-02's "before every signature verification", which
 * applied to the OTP key's RAM copy before this list replaced it).
 *
 * Public keys only: nothing here is secret or says anything about a person
 * (CLAUDE.md §5.1), so the pages need no encryption or zeroisation.
 *
 * IEC 62304 Class C — MISRA C:2012.  C11, no GNU extensions.
 */

#include "np_proto_keys.h"

#include "np_crypto.h"
#include "np_safety_config.h"
#include "np_safety_hal.h"

#include <string.h>

/* ── Snapshot layout ─────────────────────────────────────────────────────── */
#define NP_PKEY_MAGIC        0x59454B50UL   /* "PKEY" little-endian; a choice, not a standard */
#define NP_PKEY_VERSION      1UL
#define NP_PKEY_DW_HDR       0U
#define NP_PKEY_DW_SEQ       1U
#define NP_PKEY_DW_KEYS      2U
#define NP_PKEY_DW_PER_KEY   (NP_ED25519_PUBKEY_SIZE / 8U)                                    /* 4   */
#define NP_PKEY_DW_CRC       (NP_PKEY_DW_KEYS + (NP_PROTO_KEY_CAPACITY * NP_PKEY_DW_PER_KEY)) /* 34  */
#define NP_PKEY_DW_USED      (NP_PKEY_DW_CRC + 1U)                                            /* 35  */
#define NP_PKEY_BODY_BYTES   (NP_PKEY_DW_CRC * 8U)                                            /* 272 */
#define NP_PKEY_PAGE_NONE    0xFFU
#define NP_PKEY_ERASED_WORD  0xFFFFFFFFUL

_Static_assert((NP_ED25519_PUBKEY_SIZE % 8U) == 0U, "a key is a whole number of double-words");
_Static_assert(NP_PKEY_DW_USED <= NP_PKEY_SLOTS_PER_PAGE, "a snapshot fits in one page");
_Static_assert(NP_PROTO_KEY_CAPACITY <= 0xFFU, "count is one byte");
_Static_assert(NP_PKEY_PAGE_COUNT == 2U, "the A/B scheme uses exactly two pages");

/* The list.  All bytes, so its CRC covers count and keys with no padding. */
typedef struct {
    uint8_t count;
    uint8_t keys[NP_PROTO_KEY_CAPACITY][NP_ED25519_PUBKEY_SIZE];
} np_pkey_list_t;

typedef enum { PAGE_BLANK = 0, PAGE_VALID, PAGE_INVALID } np_pkey_page_t;

/* ── Module state ────────────────────────────────────────────────────────── */
static np_pkey_list_t s_list;
static uint32_t       s_ram_crc;
static bool           s_trusted;
static uint8_t        s_cur_page;        /* page holding the live snapshot, or NONE        */
static uint32_t       s_seq;             /* highest seq of any valid page; 0 when none     */
static bool           s_window_open;
static uint32_t       s_window_start_ms;
static bool           s_prev_action;
static uint8_t        s_last_result;

/* ── Helpers ─────────────────────────────────────────────────────────────── */

static bool key_is_zero(const uint8_t *k)
{
    uint8_t acc = 0U;
    uint8_t i;
    for (i = 0U; i < NP_ED25519_PUBKEY_SIZE; i++) {
        acc |= k[i];
    }
    return acc == 0U;
}

/* Every byte compared, no early exit. */
static bool key_equal(const uint8_t *a, const uint8_t *b)
{
    uint8_t diff = 0U;
    uint8_t i;
    for (i = 0U; i < NP_ED25519_PUBKEY_SIZE; i++) {
        diff |= (uint8_t)(a[i] ^ b[i]);
    }
    return diff == 0U;
}

static uint32_t list_crc(const np_pkey_list_t *l)
{
    return np_crc32((const uint8_t *)l, (uint32_t)sizeof(*l));
}

static uint32_t get_le(const uint8_t *b)
{
    return (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
}

static void put_le(uint8_t *b, uint32_t w)
{
    b[0] = (uint8_t)(w);
    b[1] = (uint8_t)(w >> 8);
    b[2] = (uint8_t)(w >> 16);
    b[3] = (uint8_t)(w >> 24);
}

/* The snapshot body, dw0..dw33, as the bytes the CRC covers (lo then hi, each LE). */
static void serialise(const np_pkey_list_t *l, uint32_t seq, uint8_t body[NP_PKEY_BODY_BYTES])
{
    uint8_t k;
    (void)memset(body, 0, NP_PKEY_BODY_BYTES);
    put_le(&body[(NP_PKEY_DW_HDR * 8U)], NP_PKEY_MAGIC);
    put_le(&body[(NP_PKEY_DW_HDR * 8U) + 4U], NP_PKEY_VERSION | ((uint32_t)l->count << 8));
    put_le(&body[(NP_PKEY_DW_SEQ * 8U)], seq);
    put_le(&body[(NP_PKEY_DW_SEQ * 8U) + 4U], ~seq);
    for (k = 0U; k < NP_PROTO_KEY_CAPACITY; k++) {
        (void)memcpy(&body[(NP_PKEY_DW_KEYS * 8U) + ((uint32_t)k * NP_ED25519_PUBKEY_SIZE)],
                     l->keys[k], NP_ED25519_PUBKEY_SIZE);
    }
}

/* Read a page and decide what it holds.  On VALID fills *l and *seq. */
static np_pkey_page_t parse_page(uint8_t page, np_pkey_list_t *l, uint32_t *seq)
{
    uint8_t  body[NP_PKEY_BODY_BYTES];
    uint32_t lo     = 0U;
    uint32_t hi     = 0U;
    uint32_t crc_lo = 0U;
    uint32_t crc_hi = 0U;
    uint32_t hdr;
    uint16_t dw;
    bool     blank  = true;
    bool     ok     = true;
    uint8_t  count;
    uint8_t  i;
    uint8_t  j;

    for (dw = 0U; dw < NP_PKEY_DW_USED; dw++) {
        np_hal_pkey_read_dword(page, dw, &lo, &hi);
        if ((lo != NP_PKEY_ERASED_WORD) || (hi != NP_PKEY_ERASED_WORD)) {
            blank = false;
        }
        if (dw < NP_PKEY_DW_CRC) {
            put_le(&body[(uint32_t)dw * 8U], lo);
            put_le(&body[((uint32_t)dw * 8U) + 4U], hi);
        } else {
            crc_lo = lo;
            crc_hi = hi;
        }
    }
    if (blank) {
        return PAGE_BLANK;
    }

    /* Commit marker first: dw34 lands last, so a torn write fails here. */
    if ((crc_lo != ~crc_hi) || (np_crc32(body, NP_PKEY_BODY_BYTES) != crc_lo)) {
        return PAGE_INVALID;
    }
    hdr   = get_le(&body[4]);
    count = (uint8_t)((hdr >> 8) & 0xFFUL);
    if ((get_le(&body[0]) != NP_PKEY_MAGIC) ||
        ((hdr & 0xFFUL) != NP_PKEY_VERSION) || ((hdr >> 16) != 0UL) ||
        (count > NP_PROTO_KEY_CAPACITY) ||
        (get_le(&body[8]) != ~get_le(&body[12]))) {
        return PAGE_INVALID;
    }

    (void)memset(l, 0, sizeof(*l));
    l->count = count;
    for (i = 0U; i < NP_PROTO_KEY_CAPACITY; i++) {
        (void)memcpy(l->keys[i],
                     &body[(NP_PKEY_DW_KEYS * 8U) + ((uint32_t)i * NP_ED25519_PUBKEY_SIZE)],
                     NP_ED25519_PUBKEY_SIZE);
        /* A held key is never zero, and an unused slot always is. */
        if ((i < count) == key_is_zero(l->keys[i])) {
            ok = false;
        }
    }
    for (i = 0U; i < count; i++) {
        for (j = (uint8_t)(i + 1U); j < count; j++) {
            if (key_equal(l->keys[i], l->keys[j])) {
                ok = false;      /* one key twice is not a list this module writes */
            }
        }
    }
    if (!ok) {
        return PAGE_INVALID;
    }
    *seq = get_le(&body[8]);
    return PAGE_VALID;
}

/* The RAM copy is trusted and still matches the CRC it was loaded or written
 * against.  A mismatch makes the list untrusted. */
static bool ram_ok(void)
{
    if (!s_trusted) {
        return false;
    }
    if (list_crc(&s_list) != s_ram_crc) {
        s_trusted = false;
        return false;
    }
    return true;
}

/* Write `next` as the new live snapshot.  true only when it read back as written;
 * false leaves the list untrusted (the old page is untouched, but the RAM state
 * no longer says which list the hub believes it set). */
static bool persist(const np_pkey_list_t *next)
{
    uint8_t        body[NP_PKEY_BODY_BYTES];
    np_pkey_list_t back;
    uint32_t       back_seq = 0U;
    uint8_t        target;
    uint32_t       seq;
    uint32_t       crc;
    uint16_t       dw;
    bool           ok;

    if (s_seq == 0xFFFFFFFFUL) {
        s_trusted = false;                /* not reachable: flash endurance ends first */
        return false;
    }
    target = (s_cur_page == 0U) ? 1U : 0U;
    seq    = s_seq + 1UL;
    serialise(next, seq, body);
    crc    = np_crc32(body, NP_PKEY_BODY_BYTES);

    ok = np_hal_pkey_erase_page(target);
    for (dw = 0U; ok && (dw < NP_PKEY_DW_CRC); dw++) {
        ok = np_hal_pkey_program_dword(target, dw, get_le(&body[(uint32_t)dw * 8U]),
                                       get_le(&body[((uint32_t)dw * 8U) + 4U]));
    }
    if (ok) {
        ok = np_hal_pkey_program_dword(target, (uint16_t)NP_PKEY_DW_CRC, crc, ~crc);
    }
    if (ok) {
        ok = (parse_page(target, &back, &back_seq) == PAGE_VALID) && (back_seq == seq) &&
             (memcmp(&back, next, sizeof(back)) == 0);
    }
    if (!ok) {
        s_trusted = false;
        return false;
    }
    (void)memcpy(&s_list, next, sizeof(s_list));
    s_ram_crc  = list_crc(&s_list);
    s_cur_page = target;
    s_seq      = seq;
    s_trusted  = true;
    return true;
}

static void take(const np_pkey_list_t *l, uint8_t page)
{
    (void)memcpy(&s_list, l, sizeof(s_list));
    s_cur_page = page;
    s_trusted  = true;
}

/* ── Public API ──────────────────────────────────────────────────────────── */

np_safe_status_t np_proto_keys_init(void)
{
    np_pkey_list_t a;
    np_pkey_list_t b;
    uint32_t       seq_a = 0U;
    uint32_t       seq_b = 0U;
    np_pkey_page_t pa;
    np_pkey_page_t pb;

    (void)memset(&s_list, 0, sizeof(s_list));
    s_trusted         = false;
    s_cur_page        = NP_PKEY_PAGE_NONE;
    s_seq             = 0U;
    s_window_open     = false;
    s_window_start_ms = 0U;
    s_prev_action     = true;             /* an action must START after power-on */
    s_last_result     = NP_SAFETY_KEY_RESULT_NONE;

    pa = parse_page(0U, &a, &seq_a);
    pb = parse_page(1U, &b, &seq_b);

    /* The next write's seq must beat every valid page, chosen or not, so a CLEAR
     * over an untrusted list is not undone at the next boot. */
    if ((pa == PAGE_VALID) && (seq_a > s_seq)) { s_seq = seq_a; }
    if ((pb == PAGE_VALID) && (seq_b > s_seq)) { s_seq = seq_b; }

    if ((pa == PAGE_VALID) && (pb == PAGE_VALID)) {
        if (seq_a > seq_b) {
            take(&a, 0U);
        } else if (seq_b > seq_a) {
            take(&b, 1U);
        } else {
            /* One seq on two pages is not a state the writer produces: refuse to choose. */
        }
    } else if (pa == PAGE_VALID) {
        take(&a, 0U);
    } else if (pb == PAGE_VALID) {
        take(&b, 1U);
    } else if ((pa == PAGE_BLANK) && (pb == PAGE_BLANK)) {
        s_trusted = true;                 /* a new part: an empty list */
    } else {
        /* No valid page, and not a new part: untrusted until CLEAR. */
    }
    if (!s_trusted) {
        (void)memset(&s_list, 0, sizeof(s_list));
    }
    s_ram_crc = list_crc(&s_list);
    return NP_SAFE_OK;
}

void np_proto_keys_tick(uint32_t now_ms, bool action)
{
    if (action && !s_prev_action) {
        s_window_open     = true;
        s_window_start_ms = now_ms;
    }
    s_prev_action = action;
    if (s_window_open &&
        ((uint32_t)(now_ms - s_window_start_ms) >= NP_PROTO_KEY_ENROL_WINDOW_MS)) {
        s_window_open = false;
    }
}

static uint8_t apply(const np_safety_state_t *state, uint8_t op, const uint8_t *key)
{
    np_pkey_list_t next;
    bool           held = false;
    bool           zero;
    uint8_t        i;
    uint8_t        n;

    if ((state == NULL) || (key == NULL)) {
        return NP_SAFETY_KEY_RESULT_INVALID;
    }
    if (state->session_active || (state->granted_mask != 0U)) {
        return NP_SAFETY_KEY_RESULT_BUSY;
    }
    zero = key_is_zero(key);

    if (op == NP_SAFETY_PROTO_KEY_OP_CLEAR) {
        if (!zero) {
            return NP_SAFETY_KEY_RESULT_INVALID;
        }
        (void)memset(&next, 0, sizeof(next));
        return persist(&next) ? NP_SAFETY_KEY_RESULT_OK : NP_SAFETY_KEY_RESULT_STORE;
    }
    if (((op != NP_SAFETY_PROTO_KEY_OP_ENROL) && (op != NP_SAFETY_PROTO_KEY_OP_REMOVE)) || zero) {
        return NP_SAFETY_KEY_RESULT_INVALID;
    }
    if (!ram_ok()) {
        return NP_SAFETY_KEY_RESULT_UNTRUSTED;
    }
    if ((op == NP_SAFETY_PROTO_KEY_OP_ENROL) && !s_window_open) {
        return NP_SAFETY_KEY_RESULT_NO_WINDOW;
    }
    for (i = 0U; i < NP_PROTO_KEY_CAPACITY; i++) {
        if (key_equal(s_list.keys[i], key) && (i < s_list.count)) {
            held = true;
        }
    }

    if (op == NP_SAFETY_PROTO_KEY_OP_ENROL) {
        if (held) {
            s_window_open = false;        /* one key per window, a held one included */
            return NP_SAFETY_KEY_RESULT_OK;
        }
        if (s_list.count >= NP_PROTO_KEY_CAPACITY) {
            return NP_SAFETY_KEY_RESULT_FULL;
        }
        (void)memcpy(&next, &s_list, sizeof(next));
        (void)memcpy(next.keys[next.count], key, NP_ED25519_PUBKEY_SIZE);
        next.count++;
        if (!persist(&next)) {
            return NP_SAFETY_KEY_RESULT_STORE;
        }
        s_window_open = false;
        return NP_SAFETY_KEY_RESULT_OK;
    }

    /* REMOVE */
    if (!held) {
        return NP_SAFETY_KEY_RESULT_NOT_FOUND;
    }
    (void)memset(&next, 0, sizeof(next));
    n = 0U;
    for (i = 0U; i < s_list.count; i++) {
        if (!key_equal(s_list.keys[i], key)) {
            (void)memcpy(next.keys[n], s_list.keys[i], NP_ED25519_PUBKEY_SIZE);
            n++;
        }
    }
    next.count = n;
    return persist(&next) ? NP_SAFETY_KEY_RESULT_OK : NP_SAFETY_KEY_RESULT_STORE;
}

uint8_t np_proto_keys_command(const np_safety_state_t *state, uint8_t op,
                              const uint8_t key[NP_ED25519_PUBKEY_SIZE])
{
    s_last_result = apply(state, op, key);
    return s_last_result;
}

np_proto_keys_lookup_t np_proto_keys_lookup(const uint8_t key[NP_ED25519_PUBKEY_SIZE],
                                            uint8_t key_out[NP_ED25519_PUBKEY_SIZE])
{
    uint8_t i;
    uint8_t idx   = 0U;
    bool    found = false;

    if (!ram_ok()) {
        return NP_PROTO_KEYS_UNTRUSTED;
    }
    if (s_list.count == 0U) {
        return NP_PROTO_KEYS_EMPTY;
    }
    if ((key == NULL) || key_is_zero(key)) {
        return NP_PROTO_KEYS_NOT_FOUND;
    }
    /* Every slot compared, every byte, whichever matches. */
    for (i = 0U; i < NP_PROTO_KEY_CAPACITY; i++) {
        if (key_equal(s_list.keys[i], key) && (i < s_list.count)) {
            found = true;
            idx   = i;
        }
    }
    if (!found) {
        return NP_PROTO_KEYS_NOT_FOUND;
    }
    if (key_out != NULL) {
        (void)memcpy(key_out, s_list.keys[idx], NP_ED25519_PUBKEY_SIZE);
    }
    return NP_PROTO_KEYS_FOUND;
}

bool np_proto_keys_find(const uint8_t key[NP_ED25519_PUBKEY_SIZE])
{
    return np_proto_keys_lookup(key, NULL) == NP_PROTO_KEYS_FOUND;
}

bool np_proto_keys_trusted(void)
{
    return s_trusted;
}

bool np_proto_keys_window_open(void)
{
    return s_window_open;
}

uint8_t np_proto_keys_count(void)
{
    return s_trusted ? s_list.count : 0U;
}

void np_proto_keys_build_report(np_safety_key_report_t *out)
{
    uint8_t  flags = 0U;
    uint8_t  count;

    if (out == NULL) {
        return;
    }
    if (s_window_open) { flags |= (uint8_t)NP_SAFETY_KEY_FLAG_WINDOW_OPEN; }
    if (s_trusted)     { flags |= (uint8_t)NP_SAFETY_KEY_FLAG_TRUSTED; }
    count = np_proto_keys_count();

    out->magic       = NP_SAFETY_KEY_REPORT_MAGIC;
    out->flags       = flags;
    out->count       = count;
    out->last_result = s_last_result;
    out->checksum    = (uint16_t)((uint16_t)NP_SAFETY_KEY_REPORT_MAGIC + (uint16_t)flags +
                                  (uint16_t)count + (uint16_t)s_last_result);
}

#ifdef NP_PROTO_KEYS_HOST_TEST
/* Host-test hook ONLY (the host tests define NP_PROTO_KEYS_HOST_TEST; the cross
 * build never does): flip one bit of the RAM list, so the per-lookup CRC
 * re-check can be exercised.  Not declared in any header. */
void np_proto_keys_test_flip_ram_bit(void);
void np_proto_keys_test_flip_ram_bit(void)
{
    s_list.keys[0][5] ^= 0x10U;
}
#endif
