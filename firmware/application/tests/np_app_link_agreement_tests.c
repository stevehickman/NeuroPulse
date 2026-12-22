/*
 * NeurOne SW-02 — Linker Script Agreement Host Tests
 * Document: NP-SW-CI-001 §4.8, §4.10, §4.12, §4.13, §4.16
 *
 * A GNU ld script cannot include a C header or another script, so a linker
 * script's addresses are always a second statement of something else.  Both
 * copies link cleanly when they disagree, and the fault appears on the device.
 * This suite is what fails instead.
 *
 * ── The application (STM32N657) ──────────────────────────────────────────────
 *
 *   app_stm32n657.ld  against  firmware/vendor/stm32n6/Include/stm32n657xx.h
 *
 * ── The bootloader (still i.MX RT1062) ───────────────────────────────────────
 *
 *   bootloader_imxrt1062.ld  against  np_config.h, which np_flexram.c programs
 *
 * ── The comparison that is missing, and what brings it back ─────────────────
 *
 * The boot loader copies the application to an address, and the application is
 * linked for an address.  Until 2026-12-22 this suite compared the two.  They are
 * now for different chips, so there is nothing to compare, and
 * test_bootloader_is_still_the_rt1062_one fails the moment that stops being true.
 *
 * It does not prove where the linked ELF lands: the script's own ASSERTs and the
 * CI steps on the image do.
 *
 * Return convention: 0 = PASS, non-zero = failure count.
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* The bootloader's hardware configuration — the SAME header
 * np_flexram_apply_partition() programs the RT1062 from.  It contributes only
 * #defines here; nothing in it is dereferenced.  NP-SW-CI-001 §4.10. */
#include "np_config.h"
#include "../../common/tests/np_ld_script_limits.h"

#ifndef NP_BOOTLOADER_LD_PATH
#error "NP_BOOTLOADER_LD_PATH must be defined by the build"
#endif
#ifndef NP_APPLICATION_LD_PATH
#error "NP_APPLICATION_LD_PATH must be defined by the build"
#endif
#ifndef NP_ST_DEVICE_H_PATH
#error "NP_ST_DEVICE_H_PATH must be defined by the build"
#endif

static int g_fail_count = 0;

#define ASSERT(cond, msg)                                            \
    do {                                                             \
        if (!(cond)) {                                               \
            printf("FAIL [%s:%d] %s\n", __func__, __LINE__, (msg));  \
            g_fail_count++;                                          \
        }                                                            \
    } while (0)

/* ── Linker script reader ─────────────────────────────────────────────────────
 *
 * Comment-stripped before parsing, for the reason np_bootloader_app_image_tests
 * records: both of these scripts EXPLAIN the arithmetic in their comments, so a
 * bare text probe would happily match the prose describing a number rather than
 * the assignment that sets it.  Comment bytes become spaces so nothing on
 * either side is joined into one token.
 */

typedef struct {
    char        text[LD_MAX_BYTES];   /* comment-stripped */
    const char *path;
} ld_script_t;

static ld_script_t g_boot;
static ld_script_t g_app;

static int ld_load(ld_script_t *s, const char *path)
{
    static char raw[LD_MAX_BYTES];

    s->path = path;

    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        printf("FAIL [%s] cannot open %s\n", __func__, path);
        g_fail_count++;
        return -1;
    }

    size_t n = fread(raw, 1U, sizeof(raw) - 1U, f);
    int truncated = (feof(f) == 0);
    fclose(f);
    raw[n] = '\0';

    if (truncated) {
        printf("FAIL [%s] %s larger than %u bytes — the parser would read a "
               "prefix and could miss an assignment\n",
               __func__, path, (unsigned)sizeof(raw));
        g_fail_count++;
        return -1;
    }

    int    in_comment = 0;
    size_t out = 0U;
    for (size_t i = 0U; i < n; i++) {
        if (!in_comment && raw[i] == '/' && i + 1U < n && raw[i + 1U] == '*') {
            in_comment = 1;
            s->text[out++] = ' ';
            s->text[out++] = ' ';
            i++;
            continue;
        }
        if (in_comment && raw[i] == '*' && i + 1U < n && raw[i + 1U] == '/') {
            in_comment = 0;
            s->text[out++] = ' ';
            s->text[out++] = ' ';
            i++;
            continue;
        }
        s->text[out++] = in_comment ? ((raw[i] == '\n') ? '\n' : ' ') : raw[i];
    }
    s->text[out] = '\0';

    if (in_comment != 0) {
        printf("FAIL [%s] unterminated block comment in %s\n", __func__, path);
        g_fail_count++;
        return -1;
    }
    return 0;
}

static const char *skip_ws(const char *p)
{
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    return p;
}

static int is_ident_char(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
           (c >= '0' && c <= '9') || c == '_';
}

/* Parse an ld numeric literal: 0x-hex, or decimal with an optional K/M suffix. */
static int parse_ld_number(const char *p, uint64_t *out, const char **end)
{
    uint64_t v = 0U;

    if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) {
        p += 2;
        if (!((*p >= '0' && *p <= '9') || (*p >= 'a' && *p <= 'f') ||
              (*p >= 'A' && *p <= 'F'))) {
            return -1;
        }
        while (1) {
            char c = *p;
            uint64_t d;
            if      (c >= '0' && c <= '9') d = (uint64_t)(c - '0');
            else if (c >= 'a' && c <= 'f') d = (uint64_t)(c - 'a') + 10U;
            else if (c >= 'A' && c <= 'F') d = (uint64_t)(c - 'A') + 10U;
            else break;
            v = (v * 16U) + d;
            p++;
        }
    } else if (*p >= '0' && *p <= '9') {
        while (*p >= '0' && *p <= '9') {
            v = (v * 10U) + (uint64_t)(*p - '0');
            p++;
        }
        if      (*p == 'K' || *p == 'k') { v *= 1024U;          p++; }
        else if (*p == 'M' || *p == 'm') { v *= 1024U * 1024U;  p++; }
    } else {
        return -1;
    }

    *out = v;
    if (end != NULL) *end = p;
    return 0;
}

/*
 * Find `<name>` used as an assignment target — the name, then whitespace, then
 * a single '='.  A non-identifier character is required before the name so
 * `_stack_size` cannot match inside a longer identifier and `NP_OCRAM_ORIGIN`
 * cannot be found by searching for `ORIGIN`.  Returns just past the '='.
 */
static const char *find_assignment(const ld_script_t *s, const char *name)
{
    size_t      nlen = strlen(name);
    const char *p    = s->text;

    while ((p = strstr(p, name)) != NULL) {
        int boundary_ok = (p == s->text) || !is_ident_char(p[-1]);
        const char *q = skip_ws(p + nlen);
        if (boundary_ok && !is_ident_char(*(p + nlen)) &&
            *q == '=' && q[1] != '=') {
            return q + 1;
        }
        p += nlen;
    }
    return NULL;
}

static int ld_value(const ld_script_t *s, const char *name, uint64_t *out)
{
    const char *rhs = find_assignment(s, name);
    if (rhs == NULL) {
        printf("FAIL [%s] no assignment to %s in %s\n", __func__, name, s->path);
        g_fail_count++;
        return -1;
    }
    if (parse_ld_number(skip_ws(rhs), out, NULL) != 0) {
        printf("FAIL [%s] %s in %s is not a numeric literal — this parser "
               "deliberately does not evaluate expressions\n",
               __func__, name, s->path);
        g_fail_count++;
        return -1;
    }
    return 0;
}

/*
 * Read `ORIGIN`/`LENGTH` from the MEMORY declaration of a named region: find
 * the region name, then the next `ORIGIN`/`LENGTH` after it.
 */
static const char *region_attr(const ld_script_t *s, const char *region,
                               const char *attr)
{
    const char *p = s->text;
    size_t      rlen = strlen(region);

    while ((p = strstr(p, region)) != NULL) {
        int boundary_ok = (p == s->text) || !is_ident_char(p[-1]);
        if (boundary_ok && !is_ident_char(*(p + rlen))) {
            /* A region declaration has a ':' before its ORIGIN.  Requiring one
             * rejects the uses of the same name inside ORIGIN(OCRAM). */
            const char *colon = strchr(p, ':');
            const char *found = strstr(p, attr);
            if (colon != NULL && found != NULL && colon < found) {
                const char *q = skip_ws(found + strlen(attr));
                if (*q == '=') return skip_ws(q + 1);
            }
        }
        p += rlen;
    }
    return NULL;
}

static int region_value(const ld_script_t *s, const char *region,
                        const char *attr, uint64_t *out)
{
    const char *rhs = region_attr(s, region, attr);
    if (rhs == NULL) {
        printf("FAIL [%s] no %s for region %s in %s\n",
               __func__, attr, region, s->path);
        g_fail_count++;
        return -1;
    }
    if (parse_ld_number(rhs, out, NULL) != 0) {
        printf("FAIL [%s] %s of %s in %s is not a numeric literal\n",
               __func__, attr, region, s->path);
        g_fail_count++;
        return -1;
    }
    return 0;
}

/*
 * Read `#define <name> <number>` from ST's device header.  Read as text because
 * the header includes the Cortex-M55 core header, which no host compiler takes.
 */
static int hdr_value(const char *name, uint64_t *out)
{
    static char line[1024];
    size_t      nlen = strlen(name);
    FILE       *f = fopen(NP_ST_DEVICE_H_PATH, "rb");

    if (f == NULL) {
        printf("FAIL [%s] cannot open %s\n", __func__, NP_ST_DEVICE_H_PATH);
        g_fail_count++;
        return -1;
    }
    while (fgets(line, (int)sizeof(line), f) != NULL) {
        if (strncmp(line, "#define", 7) != 0) continue;
        const char *p = skip_ws(line + 7);
        if (strncmp(p, name, nlen) != 0 || is_ident_char(p[nlen])) continue;
        fclose(f);
        if (parse_ld_number(skip_ws(p + nlen), out, NULL) == 0) return 0;
        printf("FAIL [%s] %s in stm32n657xx.h is not a number\n", __func__, name);
        g_fail_count++;
        return -1;
    }
    fclose(f);
    printf("FAIL [%s] stm32n657xx.h does not define %s\n", __func__, name);
    g_fail_count++;
    return -1;
}

/* ── Tests: the application ──────────────────────────────────────────────── */

/* The regions must be written in terms of the constants this suite checks.
 * Otherwise every numeric check could pass while the MEMORY block carried a
 * literal. */
/* @verifies REQ-SW02-05 */
static void test_app_regions_use_the_constants(void)
{
    struct { const char *region, *attr, *constant; } uses[] = {
        { "AXISRAM1", "ORIGIN", "NP_APP_IMAGE_ORIGIN" },
        { "AXISRAM1", "LENGTH", "NP_APP_IMAGE_LENGTH" },
        { "DTCM",     "ORIGIN", "NP_DTCM_ORIGIN"      },
        { "DTCM",     "LENGTH", "NP_DTCM_SIZE"        },
    };

    for (size_t i = 0U; i < sizeof(uses) / sizeof(uses[0]); i++) {
        const char *rhs = region_attr(&g_app, uses[i].region, uses[i].attr);
        size_t      n   = strlen(uses[i].constant);
        ASSERT(rhs != NULL && strncmp(rhs, uses[i].constant, n) == 0 &&
                   !is_ident_char(rhs[n]),
               "a region of the application script is not written in terms of "
               "the constant this suite checks");
        if (rhs == NULL) printf("       %s %s\n", uses[i].region, uses[i].attr);
    }
}

/*
 * The image region is AXISRAM1 above the FLEXRAM window, exactly.  Lower, and
 * enlarging a TCM would take memory from under the image; longer, and it would
 * run into AXISRAM2, where nothing says who owns what yet.
 */
/* @verifies REQ-SW02-05 */
static void test_image_region_is_axisram1_above_flexram(void)
{
    uint64_t base = 0U, size = 0U, flex = 0U, next = 0U, origin = 0U, length = 0U;

    if (hdr_value("SRAM1_AXI_BASE_S", &base) != 0) return;
    if (hdr_value("SRAM1_AXI_SIZE", &size) != 0) return;
    if (hdr_value("FLEXRAM_SIZE", &flex) != 0) return;
    if (hdr_value("SRAM2_AXI_BASE_S", &next) != 0) return;
    if (ld_value(&g_app, "NP_APP_IMAGE_ORIGIN", &origin) != 0) return;
    if (ld_value(&g_app, "NP_APP_IMAGE_LENGTH", &length) != 0) return;

    ASSERT(origin == base + flex,
           "NP_APP_IMAGE_ORIGIN is not SRAM1_AXI_BASE_S + FLEXRAM_SIZE");
    ASSERT(length == size - flex,
           "NP_APP_IMAGE_LENGTH is not SRAM1_AXI_SIZE - FLEXRAM_SIZE");
    ASSERT(origin + length == next,
           "the image region does not end where AXISRAM2 begins");
    ASSERT((origin % 1024U) == 0U,
           "the image base is not aligned to 1024 — SCB->VTOR ignores the low "
           "bits, so interrupts would use the wrong table");
}

/*
 * DTCM at its Secure alias and its reset size.  128 KiB needs no register write
 * (SYSCFG_CM55TCMCR reset value, RM0486 p. 812); a larger region would link and
 * then fault at the first access to memory that is not there.
 */
/* @verifies REQ-SW02-05 */
static void test_dtcm_is_the_reset_size_at_the_secure_alias(void)
{
    uint64_t base = 0U, origin = 0U, size = 0U, stack = 0U;

    if (hdr_value("DTCM_BASE_S", &base) != 0) return;
    if (ld_value(&g_app, "NP_DTCM_ORIGIN", &origin) != 0) return;
    if (ld_value(&g_app, "NP_DTCM_SIZE", &size) != 0) return;
    if (ld_value(&g_app, "NP_APP_STACK_SIZE", &stack) != 0) return;

    ASSERT(origin == base, "NP_DTCM_ORIGIN is not DTCM_BASE_S");
    ASSERT(size == 128U * 1024U,
           "NP_DTCM_SIZE is not the 128 KiB DTCM has after reset — a larger one "
           "exists only if SYSCFG_CM55TCMCR was written, once per power-on, and "
           "a reboot followed");
    ASSERT(stack < size, "the MSP stack does not fit in DTCM");
}

/*
 * .dtcm_bss is zero-initialised storage ST's startup does not clear.
 * np_app_dtcm_bss_clear() clears it in whole words between two symbols, so both
 * must exist and the script must assert their alignment.
 */
/* @verifies REQ-SW02-05 */
static void test_dtcm_bss_has_bounds_for_the_clear_function(void)
{
    ASSERT(strstr(g_app.text, "__dtcm_bss_start__ = .") != NULL &&
               strstr(g_app.text, "__dtcm_bss_end__ = .") != NULL,
           "the application script does not bound .dtcm_bss");
    ASSERT(strstr(g_app.text, "(__dtcm_bss_start__ % 8) == 0 && (__dtcm_bss_end__ % 8) == 0") != NULL,
           "the application script does not assert .dtcm_bss's alignment — a "
           "word loop could stop short of its end or run past it");
    ASSERT(strstr(g_app.text, "__dtcm_bss_end__ <= _sstack") != NULL,
           "the application script does not assert .dtcm_bss below the MSP "
           "stack, which is placed by address and so never reported as an overlap");
}

/* The names ST's startup file reads.  A missing one fails the link; this says
 * why they are there. */
/* @verifies REQ-SW02-05 */
static void test_script_provides_the_startup_symbols(void)
{
    static const char *const STARTUP_SYMBOLS[] = {
        "_sstack", "_estack", "_sidata", "_sdata", "_edata", "_sbss", "_ebss",
    };
    for (size_t i = 0U; i < sizeof(STARTUP_SYMBOLS) / sizeof(STARTUP_SYMBOLS[0]); i++) {
        ASSERT(find_assignment(&g_app, STARTUP_SYMBOLS[i]) != NULL,
               "the application script does not define a symbol that "
               "startup_stm32n657xx.s reads");
    }
    ASSERT(strstr(g_app.text, "SIZEOF(.preinit_array) + SIZEOF(.init_array) == 0") != NULL,
           "the application script does not assert that the image has no "
           "constructor — np_app_startup.c's __libc_init_array() runs none");
}

/*
 * §4.13: .lpsdr4 has an output section, is KEPT, and is asserted empty.  Without
 * the section it would be an orphan ld places silently; without KEEP() the
 * ASSERT could fire only once the buffer was used.
 */
/* @verifies REQ-SW02-05 */
static void test_lpsdr4_is_homed_kept_and_asserted_empty(void)
{
    ASSERT(strstr(g_app.text, "KEEP(*(.lpsdr4))") != NULL,
           "the application script does not KEEP .lpsdr4");
    ASSERT(strstr(g_app.text, "SIZEOF(.lpsdr4) == 0") != NULL,
           "the application script does not ASSERT .lpsdr4 empty — this device "
           "has no external RAM");
}

/* ── Tests: the two images ───────────────────────────────────────────────── */

/*
 * A reminder that fails, not a property anyone wants.  The bootloader's RAM is
 * the RT1062's OCRAM, so it cannot load this application.  When its port moves it
 * to an STM32N657 address, this test fails: delete it and put back the
 * comparison it stands in for (NP-SW-CI-001 §4.16) —
 *   the bootloader's staging address == NP_APP_IMAGE_ORIGIN, and
 *   its staging size                 == NP_APP_IMAGE_LENGTH.
 * That duplication once shipped an off-by-8-KiB (Defect C, §4.3).
 */
/* @verifies REQ-SW02-05 */
static void test_bootloader_is_still_the_rt1062_one(void)
{
    uint64_t boot_origin = 0U;

    if (region_value(&g_boot, "OCRAM", "ORIGIN", &boot_origin) != 0) return;
    ASSERT(boot_origin == 0x20200000U,
           "the bootloader is no longer linked for the i.MX RT1062: restore the "
           "comparison of its staging area with the application's image region "
           "and delete this test (NP-SW-CI-001 §4.16)");
}

/* ── Tests: the bootloader ───────────────────────────────────────────────── */

/*
 * The bootloader's own staging size must still be DERIVED, not a literal.  If
 * someone "simplifies" _app_staging_size to 440K, the test above keeps passing
 * and the derivation that makes the whole arrangement safe is gone.
 */
/* @verifies REQ-SW02-05 */
static void test_bootloader_staging_size_is_still_derived(void)
{
    const char *rhs = find_assignment(&g_boot, "_app_staging_size");

    ASSERT(rhs != NULL, "bootloader script has no _app_staging_size assignment");
    if (rhs == NULL) return;

    uint64_t literal = 0U;
    ASSERT(parse_ld_number(skip_ws(rhs), &literal, NULL) != 0,
           "_app_staging_size is a literal again — it must stay derived from "
           "LENGTH(OCRAM), _app_load_offset and _stack_size, which is the fix "
           "Defect C received");
}

/* The header's counts are what the DEVICE gets.  Anything the two linker
 * scripts assert is checked against this, never against each other only —
 * otherwise the scripts could agree with one another and disagree with the
 * silicon, which is the state OI-SWCI-39 was raised about. */
/* @verifies REQ-SW02-05 */
static void test_partition_is_self_consistent_in_the_header(void)
{
    ASSERT((uint64_t)NP_FLEXRAM_ITCM_BANKS + NP_FLEXRAM_DTCM_BANKS +
               NP_FLEXRAM_OCRAM_BANKS == (uint64_t)NP_FLEXRAM_BANK_COUNT,
           "np_config.h's FlexRAM bank counts do not sum to "
           "NP_FLEXRAM_BANK_COUNT — part of the array would be unassigned");

    ASSERT(NP_FLEXRAM_DTCM_BANKS > 0U,
           "np_config.h assigns no DTCM banks — the application's .data and "
           "MSP stack would have nowhere to live, and its Reset_Handler "
           "touches both before its first C statement");

    ASSERT((uint64_t)NP_DTCM_SIZE ==
               (uint64_t)NP_FLEXRAM_DTCM_BANKS * NP_FLEXRAM_BANK_SIZE,
           "NP_DTCM_SIZE is not NP_FLEXRAM_DTCM_BANKS banks — the derived "
           "size has been overridden with a literal");

    ASSERT((uint64_t)NP_ITCM_SIZE ==
               (uint64_t)NP_FLEXRAM_ITCM_BANKS * NP_FLEXRAM_BANK_SIZE,
           "NP_ITCM_SIZE is not NP_FLEXRAM_ITCM_BANKS banks");
}

/*
 * The bootloader script's OCRAM region is the DEDICATED OCRAM2 array, and this
 * is the test that keeps that true.  OCRAM2 ends exactly where the FlexRAM
 * OCRAM aperture begins, so as long as the partition assigns FlexRAM zero OCRAM
 * banks, the region below is the whole of OCRAM and its LENGTH is exact.
 * Assign one bank and it silently stops being — the aperture goes live, the
 * "512 KiB" becomes a description of a prefix, and nothing else in the build
 * would notice.
 */
/* @verifies REQ-SW02-05 */
static void test_bootloader_ocram_is_the_dedicated_ocram2(void)
{
    uint64_t boot_origin = 0U;
    uint64_t boot_len    = 0U;

    if (region_value(&g_boot, "OCRAM", "ORIGIN", &boot_origin) != 0) return;
    if (region_value(&g_boot, "OCRAM", "LENGTH", &boot_len) != 0) return;

    ASSERT(boot_origin == (uint64_t)NP_OCRAM_BASE,
           "the bootloader script and np_config.h disagree about NP_OCRAM_BASE");
    ASSERT(boot_len == (uint64_t)NP_OCRAM_SIZE,
           "the bootloader script and np_config.h disagree about NP_OCRAM_SIZE");

    ASSERT((uint64_t)NP_OCRAM_BASE + NP_OCRAM_SIZE ==
               (uint64_t)NP_FLEXRAM_OCRAM_BASE,
           "OCRAM2 does not end where the FlexRAM OCRAM aperture begins — the "
           "adjacency the 'OCRAM2 is the only OCRAM' claim rests on is gone");

    ASSERT(NP_FLEXRAM_OCRAM_BANKS == 0U,
           "FlexRAM is assigning OCRAM banks again — the aperture at "
           "NP_FLEXRAM_OCRAM_BASE is live and the bootloader script's OCRAM "
           "region no longer describes the whole of OCRAM");
}

/* The linker script must state the partition the header states. */
/* @verifies REQ-SW02-05 */
static void test_bootloader_script_partition_agrees_with_the_header(void)
{
    struct { const char *name; uint64_t expected; } fields[] = {
        { "NP_FLEXRAM_BANK_SIZE",   (uint64_t)NP_FLEXRAM_BANK_SIZE   },
        { "NP_FLEXRAM_BANK_COUNT",  (uint64_t)NP_FLEXRAM_BANK_COUNT  },
        { "NP_FLEXRAM_ITCM_BANKS",  (uint64_t)NP_FLEXRAM_ITCM_BANKS  },
        { "NP_FLEXRAM_DTCM_BANKS",  (uint64_t)NP_FLEXRAM_DTCM_BANKS  },
        { "NP_FLEXRAM_OCRAM_BANKS", (uint64_t)NP_FLEXRAM_OCRAM_BANKS },
    };

    for (size_t i = 0U; i < sizeof(fields) / sizeof(fields[0]); i++) {
        uint64_t got = 0U;
        if (ld_value(&g_boot, fields[i].name, &got) != 0) continue;
        ASSERT(got == fields[i].expected,
               "the bootloader linker script and np_config.h disagree about a "
               "FlexRAM bank field");
        if (got != fields[i].expected) {
            printf("       %s: script %lu, np_config.h %lu\n",
                   fields[i].name, (unsigned long)got,
                   (unsigned long)fields[i].expected);
        }
    }
}

int main(void)
{
    printf("NeurOne SW-02 linker-script agreement tests "
           "(NP-SW-CI-001 §4.8, §4.10, §4.12, §4.13, §4.16)\n");

    if (ld_load(&g_boot, NP_BOOTLOADER_LD_PATH) != 0 ||
        ld_load(&g_app,  NP_APPLICATION_LD_PATH) != 0) {
        printf("\n%d failure(s)\n", g_fail_count);
        return g_fail_count;
    }

    test_app_regions_use_the_constants();
    test_image_region_is_axisram1_above_flexram();
    test_dtcm_is_the_reset_size_at_the_secure_alias();
    test_dtcm_bss_has_bounds_for_the_clear_function();
    test_script_provides_the_startup_symbols();
    test_lpsdr4_is_homed_kept_and_asserted_empty();

    test_bootloader_is_still_the_rt1062_one();

    test_bootloader_staging_size_is_still_derived();
    test_partition_is_self_consistent_in_the_header();
    test_bootloader_ocram_is_the_dedicated_ocram2();
    test_bootloader_script_partition_agrees_with_the_header();

    if (g_fail_count == 0) {
        printf("PASS — the application script agrees with ST's header, and the "
               "bootloader script with np_config.h\n");
    } else {
        printf("\n%d failure(s)\n", g_fail_count);
    }
    return g_fail_count;
}
