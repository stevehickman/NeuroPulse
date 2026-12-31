/*
 * np_app_key_tests — the hub application's own hardware key (REQ-FWHUB-149 (b), (c); NP-FW-NVRAM-001 §3.6; OI-PRIV-127)
 *
 * The real np_rpmb_key_n6.c and np_rpmb_key_saes.c as the application builds them (NP_KEY_APPLICATION), and the real
 * derivation in common/npps-boot, on the register model the RPMB key's tests use.  What the shared binding refuses is
 * tested there, error by error; here, that the application's key comes from the level the bootloader leaves and no other,
 * and that nothing is left behind.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "np_app_key.h"
#include "np_key_regs_model.h"

static int g_fail;
#define CHECK(c, m) do { if (c) { printf("PASS: %s\n", m); } else { printf("FAIL: %s (%s:%d)\n", m, __FILE__, __LINE__); g_fail++; } } while (0)

static void app_reset(void)
{
    model_reset();
    M.hdplsr = 0xFFFFFF00U | LEVEL[NP_APP_KEY_HDPL];
}

static bool refused(void)
{
    uint8_t key[32];
    memset(key, 0xA5, sizeof key);
    if (np_app_key_retained(key) == NP_OK) return false;
    for (unsigned i = 0U; i < 32U; i++) if (key[i] != 0U) return false;
    return (M.key[0] >> 28) != 0xDU;
}

/* @verifies REQ-FWHUB-149#b */
static void test_one_key_per_helmet(void)
{
    uint8_t a[32], b[32];
    app_reset();
    CHECK(np_app_key_retained(a) == NP_OK && np_app_key_retained(b) == NP_OK && memcmp(a, b, 32U) == 0,
          "the level the bootloader leaves gives a key, and the same one again");
    CHECK(M.dhuk_loads == 2U && M.key[0] == 0U && !M.keyvalid, "from the hidden key, and nothing is left in the engine");
    CHECK(M.seals == 0U, "and the level is not touched");
    app_reset(); M.cid_fails = true;
    CHECK(np_app_key_retained(b) == NP_OK && memcmp(a, b, 32U) == 0, "the storage chip has no part in it");
    CHECK(np_app_key_retained(NULL) != NP_OK, "a null buffer is an error, not a crash");
}

/* @verifies REQ-FWHUB-149#b,c */
static void test_no_other_level(void)
{
    bool ok = true;
    for (unsigned l = 0U; l < 4U; l++) {
        if (l == NP_APP_KEY_HDPL) continue;
        app_reset(); M.hdplsr = LEVEL[l];
        ok = ok && refused() && M.dhuk_loads == 0U;
    }
    CHECK(ok, "at any other level, the bootloader's included, the hidden key is not loaded");
}

/* @verifies REQ-FWHUB-149#c */
static void test_a_doubt_gives_no_key(void)
{
    app_reset(); M.bsec_sr = (0x16UL << 26) | 2U; CHECK(refused() && M.dhuk_loads == 0U, "an open part");
    app_reset(); M.bsec_sr = 0x0DUL << 26;        CHECK(refused() && M.dhuk_loads == 0U, "a hidden key that is not valid");
    app_reset(); M.lockr = 4U;                    CHECK(refused() && M.dhuk_loads == 0U, "or is locked");
    app_reset(); M.epochsel = 1U;                 CHECK(refused() && M.dhuk_loads == 0U, "the other epoch");
    app_reset(); M.trng_fails = true;             CHECK(refused() && M.blocks == 0U, "no random generator");
    app_reset(); M.swapped = true;                CHECK(refused() && M.dhuk_loads == 0U, "an engine that fails its self-test");
    app_reset(); M.key_error_at_block = 3U;       CHECK(refused(), "a key error part way");
}

int main(void)
{
    test_one_key_per_helmet();
    test_no_other_level();
    test_a_doubt_gives_no_key();
    printf("%s: %d failure(s)\n", g_fail ? "FAILED" : "PASSED", g_fail);
    return g_fail ? 1 : 0;
}
