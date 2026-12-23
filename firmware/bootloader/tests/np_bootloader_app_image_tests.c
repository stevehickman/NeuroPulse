/*
 * NeurOne Bootloader — Application Staging Limit Host Tests
 * Document: NP-SW-CI-001 Rev 4 §4.3 (Defect C), phase 2
 *
 * Defect C (i.MX RT1062, §4.3) was one wrong number written twice: the linker
 * script and np_main.c each computed the staging size, both 8 KiB too large, and
 * the C copy silently let an image overwrite the stack the bootloader was running
 * on.  This suite checks:
 *
 *   A. The predicate: exactly the limit is accepted, one byte more is not, an
 *      empty image is not.
 *   B. The limit it is given is the one the linker script states, read out of the
 *      script, and the staging area does not reach the running bootloader.
 *   C. A staged image is hashed where it lies, and its first two vectors are
 *      checked, before anything jumps to it (OI-SWCI-15; NP-SW-CI-001 §4.18).
 *   D. The steps of the hand-over are in their order, read from the sources with
 *      comments removed: a step moved or deleted still links.
 *
 * The linker script is comment-stripped before it is read, because its comments
 * name the same symbols its assignments set.
 *
 * ── What this suite does NOT prove ───────────────────────────────────────────
 *
 * That the SHIPPING np_app_max_image_size() returns the linker's value.  It
 * cannot: a host build has no linker script, so np_app_image.c's symbol-reading
 * path is #ifdef'd out here (NP_APP_IMAGE_HOST_TEST) rather than fed a
 * stand-in — a stand-in would let this suite pass while the device binding was
 * broken, which is the failure mode it exists to prevent.  That binding is a
 * property of the linked artifact, not of any value a host can compute, and the
 * bootloader job of firmware-cross-build.yml checks it there.  Nor does it prove
 * that the hand-over works on the part: nothing here has run on one.
 *
 * Return convention: 0 = PASS, non-zero = failure count.
 */

#include "np_app_image.h"
#include "np_signature.h"
#include "monocypher-ed25519.h"   /* the test's signer (OI-SWCI-15 cases) */
#include "np_ed25519_small_order_vectors.h"   /* firmware/crypto/tests: the fourteen small-order encodings (T11) */

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "../../common/tests/np_ld_script_limits.h"
#include "../../application/tests/np_test_strip_code.h"   /* strip_to_code() */

#ifndef NP_LINKER_SCRIPT_PATH
#error "NP_LINKER_SCRIPT_PATH must be defined by the build (path to bootloader_stm32n657.ld)"
#endif

#ifndef NP_BOOT_SRC_DIR
#error "NP_BOOT_SRC_DIR must be defined by the build (firmware/bootloader/src)"
#endif

static int g_fail_count = 0;

#define ASSERT(cond, msg)                                            \
    do {                                                             \
        if (!(cond)) {                                              \
            printf("FAIL [%s:%d] %s\n", __func__, __LINE__, (msg)); \
            g_fail_count++;                                         \
        }                                                          \
    } while (0)

/* ── Linker script reader ─────────────────────────────────────────────────── */

static char g_ld_raw[LD_MAX_BYTES];
static char g_ld[LD_MAX_BYTES];   /* comment-stripped */

/* Read the script, then strip every C-style block comment.  GNU ld scripts have
 * no line-comment form, so that is the whole grammar to handle.  Comment bytes
 * become spaces rather than being deleted, so nothing on either side of a
 * comment is accidentally joined into one token. */
static int load_linker_script(void)
{
    FILE *f = fopen(NP_LINKER_SCRIPT_PATH, "rb");
    if (f == NULL) {
        printf("FAIL [%s] cannot open %s\n", __func__, NP_LINKER_SCRIPT_PATH);
        g_fail_count++;
        return -1;
    }

    size_t n = fread(g_ld_raw, 1U, sizeof(g_ld_raw) - 1U, f);
    int truncated = (feof(f) == 0);
    fclose(f);
    g_ld_raw[n] = '\0';

    if (truncated) {
        printf("FAIL [%s] linker script larger than %u bytes — parser would "
               "read a prefix and could miss an assignment\n",
               __func__, (unsigned)sizeof(g_ld_raw));
        g_fail_count++;
        return -1;
    }

    int in_comment = 0;
    size_t out = 0U;
    for (size_t i = 0U; i < n; i++) {
        if (!in_comment && g_ld_raw[i] == '/' && i + 1U < n && g_ld_raw[i + 1U] == '*') {
            in_comment = 1;
            g_ld[out++] = ' ';
            g_ld[out++] = ' ';
            i++;
            continue;
        }
        if (in_comment && g_ld_raw[i] == '*' && i + 1U < n && g_ld_raw[i + 1U] == '/') {
            in_comment = 0;
            g_ld[out++] = ' ';
            g_ld[out++] = ' ';
            i++;
            continue;
        }
        /* Keep newlines so failures can still be reasoned about by eye. */
        g_ld[out++] = in_comment ? ((g_ld_raw[i] == '\n') ? '\n' : ' ') : g_ld_raw[i];
    }
    g_ld[out] = '\0';

    ASSERT(in_comment == 0, "unterminated block comment in linker script");
    return 0;
}

/* Parse an ld literal: 0x-hex, or digits with an optional K/M suffix. */
static int parse_ld_number(const char *p, uint64_t *out, const char **end)
{
    if (*p < '0' || *p > '9') return -1;
    if (p[0] == '0' && p[1] == 'x') {
        char *stop = NULL;
        *out = strtoull(p, &stop, 16);
        if (end != NULL) *end = stop;
        return 0;
    }

    uint64_t v = 0U;
    while (*p >= '0' && *p <= '9') {
        v = (v * 10U) + (uint64_t)(*p - '0');
        p++;
    }
    if (*p == 'K' || *p == 'k') { v *= 1024U;               p++; }
    else if (*p == 'M' || *p == 'm') { v *= 1024U * 1024U;  p++; }

    *out = v;
    if (end != NULL) *end = p;
    return 0;
}

static const char *skip_ws(const char *p)
{
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    return p;
}

/*
 * Find `<name>` used as an assignment target — i.e. followed (after whitespace)
 * by a single '='.  Returns a pointer just past the '=', or NULL.  Requires a
 * non-identifier character before the name so `_stack_size` does not match
 * inside a longer identifier.
 */
static const char *find_assignment(const char *name)
{
    size_t nlen = strlen(name);
    const char *p = g_ld;

    while ((p = strstr(p, name)) != NULL) {
        int boundary_ok = (p == g_ld);
        if (!boundary_ok) {
            char c = p[-1];
            boundary_ok = !((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                            (c >= '0' && c <= '9') || c == '_');
        }
        const char *q = skip_ws(p + nlen);
        if (boundary_ok && *q == '=' && q[1] != '=') {
            return q + 1;
        }
        p += nlen;
    }
    return NULL;
}

/* Read `<name> = <number>;` out of the stripped script. */
static int ld_symbol_value(const char *name, uint64_t *out)
{
    const char *rhs = find_assignment(name);
    if (rhs == NULL) return -1;
    return parse_ld_number(skip_ws(rhs), out, NULL);
}

/* ── The staging area, as the linker script states it ─────────────────────── */

static uint64_t g_staging_start = 0U;
static uint64_t g_staging_size  = 0U;

/*
 * T1 — the script states the area, and it ends below the bootloader, which is
 * running while it fills it.
 */
/* @verifies REQ-SW02-06 */
static void test_staging_area_is_clear_of_the_bootloader(void)
{
    uint64_t fsbl = 0U;

    ASSERT(ld_symbol_value("_app_staging_start", &g_staging_start) == 0,
           "could not read _app_staging_start from the linker script");
    ASSERT(ld_symbol_value("_app_staging_size", &g_staging_size) == 0,
           "could not read _app_staging_size from the linker script");
    ASSERT(ld_symbol_value("NP_FSBL_LOAD_ADDR", &fsbl) == 0,
           "could not read NP_FSBL_LOAD_ADDR from the linker script");
    ASSERT(g_staging_size > 0U && g_staging_start + g_staging_size <= fsbl,
           "a full-size image would overwrite the running bootloader");
    ASSERT(strstr(g_ld, "_app_staging_end <= NP_FSBL_LOAD_ADDR") != NULL,
           "the linker script does not assert the same");
}

/*
 * T2 — a read rounded up to whole eMMC sectors stays inside the area.
 */
/* @verifies REQ-SW02-06 */
static void test_staging_area_is_whole_sectors(void)
{
    ASSERT(g_staging_size % NP_EMMC_SECTOR_SIZE == 0U,
           "the staging area is not a whole number of sectors: the last sector "
           "of a full-size image would be written past its end");
}

/*
 * T3 — the boundary.  Exactly the limit is accepted; one byte more is not.
 */
/* @verifies REQ-SW02-06 */
static void test_boundary(void)
{
    const uint32_t limit = (uint32_t)g_staging_size;

    ASSERT(np_app_image_size_check(limit, limit) == NP_OK,
           "an image of exactly the staging size was rejected");
    ASSERT(np_app_image_size_check(limit - 1U, limit) == NP_OK,
           "an image one byte under the limit was rejected");
    ASSERT(np_app_image_size_check(limit + 1U, limit) == NP_ERR_IMAGE_TOO_LARGE,
           "an image one byte over the limit was accepted");
    ASSERT(np_app_image_size_check(1U, limit) == NP_OK,
           "a one-byte image was rejected");
    ASSERT(np_app_image_size_check(UINT32_MAX, limit) == NP_ERR_IMAGE_TOO_LARGE,
           "UINT32_MAX was accepted");
}

/*
 * T4 — an empty image is rejected.  It has no vector table, so there is no
 * stack pointer or entry point to jump to.
 */
/* @verifies REQ-SW02-06 */
static void test_empty_image(void)
{
    const uint32_t limit = (uint32_t)g_staging_size;

    ASSERT(np_app_image_size_check(0U, limit) == NP_ERR_IMAGE_TOO_LARGE,
           "a zero-length image was accepted");
    ASSERT(np_app_image_size_check(0U, 0U) == NP_ERR_IMAGE_TOO_LARGE,
           "a zero-length image was accepted against a zero-size area");
}

/*
 * T6 — the predicate is pure: same arguments, same answer, and the limit is
 * never read from anywhere but the argument.  Checked by driving it with a
 * limit that has nothing to do with this platform.
 */
/* @verifies REQ-SW02-06 */
static void test_predicate_is_pure(void)
{
    ASSERT(np_app_image_size_check(100U, 100U) == NP_OK,
           "arbitrary limit: exact fit rejected");
    ASSERT(np_app_image_size_check(101U, 100U) == NP_ERR_IMAGE_TOO_LARGE,
           "arbitrary limit: over-limit accepted");
    ASSERT(np_app_image_size_check(100U, 100U) == np_app_image_size_check(100U, 100U),
           "np_app_image_size_check is not deterministic");
}

/* ══ OI-SWCI-15 — the staged copy is what gets verified ═══════════════════════
 *
 * np_app_image_verify_staged() is the gate load_and_jump() now runs between the
 * copy and the jump.  Images are signed here with Monocypher's RFC 8032 signer
 * under the test key in np_bootloader_test_key.h, and verified by the
 * BOOTLOADER'S OWN Ed25519 in np_signature.c — so T7 is also the first check
 * that the self-contained verifier accepts a signature from an independent
 * implementation, which no host test did before.
 */
#define STAGE_LEN   4096U
#define STAGE_AREA  (STAGE_LEN + 1024U)   /* staging area larger than the image */

static uint8_t           g_sk[64];
static uint8_t           g_sk_rogue[64];
static uint8_t           g_stage[STAGE_AREA];
static np_image_header_t g_hdr;

static void fill_image(uint8_t *dst, uint32_t len)
{
    for (uint32_t i = 0U; i < len; i++) {
        dst[i] = (uint8_t)((i * 31U) + 7U);
    }
}

static void le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8U);
    p[2] = (uint8_t)(v >> 16U); p[3] = (uint8_t)(v >> 24U);
}

/* Build g_hdr for `len` bytes of g_stage exactly as the signing host would. */
static void sign_header(const uint8_t sk[64], uint32_t version, uint32_t len)
{
    uint8_t msg[40];

    memset(&g_hdr, 0, sizeof(g_hdr));
    g_hdr.magic      = NP_IMAGE_MAGIC;
    g_hdr.version    = version;
    g_hdr.image_size = len;
    g_hdr.header_crc32 = np_crc32((const uint8_t *)&g_hdr, 12U);
    np_sha256(g_stage, len, g_hdr.image_sha256);

    memcpy(msg, g_hdr.image_sha256, 32U);
    le32(&msg[32], version);
    le32(&msg[36], len);
    crypto_ed25519_sign(g_hdr.signature, sk, msg, sizeof(msg));
}

static void rehash_crc(void)
{
    g_hdr.header_crc32 = np_crc32((const uint8_t *)&g_hdr, 12U);
}

static void stage_good(void)
{
    memset(g_stage, 0xEE, sizeof(g_stage));
    fill_image(g_stage, STAGE_LEN);
    sign_header(g_sk, 0x00010203U, STAGE_LEN);
}

static np_status_t verify(void)
{
    return np_app_image_verify_staged(&g_hdr, g_stage, STAGE_AREA);
}

/* T7 — the test key is the key the verifier was built with, and a correctly
 * signed, correctly staged image passes. */
/* @verifies REQ-SW02-06 */
static void test_staged_good_image_passes(void)
{
    uint8_t seed[32], pk[32];

    for (uint32_t i = 0U; i < 32U; i++) { seed[i] = (uint8_t)(NP_FW_TEST_SEED_FIRST + i); }
    crypto_ed25519_key_pair(g_sk, pk, seed);
    ASSERT(memcmp(pk, NP_FW_PUBLIC_KEY, 32U) == 0,
           "test seed does not derive the key compiled into np_signature.c");

    for (uint32_t i = 0U; i < 32U; i++) { seed[i] = (uint8_t)(0x40U + i); }
    crypto_ed25519_key_pair(g_sk_rogue, pk, seed);

    stage_good();
    ASSERT(verify() == NP_OK,
           "a correctly signed image staged intact was refused");
}

/* T8 — a corrupted STAGED copy is refused even though the header, which is
 * all verify_bank_header() ever checked, is perfect.  This is the defect. */
/* @verifies REQ-SW02-06 */
static void test_staged_corruption_refused(void)
{
    static const uint32_t OFFSETS[] = { 0U, 4U, 7U, 1000U, STAGE_LEN / 2U, STAGE_LEN - 1U };

    for (uint32_t k = 0U; k < sizeof(OFFSETS) / sizeof(OFFSETS[0]); k++) {
        stage_good();
        g_stage[OFFSETS[k]] ^= 0x01U;
        if (verify() != NP_ERR_BAD_IMAGE_HASH) {
            printf("FAIL [%s] a bit flip at staged offset %u was not refused\n",
                   __func__, OFFSETS[k]);
            g_fail_count++;
        }
    }

    /* A short copy: the last sector never arrived. */
    stage_good();
    memset(&g_stage[STAGE_LEN - 512U], 0xEE, 512U);
    ASSERT(verify() == NP_ERR_BAD_IMAGE_HASH, "a truncated staged copy was accepted");

    /* Bytes past image_size are not part of the image and must not matter. */
    stage_good();
    g_stage[STAGE_LEN] ^= 0xFFU;
    ASSERT(verify() == NP_OK, "a byte beyond image_size changed the verdict");
}

/* T9 — the header load_and_jump() re-read is itself re-authenticated, not
 * trusted because an earlier read of the same sector verified. */
/* @verifies REQ-SW02-06 */
static void test_reread_header_is_reauthenticated(void)
{
    /* Version changed, header CRC recomputed so only Ed25519 can catch it. */
    stage_good();
    g_hdr.version ^= 0x1U;
    rehash_crc();
    ASSERT(verify() == NP_ERR_BAD_SIGNATURE, "a re-read header with a changed version was accepted");

    /* A consistent header + image signed by someone else. */
    stage_good();
    sign_header(g_sk_rogue, 0x00010203U, STAGE_LEN);
    ASSERT(verify() == NP_ERR_BAD_SIGNATURE, "an image signed by a foreign key was accepted");

    /* Hash field swapped for the hash of what is staged: CRC does not cover it,
     * so only the signature can refuse it. */
    stage_good();
    g_stage[10] ^= 0x80U;
    np_sha256(g_stage, STAGE_LEN, g_hdr.image_sha256);
    ASSERT(verify() == NP_ERR_BAD_SIGNATURE,
           "a header whose hash was rewritten to match a modified image was accepted");

    /* Header CRC broken. */
    stage_good();
    g_hdr.header_crc32 ^= 1U;
    ASSERT(verify() == NP_ERR_BAD_HEADER_CRC, "a header with a bad CRC was accepted");
}

/* T10 — the size bound is applied before the hash reads a byte, and the
 * NULL-skips-the-hash convention of np_signature_verify() is unreachable. */
/* @verifies REQ-SW02-06 */
static void test_staged_bounds_and_null(void)
{
    stage_good();
    ASSERT(np_app_image_verify_staged(&g_hdr, g_stage, STAGE_LEN - 1U) == NP_ERR_IMAGE_TOO_LARGE,
           "an image larger than the staging area reached the hash");
    ASSERT(np_app_image_verify_staged(&g_hdr, g_stage, STAGE_LEN) == NP_OK,
           "an exact-fit staged image was refused");
    ASSERT(np_app_image_verify_staged(&g_hdr, NULL, STAGE_AREA) != NP_OK,
           "NULL staged data was accepted — the hash would have been skipped");
    ASSERT(np_app_image_verify_staged(NULL, g_stage, STAGE_AREA) != NP_OK,
           "a NULL header was accepted");
}

/* T11 — every small-order key is refused, including the shipped placeholder.
 * All fourteen encodings of the points of order dividing 8 that Monocypher
 * 4.0.2 decodes are flagged.  They come from the shared vectors header, written
 * apart from np_signature.c's list, so a wrong byte in one is not copied into
 * the other.  For each, the control shows why the guard is needed: Monocypher's
 * cofactored check alone accepts the header's one forged signature (R = [1]B,
 * S = 1) under that key, on any message.  The real test key is not flagged,
 * and the forgery fails under it. */
/* @verifies REQ-SW02-06 */
static void test_small_order_keys_refused(void)
{
    static const uint8_t PLACEHOLDER_BYTES[32] = { [31] = 0x01U };   /* np_signature.c's */
    uint8_t k[32];
    uint8_t msg[40] = { 0 };
    unsigned n;

    for (n = 0U; n < NP_SMALL_ORDER_KEY_COUNT; n++) {
        np_small_order_key(n, k);
        msg[0] = (uint8_t)n;   /* a different message for each key */
        if (!np_signature_key_is_small_order(k)) {
            printf("  not flagged: %s\n", np_small_order_name(n));
        }
        ASSERT(np_signature_key_is_small_order(k), "a small-order key was not flagged");
        ASSERT(crypto_ed25519_check(np_small_order_forged_sig(), k, msg, sizeof(msg)) == 0,
               "control: Monocypher alone accepts the forgery under every small-order key");
    }
    ASSERT(!np_signature_key_is_small_order(NP_FW_PUBLIC_KEY), "the real test key was flagged");
    ASSERT(crypto_ed25519_check(np_small_order_forged_sig(), NP_FW_PUBLIC_KEY, msg, sizeof(msg)) != 0,
           "the forgery verified under the real test key");

    /* The placeholder the cross build links, byte for byte: y = 2^248, which
     * is not the identity and not a curve point, so it must fail CLOSED by
     * failing to decode — not by this guard. */
    ASSERT(np_signature_key_is_small_order(PLACEHOLDER_BYTES) == 0,
           "the placeholder (y = 2^248) was mistaken for a small-order key");
    {
        uint8_t fsig[64] = { 0x01U };
        uint8_t fmsg[40] = { 0 };
        ASSERT(crypto_ed25519_check(fsig, PLACEHOLDER_BYTES, fmsg, sizeof(fmsg)) != 0,
               "the placeholder key verified a signature — it must fail closed");
    }
}

/* ══ NP-SW-CI-001 §4.18 — may this image be jumped to? ═══════════════════════ */

#define VEC_LOAD  0x34064000UL
#define VEC_SIZE  4096U
#define VEC_SP    (NP_APP_DTCM_BASE + NP_APP_DTCM_SIZE)

static np_status_t vectors(uint32_t sp, uint32_t entry, uint32_t size)
{
    uint8_t img[8];
    le32(&img[0], sp);
    le32(&img[4], entry);
    return np_app_image_vectors_check(img, size, VEC_LOAD);
}

/* T12 — the stack pointer is the application's, and the entry is in the image. */
/* @verifies REQ-SW02-27#a */
static void test_vectors_that_cannot_be_ours_are_refused(void)
{
    const uint32_t entry = VEC_LOAD + 0x401U;

    ASSERT(vectors(VEC_SP, entry, VEC_SIZE) == NP_OK, "the application's own shape was refused");
    ASSERT(vectors(NP_APP_DTCM_BASE + 8U, entry, VEC_SIZE) == NP_OK, "a stack low in DTCM was refused");

    ASSERT(vectors(VEC_SP + 8U, entry, VEC_SIZE) != NP_OK, "a stack above DTCM was accepted");
    ASSERT(vectors(NP_APP_DTCM_BASE, entry, VEC_SIZE) != NP_OK, "a stack with no room was accepted");
    ASSERT(vectors(0x20080000U, entry, VEC_SIZE) != NP_OK, "an i.MX RT1062 image's stack was accepted");
    ASSERT(vectors(VEC_SP - 4U, entry, VEC_SIZE) != NP_OK, "a stack not aligned to 8 was accepted");
    ASSERT(vectors(0xFFFFFFF8U, entry, VEC_SIZE) != NP_OK, "a stack pointer near the wrap was accepted");

    ASSERT(vectors(VEC_SP, VEC_LOAD + 0x400U, VEC_SIZE) != NP_OK, "an entry without the Thumb bit was accepted");
    ASSERT(vectors(VEC_SP, VEC_LOAD + VEC_SIZE + 1U, VEC_SIZE) != NP_OK, "an entry past the image was accepted");
    ASSERT(vectors(VEC_SP, VEC_LOAD + VEC_SIZE - 1U, VEC_SIZE) == NP_OK, "the image's last halfword was refused");
    ASSERT(vectors(VEC_SP, VEC_LOAD - 1U, VEC_SIZE) != NP_OK, "an entry below the image was accepted");
    ASSERT(vectors(VEC_SP, VEC_LOAD + 1U, VEC_SIZE) != NP_OK, "an entry inside the vector table was accepted");
    ASSERT(vectors(VEC_SP, 0U, VEC_SIZE) != NP_OK, "a zero entry was accepted");
    ASSERT(vectors(VEC_SP, 0xFFFFFFFFU, VEC_SIZE) != NP_OK, "a blank entry was accepted");

    ASSERT(vectors(VEC_SP, entry, 7U) != NP_OK, "an image with no room for two vectors was accepted");
    ASSERT(np_app_image_vectors_check(NULL, VEC_SIZE, VEC_LOAD) != NP_OK, "NULL was accepted");
}

/* ══ NP-SW-CI-001 §4.18 — the order of the hand-over ═════════════════════════ */

static char g_src[LD_MAX_BYTES];

static int load_source(const char *name)
{
    static char raw[LD_MAX_BYTES];
    char path[1024];

    (void)snprintf(path, sizeof(path), "%s/%s", NP_BOOT_SRC_DIR, name);
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        printf("FAIL [%s] cannot open %s\n", __func__, path);
        g_fail_count++;
        return -1;
    }
    size_t n = fread(raw, 1U, sizeof(raw) - 1U, f);
    int whole = feof(f);
    fclose(f);
    ASSERT(whole != 0, "a source file is larger than the test's buffer");
    strip_to_code(raw, n, g_src);
    return 0;
}

/* Every step, each after the one before it, starting at `from`. */
static void in_order(const char *from, const char *const *steps, size_t n)
{
    const char *p = strstr(g_src, from);
    ASSERT(p != NULL, "the function whose steps are checked is gone");
    for (size_t i = 0U; p != NULL && i < n; i++) {
        const char *q = strstr(p, steps[i]);
        if (q == NULL) {
            printf("FAIL [%s] %s: \"%s\" is missing or out of order\n", __func__, from, steps[i]);
            g_fail_count++;
            return;
        }
        p = q + strlen(steps[i]);
    }
}
#define IN_ORDER(from, steps) in_order((from), (steps), sizeof(steps) / sizeof((steps)[0]))

/* T13 — nothing of an image is trusted before it is verified where it lies, and
 * nothing of the RPMB key's working state outlives its last use. */
/* @verifies REQ-SW02-27#a,c,d */
/* @verifies REQ-RPMBK-09#e */
static void test_order_from_the_copy_to_the_jump(void)
{
    static const char *const STEPS[] = {
        "np_app_image_size_check(",
        "np_emmc_read(np_emmc_bank_lba(bank) + 1U",
        "np_app_image_verify_staged(",   "if (ret != NP_OK) return ret;",
        "np_app_image_vectors_check(",   "if (ret != NP_OK) return ret;",
        "np_ota_boot_handover(bank",
        "np_boot_selector_set_bank(bank)",
        "if (np_boot_selector_get_bank() != bank) return NP_ERR_GENERIC;",
        "wipe_dead_stack()",
        "if (np_rpmb_key_seal() != NP_OK) return NP_ERR_GENERIC;",
        "return np_handover_jump(app_dest)",
    };
    if (load_source("np_main.c") != 0) return;
    IN_ORDER("static np_status_t load_and_jump(", STEPS);
}

/* T14 — the core supply is settled first, and with no store for the running bank
 * nothing is read or written. */
/* @verifies REQ-SW02-27#c,e */
/* @verifies REQ-SW02-31#a */
static void test_no_store_stops_before_the_emmc(void)
{
    static const char *const STEPS[] = {
        "if (!np_boot_authorised(rom_context))", "goto halt;",
        "if (!np_boot_supply_set())", "goto halt;",
        "if (!np_boot_selector_ready())", "goto halt;", "np_emmc_init()", "zero_scratch_partition()",
        "np_dfu_enter()", "halt:",
    };
    if (load_source("np_main.c") != 0) return;
    IN_ORDER("void np_boot_main(uint32_t rom_context)", STEPS);
}

/* T15 — what the application may rely on (np_handover.h). */
/* @verifies REQ-SW02-27#b,d */
static void test_order_of_the_jump(void)
{
    static const char *const STEPS[] = {
        "fill_dtcm()",
        "if ((SCB->CCR & SCB_CCR_DC_Msk) != 0U)", "return NP_ERR_GENERIC;",
        "if ((MPU->CTRL & MPU_CTRL_ENABLE_Msk) != 0U)", "return NP_ERR_GENERIC;",
        "SAU->CTRL = 0U",
        "if ((SAU->CTRL & (SAU_CTRL_ENABLE_Msk | SAU_CTRL_ALLNS_Msk)) != 0U)", "return NP_ERR_GENERIC;",
        "SysTick->CTRL = 0U", "NVIC->ICER[i]", "NVIC->ICPR[i]", "SCB->ICSR =",
        "SCB_InvalidateICache()",
        "SCB->VTOR = (uint32_t)image",
        "jump(vectors[0], vectors[1])",
    };
    if (load_source("np_handover.c") != 0) return;
    IN_ORDER("np_status_t np_handover_jump(", STEPS);
    ASSERT(strstr(g_src, "volatile uint32_t *p ") != NULL,
           "DTCM is not filled through a volatile word pointer: the compiler may "
           "use narrower stores or a memset");
}

/* T17 — nothing is written for an undeclared supply; the wait is bounded; the
 * answer is what the part reads back. */
/* @verifies REQ-SW02-27#e */
static void test_order_of_the_supply(void)
{
    static const char *const STEPS[] = {
        "if (board == NP_CORE_SUPPLY_SMPS)", "PWR->CR1 |= PWR_CR1_SDEN;",
        "else if (board == NP_CORE_SUPPLY_EXTERNAL)", "PWR->CR1 &= ~PWR_CR1_SDEN;",
        "else {", "return false;",
        "PWR_VOSCR_ACTVOSRDY", "NP_BOOT_SUPPLY_MAX_POLLS", "return false;",
        "return np_core_supply_ok(board, PWR->CR1)",
    };
    if (load_source("np_boot_supply.c") != 0) return;
    IN_ORDER("bool np_boot_supply_set(void)", STEPS);
}

/* T16 — the D-cache is off, and the MPU, before any boot code runs. */
/* @verifies REQ-SW02-27#b */
static void test_order_of_the_start(void)
{
    static const char *const STEPS[] = {
        "SCB->VTOR = (uint32_t)VECTORS", "MPU->CTRL = 0U", "__DSB()", "__ISB()", "SCB_DisableDCache()", "np_boot_main(rom_context)",
    };
    if (load_source("np_boot_startup.c") != 0) return;
    IN_ORDER("void np_boot_start(uint32_t rom_context)", STEPS);
}

int main(void)
{
    if (load_linker_script() != 0) {
        printf("FAILED: %d assertion(s)\n", g_fail_count);
        return g_fail_count == 0 ? 1 : g_fail_count;
    }

    test_staging_area_is_clear_of_the_bootloader();
    test_staging_area_is_whole_sectors();
    test_boundary();
    test_empty_image();
    test_predicate_is_pure();

    test_staged_good_image_passes();
    test_staged_corruption_refused();
    test_reread_header_is_reauthenticated();
    test_staged_bounds_and_null();
    test_small_order_keys_refused();

    test_vectors_that_cannot_be_ours_are_refused();
    test_order_from_the_copy_to_the_jump();
    test_no_store_stops_before_the_emmc();
    test_order_of_the_jump();
    test_order_of_the_start();
    test_order_of_the_supply();

    if (g_fail_count == 0) {
        printf("PASS: all np_bootloader_app_image tests (staging %llu KiB at 0x%llX)\n",
               (unsigned long long)(g_staging_size / 1024U),
               (unsigned long long)g_staging_start);
    } else {
        printf("FAILED: %d assertion(s)\n", g_fail_count);
    }
    return g_fail_count;
}
