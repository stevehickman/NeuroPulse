/*
 * NeurOne np_crypto — Host Smoke Tests (TDD)
 * Document: NP-SW-001 §9.4 (SW-01-M07 Ed25519 dependency)
 *
 * RFC 8032 §6 Ed25519 test vectors (TV1, TV2).
 * NIST FIPS 180-4 SHA-256 / SHA-512 test vectors.
 * IEEE 802.3 CRC-32 test vector ("123456789" → 0xCBF43926).
 *
 * Phase 1 (RED): all positive-behavior tests FAIL against stub.
 * Phase 2 (GREEN): all tests PASS after real implementation.
 *
 * IEC 62304 Class C — np_crypto consumed by SW-01 (safety MCU).
 * Test binary runs on host; not a hardware test.
 */

#include "np_crypto.h"

#include <stdint.h>
#include <string.h>
#include <stdio.h>

#include "monocypher.h"                       /* crypto_eddsa_check_equation, crypto_eddsa_scalarbase: the oracle */
#include "monocypher-ed25519.h"               /* crypto_ed25519_check: what np_ed25519_verify wraps */
#include "np_ed25519_small_order_vectors.h"

static int g_failures = 0;

static void check(int cond, const char *name)
{
    if (cond) {
        printf("PASS: %s\n", name);
    } else {
        printf("FAIL: %s\n", name);
        g_failures++;
    }
}

static void check_bytes(const uint8_t *EXPECTED, const uint8_t *got,
                         uint32_t len, const char *name)
{
    int ok = (memcmp(EXPECTED, got, (size_t)len) == 0);
    check(ok, name);
    if (!ok) {
        uint32_t i;
        printf("  Expected: ");
        for (i = 0U; i < len; i++) { printf("%02x", EXPECTED[i]); }
        printf("\n  Got:      ");
        for (i = 0U; i < len; i++) { printf("%02x", got[i]); }
        printf("\n");
    }
}

/* ── SHA-256 NIST FIPS 180-4 vectors ──────────────────────────────────────── */

/* @verifies DI-SAFE-06 */
static void test_sha256(void)
{
    /* Empty message */
    {
        static const uint8_t EXPECTED[NP_SHA256_SIZE] = {
            0xe3U, 0xb0U, 0xc4U, 0x42U, 0x98U, 0xfcU, 0x1cU, 0x14U,
            0x9aU, 0xfbU, 0xf4U, 0xc8U, 0x99U, 0x6fU, 0xb9U, 0x24U,
            0x27U, 0xaeU, 0x41U, 0xe4U, 0x64U, 0x9bU, 0x93U, 0x4cU,
            0xa4U, 0x95U, 0x99U, 0x1bU, 0x78U, 0x52U, 0xb8U, 0x55U
        };
        static const uint8_t DUMMY[1] = { 0x00U };
        uint8_t out[NP_SHA256_SIZE];
        np_sha256(DUMMY, 0U, out);
        check_bytes(EXPECTED, out, NP_SHA256_SIZE, "sha256 empty message");
    }

    /* "abc" */
    {
        static const uint8_t MSG[3] = { 0x61U, 0x62U, 0x63U };
        static const uint8_t EXPECTED[NP_SHA256_SIZE] = {
            0xbaU, 0x78U, 0x16U, 0xbfU, 0x8fU, 0x01U, 0xcfU, 0xeaU,
            0x41U, 0x41U, 0x40U, 0xdeU, 0x5dU, 0xaeU, 0x22U, 0x23U,
            0xb0U, 0x03U, 0x61U, 0xa3U, 0x96U, 0x17U, 0x7aU, 0x9cU,
            0xb4U, 0x10U, 0xffU, 0x61U, 0xf2U, 0x00U, 0x15U, 0xadU
        };
        uint8_t out[NP_SHA256_SIZE];
        np_sha256(MSG, 3U, out);
        check_bytes(EXPECTED, out, NP_SHA256_SIZE, "sha256 'abc'");
    }
}

/* ── SHA-512 NIST FIPS 180-4 vectors ──────────────────────────────────────── */

/* @verifies DI-SAFE-06 */
static void test_sha512(void)
{
    /* Empty message */
    {
        static const uint8_t EXPECTED[NP_SHA512_SIZE] = {
            0xcfU, 0x83U, 0xe1U, 0x35U, 0x7eU, 0xefU, 0xb8U, 0xbdU,
            0xf1U, 0x54U, 0x28U, 0x50U, 0xd6U, 0x6dU, 0x80U, 0x07U,
            0xd6U, 0x20U, 0xe4U, 0x05U, 0x0bU, 0x57U, 0x15U, 0xdcU,
            0x83U, 0xf4U, 0xa9U, 0x21U, 0xd3U, 0x6cU, 0xe9U, 0xceU,
            0x47U, 0xd0U, 0xd1U, 0x3cU, 0x5dU, 0x85U, 0xf2U, 0xb0U,
            0xffU, 0x83U, 0x18U, 0xd2U, 0x87U, 0x7eU, 0xecU, 0x2fU,
            0x63U, 0xb9U, 0x31U, 0xbdU, 0x47U, 0x41U, 0x7aU, 0x81U,
            0xa5U, 0x38U, 0x32U, 0x7aU, 0xf9U, 0x27U, 0xdaU, 0x3eU
        };
        static const uint8_t DUMMY[1] = { 0x00U };
        uint8_t out[NP_SHA512_SIZE];
        np_sha512(DUMMY, 0U, out);
        check_bytes(EXPECTED, out, NP_SHA512_SIZE, "sha512 empty message");
    }

    /* "abc" */
    {
        static const uint8_t MSG[3] = { 0x61U, 0x62U, 0x63U };
        static const uint8_t EXPECTED[NP_SHA512_SIZE] = {
            0xddU, 0xafU, 0x35U, 0xa1U, 0x93U, 0x61U, 0x7aU, 0xbaU,
            0xccU, 0x41U, 0x73U, 0x49U, 0xaeU, 0x20U, 0x41U, 0x31U,
            0x12U, 0xe6U, 0xfaU, 0x4eU, 0x89U, 0xa9U, 0x7eU, 0xa2U,
            0x0aU, 0x9eU, 0xeeU, 0xe6U, 0x4bU, 0x55U, 0xd3U, 0x9aU,
            0x21U, 0x92U, 0x99U, 0x2aU, 0x27U, 0x4fU, 0xc1U, 0xa8U,
            0x36U, 0xbaU, 0x3cU, 0x23U, 0xa3U, 0xfeU, 0xebU, 0xbdU,
            0x45U, 0x4dU, 0x44U, 0x23U, 0x64U, 0x3cU, 0xe8U, 0x0eU,
            0x2aU, 0x9aU, 0xc9U, 0x4fU, 0xa5U, 0x4cU, 0xa4U, 0x9fU
        };
        uint8_t out[NP_SHA512_SIZE];
        np_sha512(MSG, 3U, out);
        check_bytes(EXPECTED, out, NP_SHA512_SIZE, "sha512 'abc'");
    }
}

/* ── CRC-32 IEEE 802.3 vectors ────────────────────────────────────────────── */

/* @verifies DI-SAFE-06 */
static void test_crc32(void)
{
    /* "123456789" → 0xCBF43926 */
    {
        static const uint8_t MSG[9] = {
            0x31U, 0x32U, 0x33U, 0x34U, 0x35U,
            0x36U, 0x37U, 0x38U, 0x39U
        };
        uint32_t crc = np_crc32(MSG, 9U);
        check(crc == 0xCBF43926UL, "crc32 '123456789' == 0xCBF43926");
    }
}

/* ── Ed25519 RFC 8032 §6 test vectors ─────────────────────────────────────── */

/* @verifies DI-SAFE-06 */
static void test_ed25519(void)
{
    /* TV1 — empty message */
    {
        static const uint8_t PK[NP_ED25519_PUBKEY_SIZE] = {
            0xd7U, 0x5aU, 0x98U, 0x01U, 0x82U, 0xb1U, 0x0aU, 0xb7U,
            0xd5U, 0x4bU, 0xfeU, 0xd3U, 0xc9U, 0x64U, 0x07U, 0x3aU,
            0x0eU, 0xe1U, 0x72U, 0xf3U, 0xdaU, 0xa6U, 0x23U, 0x25U,
            0xafU, 0x02U, 0x1aU, 0x68U, 0xf7U, 0x07U, 0x51U, 0x1aU
        };
        static const uint8_t SIGNATURE[NP_ED25519_SIG_SIZE] = {
            0xe5U, 0x56U, 0x43U, 0x00U, 0xc3U, 0x60U, 0xacU, 0x72U,
            0x90U, 0x86U, 0xe2U, 0xccU, 0x80U, 0x6eU, 0x82U, 0x8aU,
            0x84U, 0x87U, 0x7fU, 0x1eU, 0xb8U, 0xe5U, 0xd9U, 0x74U,
            0xd8U, 0x73U, 0xe0U, 0x65U, 0x22U, 0x49U, 0x01U, 0x55U,
            0x5fU, 0xb8U, 0x82U, 0x15U, 0x90U, 0xa3U, 0x3bU, 0xacU,
            0xc6U, 0x1eU, 0x39U, 0x70U, 0x1cU, 0xf9U, 0xb4U, 0x6bU,
            0xd2U, 0x5bU, 0xf5U, 0xf0U, 0x59U, 0x5bU, 0xbeU, 0x24U,
            0x65U, 0x51U, 0x41U, 0x43U, 0x8eU, 0x7aU, 0x10U, 0x0bU
        };
        static const uint8_t DUMMY[1] = { 0x00U };
        int r = np_ed25519_verify(PK, DUMMY, 0U, SIGNATURE);
        check(r == 0, "ed25519 TV1 empty message → accepted");
    }

    /* TV2 — message = 0x72 */
    {
        static const uint8_t PK[NP_ED25519_PUBKEY_SIZE] = {
            0x3dU, 0x40U, 0x17U, 0xc3U, 0xe8U, 0x43U, 0x89U, 0x5aU,
            0x92U, 0xb7U, 0x0aU, 0xa7U, 0x4dU, 0x1bU, 0x7eU, 0xbcU,
            0x9cU, 0x98U, 0x2cU, 0xcfU, 0x2eU, 0xc4U, 0x96U, 0x8cU,
            0xc0U, 0xcdU, 0x55U, 0xf1U, 0x2aU, 0xf4U, 0x66U, 0x0cU
        };
        static const uint8_t MSG[1] = { 0x72U };
        static const uint8_t SIGNATURE[NP_ED25519_SIG_SIZE] = {
            0x92U, 0xa0U, 0x09U, 0xa9U, 0xf0U, 0xd4U, 0xcaU, 0xb8U,
            0x72U, 0x0eU, 0x82U, 0x0bU, 0x5fU, 0x64U, 0x25U, 0x40U,
            0xa2U, 0xb2U, 0x7bU, 0x54U, 0x16U, 0x50U, 0x3fU, 0x8fU,
            0xb3U, 0x76U, 0x22U, 0x23U, 0xebU, 0xdbU, 0x69U, 0xdaU,
            0x08U, 0x5aU, 0xc1U, 0xe4U, 0x3eU, 0x15U, 0x99U, 0x6eU,
            0x45U, 0x8fU, 0x36U, 0x13U, 0xd0U, 0xf1U, 0x1dU, 0x8cU,
            0x38U, 0x7bU, 0x2eU, 0xaeU, 0xb4U, 0x30U, 0x2aU, 0xeeU,
            0xb0U, 0x0dU, 0x29U, 0x16U, 0x12U, 0xbbU, 0x0cU, 0x00U
        };
        int r = np_ed25519_verify(PK, MSG, 1U, SIGNATURE);
        check(r == 0, "ed25519 TV2 msg=0x72 → accepted");
    }

    /* Corrupted first byte of R — must be rejected */
    {
        static const uint8_t PK[NP_ED25519_PUBKEY_SIZE] = {
            0x3dU, 0x40U, 0x17U, 0xc3U, 0xe8U, 0x43U, 0x89U, 0x5aU,
            0x92U, 0xb7U, 0x0aU, 0xa7U, 0x4dU, 0x1bU, 0x7eU, 0xbcU,
            0x9cU, 0x98U, 0x2cU, 0xcfU, 0x2eU, 0xc4U, 0x96U, 0x8cU,
            0xc0U, 0xcdU, 0x55U, 0xf1U, 0x2aU, 0xf4U, 0x66U, 0x0cU
        };
        static const uint8_t MSG[1] = { 0x72U };
        static uint8_t bad_sig[NP_ED25519_SIG_SIZE] = {
            0x92U, 0xa0U, 0x09U, 0xa9U, 0xf0U, 0xd4U, 0xcaU, 0xb8U,
            0x72U, 0x0eU, 0x82U, 0x0bU, 0x5fU, 0x64U, 0x25U, 0x40U,
            0xa2U, 0xb2U, 0x7bU, 0x54U, 0x16U, 0x50U, 0x3fU, 0x8fU,
            0xb3U, 0x76U, 0x22U, 0x23U, 0xebU, 0xdbU, 0x69U, 0xdaU,
            0x08U, 0x5aU, 0xc1U, 0xe4U, 0x3eU, 0x15U, 0x99U, 0x6eU,
            0x45U, 0x8fU, 0x36U, 0x13U, 0xd0U, 0xf1U, 0x1dU, 0x8cU,
            0x38U, 0x7bU, 0x2eU, 0xaeU, 0xb4U, 0x30U, 0x2aU, 0xeeU,
            0xb0U, 0x0dU, 0x29U, 0x16U, 0x12U, 0xbbU, 0x0cU, 0x00U
        };
        bad_sig[0] ^= 0xFFU;
        int r = np_ed25519_verify(PK, MSG, 1U, bad_sig);
        check(r != 0, "ed25519 corrupted R byte → rejected");
    }

    /* Corrupted last byte of S — must be rejected */
    {
        static const uint8_t PK[NP_ED25519_PUBKEY_SIZE] = {
            0x3dU, 0x40U, 0x17U, 0xc3U, 0xe8U, 0x43U, 0x89U, 0x5aU,
            0x92U, 0xb7U, 0x0aU, 0xa7U, 0x4dU, 0x1bU, 0x7eU, 0xbcU,
            0x9cU, 0x98U, 0x2cU, 0xcfU, 0x2eU, 0xc4U, 0x96U, 0x8cU,
            0xc0U, 0xcdU, 0x55U, 0xf1U, 0x2aU, 0xf4U, 0x66U, 0x0cU
        };
        static const uint8_t MSG[1] = { 0x72U };
        static uint8_t bad_sig[NP_ED25519_SIG_SIZE] = {
            0x92U, 0xa0U, 0x09U, 0xa9U, 0xf0U, 0xd4U, 0xcaU, 0xb8U,
            0x72U, 0x0eU, 0x82U, 0x0bU, 0x5fU, 0x64U, 0x25U, 0x40U,
            0xa2U, 0xb2U, 0x7bU, 0x54U, 0x16U, 0x50U, 0x3fU, 0x8fU,
            0xb3U, 0x76U, 0x22U, 0x23U, 0xebU, 0xdbU, 0x69U, 0xdaU,
            0x08U, 0x5aU, 0xc1U, 0xe4U, 0x3eU, 0x15U, 0x99U, 0x6eU,
            0x45U, 0x8fU, 0x36U, 0x13U, 0xd0U, 0xf1U, 0x1dU, 0x8cU,
            0x38U, 0x7bU, 0x2eU, 0xaeU, 0xb4U, 0x30U, 0x2aU, 0xeeU,
            0xb0U, 0x0dU, 0x29U, 0x16U, 0x12U, 0xbbU, 0x0cU, 0x00U
        };
        bad_sig[63] ^= 0x01U;
        int r = np_ed25519_verify(PK, MSG, 1U, bad_sig);
        check(r != 0, "ed25519 corrupted S byte → rejected");
    }

    /* msg_len exceeding NP_CRYPTO_ED25519_MSG_MAX_LEN → rejected without crash */
    {
        static const uint8_t PK[NP_ED25519_PUBKEY_SIZE] = { 0U };
        static const uint8_t SIGNATURE[NP_ED25519_SIG_SIZE] = { 0U };
        static const uint8_t MSG[NP_CRYPTO_ED25519_MSG_MAX_LEN + 1U] = { 0U };
        int r = np_ed25519_verify(PK, MSG, NP_CRYPTO_ED25519_MSG_MAX_LEN + 1U, SIGNATURE);
        check(r != 0, "ed25519 msg_len > NP_CRYPTO_ED25519_MSG_MAX_LEN → rejected");
    }

    /* All-zero public key must not crash (degenerate input) */
    {
        static const uint8_t PK[NP_ED25519_PUBKEY_SIZE] = { 0U };
        static const uint8_t MSG[1] = { 0x72U };
        static const uint8_t SIGNATURE[NP_ED25519_SIG_SIZE] = { 0U };
        int r = np_ed25519_verify(PK, MSG, 1U, SIGNATURE);
        check(r != 0, "ed25519 all-zero pk → rejected (not a valid point)");
    }
}

/*
 * [8]A is the identity, by Monocypher's own decoder and arithmetic: crypto_eddsa_check_equation() computes
 * [8](S*B - h*A - R) and compares it with the identity, so S = 0, h = 1 and R = the identity ask whether [8]A is it.
 * False also when A does not decode.
 */
static int eight_a_is_identity(const uint8_t a[NP_ED25519_PUBKEY_SIZE])
{
    uint8_t sig[NP_ED25519_SIG_SIZE] = { 0U };
    uint8_t h[32] = { 0U };
    sig[0] = 0x01U;   /* R = 01 00...00, the identity; S = 0 */
    h[0]   = 0x01U;
    return crypto_eddsa_check_equation(sig, a, h) == 0;
}

/* @verifies DI-SAFE-06 */
static void test_ed25519_small_order_keys(void)
{
    /* A 32-byte message: the size of the session hash the safety MCU checks (np_session_sig.c). */
    static const uint8_t HASH[32] = {
        0x6eU, 0x70U, 0x2dU, 0x73U, 0x65U, 0x73U, 0x73U, 0x69U, 0x6fU, 0x6eU, 0x2dU, 0x68U, 0x61U, 0x73U, 0x68U, 0x2dU,
        0x61U, 0x6eU, 0x79U, 0x2dU, 0x6dU, 0x65U, 0x73U, 0x73U, 0x61U, 0x67U, 0x65U, 0x2dU, 0x61U, 0x74U, 0x2dU, 0x61U,
    };
    static const uint8_t OTHER[3] = { 0x61U, 0x62U, 0x63U };
    const uint8_t *forged = np_small_order_forged_sig();
    uint8_t base[32];
    uint8_t one[32] = { 0x01U };
    unsigned n;

    crypto_eddsa_scalarbase(base, one);
    check(memcmp(base, forged, 32) == 0, "small order: the forged R is [1]B and its S is 1");
    check(!np_ed25519_pubkey_is_small_order(base) && !eight_a_is_identity(base),
          "small order: the base point is not of small order");
    check(crypto_ed25519_check(forged, base, HASH, sizeof HASH) != 0,
          "small order: the forgery fails under a key of order L (it needs a small-order key)");

    for (n = 0U; n < NP_SMALL_ORDER_KEY_COUNT; n++) {
        uint8_t a[32];
        char name[160];
        np_small_order_key(n, a);
        const char *what = np_small_order_name(n);

        (void)snprintf(name, sizeof name, "small order %s: Monocypher decodes it and [8]A is the identity", what);
        check(eight_a_is_identity(a), name);
        (void)snprintf(name, sizeof name, "small order %s: raw crypto_ed25519_check accepts the forgery, for two messages",
                       what);
        check(crypto_ed25519_check(forged, a, HASH, sizeof HASH) == 0
              && crypto_ed25519_check(forged, a, OTHER, sizeof OTHER) == 0, name);
        (void)snprintf(name, sizeof name, "small order %s: np_ed25519_pubkey_is_small_order says so", what);
        check(np_ed25519_pubkey_is_small_order(a), name);
        (void)snprintf(name, sizeof name, "small order %s: np_ed25519_verify refuses the forgery", what);
        check(np_ed25519_verify(a, HASH, sizeof HASH, forged) == -1
              && np_ed25519_verify(a, OTHER, sizeof OTHER, forged) == -1, name);
    }

    /* The identity, as the brief named it: 01 00...00 signs a session hash for anyone, and is refused. */
    {
        uint8_t identity[32] = { 0x01U };
        check(crypto_ed25519_check(forged, identity, HASH, sizeof HASH) == 0
              && np_ed25519_verify(identity, HASH, sizeof HASH, forged) == -1,
              "small order: under 01 00...00 a forged session-hash signature passes Monocypher;"
              " np_ed25519_verify refuses it");
    }

    /*
     * The list is exact: a key one bit away from each y value (bit 4 of byte 15, which no two entries differ in alone)
     * is not of small order, by Monocypher's arithmetic, and is not refused as one.
     */
    for (n = 0U; n < NP_SMALL_ORDER_KEY_COUNT; n++) {
        uint8_t a[32];
        char name[160];
        np_small_order_key(n, a);
        a[15] ^= 0x10U;
        (void)snprintf(name, sizeof name,
                       "small order: one bit from %s is not of small order, and is not refused as one",
                       np_small_order_name(n));
        check(!eight_a_is_identity(a) && !np_ed25519_pubkey_is_small_order(a), name);
    }

    /* The RFC 8032 keys this file verifies with are not refused. */
    {
        static const uint8_t TV1_PK[32] = {
            0xd7U, 0x5aU, 0x98U, 0x01U, 0x82U, 0xb1U, 0x0aU, 0xb7U,
            0xd5U, 0x4bU, 0xfeU, 0xd3U, 0xc9U, 0x64U, 0x07U, 0x3aU,
            0x0eU, 0xe1U, 0x72U, 0xf3U, 0xdaU, 0xa6U, 0x23U, 0x25U,
            0xafU, 0x02U, 0x1aU, 0x68U, 0xf7U, 0x07U, 0x51U, 0x1aU,
        };
        check(!np_ed25519_pubkey_is_small_order(TV1_PK), "small order: the RFC 8032 TV1 key is not refused");
    }
}

int main(void)
{
    test_sha256();
    test_sha512();
    test_crc32();
    test_ed25519();
    test_ed25519_small_order_keys();

    printf("\n%s (%d failure(s))\n",
           g_failures == 0 ? "ALL TESTS PASSED" : "TESTS FAILED",
           g_failures);
    return g_failures == 0 ? 0 : 1;
}
