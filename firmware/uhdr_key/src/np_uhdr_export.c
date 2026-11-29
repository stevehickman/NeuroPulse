/*
 * NeurOne Per-Person UHDR Keys — profile export, import and listing
 * Document: NP-FW-EMMC-002 §C.8.4, §C.8.8 (OI-PRIV-34, NP-PRIV-ANALYSIS-004)
 * IEC 62304 Class: SW-02 Class B (main processor)
 *
 * See np_uhdr_export.h for the object format.  Pure streaming logic plus, in
 * NPTEST_HOST builds, a RAM model of the four profile-file seams.  This module
 * never sees a profile key: it moves sealed bytes and records only.
 */

#include "np_uhdr_export.h"
#include "np_uhdr_key_internal.h"

#include <stddef.h>
#include <string.h>

typedef char np_uhdr_export_header_size_check[
    (sizeof(np_uhdr_export_header_t) == NP_UHDR_EXPORT_HEADER_SIZE) ? 1 : -1];

/* The smallest sealed file: its clear header and a final chunk that is only
 * a tag (§C.8.7). */
#define MIN_SEALED_FILE  ((uint64_t)NP_UHDR_SEAL_HEADER_SIZE + NP_UHDR_GCM_TAG_LEN)

enum { PH_HEAD = 0, PH_LEN, PH_FHDR, PH_BODY, PH_PAD, PH_DONE };

/* ── Helpers ──────────────────────────────────────────────────────────────── */

static void put_u32_le(uint8_t *o, uint32_t v)
{
    o[0] = (uint8_t)v; o[1] = (uint8_t)(v >> 8); o[2] = (uint8_t)(v >> 16); o[3] = (uint8_t)(v >> 24);
}

static uint32_t get_u32_le(const uint8_t *i)
{
    return (uint32_t)i[0] | ((uint32_t)i[1] << 8) | ((uint32_t)i[2] << 16) | ((uint32_t)i[3] << 24);
}

static void put_u64_le(uint8_t *o, uint64_t v)
{
    for (unsigned k = 0; k < 8U; k++) { o[k] = (uint8_t)(v >> (8U * k)); }
}

uint64_t np_uhdr_export_bucket(uint64_t content_bytes)
{
    uint64_t b = NP_UHDR_EXPORT_BUCKET_FLOOR;
    while (b < content_bytes) {
        if (b > (UINT64_MAX >> 1)) {
            return 0U;                       /* no bucket: refused by callers */
        }
        b <<= 1;
    }
    return b;
}

static bool is_bucket(uint64_t total)
{
    return total >= NP_UHDR_EXPORT_BUCKET_FLOOR && (total & (total - 1U)) == 0U;
}

/* A stored sealed file's length has the shape §C.8.7 gives: the header, any
 * number of full chunks, and a final chunk shorter than a block but at least a
 * tag. */
static bool sealed_len_ok(uint64_t len)
{
    if (len < MIN_SEALED_FILE || len > UINT32_MAX) {
        return false;
    }
    const uint64_t rem = (len - NP_UHDR_SEAL_HEADER_SIZE) % NP_UHDR_SEAL_BLOCK_BYTES;
    return rem >= NP_UHDR_GCM_TAG_LEN;
}

/* Walk the files of `slot`: their count, the content length of the object and
 * a fingerprint of (id, size) in order.  Malformed sizes fail closed. */
static np_uhdr_status_t scan_files(uint8_t slot, uint32_t *count, uint64_t *content,
                                   uint8_t fp[NP_SHA256_SIZE])
{
    np_sha256_ctx_t c;
    np_sha256_init(&c);
    uint64_t sum = NP_UHDR_EXPORT_HEAD_SIZE;
    uint32_t n = 0U;
    for (;;) {
        uint8_t id[NP_UHDR_FILE_ID_LEN];
        uint64_t size = 0U;
        const np_uhdr_status_t st = np_uhdr_hal_pfile_list(slot, n, id, &size);
        if (st == NP_UHDR_ERR_EMPTY) {
            break;
        }
        if (st != NP_UHDR_OK || !sealed_len_ok(size) || n == UINT32_MAX) {
            np_sha256_final(&c, fp);
            return NP_UHDR_ERR_CONFIG;
        }
        uint8_t le[8];
        put_u64_le(le, size);
        np_sha256_update(&c, id, NP_UHDR_FILE_ID_LEN);
        np_sha256_update(&c, le, 8U);
        sum += NP_UHDR_EXPORT_FILE_LEN_SIZE + size;
        n++;
    }
    np_sha256_final(&c, fp);
    *count = n;
    *content = sum;
    return NP_UHDR_OK;
}

static bool ct_equal(const uint8_t *a, const uint8_t *b, size_t n)
{
    uint8_t acc = 0U;
    for (size_t i = 0; i < n; i++) { acc |= (uint8_t)(a[i] ^ b[i]); }
    return acc == 0U;
}

/* ── Listing ──────────────────────────────────────────────────────────────── */

np_uhdr_status_t np_uhdr_export_list(np_uhdr_profile_listing_t out[NP_UHDR_PROFILE_MAX],
                                     uint8_t *count_out)
{
    if (out == NULL || count_out == NULL) {
        return NP_UHDR_ERR_INVALID;
    }
    *count_out = 0U;
    uint8_t n = 0U;
    for (uint8_t slot = 0U; slot < NP_UHDR_PROFILE_MAX; slot++) {
        np_uhdr_profile_export_t rec;
        np_uhdr_status_t st = np_uhdr_profile_export(slot, &rec);
        if (st == NP_UHDR_ERR_EMPTY) {
            continue;
        }
        if (st != NP_UHDR_OK) {
            memset(out, 0, sizeof(np_uhdr_profile_listing_t) * NP_UHDR_PROFILE_MAX);
            return NP_UHDR_ERR_CONFIG;       /* never a partial list */
        }
        uint32_t files = 0U;
        uint64_t content = 0U;
        uint8_t fp[NP_SHA256_SIZE];
        st = scan_files(slot, &files, &content, fp);
        const uint64_t bucket = (st == NP_UHDR_OK) ? np_uhdr_export_bucket(content) : 0U;
        if (bucket == 0U) {
            memset(&rec, 0, sizeof(rec));
            memset(out, 0, sizeof(np_uhdr_profile_listing_t) * NP_UHDR_PROFILE_MAX);
            return NP_UHDR_ERR_CONFIG;
        }
        out[n].slot = slot;
        memcpy(out[n].profile_id, rec.profile_id, NP_UHDR_PROFILE_ID_LEN);
        out[n].bucket_bytes = bucket;
        n++;
        memset(&rec, 0, sizeof(rec));
    }
    *count_out = n;
    return NP_UHDR_OK;
}

/* ── Receipts ─────────────────────────────────────────────────────────────── */

static np_uhdr_export_receipt_t g_receipts[NP_UHDR_EXPORT_RECEIPTS_MAX];
static uint8_t g_receipt_count;

static np_uhdr_status_t receipt_record(const np_uhdr_export_receipt_t *r)
{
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
    np_uhdr_secure_zero(g_receipts, sizeof(g_receipts));
    g_receipt_count = 0U;
}

uint8_t np_uhdr_export_receipt_count(void)
{
    return g_receipt_count;
}

/* ── Export ───────────────────────────────────────────────────────────────── */

void np_uhdr_export_abort(np_uhdr_export_t *x)
{
    if (x == NULL) {
        return;
    }
    memset(x, 0, sizeof(*x));                /* sealed bytes only: no secret */
}

np_uhdr_status_t np_uhdr_export_begin(np_uhdr_export_t *x, uint8_t slot, uint64_t *total_out)
{
    if (x == NULL || slot >= NP_UHDR_PROFILE_MAX) {
        return NP_UHDR_ERR_INVALID;
    }
    memset(x, 0, sizeof(*x));
    np_uhdr_profile_export_t rec;
    np_uhdr_status_t st = np_uhdr_profile_export(slot, &rec);
    if (st != NP_UHDR_OK) {
        return st;                           /* EMPTY, CONFIG or PARAM */
    }
    uint64_t content = 0U;
    st = scan_files(slot, &x->file_count, &content, x->files_fp_begin);
    const uint64_t total = (st == NP_UHDR_OK) ? np_uhdr_export_bucket(content) : 0U;
    if (total == 0U) {
        memset(&rec, 0, sizeof(rec));
        np_uhdr_export_abort(x);
        return NP_UHDR_ERR_CONFIG;
    }
    np_uhdr_export_header_t h;
    h.magic       = NP_UHDR_EXPORT_MAGIC;
    h.format      = NP_UHDR_EXPORT_FORMAT;
    h.total_bytes = total;
    h.file_count  = x->file_count;
    h.reserved    = 0U;
    memcpy(x->head, &h, NP_UHDR_EXPORT_HEADER_SIZE);
    memcpy(x->head + NP_UHDR_EXPORT_HEADER_SIZE, &rec, NP_UHDR_PROFILE_RECORD_SIZE);
    memset(&rec, 0, sizeof(rec));

    x->slot  = slot;
    x->total = total;
    x->phase = PH_HEAD;
    np_sha256_init(&x->digest);
    np_sha256_init(&x->files_fp);
    x->open = true;
    if (total_out != NULL) {
        *total_out = total;
    }
    return NP_UHDR_OK;
}

/* Move to the next file, or to the padding after the last.  Each file's id
 * and size are fingerprinted as they are reached; at the padding the
 * fingerprint must equal the one taken at begin, and no file may have been
 * added, so an export of a profile whose files changed fails. */
static np_uhdr_status_t next_file(np_uhdr_export_t *x)
{
    if (x->file_index < x->file_count) {
        uint64_t size = 0U;
        if (np_uhdr_hal_pfile_list(x->slot, x->file_index, x->cur_id, &size) != NP_UHDR_OK ||
            !sealed_len_ok(size)) {
            return NP_UHDR_ERR_STATE;
        }
        uint8_t le[8];
        put_u64_le(le, size);
        np_sha256_update(&x->files_fp, x->cur_id, NP_UHDR_FILE_ID_LEN);
        np_sha256_update(&x->files_fp, le, 8U);
        if (x->pos + NP_UHDR_EXPORT_FILE_LEN_SIZE + size > x->total) {
            return NP_UHDR_ERR_STATE;        /* grew past its bucket */
        }
        put_u32_le(x->len_le, (uint32_t)size);
        x->cur_size = size;
        x->cur_off  = 0U;
        x->phase    = PH_LEN;
        return NP_UHDR_OK;
    }
    uint8_t fp[NP_SHA256_SIZE];
    uint8_t id[NP_UHDR_FILE_ID_LEN];
    uint64_t size = 0U;
    np_sha256_final(&x->files_fp, fp);
    if (!ct_equal(fp, x->files_fp_begin, NP_SHA256_SIZE) ||
        np_uhdr_hal_pfile_list(x->slot, x->file_count, id, &size) != NP_UHDR_ERR_EMPTY) {
        return NP_UHDR_ERR_STATE;
    }
    x->phase = PH_PAD;
    return NP_UHDR_OK;
}

np_uhdr_status_t np_uhdr_export_read(np_uhdr_export_t *x, uint8_t *buf, size_t cap,
                                     size_t *n_out)
{
    if (x == NULL || buf == NULL || n_out == NULL) {
        return NP_UHDR_ERR_INVALID;
    }
    *n_out = 0U;
    if (!x->open) {
        return NP_UHDR_ERR_STATE;
    }
    size_t n = 0U;
    np_uhdr_status_t st = NP_UHDR_OK;
    while (n < cap && x->pos < x->total && st == NP_UHDR_OK) {
        const size_t room = cap - n;
        size_t k = 0U;
        switch (x->phase) {
        case PH_HEAD: {
            const uint64_t left = NP_UHDR_EXPORT_HEAD_SIZE - x->pos;
            k = (left < room) ? (size_t)left : room;
            memcpy(buf + n, x->head + x->pos, k);
            if (x->pos + k == NP_UHDR_EXPORT_HEAD_SIZE) {
                x->pos += k; n += k; k = 0U;
                st = next_file(x);
            }
            break;
        }
        case PH_LEN: {
            const size_t left = NP_UHDR_EXPORT_FILE_LEN_SIZE - (size_t)x->cur_off;
            k = (left < room) ? left : room;
            memcpy(buf + n, x->len_le + x->cur_off, k);
            x->cur_off += k;
            if (x->cur_off == NP_UHDR_EXPORT_FILE_LEN_SIZE) {
                x->cur_off = 0U;
                x->phase   = PH_BODY;
            }
            break;
        }
        case PH_BODY: {
            const uint64_t left = x->cur_size - x->cur_off;
            k = (left < room) ? (size_t)left : room;
            if (np_uhdr_hal_pfile_read(x->slot, x->cur_id, x->cur_off, buf + n, k) != NP_UHDR_OK) {
                st = NP_UHDR_ERR_CONFIG;
                k = 0U;
                break;
            }
            x->cur_off += k;
            if (x->cur_off == x->cur_size) {
                x->pos += k; n += k; k = 0U;
                x->file_index++;
                st = next_file(x);
            }
            break;
        }
        case PH_PAD: {
            const uint64_t left = x->total - x->pos;
            k = (left < room) ? (size_t)left : room;
            memset(buf + n, 0, k);
            break;
        }
        default:
            st = NP_UHDR_ERR_STATE;
            break;
        }
        x->pos += k;
        n += k;
    }
    if (st != NP_UHDR_OK) {
        memset(buf, 0, cap);
        np_uhdr_export_abort(x);
        return st;
    }
    if (n > 0U) {
        np_sha256_update(&x->digest, buf, (uint32_t)n);
    }
    *n_out = n;
    return NP_UHDR_OK;
}

np_uhdr_status_t np_uhdr_export_finish(np_uhdr_export_t *x, np_uhdr_export_receipt_t *receipt_out)
{
    if (x == NULL || receipt_out == NULL) {
        return NP_UHDR_ERR_INVALID;
    }
    memset(receipt_out, 0, sizeof(*receipt_out));
    if (!x->open || x->pos != x->total || x->phase != PH_PAD) {
        np_uhdr_export_abort(x);
        return NP_UHDR_ERR_STATE;
    }
    /* The record must still be the one exported (not deleted, replaced or
     * re-imported while the bytes were going out). */
    np_uhdr_profile_export_t rec;
    const np_uhdr_status_t st = np_uhdr_profile_export(x->slot, &rec);
    const bool same = (st == NP_UHDR_OK) &&
        memcmp(&rec, x->head + NP_UHDR_EXPORT_HEADER_SIZE, NP_UHDR_PROFILE_RECORD_SIZE) == 0;
    memset(&rec, 0, sizeof(rec));
    if (!same) {
        np_uhdr_export_abort(x);
        return NP_UHDR_ERR_STATE;
    }
    np_uhdr_export_receipt_t r;
    memcpy(r.profile_id,
           x->head + NP_UHDR_EXPORT_HEADER_SIZE + offsetof(np_uhdr_profile_record_t, profile_id),
           NP_UHDR_PROFILE_ID_LEN);
    np_sha256_final(&x->digest, r.sha256);
    np_uhdr_export_abort(x);
    if (receipt_record(&r) != NP_UHDR_OK) {
        memset(&r, 0, sizeof(r));
        return NP_UHDR_ERR_STATE;
    }
    memcpy(receipt_out, &r, sizeof(r));
    return NP_UHDR_OK;
}

/* ── Import ───────────────────────────────────────────────────────────────── */

/* Remove every file of `slot`.  Used only on a slot that was empty when the
 * import began, so everything in it is the import's own. */
static np_uhdr_status_t remove_all_files(uint8_t slot)
{
    for (uint32_t guard = 0U; guard < UINT32_MAX; guard++) {
        uint8_t id[NP_UHDR_FILE_ID_LEN];
        uint64_t size = 0U;
        const np_uhdr_status_t st = np_uhdr_hal_pfile_list(slot, 0U, id, &size);
        if (st == NP_UHDR_ERR_EMPTY) {
            return NP_UHDR_OK;
        }
        if (st != NP_UHDR_OK || np_uhdr_hal_pfile_remove(slot, id) != NP_UHDR_OK) {
            return NP_UHDR_ERR_CONFIG;
        }
    }
    return NP_UHDR_ERR_CONFIG;
}

static bool slot_has_files(uint8_t slot, np_uhdr_status_t *err)
{
    uint8_t id[NP_UHDR_FILE_ID_LEN];
    uint64_t size = 0U;
    const np_uhdr_status_t st = np_uhdr_hal_pfile_list(slot, 0U, id, &size);
    *err = (st == NP_UHDR_OK || st == NP_UHDR_ERR_EMPTY) ? NP_UHDR_OK : NP_UHDR_ERR_CONFIG;
    return st == NP_UHDR_OK;
}

/* Another slot already holds this profile id (the same export imported twice
 * would make the reset's "each exactly once" ambiguous, NP-FW-HUB-001 §4.7.4
 * step 9). */
static np_uhdr_status_t id_unique(uint8_t slot, const uint8_t id[NP_UHDR_PROFILE_ID_LEN])
{
    for (uint8_t s = 0U; s < NP_UHDR_PROFILE_MAX; s++) {
        if (s == slot) {
            continue;
        }
        np_uhdr_profile_record_t r;
        const np_uhdr_status_t st = np_uhdr_hal_profile_read(s, &r);
        if (st == NP_UHDR_ERR_EMPTY) {
            continue;
        }
        const bool same = (st == NP_UHDR_OK) &&
                          memcmp(r.profile_id, id, NP_UHDR_PROFILE_ID_LEN) == 0;
        memset(&r, 0, sizeof(r));
        if (st != NP_UHDR_OK) {
            return NP_UHDR_ERR_CONFIG;
        }
        if (same) {
            return NP_UHDR_ERR_EXISTS;
        }
    }
    return NP_UHDR_OK;
}

void np_uhdr_import_abort(np_uhdr_import_t *im)
{
    if (im == NULL) {
        return;
    }
    if (im->open) {
        (void)remove_all_files(im->slot);
    }
    memset(im, 0, sizeof(*im));
}

static np_uhdr_status_t import_fail(np_uhdr_import_t *im, np_uhdr_status_t st)
{
    np_uhdr_import_abort(im);
    return st;
}

np_uhdr_status_t np_uhdr_import_begin(np_uhdr_import_t *im, uint8_t slot)
{
    if (im == NULL || slot >= NP_UHDR_PROFILE_MAX) {
        return NP_UHDR_ERR_INVALID;
    }
    memset(im, 0, sizeof(*im));
    np_uhdr_profile_record_t r;
    const np_uhdr_status_t st = np_uhdr_hal_profile_read(slot, &r);
    memset(&r, 0, sizeof(r));
    if (st == NP_UHDR_OK) {
        return NP_UHDR_ERR_EXISTS;
    }
    if (st != NP_UHDR_ERR_EMPTY) {
        return NP_UHDR_ERR_CONFIG;
    }
    np_uhdr_status_t err = NP_UHDR_OK;
    if (slot_has_files(slot, &err)) {
        return NP_UHDR_ERR_EXISTS;           /* leftovers: np_uhdr_profile_destroy first */
    }
    if (err != NP_UHDR_OK) {
        return err;
    }
    im->slot  = slot;
    im->phase = PH_HEAD;
    im->open  = true;
    return NP_UHDR_OK;
}

/* The header and record are in: check them before any file is written. */
static np_uhdr_status_t parse_head(np_uhdr_import_t *im)
{
    np_uhdr_export_header_t h;
    np_uhdr_profile_record_t r;
    memcpy(&h, im->head, NP_UHDR_EXPORT_HEADER_SIZE);
    memcpy(&r, im->head + NP_UHDR_EXPORT_HEADER_SIZE, NP_UHDR_PROFILE_RECORD_SIZE);
    np_uhdr_status_t st = NP_UHDR_OK;
    if (h.magic != NP_UHDR_EXPORT_MAGIC || h.format != NP_UHDR_EXPORT_FORMAT ||
        h.reserved != 0U || !is_bucket(h.total_bytes) ||
        h.total_bytes < (uint64_t)NP_UHDR_EXPORT_HEAD_SIZE +
                        (uint64_t)h.file_count * (NP_UHDR_EXPORT_FILE_LEN_SIZE + MIN_SEALED_FILE) ||
        r.magic != NP_UHDR_PROFILE_MAGIC || r.format != NP_UHDR_PROFILE_FORMAT ||
        r.state != NP_UHDR_PROFILE_DORMANT) {
        st = NP_UHDR_ERR_INVALID;            /* full checks: np_uhdr_profile_import */
    } else {
        st = id_unique(im->slot, r.profile_id);
    }
    memset(&r, 0, sizeof(r));
    if (st != NP_UHDR_OK) {
        return st;
    }
    im->total      = h.total_bytes;
    im->file_count = h.file_count;
    im->fill       = 0U;
    im->phase      = (im->file_count > 0U) ? PH_LEN : PH_PAD;
    return NP_UHDR_OK;
}

/* The file's clear header is in: check it and create the file exclusively. */
static np_uhdr_status_t open_file(np_uhdr_import_t *im)
{
    np_uhdr_seal_header_t fh;
    memcpy(&fh, im->fhdr, NP_UHDR_SEAL_HEADER_SIZE);
    if (fh.magic != NP_UHDR_SEAL_MAGIC || fh.format != NP_UHDR_SEAL_FORMAT ||
        fh.chunk_pt_bytes != NP_UHDR_SEAL_CHUNK_PT_BYTES || fh.reserved != 0U) {
        return NP_UHDR_ERR_INVALID;
    }
    memcpy(im->cur_id, fh.file_id, NP_UHDR_FILE_ID_LEN);
    const np_uhdr_status_t st =
        np_uhdr_hal_pfile_write(im->slot, im->cur_id, 0U, im->fhdr, NP_UHDR_SEAL_HEADER_SIZE);
    if (st != NP_UHDR_OK) {
        return (st == NP_UHDR_ERR_EXISTS) ? NP_UHDR_ERR_EXISTS : NP_UHDR_ERR_CONFIG;
    }
    im->cur_off = NP_UHDR_SEAL_HEADER_SIZE;
    return NP_UHDR_OK;
}

static void file_done(np_uhdr_import_t *im)
{
    im->file_index++;
    im->fill  = 0U;
    im->phase = (im->file_index < im->file_count) ? PH_LEN : PH_PAD;
}

np_uhdr_status_t np_uhdr_import_write(np_uhdr_import_t *im, const uint8_t *buf, size_t len)
{
    if (im == NULL || (buf == NULL && len > 0U)) {
        return NP_UHDR_ERR_INVALID;
    }
    if (!im->open) {
        return NP_UHDR_ERR_STATE;
    }
    while (len > 0U) {
        if (im->phase != PH_HEAD && im->pos >= im->total) {
            return import_fail(im, NP_UHDR_ERR_INVALID);   /* bytes past the end */
        }
        size_t k = 0U;
        np_uhdr_status_t st = NP_UHDR_OK;
        switch (im->phase) {
        case PH_HEAD: {
            const size_t left = NP_UHDR_EXPORT_HEAD_SIZE - im->fill;
            k = (len < left) ? len : left;
            memcpy(im->head + im->fill, buf, k);
            im->fill += (uint32_t)k;
            if (im->fill == NP_UHDR_EXPORT_HEAD_SIZE) {
                st = parse_head(im);
            }
            break;
        }
        case PH_LEN: {
            const size_t left = NP_UHDR_EXPORT_FILE_LEN_SIZE - im->fill;
            k = (len < left) ? len : left;
            memcpy(im->len_le + im->fill, buf, k);
            im->fill += (uint32_t)k;
            if (im->fill == NP_UHDR_EXPORT_FILE_LEN_SIZE) {
                im->cur_len = get_u32_le(im->len_le);
                im->fill    = 0U;
                if (!sealed_len_ok(im->cur_len) ||
                    im->pos + k + im->cur_len > im->total) {
                    st = NP_UHDR_ERR_INVALID;
                } else {
                    im->phase = PH_FHDR;
                }
            }
            break;
        }
        case PH_FHDR: {
            const size_t left = NP_UHDR_SEAL_HEADER_SIZE - im->fill;
            k = (len < left) ? len : left;
            memcpy(im->fhdr + im->fill, buf, k);
            im->fill += (uint32_t)k;
            if (im->fill == NP_UHDR_SEAL_HEADER_SIZE) {
                st = open_file(im);
                if (st == NP_UHDR_OK) {
                    im->phase = PH_BODY;
                }
            }
            break;
        }
        case PH_BODY: {
            const uint64_t left = im->cur_len - im->cur_off;
            k = (len < left) ? len : (size_t)left;
            if (np_uhdr_hal_pfile_write(im->slot, im->cur_id, im->cur_off, buf, k) != NP_UHDR_OK) {
                st = NP_UHDR_ERR_CONFIG;
                break;
            }
            im->cur_off += k;
            if (im->cur_off == im->cur_len) {
                file_done(im);
            }
            break;
        }
        case PH_PAD: {
            const uint64_t left = im->total - im->pos;
            k = (len < left) ? len : (size_t)left;
            for (size_t i = 0; i < k; i++) {
                if (buf[i] != 0U) {
                    st = NP_UHDR_ERR_INVALID;
                    break;
                }
            }
            break;
        }
        default:
            st = NP_UHDR_ERR_STATE;
            break;
        }
        if (st != NP_UHDR_OK) {
            return import_fail(im, st);
        }
        im->pos += k;
        buf     += k;
        len     -= k;
    }
    return NP_UHDR_OK;
}

np_uhdr_status_t np_uhdr_import_finish(np_uhdr_import_t *im)
{
    if (im == NULL) {
        return NP_UHDR_ERR_INVALID;
    }
    if (!im->open) {
        return NP_UHDR_ERR_STATE;
    }
    if (im->phase != PH_PAD || im->pos != im->total) {
        return import_fail(im, NP_UHDR_ERR_INVALID);       /* cut short */
    }
    np_uhdr_profile_export_t rec;
    memcpy(&rec, im->head + NP_UHDR_EXPORT_HEADER_SIZE, NP_UHDR_PROFILE_RECORD_SIZE);
    np_uhdr_status_t st = id_unique(im->slot, rec.profile_id);
    if (st == NP_UHDR_OK) {
        st = np_uhdr_profile_import(im->slot, &rec);
    }
    memset(&rec, 0, sizeof(rec));
    if (st != NP_UHDR_OK) {
        return import_fail(im, st);
    }
    memset(im, 0, sizeof(*im));              /* the files stay: they are the profile's */
    return NP_UHDR_OK;
}

/* ── Destroy ──────────────────────────────────────────────────────────────── */

np_uhdr_status_t np_uhdr_profile_destroy(uint8_t slot, np_uhdr_profile_ctx_t *ctx)
{
    if (slot >= NP_UHDR_PROFILE_MAX) {
        return NP_UHDR_ERR_INVALID;
    }
    const np_uhdr_status_t st = np_uhdr_profile_delete(slot, ctx);
    if (st != NP_UHDR_OK) {
        return st;                           /* the record stays; nothing removed */
    }
    return remove_all_files(slot);
}

/* ── Host test stubs (NPTEST_HOST) ───────────────────────────────────────────
 * NOT compiled into target firmware.  A RAM model of each slot's files, with
 * fault injection, so the export, import and destroy paths are exercisable on
 * host CI.
 */
#ifdef NPTEST_HOST

#define HOST_PFILES_PER_SLOT  4U
#define HOST_PFILE_CAP        8192U

typedef struct {
    bool     used;
    uint8_t  id[NP_UHDR_FILE_ID_LEN];
    uint32_t len;
    uint8_t  data[HOST_PFILE_CAP];
} host_pfile_t;

static host_pfile_t g_pfiles[NP_UHDR_PROFILE_MAX][HOST_PFILES_PER_SLOT];
static bool g_pfile_read_fail;
static bool g_pfile_write_fail;
static void (*g_pfile_read_hook)(void);

static host_pfile_t *host_find(uint8_t slot, const uint8_t id[NP_UHDR_FILE_ID_LEN])
{
    for (unsigned i = 0; i < HOST_PFILES_PER_SLOT; i++) {
        host_pfile_t *f = &g_pfiles[slot][i];
        if (f->used && memcmp(f->id, id, NP_UHDR_FILE_ID_LEN) == 0) {
            return f;
        }
    }
    return NULL;
}

np_uhdr_status_t np_uhdr_hal_pfile_list(uint8_t profile, uint32_t index,
                                        uint8_t file_id[NP_UHDR_FILE_ID_LEN],
                                        uint64_t *size_out)
{
    if (profile >= NP_UHDR_PROFILE_MAX || file_id == NULL || size_out == NULL) {
        return NP_UHDR_ERR_INVALID;
    }
    uint32_t seen = 0U;
    for (unsigned i = 0; i < HOST_PFILES_PER_SLOT; i++) {
        const host_pfile_t *f = &g_pfiles[profile][i];
        if (!f->used) {
            continue;
        }
        if (seen == index) {
            memcpy(file_id, f->id, NP_UHDR_FILE_ID_LEN);
            *size_out = f->len;
            return NP_UHDR_OK;
        }
        seen++;
    }
    return NP_UHDR_ERR_EMPTY;
}

np_uhdr_status_t np_uhdr_hal_pfile_read(uint8_t profile,
                                        const uint8_t file_id[NP_UHDR_FILE_ID_LEN],
                                        uint64_t offset, uint8_t *buf, size_t len)
{
    if (profile >= NP_UHDR_PROFILE_MAX || file_id == NULL || (buf == NULL && len > 0U)) {
        return NP_UHDR_ERR_INVALID;
    }
    if (g_pfile_read_hook != NULL) {
        void (*hook)(void) = g_pfile_read_hook;
        g_pfile_read_hook = NULL;
        hook();
    }
    if (g_pfile_read_fail) {
        return NP_UHDR_ERR_CONFIG;
    }
    const host_pfile_t *f = host_find(profile, file_id);
    if (f == NULL || offset > f->len || len > f->len - offset) {
        return NP_UHDR_ERR_CONFIG;
    }
    memcpy(buf, f->data + offset, len);
    return NP_UHDR_OK;
}

np_uhdr_status_t np_uhdr_hal_pfile_write(uint8_t profile,
                                         const uint8_t file_id[NP_UHDR_FILE_ID_LEN],
                                         uint64_t offset, const uint8_t *buf, size_t len)
{
    if (profile >= NP_UHDR_PROFILE_MAX || file_id == NULL || (buf == NULL && len > 0U)) {
        return NP_UHDR_ERR_INVALID;
    }
    if (g_pfile_write_fail) {
        return NP_UHDR_ERR_CONFIG;
    }
    host_pfile_t *f = host_find(profile, file_id);
    if (offset == 0U) {
        if (f != NULL) {
            return NP_UHDR_ERR_EXISTS;
        }
        for (unsigned i = 0; i < HOST_PFILES_PER_SLOT && f == NULL; i++) {
            if (!g_pfiles[profile][i].used) {
                f = &g_pfiles[profile][i];
            }
        }
        if (f == NULL) {
            return NP_UHDR_ERR_CONFIG;       /* the model is full */
        }
        f->used = true;
        memcpy(f->id, file_id, NP_UHDR_FILE_ID_LEN);
        f->len = 0U;
    } else if (f == NULL || offset != f->len) {
        return NP_UHDR_ERR_CONFIG;
    }
    if (len > HOST_PFILE_CAP - f->len) {
        return NP_UHDR_ERR_CONFIG;
    }
    memcpy(f->data + f->len, buf, len);
    f->len += (uint32_t)len;
    return NP_UHDR_OK;
}

np_uhdr_status_t np_uhdr_hal_pfile_remove(uint8_t profile,
                                          const uint8_t file_id[NP_UHDR_FILE_ID_LEN])
{
    if (profile >= NP_UHDR_PROFILE_MAX || file_id == NULL) {
        return NP_UHDR_ERR_INVALID;
    }
    host_pfile_t *f = host_find(profile, file_id);
    if (f != NULL) {
        memset(f, 0, sizeof(*f));
    }
    return NP_UHDR_OK;
}

/* Test-only controls. */
void np_uhdr_host_pfile_reset(void)
{
    memset(g_pfiles, 0, sizeof(g_pfiles));
    g_pfile_read_fail  = false;
    g_pfile_write_fail = false;
    g_pfile_read_hook  = NULL;
}
void np_uhdr_host_pfile_read_fail(bool f)  { g_pfile_read_fail = f; }
void np_uhdr_host_pfile_write_fail(bool f) { g_pfile_write_fail = f; }
/* Called once, at the next file read: a test plays a writer landing mid-export. */
void np_uhdr_host_pfile_on_next_read(void (*hook)(void)) { g_pfile_read_hook = hook; }
unsigned np_uhdr_host_pfile_count(uint8_t slot)
{
    unsigned n = 0U;
    for (unsigned i = 0; i < HOST_PFILES_PER_SLOT; i++) {
        n += g_pfiles[slot][i].used ? 1U : 0U;
    }
    return n;
}

#endif /* NPTEST_HOST */
