/*
 * NeurOne SW-02 — L1 Cache State Agreement Host Tests
 * Document: NP-SW-CI-001 §4.14 (closes OI-SWCI-45), §4.16
 *
 * np_app_cache.h states the cache state the image runs with: I-cache on, D-cache
 * off.  This suite compares that with the code that brings it about:
 *
 *   system_stm32n6xx_s.c   ST's SystemInit(), which must touch neither cache
 *   np_app_cache.c         which must refuse a D-cache that is on, and turn the
 *                          I-cache on
 *   np_app_main.c          which must do that before anything else
 *
 * On the RT1062 four documents described a D-cache nothing had ever turned on,
 * because nothing compared the claim with the code (§4.14.1).
 *
 * It does not prove what the running part has enabled: np_app_cache_init() reads
 * SCB->CCR on the device, and a CI step reads the linked image.
 *
 * Return convention: 0 = PASS, non-zero = failure count.
 */

#include <stdio.h>
#include <string.h>

#include "np_app_cache.h"          /* the decision, as the image sees it */
#include "np_test_strip_code.h"    /* strip_to_code() */

#if !defined(NP_APP_MAIN_C_PATH) || !defined(NP_APP_CACHE_C_PATH) || \
    !defined(NP_ST_SYSTEM_C_PATH) || !defined(NP_ST_STARTUP_S_PATH)
#error "the four probe paths must be defined by the build"
#endif

static int g_fail_count = 0;

#define ASSERT(cond, msg)                                            \
    do {                                                             \
        if (!(cond)) {                                               \
            printf("FAIL [%s:%d] %s\n", __func__, __LINE__, (msg));  \
            g_fail_count++;                                          \
        }                                                            \
    } while (0)

/*
 * Read a whole file.  Returns NULL and counts a failure on any short read, so a
 * probe can never report "token absent" because it only saw a prefix — the
 * failure mode that would turn every case below into a silent pass.
 */
static char *slurp(const char *path, char *buf, size_t cap, const char *who)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        printf("FAIL [%s] cannot open %s\n", who, path);
        g_fail_count++;
        return NULL;
    }
    size_t n = fread(buf, 1U, cap - 1U, f);
    int    truncated = (feof(f) == 0);
    fclose(f);
    buf[n] = '\0';

    if (truncated) {
        printf("FAIL [%s] %s is larger than %u bytes — the probe would read a "
               "prefix and could miss what it is looking for\n",
               who, path, (unsigned)cap);
        g_fail_count++;
        return NULL;
    }
    return buf;
}

static char g_raw[1024U * 1024U];
static char g_code[1024U * 1024U];

/* ── 1. The decision, pinned ─────────────────────────────────────────────────
 *
 * Not a tautology over the header it includes: these two values are what every
 * other case here, np_app_cache_init() on the device, and the CI census
 * over the image are all written against.  Changing either is a design event
 * (§4.14.3 names the four things it has to come with), so it stops here and is
 * looked at rather than being silently re-derived.
 */
/* @verifies REQ-SW02-05 */
static void test_declared_state(void)
{
    ASSERT(NP_SW02_DCACHE_ENABLED == 0,
           "NP_SW02_DCACHE_ENABLED is no longer 0. Enabling the D-cache needs "
           "MPU region attributes, DMA cache maintenance, a handover contract "
           "(OI-SWCI-15) and a board to measure on — see NP-SW-CI-001 §4.14.3 "
           "and update this suite, the CI census and the record together");

    ASSERT(NP_SW02_ICACHE_ENABLED == 1,
           "NP_SW02_ICACHE_ENABLED is no longer 1. np_app_cache_init() turns the "
           "I-cache on and would then halt every boot");
}

/* ── 2. ST's SystemInit() touches neither cache ──────────────────────────── */
/* @verifies REQ-SW02-05 */
static void test_system_init_touches_no_cache(void)
{
    if (slurp(NP_ST_SYSTEM_C_PATH, g_raw, sizeof(g_raw), __func__) == NULL) {
        return;
    }
    strip_to_code(g_raw, strlen(g_raw), g_code);

    ASSERT(strstr(g_code, "void SystemInit(void)") != NULL,
           "ST's system file has no SystemInit() — this probe is reading the "
           "wrong file");
    ASSERT(strstr(g_code, "SCB_EnableDCache") == NULL && strstr(g_code, "CCR_DC") == NULL,
           "ST's SystemInit() now touches the D-cache. The image has no MPU "
           "configuration and no cache maintenance (§4.14.3)");
    ASSERT(strstr(g_code, "SCB_EnableICache") == NULL && strstr(g_code, "CCR_IC") == NULL,
           "ST's SystemInit() now touches the I-cache; np_app_cache.h says "
           "np_app_cache_init() is what turns it on");
}

/* ── 3. np_app_cache.c refuses the D-cache before it changes anything ────── */
/* @verifies REQ-SW02-05 */
static void test_cache_init_refuses_dcache_then_enables_icache(void)
{
    if (slurp(NP_APP_CACHE_C_PATH, g_raw, sizeof(g_raw), __func__) == NULL) {
        return;
    }
    strip_to_code(g_raw, strlen(g_raw), g_code);

    const char *dc_read = strstr(g_code, "SCB_CCR_DC_Msk");
    const char *ic_on   = strstr(g_code, "SCB_EnableICache(");
    const char *ic_read = strstr(g_code, "SCB_CCR_IC_Msk");

    ASSERT(dc_read != NULL && ic_on != NULL && ic_read != NULL,
           "np_app_cache_init() no longer reads both cache bits and enables the "
           "I-cache");
    if (dc_read != NULL && ic_on != NULL && ic_read != NULL) {
        ASSERT(dc_read < ic_on && ic_on < ic_read,
               "np_app_cache_init() must check the D-cache, then enable the "
               "I-cache, then check it, in that order");
    }
    ASSERT(strstr(g_code, "SCB_DisableDCache") == NULL,
           "np_app_cache_init() now turns the D-cache off. That hides a boot "
           "loader that left it on, whose copy of this image may not have "
           "reached RAM (np_app_cache.h)");
    ASSERT(strstr(g_code, "SCB_EnableDCache") == NULL,
           "np_app_cache_init() enables the D-cache (§4.14.3)");
}

/* ── 4. ST's startup clears one region, and it is not .dtcm_bss ────────────── */
/* @verifies REQ-SW02-05 */
static void test_startup_clears_only_bss(void)
{
    if (slurp(NP_ST_STARTUP_S_PATH, g_raw, sizeof(g_raw), __func__) == NULL) {
        return;
    }
    ASSERT(strstr(g_raw, "ldr r2, =_sbss") != NULL && strstr(g_raw, "ldr r4, =_ebss") != NULL,
           "ST's startup no longer clears _sbss.._ebss, which .bss relies on");
    ASSERT(strstr(g_raw, "dtcm") == NULL,
           "ST's startup now names a DTCM region; np_app_dtcm.c says clearing "
           ".dtcm_bss is this image's job");
}

/* ── 5. The boot path still checks the state ─────────────────────────────────
 *
 * A probe of np_app_main.c's CODE, for the same reason the clock suite probes
 * code: this file's own header comment names every symbol below.
 *
 * Its limits are the clock suite's limits.  It proves the call appears in code
 * and where it appears relative to the rest of the boot sequence; it does not
 * prove reachability, and the cross-build cannot supply that either, because
 * --whole-archive puts symbols in the image whether or not anything calls them.
 * What it buys is that deleting the check while leaving §4.14 asserting it
 * fails a test instead of passing in silence.
 */
/* @verifies REQ-SW02-05 */
static void test_boot_path_checks_the_cache_state(void)
{
    if (slurp(NP_APP_MAIN_C_PATH, g_raw, sizeof(g_raw), __func__) == NULL) {
        return;
    }
    strip_to_code(g_raw, strlen(g_raw), g_code);

    const char *cache_chk = strstr(g_code, "np_app_cache_init(");
    const char *dtcm_clr  = strstr(g_code, "np_app_dtcm_bss_clear(");
    const char *clock     = strstr(g_code, "np_platform_clock_init(");
    const char *handover  = strstr(g_code, "np_hub_control_app_main(");

    ASSERT(cache_chk != NULL,
           "np_app_main.c no longer calls np_app_cache_init() in code; "
           "the L1 cache state the image is built for is unverified and "
           "NP-SW-CI-001 §4.14 is asserting a check that is not there");
    ASSERT(dtcm_clr != NULL,
           "np_app_main.c no longer calls np_app_dtcm_bss_clear(); this probe "
           "is anchored to a boot path that no longer exists");
    ASSERT(clock != NULL && handover != NULL,
           "np_app_main.c no longer contains the clock step or the handover; "
           "this probe is anchored to a boot path that no longer exists");

    if (cache_chk != NULL && dtcm_clr != NULL && clock != NULL && handover != NULL) {
        ASSERT(cache_chk < dtcm_clr,
               "the cache-state check no longer precedes the .dtcm_bss clear — "
               "the image would make its first bulk write under a memory model "
               "it has not checked (§4.14.5)");
        ASSERT(cache_chk < clock && cache_chk < handover,
               "the cache-state check runs after the clock step or after control "
               "is handed to np_hub_control_app_main()");
    }
}

int main(void)
{
    printf("np_app_cache_agreement_tests (NP-SW-CI-001 §4.14, OI-SWCI-45)\n");

    test_declared_state();
    test_system_init_touches_no_cache();
    test_cache_init_refuses_dcache_then_enables_icache();
    test_startup_clears_only_bss();
    test_boot_path_checks_the_cache_state();

    if (g_fail_count == 0) {
        printf("PASS: the declared L1 cache state, ST's startup and the boot path agree\n");
    } else {
        printf("FAILED: %d assertion(s)\n", g_fail_count);
    }
    return g_fail_count;
}
