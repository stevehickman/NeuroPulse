/*
 * NeurOne Per-Person UHDR Keys — export, import and listing host tests
 * Document: NP-FW-EMMC-002 §C.8.4, §C.8.8 (OI-PRIV-34, NP-PRIV-ANALYSIS-004)
 *
 * Builds profiles with sealed files on a host "helmet" (the NPTEST_HOST stubs
 * of np_uhdr_key.c, np_uhdr_profile.c, np_uhdr_seal.c and np_uhdr_export.c),
 * exports them, moves the bytes to a second helmet (another fused key, an
 * empty store) and imports them, then opens them with the recovery code and
 * reads the files back.  Also the profile list and the export receipts the
 * factory-reset command checks (NP-FW-HUB-001 §4.7.4 steps 9 and 10).
 *
 * Return convention: 0 = PASS, non-zero = failure count.
 */

#include "np_crypto.h"
#include "np_uhdr_export.h"
#include "np_uhdr_key.h"
#include "np_uhdr_profile.h"
#include "np_uhdr_seal.h"

#include <stdio.h>
#include <string.h>

/* Test-only controls (NPTEST_HOST). */
extern void np_uhdr_host_reset(void);
extern void np_uhdr_host_set_device_key(const uint8_t *key);
extern np_uhdr_status_t np_uhdr_hal_attempts_write(uint32_t failed);
extern void np_uhdr_host_profile_reset(void);
extern void np_uhdr_host_pfile_reset(void);
extern void np_uhdr_host_pfile_read_fail(bool f);
extern void np_uhdr_host_pfile_write_fail(bool f);
extern void np_uhdr_host_pfile_on_next_read(void (*hook)(void));
extern unsigned np_uhdr_host_pfile_count(uint8_t slot);

static int g_fail_count = 0;

#define ASSERT(cond, msg)                                            \
    do {                                                             \
        if (!(cond)) {                                              \
            printf("FAIL [%s:%d] %s\n", __func__, __LINE__, (msg)); \
            g_fail_count++;                                         \
        }                                                          \
    } while (0)

static const uint8_t CRED_ANA[] = { 'a', 'n', 'a' };
static const uint8_t CRED_BEN[] = { 'b', 'e', 'n' };
static const uint8_t CRED_NEW[] = { 'n', 'e', 'w' };

static const uint8_t DEVKEY_2[NP_UHDR_HWKEY_LEN] = {
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88,
    0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF, 0x00,
    0x0F, 0x1E, 0x2D, 0x3C, 0x4B, 0x5A, 0x69, 0x78,
    0x87, 0x96, 0xA5, 0xB4, 0xC3, 0xD2, 0xE1, 0xF0,
};

/* The largest export a test makes: two buckets above the floor. */
#define OBJ_CAP (4U * (size_t)NP_UHDR_EXPORT_BUCKET_FLOOR)
static uint8_t g_obj[OBJ_CAP];
static uint8_t g_obj2[OBJ_CAP];

static uint8_t g_plain_a[1500];
static uint8_t g_plain_b[700];
static uint8_t g_back[4096];

/* ── Helpers ─────────────────────────────────────────────────────────────── */

static void fresh_helmet(void)
{
    np_uhdr_host_reset();
    np_uhdr_host_profile_reset();
    np_uhdr_host_pfile_reset();
    np_uhdr_export_receipts_clear();
    (void)np_uhdr_hal_attempts_write(0U);
    for (size_t i = 0; i < sizeof(g_plain_a); i++) { g_plain_a[i] = (uint8_t)(i * 5U + 1U); }
    for (size_t i = 0; i < sizeof(g_plain_b); i++) { g_plain_b[i] = (uint8_t)(i * 11U + 7U); }
}

/* The same helmet hardware replaced: another fused key, an empty store.  The
 * TRNG is not rewound, so ids drawn here differ from the first helmet's. */
static void second_helmet(void)
{
    np_uhdr_host_profile_reset();
    np_uhdr_host_pfile_reset();
    np_uhdr_export_receipts_clear();
    np_uhdr_host_set_device_key(DEVKEY_2);
    (void)np_uhdr_hal_attempts_write(0U);
}

typedef struct {
    uint8_t slot;
    uint8_t id[NP_UHDR_FILE_ID_LEN];
    uint64_t off;
    np_uhdr_status_t st;
} pf_sink_t;

static np_uhdr_status_t pf_sink(void *c, const uint8_t *chunk, size_t len)
{
    pf_sink_t *s = (pf_sink_t *)c;
    np_uhdr_status_t st = np_uhdr_hal_pfile_write(s->slot, s->id, s->off, chunk, len);
    s->off += len;
    return st;
}

/* Seal `data` as a new file of the open profile `p` in its slot's store. */
static np_uhdr_status_t store_file(const np_uhdr_profile_ctx_t *p, const uint8_t *data,
                                   size_t len, uint8_t id_out[NP_UHDR_FILE_ID_LEN])
{
    np_uhdr_seal_writer_t w;
    np_uhdr_seal_header_t h;
    np_uhdr_status_t st = np_uhdr_seal_writer_begin(&w, p, &h);
    if (st != NP_UHDR_OK) return st;
    pf_sink_t s = { .slot = p->slot, .off = 0U };
    memcpy(s.id, h.file_id, NP_UHDR_FILE_ID_LEN);
    st = np_uhdr_hal_pfile_write(p->slot, s.id, 0U, (const uint8_t *)&h, sizeof(h));
    if (st != NP_UHDR_OK) return st;
    s.off = sizeof(h);
    st = np_uhdr_seal_writer_put(&w, data, len, pf_sink, &s);
    if (st != NP_UHDR_OK) return st;
    st = np_uhdr_seal_writer_finish(&w, pf_sink, &s);
    if (id_out != NULL) memcpy(id_out, h.file_id, NP_UHDR_FILE_ID_LEN);
    return st;
}

/* Read a stored file back through the open profile `p`. */
static np_uhdr_status_t read_file(const np_uhdr_profile_ctx_t *p,
                                  const uint8_t id[NP_UHDR_FILE_ID_LEN],
                                  uint8_t *out, size_t *out_len)
{
    uint8_t idx_id[NP_UHDR_FILE_ID_LEN];
    uint64_t size = 0U;
    bool found = false;
    for (uint32_t i = 0; np_uhdr_hal_pfile_list(p->slot, i, idx_id, &size) == NP_UHDR_OK; i++) {
        if (memcmp(idx_id, id, NP_UHDR_FILE_ID_LEN) == 0) { found = true; break; }
    }
    if (!found) return NP_UHDR_ERR_EMPTY;
    np_uhdr_seal_header_t h;
    np_uhdr_status_t st = np_uhdr_hal_pfile_read(p->slot, id, 0U, (uint8_t *)&h, sizeof(h));
    if (st != NP_UHDR_OK) return st;
    np_uhdr_seal_reader_t r;
    st = np_uhdr_seal_reader_begin(&r, p, &h);
    if (st != NP_UHDR_OK) return st;
    uint64_t off = sizeof(h);
    size_t total = 0U;
    while (off < size) {
        uint8_t chunk[NP_UHDR_SEAL_BLOCK_BYTES];
        size_t n = (size - off < NP_UHDR_SEAL_BLOCK_BYTES) ? (size_t)(size - off)
                                                           : NP_UHDR_SEAL_BLOCK_BYTES;
        st = np_uhdr_hal_pfile_read(p->slot, id, off, chunk, n);
        if (st != NP_UHDR_OK) return st;
        size_t got = 0U;
        st = np_uhdr_seal_reader_chunk(&r, chunk, n, out + total, &got);
        if (st != NP_UHDR_OK) return st;
        total += got;
        off += n;
    }
    *out_len = total;
    return np_uhdr_seal_reader_finish(&r);
}

/* Export slot `slot` whole into `obj`, reading in pieces of `piece` bytes. */
static np_uhdr_status_t export_all(uint8_t slot, uint8_t *obj, size_t piece, uint64_t *len_out,
                                   np_uhdr_export_receipt_t *rcpt)
{
    np_uhdr_export_t x;
    uint64_t total = 0U;
    np_uhdr_status_t st = np_uhdr_export_begin(&x, slot, &total);
    if (st != NP_UHDR_OK) return st;
    if (total > OBJ_CAP) { np_uhdr_export_abort(&x); return NP_UHDR_ERR_INVALID; }
    uint64_t pos = 0U;
    for (;;) {
        size_t n = 0U;
        st = np_uhdr_export_read(&x, obj + pos, piece, &n);
        if (st != NP_UHDR_OK) return st;
        if (n == 0U) break;
        pos += n;
    }
    *len_out = pos;
    return np_uhdr_export_finish(&x, rcpt);
}

static np_uhdr_status_t import_all(uint8_t slot, const uint8_t *obj, uint64_t len, size_t piece)
{
    np_uhdr_import_t im;
    np_uhdr_status_t st = np_uhdr_import_begin(&im, slot);
    if (st != NP_UHDR_OK) return st;
    uint64_t pos = 0U;
    while (pos < len) {
        size_t n = (len - pos < piece) ? (size_t)(len - pos) : piece;
        st = np_uhdr_import_write(&im, obj + pos, n);
        if (st != NP_UHDR_OK) return st;
        pos += n;
    }
    return np_uhdr_import_finish(&im);
}

/* Ana in slot 0 with two files, Ben in slot 3 with one. */
static void two_people(np_uhdr_profile_ctx_t *ana, np_uhdr_profile_ctx_t *ben,
                       uint8_t code_ana[NP_UHDR_RECOVERY_CODE_LEN],
                       uint8_t fa1[NP_UHDR_FILE_ID_LEN], uint8_t fa2[NP_UHDR_FILE_ID_LEN],
                       uint8_t fb1[NP_UHDR_FILE_ID_LEN])
{
    uint8_t code_ben[NP_UHDR_RECOVERY_CODE_LEN];
    fresh_helmet();
    (void)np_uhdr_profile_create(0, CRED_ANA, sizeof(CRED_ANA), ana, code_ana);
    (void)np_uhdr_profile_create(3, CRED_BEN, sizeof(CRED_BEN), ben, code_ben);
    (void)store_file(ana, g_plain_a, sizeof(g_plain_a), fa1);
    (void)store_file(ana, g_plain_b, sizeof(g_plain_b), fa2);
    (void)store_file(ben, g_plain_b, sizeof(g_plain_b), fb1);
}

static int is_zero(const uint8_t *b, size_t n)
{
    for (size_t i = 0; i < n; i++) { if (b[i] != 0U) return 0; }
    return 1;
}

/* ── Tests ───────────────────────────────────────────────────────────────── */

/* @verifies-none harness self-check: the export header is byte-exact */
static void test_sizes(void)
{
    ASSERT(sizeof(np_uhdr_export_header_t) == NP_UHDR_EXPORT_HEADER_SIZE, "header is 24 bytes");
    ASSERT(NP_UHDR_EXPORT_HEAD_SIZE == 240U, "header and record are 240 bytes");
    ASSERT(sizeof(np_uhdr_export_receipt_t) == 48U, "a receipt is 48 bytes (NP-FW-HUB-001 §4.7.4)");
}

/* @verifies REQ-EMMC2-09#a */
static void test_export_moves_a_profile_to_another_helmet(void)
{
    np_uhdr_profile_ctx_t ana, ben, back;
    uint8_t code[NP_UHDR_RECOVERY_CODE_LEN];
    uint8_t fa1[NP_UHDR_FILE_ID_LEN], fa2[NP_UHDR_FILE_ID_LEN], fb1[NP_UHDR_FILE_ID_LEN];
    two_people(&ana, &ben, code, fa1, fa2, fb1);
    uint8_t ana_id[NP_UHDR_PROFILE_ID_LEN];
    memcpy(ana_id, ana.profile_id, sizeof(ana_id));
    np_uhdr_profile_close(&ana);
    np_uhdr_profile_close(&ben);

    /* No credential: the export runs with every profile closed. */
    uint64_t len = 0U;
    np_uhdr_export_receipt_t rc;
    ASSERT(export_all(0, g_obj, 1000U, &len, &rc) == NP_UHDR_OK, "export needs no credential");

    /* The record in the object carries no wrap-1 byte and no count. */
    np_uhdr_profile_record_t rec;
    memcpy(&rec, g_obj + NP_UHDR_EXPORT_HEADER_SIZE, sizeof(rec));
    ASSERT(rec.state == NP_UHDR_PROFILE_DORMANT && rec.failed_attempts == 0U &&
           is_zero(rec.kdf_salt, sizeof(rec.kdf_salt)) && is_zero(rec.w1_ct, sizeof(rec.w1_ct)) &&
           is_zero(rec.w1_tag, sizeof(rec.w1_tag)) && rec.argon2id_m_cost == 0U,
           "the exported record is dormant, with no wrap 1 and a zero count");
    ASSERT(memcmp(rec.profile_id, ana_id, sizeof(ana_id)) == 0, "it is Ana's record");

    /* Ben's file is not in Ana's export: each file is in it byte for byte. */
    uint8_t stored[NP_UHDR_SEAL_HEADER_SIZE];
    (void)np_uhdr_hal_pfile_read(3, fb1, 0U, stored, sizeof(stored));
    int ben_found = 0;
    for (uint64_t i = 0; i + sizeof(stored) <= len; i++) {
        if (memcmp(g_obj + i, stored, sizeof(stored)) == 0) { ben_found = 1; break; }
    }
    ASSERT(!ben_found, "another person's file is not in the export");

    /* A replacement helmet. */
    second_helmet();
    ASSERT(import_all(5, g_obj, len, 777U) == NP_UHDR_OK, "the export imports on another helmet");
    ASSERT(np_uhdr_host_pfile_count(5) == 2U, "both of Ana's files arrive");
    ASSERT(np_uhdr_profile_unlock(5, CRED_ANA, sizeof(CRED_ANA), &back) == NP_UHDR_ERR_STATE,
           "imported: no credential opens it, not even the person's own");
    ASSERT(np_uhdr_profile_rebind(5, code, CRED_NEW, sizeof(CRED_NEW), &back) == NP_UHDR_OK,
           "the recovery code binds it to this helmet");

    size_t n = 0U;
    ASSERT(read_file(&back, fa1, g_back, &n) == NP_UHDR_OK && n == sizeof(g_plain_a) &&
           memcmp(g_back, g_plain_a, n) == 0, "her first file reads back exactly");
    ASSERT(read_file(&back, fa2, g_back, &n) == NP_UHDR_OK && n == sizeof(g_plain_b) &&
           memcmp(g_back, g_plain_b, n) == 0, "her second file reads back exactly");
    np_uhdr_profile_close(&back);
}

/* @verifies REQ-EMMC2-09#b */
static void test_export_is_padded_to_its_bucket(void)
{
    ASSERT(np_uhdr_export_bucket(0U) == NP_UHDR_EXPORT_BUCKET_FLOOR, "nothing: the floor");
    ASSERT(np_uhdr_export_bucket(NP_UHDR_EXPORT_BUCKET_FLOOR) == NP_UHDR_EXPORT_BUCKET_FLOOR,
           "exactly the floor: the floor");
    ASSERT(np_uhdr_export_bucket(NP_UHDR_EXPORT_BUCKET_FLOOR + 1U) == 2U * NP_UHDR_EXPORT_BUCKET_FLOOR,
           "one byte more: the next power of two");
    ASSERT(np_uhdr_export_bucket(3U * NP_UHDR_EXPORT_BUCKET_FLOOR) == 4U * NP_UHDR_EXPORT_BUCKET_FLOOR,
           "three floors: four");

    np_uhdr_profile_ctx_t ana, ben;
    uint8_t code[NP_UHDR_RECOVERY_CODE_LEN];
    uint8_t fa1[NP_UHDR_FILE_ID_LEN], fa2[NP_UHDR_FILE_ID_LEN], fb1[NP_UHDR_FILE_ID_LEN];
    two_people(&ana, &ben, code, fa1, fa2, fb1);
    uint64_t la = 0U, lb = 0U;
    np_uhdr_export_receipt_t r;
    ASSERT(export_all(0, g_obj, 4096U, &la, &r) == NP_UHDR_OK &&
           export_all(3, g_obj2, 4096U, &lb, &r) == NP_UHDR_OK, "both export");
    ASSERT(la == NP_UHDR_EXPORT_BUCKET_FLOOR && lb == la,
           "two files and one file: one length, the bucket");

    np_uhdr_export_header_t h;
    memcpy(&h, g_obj, sizeof(h));
    ASSERT(h.total_bytes == la, "the header states the bucket");
    /* After the files, nothing but zeros. */
    uint64_t content = NP_UHDR_EXPORT_HEAD_SIZE;
    for (uint32_t i = 0; i < h.file_count; i++) {
        uint32_t flen;
        memcpy(&flen, g_obj + content, 4U);
        content += 4U + flen;
    }
    ASSERT(is_zero(g_obj + content, (size_t)(la - content)), "the padding is zero bytes");
    np_uhdr_profile_close(&ana);
    np_uhdr_profile_close(&ben);
}

/* @verifies REQ-EMMC2-09#c */
static void test_import_refuses_bad_objects_and_leaves_nothing(void)
{
    np_uhdr_profile_ctx_t ana, ben, x;
    uint8_t code[NP_UHDR_RECOVERY_CODE_LEN];
    uint8_t fa1[NP_UHDR_FILE_ID_LEN], fa2[NP_UHDR_FILE_ID_LEN], fb1[NP_UHDR_FILE_ID_LEN];
    two_people(&ana, &ben, code, fa1, fa2, fb1);
    uint64_t len = 0U;
    np_uhdr_export_receipt_t r;
    (void)export_all(0, g_obj, 4096U, &len, &r);

    /* Occupied slot, and a slot with files left in it. */
    ASSERT(import_all(3, g_obj, len, 4096U) == NP_UHDR_ERR_EXISTS, "an occupied slot is refused");
    /* The same helmet already holds Ana's profile id (slot 0). */
    ASSERT(import_all(7, g_obj, len, 4096U) == NP_UHDR_ERR_EXISTS && np_uhdr_host_pfile_count(7) == 0U,
           "a profile id already on the helmet is refused, nothing written");

    second_helmet();
    uint8_t stray[NP_UHDR_FILE_ID_LEN] = { 9 };
    (void)np_uhdr_hal_pfile_write(2, stray, 0U, (const uint8_t *)"x", 1U);
    ASSERT(import_all(2, g_obj, len, 4096U) == NP_UHDR_ERR_EXISTS, "a slot with files is refused");
    (void)np_uhdr_hal_pfile_remove(2, stray);

    struct { const char *what; size_t at; uint8_t xor_; } cases[] = {
        { "bad magic",           0U,                                        0x01 },
        { "bad format",          4U,                                        0x01 },
        { "total not a bucket",  8U,                                        0x01 },
        { "reserved not zero",   20U,                                       0x01 },
        { "record not dormant",  NP_UHDR_EXPORT_HEADER_SIZE + 8U,           0x03 },
        { "wrap-1 byte present", NP_UHDR_EXPORT_HEADER_SIZE + 32U,          0x01 },
        { "file length malformed", NP_UHDR_EXPORT_HEAD_SIZE + 3U,           0x80 },
        { "file header malformed", NP_UHDR_EXPORT_HEAD_SIZE + 4U,           0x01 },
        { "padding not zero",    (size_t)NP_UHDR_EXPORT_BUCKET_FLOOR - 1U,  0x01 },
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        memcpy(g_obj2, g_obj, (size_t)len);
        g_obj2[cases[i].at] ^= cases[i].xor_;
        np_uhdr_status_t st = import_all(4, g_obj2, len, 1000U);
        ASSERT(st != NP_UHDR_OK, cases[i].what);
        ASSERT(np_uhdr_host_pfile_count(4) == 0U &&
               np_uhdr_profile_unlock(4, CRED_ANA, sizeof(CRED_ANA), &x) == NP_UHDR_ERR_EMPTY,
               "a refused import leaves no file and no record");
    }

    /* Cut short, and a byte too many. */
    ASSERT(import_all(4, g_obj, len - 1U, 1000U) != NP_UHDR_OK && np_uhdr_host_pfile_count(4) == 0U,
           "a truncated object is refused and leaves nothing");
    memcpy(g_obj2, g_obj, (size_t)len);
    g_obj2[len] = 0U;
    ASSERT(import_all(4, g_obj2, len + 1U, 1000U) != NP_UHDR_OK && np_uhdr_host_pfile_count(4) == 0U,
           "bytes past the bucket are refused");

    /* The same file twice: two files of equal length, the second overwritten
     * with the first, so the object names one file id twice. */
    fresh_helmet();
    (void)np_uhdr_profile_create(0, CRED_ANA, sizeof(CRED_ANA), &ana, code);
    (void)store_file(&ana, g_plain_b, sizeof(g_plain_b), fa1);
    (void)store_file(&ana, g_plain_b, sizeof(g_plain_b), fa2);
    np_uhdr_profile_close(&ana);
    (void)export_all(0, g_obj, 4096U, &len, &r);
    uint32_t l1;
    memcpy(&l1, g_obj + NP_UHDR_EXPORT_HEAD_SIZE, 4U);
    const size_t f1 = NP_UHDR_EXPORT_HEAD_SIZE + 4U;
    const size_t f2 = f1 + l1 + 4U;
    memcpy(g_obj + f2, g_obj + f1, l1);          /* second file := first file */
    second_helmet();
    ASSERT(import_all(1, g_obj, len, 333U) == NP_UHDR_ERR_EXISTS && np_uhdr_host_pfile_count(1) == 0U,
           "a duplicated file is refused and the first copy removed");

    /* A write error mid-import rolls back. */
    fresh_helmet();
    (void)np_uhdr_profile_create(0, CRED_ANA, sizeof(CRED_ANA), &ana, code);
    (void)store_file(&ana, g_plain_a, sizeof(g_plain_a), fa1);
    np_uhdr_profile_close(&ana);
    (void)export_all(0, g_obj, 4096U, &len, &r);
    second_helmet();
    np_uhdr_import_t im;
    ASSERT(np_uhdr_import_begin(&im, 2) == NP_UHDR_OK, "begin");
    ASSERT(np_uhdr_import_write(&im, g_obj, NP_UHDR_EXPORT_HEAD_SIZE + 4U + 100U) == NP_UHDR_OK,
           "part of the first file written");
    np_uhdr_host_pfile_write_fail(true);
    ASSERT(np_uhdr_import_write(&im, g_obj + NP_UHDR_EXPORT_HEAD_SIZE + 104U, 1000U) == NP_UHDR_ERR_CONFIG,
           "a write error fails the import");
    np_uhdr_host_pfile_write_fail(false);
    ASSERT(np_uhdr_host_pfile_count(2) == 0U && np_uhdr_import_finish(&im) == NP_UHDR_ERR_STATE,
           "and leaves nothing; the importer is closed");
}

static np_uhdr_profile_ctx_t *g_hook_ctx;
static void add_file_mid_export(void)
{
    (void)store_file(g_hook_ctx, g_plain_b, 100U, NULL);
}

/* @verifies REQ-EMMC2-09#d */
static void test_a_changing_profile_gives_no_receipt(void)
{
    np_uhdr_profile_ctx_t ana, ben;
    uint8_t code[NP_UHDR_RECOVERY_CODE_LEN];
    uint8_t fa1[NP_UHDR_FILE_ID_LEN], fa2[NP_UHDR_FILE_ID_LEN], fb1[NP_UHDR_FILE_ID_LEN];
    two_people(&ana, &ben, code, fa1, fa2, fb1);

    /* A file is added while the export runs. */
    g_hook_ctx = &ana;
    np_uhdr_host_pfile_on_next_read(add_file_mid_export);
    uint64_t len = 0U;
    np_uhdr_export_receipt_t r;
    memset(&r, 0, sizeof(r));
    ASSERT(export_all(0, g_obj, 4096U, &len, &r) != NP_UHDR_OK, "a file added mid-export fails it");
    ASSERT(np_uhdr_export_receipt_count() == 0U && is_zero(r.sha256, sizeof(r.sha256)),
           "and no receipt is made");

    /* The record is replaced between the last byte and finish. */
    np_uhdr_export_t x;
    ASSERT(np_uhdr_export_begin(&x, 3, NULL) == NP_UHDR_OK, "begin Ben's export");
    size_t n = 1U;
    uint64_t pos = 0U;
    while (n > 0U) {
        ASSERT(np_uhdr_export_read(&x, g_obj + pos, 65536U, &n) == NP_UHDR_OK, "read");
        pos += n;
    }
    uint8_t code2[NP_UHDR_RECOVERY_CODE_LEN];
    (void)np_uhdr_profile_delete(3, &ben);
    (void)np_uhdr_profile_create(3, CRED_BEN, sizeof(CRED_BEN), &ben, code2);
    ASSERT(np_uhdr_export_finish(&x, &r) == NP_UHDR_ERR_STATE && np_uhdr_export_receipt_count() == 0U,
           "a record replaced during the export gives no receipt");

    /* A read error closes the exporter; finish then refuses. */
    ASSERT(np_uhdr_export_begin(&x, 0, NULL) == NP_UHDR_OK, "begin");
    np_uhdr_host_pfile_read_fail(true);
    ASSERT(np_uhdr_export_read(&x, g_obj, 4096U, &n) == NP_UHDR_ERR_CONFIG, "a read error fails it");
    np_uhdr_host_pfile_read_fail(false);
    ASSERT(np_uhdr_export_finish(&x, &r) == NP_UHDR_ERR_STATE && np_uhdr_export_receipt_count() == 0U,
           "no receipt after a failed export");

    /* An export abandoned part-way gives none either. */
    ASSERT(np_uhdr_export_begin(&x, 0, NULL) == NP_UHDR_OK &&
           np_uhdr_export_read(&x, g_obj, 300U, &n) == NP_UHDR_OK, "part read");
    ASSERT(np_uhdr_export_finish(&x, &r) == NP_UHDR_ERR_STATE && np_uhdr_export_receipt_count() == 0U,
           "an incomplete export gives no receipt");
    np_uhdr_profile_close(&ana);
    np_uhdr_profile_close(&ben);
}

/* @verifies REQ-EMMC2-09#e */
static void test_destroy_removes_record_then_files(void)
{
    np_uhdr_profile_ctx_t ana, ben, x;
    uint8_t code[NP_UHDR_RECOVERY_CODE_LEN];
    uint8_t fa1[NP_UHDR_FILE_ID_LEN], fa2[NP_UHDR_FILE_ID_LEN], fb1[NP_UHDR_FILE_ID_LEN];
    two_people(&ana, &ben, code, fa1, fa2, fb1);
    ASSERT(np_uhdr_profile_destroy(0, &ana) == NP_UHDR_OK, "destroy Ana");
    ASSERT(!ana.open, "her open context is zeroed");
    ASSERT(np_uhdr_profile_unlock(0, CRED_ANA, sizeof(CRED_ANA), &x) == NP_UHDR_ERR_EMPTY &&
           np_uhdr_host_pfile_count(0) == 0U, "no record and no file remain");
    ASSERT(np_uhdr_host_pfile_count(3) == 1U, "Ben's file is untouched");
    /* A stray file in an empty slot (a destroy cut short) blocks an import
     * until destroy runs again. */
    uint8_t stray[NP_UHDR_FILE_ID_LEN] = { 1, 2, 3 };
    (void)np_uhdr_hal_pfile_write(0, stray, 0U, (const uint8_t *)"zz", 2U);
    np_uhdr_import_t im;
    ASSERT(np_uhdr_import_begin(&im, 0) == NP_UHDR_ERR_EXISTS, "an import into it is refused");
    ASSERT(np_uhdr_profile_destroy(0, NULL) == NP_UHDR_OK && np_uhdr_host_pfile_count(0) == 0U,
           "re-running destroy on the empty slot removes the leftover");
    np_uhdr_profile_close(&ben);
}

/* @verifies REQ-EMMC2-10#a */
static void test_list_names_every_profile_and_nothing_else(void)
{
    np_uhdr_profile_listing_t list[NP_UHDR_PROFILE_MAX];
    uint8_t count = 99U;
    fresh_helmet();
    ASSERT(np_uhdr_export_list(list, &count) == NP_UHDR_OK && count == 0U,
           "an empty helmet lists nothing (and the list is still returned)");

    np_uhdr_profile_ctx_t ana, ben;
    uint8_t code[NP_UHDR_RECOVERY_CODE_LEN];
    uint8_t fa1[NP_UHDR_FILE_ID_LEN], fa2[NP_UHDR_FILE_ID_LEN], fb1[NP_UHDR_FILE_ID_LEN];
    two_people(&ana, &ben, code, fa1, fa2, fb1);
    /* A dormant profile too: Ana's export imported into a second helmet with
     * one live profile of its own. */
    uint64_t len = 0U;
    np_uhdr_export_receipt_t r;
    (void)export_all(0, g_obj, 4096U, &len, &r);
    uint8_t ana_id[NP_UHDR_PROFILE_ID_LEN];
    memcpy(ana_id, ana.profile_id, sizeof(ana_id));
    np_uhdr_profile_close(&ana);
    np_uhdr_profile_close(&ben);

    second_helmet();
    np_uhdr_profile_ctx_t cal;
    (void)np_uhdr_profile_create(9, CRED_NEW, sizeof(CRED_NEW), &cal, code);
    (void)import_all(2, g_obj, len, 4096U);
    ASSERT(np_uhdr_export_list(list, &count) == NP_UHDR_OK && count == 2U,
           "a live and a dormant profile: both listed");
    ASSERT(list[0].slot == 2U && memcmp(list[0].profile_id, ana_id, sizeof(ana_id)) == 0 &&
           list[0].bucket_bytes == NP_UHDR_EXPORT_BUCKET_FLOOR, "the dormant one, by id and bucket");
    ASSERT(list[1].slot == 9U && memcmp(list[1].profile_id, cal.profile_id, NP_UHDR_PROFILE_ID_LEN) == 0,
           "the live one, by id");

    /* A record that cannot be read fails the whole list, never a part. */
    extern np_uhdr_profile_record_t *np_uhdr_host_profile_slot_mut(uint8_t slot);
    np_uhdr_host_profile_slot_mut(9)->magic ^= 1U;
    ASSERT(np_uhdr_export_list(list, &count) == NP_UHDR_ERR_CONFIG && count == 0U,
           "a malformed record fails the list closed");
    np_uhdr_profile_close(&cal);
}

/* @verifies REQ-EMMC2-10#b */
static void test_receipt_is_the_digest_of_the_bytes_produced(void)
{
    np_uhdr_profile_ctx_t ana, ben;
    uint8_t code[NP_UHDR_RECOVERY_CODE_LEN];
    uint8_t fa1[NP_UHDR_FILE_ID_LEN], fa2[NP_UHDR_FILE_ID_LEN], fb1[NP_UHDR_FILE_ID_LEN];
    two_people(&ana, &ben, code, fa1, fa2, fb1);

    /* Uneven pieces, so field and chunk boundaries fall mid-read. */
    const size_t pieces[] = { 1U, 3U, 241U, 4096U, 65537U };
    for (size_t i = 0; i < sizeof(pieces) / sizeof(pieces[0]); i++) {
        uint64_t len = 0U;
        np_uhdr_export_receipt_t r;
        uint8_t want[NP_SHA256_SIZE];
        np_uhdr_export_receipts_clear();
        ASSERT(export_all(0, g_obj, pieces[i], &len, &r) == NP_UHDR_OK, "export");
        np_sha256(g_obj, (uint32_t)len, want);
        ASSERT(memcmp(r.sha256, want, sizeof(want)) == 0,
               "the receipt's digest is the SHA-256 of exactly the bytes produced");
        ASSERT(memcmp(r.profile_id, ana.profile_id, NP_UHDR_PROFILE_ID_LEN) == 0, "of Ana's profile");
        ASSERT(np_uhdr_export_receipt_count() == 1U, "one receipt recorded");
        if (i > 0U) {
            ASSERT(memcmp(g_obj, g_obj2, (size_t)len) == 0, "every piece size gives the same bytes");
        }
        memcpy(g_obj2, g_obj, (size_t)len);
    }
    /* A second export of the same profile replaces, not adds. */
    uint64_t len = 0U;
    np_uhdr_export_receipt_t r;
    (void)export_all(0, g_obj, 4096U, &len, &r);
    ASSERT(np_uhdr_export_receipt_count() == 1U, "re-exporting replaces the receipt");
    (void)export_all(3, g_obj, 4096U, &len, &r);
    ASSERT(np_uhdr_export_receipt_count() == 2U, "another profile adds one");
    np_uhdr_profile_close(&ana);
    np_uhdr_profile_close(&ben);
}

/* @verifies REQ-EMMC2-10#c */
static void test_receipts_match_only_their_export_and_clear(void)
{
    np_uhdr_profile_ctx_t ana, ben;
    uint8_t code[NP_UHDR_RECOVERY_CODE_LEN];
    uint8_t fa1[NP_UHDR_FILE_ID_LEN], fa2[NP_UHDR_FILE_ID_LEN], fb1[NP_UHDR_FILE_ID_LEN];
    two_people(&ana, &ben, code, fa1, fa2, fb1);
    uint64_t len = 0U;
    np_uhdr_export_receipt_t ra, rb;
    (void)export_all(0, g_obj, 4096U, &len, &ra);
    (void)export_all(3, g_obj, 4096U, &len, &rb);

    ASSERT(np_uhdr_export_receipt_matches(ra.profile_id, ra.sha256), "Ana's receipt matches");
    ASSERT(!np_uhdr_export_receipt_matches(ra.profile_id, rb.sha256), "not with Ben's digest");
    uint8_t other[NP_SHA256_SIZE];
    memcpy(other, ra.sha256, sizeof(other));
    other[31] ^= 1U;
    ASSERT(!np_uhdr_export_receipt_matches(ra.profile_id, other), "not with a digest one bit off");
    uint8_t unknown[NP_UHDR_PROFILE_ID_LEN] = { 0 };
    ASSERT(!np_uhdr_export_receipt_matches(unknown, ra.sha256), "not for a profile never exported");

    /* The table holds at most 24 profiles and refuses a 25th. */
    np_uhdr_export_receipts_clear();
    np_uhdr_profile_close(&ana);
    np_uhdr_profile_close(&ben);
    fresh_helmet();
    np_uhdr_profile_ctx_t p;
    for (uint8_t s = 0; s < NP_UHDR_PROFILE_MAX; s++) {
        (void)np_uhdr_profile_create(s, CRED_ANA, sizeof(CRED_ANA), &p, code);
        np_uhdr_profile_close(&p);
        ASSERT(export_all(s, g_obj, 65536U, &len, &ra) == NP_UHDR_OK, "export each of 24");
    }
    ASSERT(np_uhdr_export_receipt_count() == NP_UHDR_EXPORT_RECEIPTS_MAX, "24 receipts");
    /* A 25th profile id (slot 0 replaced by a new profile) is refused. */
    (void)np_uhdr_profile_delete(0, NULL);
    (void)np_uhdr_profile_create(0, CRED_BEN, sizeof(CRED_BEN), &p, code);
    np_uhdr_profile_close(&p);
    ASSERT(export_all(0, g_obj, 65536U, &len, &rb) == NP_UHDR_ERR_STATE &&
           !np_uhdr_export_receipt_matches(rb.profile_id, rb.sha256),
           "a 25th profile gets no receipt rather than evicting one");

    np_uhdr_export_receipts_clear();
    ASSERT(np_uhdr_export_receipt_count() == 0U && !np_uhdr_export_receipt_matches(ra.profile_id, ra.sha256),
           "clearing (at disconnect) forgets every receipt");
}

int main(void)
{
    test_sizes();
    test_export_moves_a_profile_to_another_helmet();
    test_export_is_padded_to_its_bucket();
    test_import_refuses_bad_objects_and_leaves_nothing();
    test_a_changing_profile_gives_no_receipt();
    test_destroy_removes_record_then_files();
    test_list_names_every_profile_and_nothing_else();
    test_receipt_is_the_digest_of_the_bytes_produced();
    test_receipts_match_only_their_export_and_clear();

    if (g_fail_count == 0) {
        printf("PASS: all np_uhdr_export tests\n");
    } else {
        printf("FAILED: %d assertion(s)\n", g_fail_count);
    }
    return g_fail_count;
}
