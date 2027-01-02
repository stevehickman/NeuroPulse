/*
 * NeurOne Hub Control Program — the helmet's transfer secret (REQ-FWHUB-145, REQ-FWHUB-146; OI-PRIV-119 (c))
 * Document: NP-FW-HUB-001 §6.13 (c), (d); NP-FW-EMMC-002 §A.7 (2), (9)
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * See np_transfer_secret.h.
 */

#include "np_transfer_secret.h"

#include <string.h>

#include "np_modref_book.h"
#include "np_warranty_token.h"

#define XS_OFF_MAGIC    0u
#define XS_OFF_VERSION  4u
#define XS_OFF_FLAGS    5u
#define XS_OFF_RESERVED 6u
#define XS_OFF_CURRENT  8u
#define XS_OFF_PENDING  (XS_OFF_CURRENT + NP_XFER_SECRET_LEN)

_Static_assert(XS_OFF_PENDING + NP_XFER_SECRET_LEN == NP_XFER_RECORD_LEN, "the record is 72 bytes (np_transfer_secret.h)");

#define XS_FLAGS_DEFINED (NP_XFER_FLAG_CURRENT | NP_XFER_FLAG_PENDING | NP_XFER_FLAG_HANDOVER)

static uint8_t         s_rec[NP_XFER_RECORD_LEN];   /* the record as stored; all zero when none is */
static bool            s_known;
static np_hub_status_t s_why = NP_HUB_ERR_STORE_IO; /* what an unknown state answers */

static void wipe(void *p, size_t n)
{
    volatile uint8_t *v = (volatile uint8_t *)p;
    while (n-- > 0u) {
        *v++ = 0u;
    }
}

static bool all_one_value(const uint8_t *p, size_t n)
{
    for (size_t i = 1u; i < n; i++) {
        if (p[i] != p[0]) {
            return false;
        }
    }
    return true;
}

static bool all_zero(const uint8_t *p, size_t n)
{
    uint8_t acc = 0u;
    for (size_t i = 0u; i < n; i++) {
        acc |= p[i];
    }
    return acc == 0u;
}

/* Equal, with no early exit: e is a secret. */
static bool equal(const uint8_t *a, const uint8_t *b, size_t n)
{
    uint8_t diff = 0u;
    for (size_t i = 0u; i < n; i++) {
        diff |= (uint8_t)(a[i] ^ b[i]);
    }
    return diff == 0u;
}

static bool record_valid(const uint8_t *r)
{
    const uint8_t f = r[XS_OFF_FLAGS];
    if (r[0] != 'N' || r[1] != 'P' || r[2] != 'X' || r[3] != 'S' || r[XS_OFF_VERSION] != NP_XFER_RECORD_VERSION ||
        (f & (uint8_t)~XS_FLAGS_DEFINED) != 0u || r[XS_OFF_RESERVED] != 0u || r[XS_OFF_RESERVED + 1u] != 0u) {
        return false;
    }
    /* HAND-OVER OWED is set only by a commit, which leaves e current and nothing pending. */
    if ((f & NP_XFER_FLAG_HANDOVER) != 0u && (f & NP_XFER_FLAG_CURRENT) == 0u) {
        return false;
    }
    const bool cur = (f & NP_XFER_FLAG_CURRENT) != 0u;
    const bool pen = (f & NP_XFER_FLAG_PENDING) != 0u;
    if (cur ? all_one_value(&r[XS_OFF_CURRENT], NP_XFER_SECRET_LEN) : !all_zero(&r[XS_OFF_CURRENT], NP_XFER_SECRET_LEN)) {
        return false;
    }
    if (pen ? all_one_value(&r[XS_OFF_PENDING], NP_XFER_SECRET_LEN) : !all_zero(&r[XS_OFF_PENDING], NP_XFER_SECRET_LEN)) {
        return false;
    }
    if (cur && pen && equal(&r[XS_OFF_CURRENT], &r[XS_OFF_PENDING], NP_XFER_SECRET_LEN)) {
        return false;
    }
    return true;
}

static np_hub_status_t load(void)
{
    uint8_t buf[NP_XFER_RECORD_LEN];
    wipe(s_rec, sizeof s_rec);
    s_known = false;
    np_hub_status_t st = np_xfer_hal_store_read(buf, sizeof buf);
    if (st == NP_HUB_ERR_NOT_PRESENT) {
        s_known = true;                 /* never registered: no e, nothing pending */
    } else if (st == NP_HUB_OK && !record_valid(buf)) {
        st = NP_HUB_ERR_STORE_INTEGRITY;
    } else if (st == NP_HUB_OK) {
        memcpy(s_rec, buf, sizeof s_rec);
        s_known = true;
    }
    wipe(buf, sizeof buf);
    if (!s_known) {
        s_why = (st == NP_HUB_OK || st == NP_HUB_ERR_NOT_PRESENT) ? NP_HUB_ERR_STORE_IO : st;
        return s_why;
    }
    return st;
}

/* The state, read from the store once and again after any failed write.  NP_HUB_OK when known. */
static np_hub_status_t ensure_known(void)
{
    if (s_known) {
        return NP_HUB_OK;
    }
    np_hub_status_t st = load();
    return (st == NP_HUB_OK || st == NP_HUB_ERR_NOT_PRESENT) ? NP_HUB_OK : st;
}

np_hub_status_t np_xfer_boot(void)
{
    s_known = false;
    return load();
}

/* Write `next` as the whole record.  On a failure, write the old record back once and forget the RAM copy, so the
 * next operation answers from the store (a failed write may have landed). */
static np_hub_status_t write_record(const uint8_t next[NP_XFER_RECORD_LEN])
{
    np_hub_status_t st = np_xfer_hal_store_write(next, NP_XFER_RECORD_LEN);
    if (st == NP_HUB_OK) {
        memcpy(s_rec, next, NP_XFER_RECORD_LEN);
        return NP_HUB_OK;
    }
    if ((s_rec[XS_OFF_FLAGS] & XS_FLAGS_DEFINED) != 0u) {
        (void)np_xfer_hal_store_write(s_rec, NP_XFER_RECORD_LEN);
    }
    wipe(s_rec, sizeof s_rec);
    s_known = false;
    return st;
}

static np_hub_status_t digest_of(const uint8_t *secret, uint8_t out[NP_XFER_DIGEST_LEN])
{
    return np_transfer_digest(secret, out) == 0 ? NP_HUB_OK : NP_HUB_ERR_GENERIC;
}

static np_hub_status_t held_digest(uint8_t flag, size_t off, uint8_t out[NP_XFER_DIGEST_LEN])
{
    if (out == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    memset(out, 0, NP_XFER_DIGEST_LEN);
    np_hub_status_t st = ensure_known();
    if (st != NP_HUB_OK) {
        return st;
    }
    if ((s_rec[XS_OFF_FLAGS] & flag) == 0u) {
        return NP_HUB_ERR_NOT_PRESENT;
    }
    return digest_of(&s_rec[off], out);
}

np_hub_status_t np_xfer_current_digest(uint8_t out[NP_XFER_DIGEST_LEN])
{
    return held_digest(NP_XFER_FLAG_CURRENT, XS_OFF_CURRENT, out);
}

np_hub_status_t np_xfer_pending_digest(uint8_t out[NP_XFER_DIGEST_LEN])
{
    return held_digest(NP_XFER_FLAG_PENDING, XS_OFF_PENDING, out);
}

np_hub_status_t np_xfer_current_secret(uint8_t out[NP_XFER_SECRET_LEN])
{
    if (out == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    memset(out, 0, NP_XFER_SECRET_LEN);
    np_hub_status_t st = ensure_known();
    if (st != NP_HUB_OK) {
        return st;
    }
    if ((s_rec[XS_OFF_FLAGS] & NP_XFER_FLAG_CURRENT) == 0u) {
        return NP_HUB_ERR_NOT_PRESENT;
    }
    memcpy(out, &s_rec[XS_OFF_CURRENT], NP_XFER_SECRET_LEN);
    return NP_HUB_OK;
}

/* Does `name` name the secret the flag says is held?  With none held, only 32 zero bytes do. */
static bool names_held(uint8_t flag, size_t off, const uint8_t name[NP_XFER_DIGEST_LEN])
{
    if ((s_rec[XS_OFF_FLAGS] & flag) == 0u) {
        return flag == NP_XFER_FLAG_CURRENT && all_zero(name, NP_XFER_DIGEST_LEN);
    }
    uint8_t d[NP_XFER_DIGEST_LEN];
    bool ok = digest_of(&s_rec[off], d) == NP_HUB_OK && equal(d, name, NP_XFER_DIGEST_LEN);
    wipe(d, sizeof d);
    return ok;
}

np_hub_status_t np_xfer_prepare(const uint8_t named_current[NP_XFER_DIGEST_LEN],
                                uint8_t pending_digest_out[NP_XFER_DIGEST_LEN])
{
    if (named_current == NULL || pending_digest_out == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    memset(pending_digest_out, 0, NP_XFER_DIGEST_LEN);
    np_hub_status_t st = ensure_known();
    if (st != NP_HUB_OK) {
        return st;
    }
    if (!names_held(NP_XFER_FLAG_CURRENT, XS_OFF_CURRENT, named_current)) {
        return NP_HUB_ERR_TOKEN_MISMATCH;
    }
    if ((s_rec[XS_OFF_FLAGS] & NP_XFER_FLAG_PENDING) == 0u) {
        uint8_t next[NP_XFER_RECORD_LEN];
        memcpy(next, s_rec, sizeof next);
        next[0] = 'N'; next[1] = 'P'; next[2] = 'X'; next[3] = 'S';
        next[XS_OFF_VERSION] = NP_XFER_RECORD_VERSION;
        if (np_warranty_hal_trng_generate(&next[XS_OFF_PENDING], NP_XFER_SECRET_LEN) != NP_HUB_OK ||
            all_one_value(&next[XS_OFF_PENDING], NP_XFER_SECRET_LEN) ||
            ((next[XS_OFF_FLAGS] & NP_XFER_FLAG_CURRENT) != 0u &&
             equal(&next[XS_OFF_PENDING], &next[XS_OFF_CURRENT], NP_XFER_SECRET_LEN))) {
            wipe(next, sizeof next);
            return NP_HUB_ERR_GENERIC;
        }
        next[XS_OFF_FLAGS] = (uint8_t)(next[XS_OFF_FLAGS] | NP_XFER_FLAG_PENDING);
        st = write_record(next);
        wipe(next, sizeof next);
        if (st != NP_HUB_OK) {
            return st;
        }
    }
    return digest_of(&s_rec[XS_OFF_PENDING], pending_digest_out);
}

np_hub_status_t np_xfer_commit(const uint8_t named_pending[NP_XFER_DIGEST_LEN], bool *replaced_out)
{
    if (replaced_out != NULL) {
        *replaced_out = false;
    }
    if (named_pending == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    np_hub_status_t st = ensure_known();
    if (st != NP_HUB_OK) {
        return st;
    }
    if ((s_rec[XS_OFF_FLAGS] & NP_XFER_FLAG_PENDING) == 0u ||
        !names_held(NP_XFER_FLAG_PENDING, XS_OFF_PENDING, named_pending)) {
        return NP_HUB_ERR_TOKEN_MISMATCH;
    }
    const bool replaced = (s_rec[XS_OFF_FLAGS] & NP_XFER_FLAG_CURRENT) != 0u;
    uint8_t next[NP_XFER_RECORD_LEN];
    memcpy(next, s_rec, sizeof next);
    memcpy(&next[XS_OFF_CURRENT], &s_rec[XS_OFF_PENDING], NP_XFER_SECRET_LEN);
    memset(&next[XS_OFF_PENDING], 0, NP_XFER_SECRET_LEN);
    /* A hand-over already owed stays owed; this commit owes one if it replaced an e. */
    next[XS_OFF_FLAGS] = (uint8_t)(NP_XFER_FLAG_CURRENT | (replaced ? NP_XFER_FLAG_HANDOVER : 0u) |
                                (s_rec[XS_OFF_FLAGS] & NP_XFER_FLAG_HANDOVER));
    st = write_record(next);
    wipe(next, sizeof next);
    if (st == NP_HUB_OK && replaced_out != NULL) {
        *replaced_out = replaced;
    }
    return st;
}

np_hub_status_t np_xfer_discard(const uint8_t named_pending[NP_XFER_DIGEST_LEN])
{
    if (named_pending == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    np_hub_status_t st = ensure_known();
    if (st != NP_HUB_OK) {
        return st;
    }
    if ((s_rec[XS_OFF_FLAGS] & NP_XFER_FLAG_PENDING) == 0u ||
        !names_held(NP_XFER_FLAG_PENDING, XS_OFF_PENDING, named_pending)) {
        return NP_HUB_ERR_TOKEN_MISMATCH;
    }
    uint8_t next[NP_XFER_RECORD_LEN];
    memcpy(next, s_rec, sizeof next);
    memset(&next[XS_OFF_PENDING], 0, NP_XFER_SECRET_LEN);
    next[XS_OFF_FLAGS] = (uint8_t)(next[XS_OFF_FLAGS] & (uint8_t)~NP_XFER_FLAG_PENDING);
    st = write_record(next);
    wipe(next, sizeof next);
    return st;
}

/* Both steps are idempotent in effect: a book emptied twice is empty, and a token renewed twice still begins an era the
 * seller's records are not in. */
static np_hub_status_t hand_over(void)
{
    np_hub_status_t st = np_modref_book_clear();
    return st == NP_HUB_OK ? np_warranty_token_renew() : st;
}

np_hub_status_t np_xfer_settle(void)
{
    np_hub_status_t st = ensure_known();
    if (st != NP_HUB_OK) {
        return st;
    }
    if ((s_rec[XS_OFF_FLAGS] & NP_XFER_FLAG_HANDOVER) == 0u) {
        return NP_HUB_OK;
    }
    st = hand_over();
    if (st != NP_HUB_OK) {
        return st;
    }
    uint8_t next[NP_XFER_RECORD_LEN];
    memcpy(next, s_rec, sizeof next);
    next[XS_OFF_FLAGS] = (uint8_t)(next[XS_OFF_FLAGS] & (uint8_t)~NP_XFER_FLAG_HANDOVER);
    st = write_record(next);
    wipe(next, sizeof next);
    return st;
}

np_hub_status_t np_xfer_start_over(void)
{
    uint8_t buf[NP_XFER_RECORD_LEN];
    np_hub_status_t st = np_xfer_hal_store_read(buf, sizeof buf);
    wipe(buf, sizeof buf);
    if (st != NP_HUB_ERR_STORE_INTEGRITY) {
        return (st == NP_HUB_OK || st == NP_HUB_ERR_NOT_PRESENT) ? NP_HUB_ERR_TOKEN_MISMATCH : st;
    }
    st = hand_over();
    if (st == NP_HUB_OK) {
        st = np_xfer_hal_store_discard();
    }
    s_known = false;                    /* whatever happened, the next operation asks the store */
    return st;
}
