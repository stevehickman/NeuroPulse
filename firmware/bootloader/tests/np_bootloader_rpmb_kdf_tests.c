/*
 * NeurOne Bootloader — common/npps-boot's C entries, from C, host tests
 * (OI-PRIV-32, NP-PRIV-ANALYSIS-004; OI-SW02-01; NP-REG-UPG-001 REQ-RPMBK-07;
 * NP-SW-001 REQ-SW02-16 (e), REQ-SW02-23)
 *
 * Links the host build of common/npps-boot (the same Rust source the device
 * build links for thumbv8m.main-none-eabihf), so the C declarations, the status
 * values and the C ABI are what is tested:
 *   - np_rpmb_key_derive() (np_rpmb_kdf.h): every refusal is
 *     NP_ERR_ROLLBACK_STORE and wipes the key. Its vectors (RFC 4493, NIST CAVP,
 *     an independent implementation) are in common/npps-boot/tests/rpmb_kdf.rs,
 *     which has a software AES; a C AES would be a second implementation;
 *   - np_rpmb_hmac_sha256() (np_rpmb_mac.h) through the C ABI against RFC 4231
 *     (rfc-editor.org, read 2026-12-20);
 *   - the bootloader's own C SHA-256, np_sha256() (np_signature.c, image
 *     hashes), pinned to the crate's SHA-256 on FIPS 180-2's examples and on
 *     every length across the padding boundaries, while both exist (OI-SW02-01
 *     §6: "must be pinned to each other by test vectors"; OI-SW02-04).
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "np_rpmb_mac.h"
#include "np_signature.h"
#include "np_rpmb_kdf.h"

static int g_fail;
#define CHECK(c, m) do { if (c) { printf("PASS: %s\n", m); } else { printf("FAIL: %s\n", m); g_fail++; } } while (0)

static void unhex(const char *h, uint8_t *out, size_t n)
{
    for (size_t i = 0U; i < n; i++) {
        unsigned v = 0U;
        (void)sscanf(h + 2U * i, "%2x", &v);
        out[i] = (uint8_t)v;
    }
}

/* ── HMAC-SHA256 through the seam ────────────────────────────────────────── */

/* RFC 4231 test cases 1 to 5 (§4.2 to §4.6). The seam takes the RPMB key's 32
 * bytes; HMAC zero-pads a key shorter than SHA-256's 64-byte block (RFC 2104
 * §2), so each key zero-padded to 32 bytes gives the RFC's MAC. Cases 6 and 7
 * (131-byte keys) cannot pass through a 32-byte key; the Rust test runs them. */
/* @verifies REQ-SW02-16#e */
static void test_seam_matches_rfc4231(void)
{
    static const struct {
        uint8_t key_byte; size_t key_len; const char *key_hex;
        uint8_t data_byte; size_t data_len; const char *data;
        const char *mac; size_t cmp; const char *name;
    } tc[] = {
        { 0x0b, 20, NULL, 0, 8, "Hi There",
          "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7", 32, "RFC 4231 test case 1" },
        { 0, 4, "4a656665", 0, 28, "what do ya want for nothing?",
          "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843", 32, "RFC 4231 test case 2" },
        { 0xaa, 20, NULL, 0xdd, 50, NULL,
          "773ea91e36800e46854db8ebd09181a72959098b3ef8c122d9635514ced565fe", 32, "RFC 4231 test case 3" },
        { 0, 25, "0102030405060708090a0b0c0d0e0f10111213141516171819", 0xcd, 50, NULL,
          "82558a389a443c0ea4cc819899f2083a85f0faa3e578f8077a2e3ff46729665b", 32, "RFC 4231 test case 4" },
        { 0x0c, 20, NULL, 0, 20, "Test With Truncation",
          "a3b6167473100ee06e0c796c2955552b", 16, "RFC 4231 test case 5 (128 bits)" },
    };
    for (size_t i = 0U; i < sizeof(tc) / sizeof(tc[0]); i++) {
        uint8_t key[32] = {0}, data[64], want[32], mac[32];
        if (tc[i].key_hex != NULL) unhex(tc[i].key_hex, key, tc[i].key_len);
        else memset(key, tc[i].key_byte, tc[i].key_len);
        if (tc[i].data != NULL) memcpy(data, tc[i].data, tc[i].data_len);
        else memset(data, tc[i].data_byte, tc[i].data_len);
        unhex(tc[i].mac, want, tc[i].cmp);
        np_status_t st = np_rpmb_hmac_sha256(key, data, tc[i].data_len, mac);
        CHECK(st == NP_OK && memcmp(mac, want, tc[i].cmp) == 0, tc[i].name);
    }
}

/* Every refusal is NP_ERR_ROLLBACK_STORE, the status the RPMB module turns into
 * a refused frame and an unreadable floor, and writes no MAC. */
/* @verifies REQ-SW02-16#e */
static void test_seam_refuses_and_writes_no_mac(void)
{
    uint8_t key[32], msg[284], mac[32];
    memset(key, 0x11, sizeof key);
    memset(msg, 0x22, sizeof msg);
    memset(mac, 0x5a, sizeof mac);
    CHECK(np_rpmb_hmac_sha256(NULL, msg, sizeof msg, mac) == NP_ERR_ROLLBACK_STORE, "null key refused");
    CHECK(np_rpmb_hmac_sha256(key, NULL, sizeof msg, mac) == NP_ERR_ROLLBACK_STORE, "null message of non-zero length refused");
    CHECK(np_rpmb_hmac_sha256(key, msg, sizeof msg, NULL) == NP_ERR_ROLLBACK_STORE, "null MAC refused");
    CHECK(np_rpmb_hmac_sha256(key, msg, SIZE_MAX, mac) == NP_ERR_ROLLBACK_STORE, "impossible length refused");
    uint8_t untouched[32];
    memset(untouched, 0x5a, sizeof untouched);
    CHECK(memcmp(mac, untouched, sizeof mac) == 0, "a refusal writes no MAC");
}

/* ── The bootloader's C SHA-256 pinned to the core's ─────────────────────── */

/* @verifies REQ-SW02-23 */
static void test_c_sha256_pinned_to_core_sha256(void)
{
    static uint8_t big[1000000];
    static const struct { const char *m; size_t len; int big; const char *d; const char *name; } v[] = {
        { "abc", 3, 0, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", "FIPS 180-2 \"abc\"" },
        { "", 0, 0, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", "empty message" },
        { "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", 56, 0,
          "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1", "FIPS 180-2 448-bit message" },
        { NULL, sizeof big, 1, "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0", "FIPS 180-2 one million 'a'" },
    };
    memset(big, 'a', sizeof big);
    for (size_t i = 0U; i < sizeof(v) / sizeof(v[0]); i++) {
        const uint8_t *m = v[i].big ? big : (const uint8_t *)v[i].m;
        uint8_t want[32], c[32], r[32];
        unhex(v[i].d, want, 32U);
        np_sha256(m, v[i].len, c);
        np_status_t rc = np_npps_sha256(m, v[i].len, r);
        CHECK(rc == NP_OK && memcmp(c, want, 32U) == 0 && memcmp(r, want, 32U) == 0, v[i].name);
    }
    /* Every length from 0 to 300 bytes, across the 55/56 and 63/64/65-byte
     * padding boundaries of several blocks, on a non-repeating pattern. */
    int same = 1;
    for (size_t len = 0U; len <= 300U; len++) {
        uint8_t m[300], c[32], r[32];
        for (size_t j = 0U; j < len; j++) m[j] = (uint8_t)(j * 131U + len);
        np_sha256(m, len, c);
        if (np_npps_sha256(m, len, r) != NP_OK || memcmp(c, r, 32U) != 0) {
            printf("  differ at length %zu\n", len);
            same = 0;
        }
    }
    CHECK(same, "np_sha256 and the core's SHA-256 agree on every length 0 to 300");
}

/* ── The RPMB key derivation's C entry, from C ───────────────────────────── */

static int32_t failing_aes(void *ctx, const uint8_t *in, uint8_t *out)
{
    (void)ctx; (void)in;
    memset(out, 0xEE, 16U);
    return -1;
}

static int32_t counting_aes(void *ctx, const uint8_t *in, uint8_t *out)
{
    (*(unsigned *)ctx)++;
    memcpy(out, in, 16U);
    return 0;
}

/* @verifies REQ-RPMBK-07#c,d */
static void test_kdf_entry_refuses_and_wipes(void)
{
    uint8_t cid[16], key[32], zero[32] = {0};
    unsigned calls = 0U;
    for (size_t i = 0U; i < sizeof cid; i++) cid[i] = (uint8_t)(0x10U + i);

    memset(key, 0xA5, sizeof key);
    CHECK(np_rpmb_key_derive(failing_aes, NULL, cid, key) == NP_ERR_ROLLBACK_STORE &&
          memcmp(key, zero, 32U) == 0, "a failing block operation: error, key wiped");
    memset(key, 0xA5, sizeof key);
    CHECK(np_rpmb_key_derive(NULL, NULL, cid, key) == NP_ERR_ROLLBACK_STORE &&
          memcmp(key, zero, 32U) == 0, "no block operation: error, key wiped");
    memset(key, 0xA5, sizeof key);
    CHECK(np_rpmb_key_derive(counting_aes, &calls, NULL, key) == NP_ERR_ROLLBACK_STORE &&
          memcmp(key, zero, 32U) == 0, "no CID: error, key wiped");
    memset(cid, 0x00, sizeof cid);
    memset(key, 0xA5, sizeof key);
    CHECK(np_rpmb_key_derive(counting_aes, &calls, cid, key) == NP_ERR_ROLLBACK_STORE &&
          memcmp(key, zero, 32U) == 0, "an all-zero CID: error, key wiped");
    memset(cid, 0xFF, sizeof cid);
    memset(key, 0xA5, sizeof key);
    CHECK(np_rpmb_key_derive(counting_aes, &calls, cid, key) == NP_ERR_ROLLBACK_STORE &&
          memcmp(key, zero, 32U) == 0, "an all-one CID: error, key wiped");
    CHECK(calls == 0U, "the hidden key is never used for a refused CID");
}

int main(void)
{
    test_seam_matches_rfc4231();
    test_seam_refuses_and_writes_no_mac();
    test_c_sha256_pinned_to_core_sha256();
    test_kdf_entry_refuses_and_wipes();
    printf("\n%s (%d failure%s)\n", g_fail ? "FAILED" : "PASSED", g_fail, g_fail == 1 ? "" : "s");
    return g_fail ? 1 : 0;
}
