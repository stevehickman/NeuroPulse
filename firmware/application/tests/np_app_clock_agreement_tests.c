/*
 * NeurOne SW-02 — Core Clock Agreement Host Tests
 * Document: NP-SW-CI-001 §4.11 (OI-SWCI-41), §4.16
 *
 * configCPU_CLOCK_HZ (FreeRTOSConfig.h) is the unit every FreeRTOS interval in
 * the image is measured in, because the port computes the SysTick reload from
 * it.  Today it is a PLACEHOLDER: HSI_VALUE, the internal oscillator as ST's
 * system_stm32n6xx_s.c gives it.  The operating frequency is not chosen.
 *
 * A core clock that differs does not fault, hang or assert.  It rescales every
 * tick, every timeout and the NP_SAFETY_HEARTBEAT_MS beat by one ratio, so
 * nothing in the system has a correct interval to compare itself with.  This
 * suite computes that rescaling, both ways, and shows that the safety MCU's
 * watchdog does not catch it.  That is why np_app_main.c reads the clock back and
 * halts, and the last test checks that it still does.
 *
 * It does not prove what the part runs at.  A host has no RCC; that is checked on
 * the device, in main().
 *
 * Return convention: 0 = PASS, non-zero = failure count.
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "np_test_strip_code.h"   /* strip_to_code() — shared with §4.14 */

/*
 * FreeRTOSConfig.h is included rather than text-parsed, deliberately.
 * configCPU_CLOCK_HZ is defined TWICE in that file — once for the POSIX host
 * smoke test and once for the target — so a text probe would have to decide
 * which branch it was looking at, and would be reading the preprocessor's job
 * out of its hands.  Including it with NP_FREERTOS_POSIX_HOST undefined makes
 * the compiler resolve the branch, which is the same mechanism the target build
 * uses and therefore cannot disagree with it.
 *
 * Two names the config uses must exist first.  They are FreeRTOS kernel types,
 * and pulling in the kernel headers for two tokens would drag the whole port
 * into a host test that has no scheduler in it.  The TickType_t width is not
 * guessed: TICK_TYPE_WIDTH_32_BITS is given the value the kernel gives it, and
 * the first test case asserts the config actually selects it — so if the
 * configuration ever moved to a 16- or 64-bit tick, this file fails rather than
 * quietly computing with the wrong type.
 */
typedef uint32_t TickType_t;
#define TICK_TYPE_WIDTH_16_BITS  0
#define TICK_TYPE_WIDTH_32_BITS  1
#define TICK_TYPE_WIDTH_64_BITS  2

#include "FreeRTOSConfig.h"       /* configCPU_CLOCK_HZ, configTICK_RATE_HZ    */
#include "np_hub_config.h"        /* NP_SAFETY_HEARTBEAT_MS, _WATCHDOG_MS      */

#ifndef NP_APP_MAIN_C_PATH
#error "NP_APP_MAIN_C_PATH must be defined by the build"
#endif
#ifndef NP_ST_SYSTEM_C_PATH
#error "NP_ST_SYSTEM_C_PATH must be defined by the build"
#endif

static int g_fail_count = 0;

#define ASSERT(cond, msg)                                            \
    do {                                                             \
        if (!(cond)) {                                               \
            printf("FAIL [%s:%d] %s\n", __func__, __LINE__, (msg));  \
            g_fail_count++;                                          \
        }                                                            \
    } while (0)

/* SysTick's LOAD register is 24 bits wide on every Cortex-M. */
#define SYSTICK_LOAD_MAX  0x00FFFFFFUL

/* Read `#define <name> <decimal>UL` from ST's system file, where these are
 * private to the .c and so cannot be included. */
static uint32_t st_define(const char *name)
{
    char          line[512];
    char          key[64];
    unsigned long v = 0UL;
    FILE         *f = fopen(NP_ST_SYSTEM_C_PATH, "rb");

    if (f == NULL) {
        printf("FAIL [%s] cannot open %s\n", __func__, NP_ST_SYSTEM_C_PATH);
        g_fail_count++;
        return 0U;
    }
    while (fgets(line, (int)sizeof(line), f) != NULL) {
        if (sscanf(line, " #define %63s %luUL", key, &v) == 2 && strcmp(key, name) == 0) {
            fclose(f);
            return (uint32_t)v;
        }
    }
    fclose(f);
    printf("FAIL [%s] ST's system file does not define %s\n", __func__, name);
    g_fail_count++;
    return 0U;
}

/* ── 1. The configuration this file computes against ─────────────────────── */
/* @verifies REQ-SW02-05 */
static void test_declared_constants(void)
{
    ASSERT(configTICK_TYPE_WIDTH_IN_BITS == TICK_TYPE_WIDTH_32_BITS,
           "FreeRTOSConfig.h no longer selects a 32-bit tick; the TickType_t "
           "typedef at the top of this file is then wrong");

    ASSERT(configCPU_CLOCK_HZ == st_define("HSI_VALUE"),
           "configCPU_CLOCK_HZ is no longer ST's HSI_VALUE. If the operating "
           "frequency has been chosen, replace this with the figure and its "
           "source, and update NP-SW-CI-001 §4.16 with it");

    ASSERT(configTICK_RATE_HZ == 1000U,
           "configTICK_RATE_HZ moved; the arithmetic below assumes a 1 ms tick");
}

/* ── 2. SysTick can express the configured tick ──────────────────────────────
 * The reload register is 24 bits.  A value that overflows it does not fail: the
 * port writes the low bits and the system ticks at a rate nobody chose. */
/* @verifies REQ-SW02-05 */
static void test_systick_reload_is_representable(void)
{
    ASSERT((configCPU_CLOCK_HZ % configTICK_RATE_HZ) == 0UL,
           "configCPU_CLOCK_HZ is not a multiple of configTICK_RATE_HZ; the "
           "port drops the remainder and the tick drifts");
    ASSERT((configCPU_CLOCK_HZ / configTICK_RATE_HZ) - 1UL <= SYSTICK_LOAD_MAX,
           "the SysTick reload does not fit the 24-bit LOAD register");
}

/* What an interval of `ms` on the hub really lasts, in us, with the core at `hz`. */
static uint64_t actual_us(uint32_t ms, uint32_t hz)
{
    return ((uint64_t)ms * 1000ULL * (uint64_t)configCPU_CLOCK_HZ) / (uint64_t)hz;
}

/* ── 3. A slower core: the heartbeat is late, and the watchdog does not see it ─
 * The example is the external oscillator at ST's default, 48 MHz. */
/* @verifies REQ-SW02-05 */
static void test_slow_core_delays_the_heartbeat_silently(void)
{
    uint32_t hz = st_define("HSE_VALUE");
    if (hz == 0U) return;

    uint64_t beat = actual_us(NP_SAFETY_HEARTBEAT_MS, hz);

    ASSERT(beat > (uint64_t)NP_SAFETY_HEARTBEAT_MS * 1000ULL,
           "this test's premise has changed: HSE_VALUE is not below "
           "configCPU_CLOCK_HZ");
    ASSERT(beat < (uint64_t)NP_SAFETY_WATCHDOG_MS * 1000ULL,
           "this test's premise has changed: the late heartbeat now exceeds the "
           "watchdog, so the error would announce itself");
    printf("      core at %lu Hz: a %u ms heartbeat takes %llu us (watchdog %u ms, not tripped)\n",
           (unsigned long)hz, (unsigned)NP_SAFETY_HEARTBEAT_MS,
           (unsigned long long)beat, (unsigned)NP_SAFETY_WATCHDOG_MS);
}

/* ── 4. A faster core: the hub's waits end early, and nothing sees that either ─
 * The likelier case, because the boot ROM may hand over on a PLL.  The example is
 * twice the configured clock.  The safety MCU keeps its own time, so its lockout
 * holds; the hub's copy of it does not. */
/* @verifies REQ-SW02-05 */
static void test_fast_core_shortens_the_lockout_silently(void)
{
    uint32_t hz = 2U * (uint32_t)configCPU_CLOCK_HZ;

    ASSERT(actual_us(NP_SAFETY_HEARTBEAT_MS, hz) < (uint64_t)NP_SAFETY_WATCHDOG_MS * 1000ULL,
           "an early heartbeat tripped the watchdog, which it cannot do");
    ASSERT(actual_us(NP_CARDIAC_LOCKOUT_MS, hz) == (uint64_t)NP_CARDIAC_LOCKOUT_MS * 500ULL,
           "at twice the clock the hub's cardiac lockout is not half as long");
    printf("      core at %lu Hz: the hub's %u ms cardiac lockout ends after %llu ms\n",
           (unsigned long)hz, (unsigned)NP_CARDIAC_LOCKOUT_MS,
           (unsigned long long)(actual_us(NP_CARDIAC_LOCKOUT_MS, hz) / 1000ULL));
}

/* ── 5. The boot path still contains the check ───────────────────────────────
 *
 * A probe of np_app_main.c's CODE, and the emphasis is not decoration: the
 * first version of this case searched the file as raw text and passed against a
 * boot path with the check deleted, because np_app_main.c EXPLAINS the check at
 * length in its header comment and every token the probe looked for was sitting
 * in the prose.  It was caught by mutating the file it reads.  That is the same
 * defect np_bootloader_app_image_tests records for the linker scripts, and the
 * same fix: strip what the compiler would strip before looking.
 *
 * Comments and string literals are both removed — a string is as good a hiding
 * place for a token as a comment, and this file's own build note is a long
 * string sitting in the middle of the code.
 *
 * Its limits are worth stating plainly even so.  It proves the tokens appear in
 * code, and that the clock call precedes the handover to np_hub_control_app_main().
 * It does not prove they are reachable or correctly wired to each other; nothing
 * on a host can.  The cross-build cannot supply it either — --whole-archive puts
 * np_platform_clock_init() in the image whether or not anything calls it, so the
 * ELF is not evidence that main() calls it.
 *
 * What it does buy is that the claim in NP-SW-CI-001 §4.11 and the claim in the
 * code cannot drift apart unnoticed: deleting the check while leaving the
 * document asserting it now fails a test rather than passing in silence.
 */

/* strip_to_code() lives in np_test_strip_code.h — extracted at §4.14 when a
 * second suite in this directory needed the same probe, rather than copied.
 * Its limits, and the mutation that proved the raw-text version useless, are
 * recorded there. */

/* @verifies REQ-SW02-05 */
static void test_boot_path_verifies_the_clock(void)
{
    static char raw[512U * 1024U];
    static char code[512U * 1024U];

    FILE *f = fopen(NP_APP_MAIN_C_PATH, "rb");
    if (f == NULL) {
        printf("FAIL [%s] cannot open %s\n", __func__, NP_APP_MAIN_C_PATH);
        g_fail_count++;
        return;
    }
    size_t n = fread(raw, 1U, sizeof(raw) - 1U, f);
    int truncated = (feof(f) == 0);
    fclose(f);
    raw[n] = '\0';

    if (truncated) {
        printf("FAIL [%s] %s larger than %u bytes — the probe would read a "
               "prefix and could miss the check\n",
               __func__, NP_APP_MAIN_C_PATH, (unsigned)sizeof(raw));
        g_fail_count++;
        return;
    }

    strip_to_code(raw, n, code);

    const char *clock_init = strstr(code, "np_platform_clock_init(");
    const char *core_upd   = strstr(code, "SystemCoreClockUpdate(");
    const char *cfg_hz     = strstr(code, "configCPU_CLOCK_HZ");
    const char *measured   = strstr(code, "SystemCoreClock != configCPU_CLOCK_HZ");
    const char *handover   = strstr(code, "np_hub_control_app_main(");

    ASSERT(clock_init != NULL,
           "np_app_main.c no longer calls np_platform_clock_init() in code; "
           "the boot path has no clock configuration step at all");
    ASSERT(core_upd != NULL,
           "np_app_main.c no longer calls SystemCoreClockUpdate() in code; the "
           "clock would be taken on the driver's word instead of read from the "
           "RCC");
    ASSERT(cfg_hz != NULL,
           "np_app_main.c no longer compares anything against "
           "configCPU_CLOCK_HZ; the established clock is unverified");
    ASSERT(measured != NULL && core_upd != NULL && core_upd < measured,
           "np_app_main.c does not compare SystemCoreClock with "
           "configCPU_CLOCK_HZ after SystemCoreClockUpdate(). SystemCoreClock "
           "starts at HSI_VALUE, which is configCPU_CLOCK_HZ today, so a "
           "comparison before the update passes without looking at the part");
    ASSERT(handover != NULL,
           "np_app_main.c no longer calls np_hub_control_app_main(); this probe "
           "is anchored to a boot path that no longer exists");

    if (clock_init != NULL && core_upd != NULL && cfg_hz != NULL && handover != NULL) {
        ASSERT(clock_init < core_upd,
               "the clock is read back before it is configured");
        ASSERT(core_upd < handover && cfg_hz < handover,
               "the clock check runs AFTER control is handed to "
               "np_hub_control_app_main(); by then the tasks that depend on the "
               "tick have already been created");
    }
}

int main(void)
{
    printf("np_app_clock_agreement_tests (NP-SW-CI-001 §4.11, §4.16, OI-SWCI-41)\n");

    test_declared_constants();
    test_systick_reload_is_representable();
    test_slow_core_delays_the_heartbeat_silently();
    test_fast_core_shortens_the_lockout_silently();
    test_boot_path_verifies_the_clock();

    if (g_fail_count == 0) {
        printf("PASS: core clock declarations agree with the boot-path check\n");
    } else {
        printf("FAILED: %d assertion(s)\n", g_fail_count);
    }
    return g_fail_count;
}
