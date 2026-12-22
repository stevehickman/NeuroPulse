/*
 * NeurOne SW-02 Platform Layer — the warm-reset words: TAMP backup registers
 * Document: NP-SW-001 REQ-SW02-27; OI-FWHUB-55
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * The map, its sources and its limits are np_warm_word_n657.h's.  This file gives
 * it the real bus, proves its addresses and bits against ST's header, and gives the
 * factory reset its flag word (np_factory_reset_config.h), TAMP_BKP9R.  The
 * bootloader links the same np_warm_word_n657.c when it is ported, against the same
 * registers, so the two images agree on where each word is.  It has never run on
 * the part.
 */

#include <stddef.h>
#include <stdint.h>

#include "np_factory_reset_config.h"
#include "np_platform_device.h"
#include "np_platform_trap.h"
#include "np_warm_word_n657.h"

/* ── np_warm_word_n657.h against ST's header ─────────────────────────────── */
#define NP_CHECK(ours, st)  _Static_assert((ours) == (st), #ours " is not ST's " #st)
NP_CHECK(NP_N657_RCC_BASE,      RCC_BASE_S);
NP_CHECK(NP_N657_PWR_BASE,      PWR_BASE_S);
NP_CHECK(NP_N657_TAMP_BASE,     TAMP_BASE_S);
NP_CHECK(NP_N657_RCC_APB4ENR1,  RCC_BASE_S + offsetof(RCC_TypeDef, APB4ENR1));
NP_CHECK(NP_N657_RCC_APB4ENSR1, RCC_BASE_S + offsetof(RCC_TypeDef, APB4ENSR1));
NP_CHECK(NP_N657_RCC_RTCAPB,    RCC_APB4ENR1_RTCAPBEN);
NP_CHECK(NP_N657_RCC_RTCAPB,    RCC_APB4ENSR1_RTCAPBENS);
NP_CHECK(NP_N657_PWR_DBPCR,     PWR_BASE_S + offsetof(PWR_TypeDef, DBPCR));
NP_CHECK(NP_N657_PWR_DBP,       PWR_DBPCR_DBP);
NP_CHECK(NP_N657_TAMP_BKPR(0),  TAMP_BASE_S + offsetof(TAMP_TypeDef, BKP0R));
NP_CHECK(NP_N657_TAMP_BKPR(NP_WARM_N657_BKP_BOOT),  TAMP_BASE_S + offsetof(TAMP_TypeDef, BKP8R));
NP_CHECK(NP_N657_TAMP_BKPR(NP_WARM_N657_BKP_FACTORY_RESET), TAMP_BASE_S + offsetof(TAMP_TypeDef, BKP9R));
NP_CHECK(NP_N657_TAMP_BKPR(NP_WARM_N657_BKP_COUNT - 1U),   TAMP_BASE_S + offsetof(TAMP_TypeDef, BKP31R));

/* The factory reset's flag and the boot word's reset value agree with the
 * bootloader's reading of them (np_config.h, np_main.c). */
NP_CHECK(NP_FR_RESET_IN_PROGRESS, 1UL);

/* ── The bus ─────────────────────────────────────────────────────────────── */

static uint32_t bus_read(uint32_t addr)
{
    return *(volatile uint32_t *)(uintptr_t)addr;
}

static void bus_write(uint32_t addr, uint32_t value)
{
    *(volatile uint32_t *)(uintptr_t)addr = value;
}

static const np_warm_n657_bus_t NP_WARM_BUS = { bus_read, bus_write };

const np_warm_n657_bus_t *np_warm_n657_bus(void)
{
    return &NP_WARM_BUS;
}

/* ── The factory reset's flag word ───────────────────────────────────────── */

/* The module reads and writes the word through this address (np_factory_reset.c,
 * R-3, R-11 and the boot check), so the backup domain is opened here and left open
 * (np_warm_word_n657.h, "Access").  Never NULL, so a domain that does not open
 * stops the image, as this seam did before it had a register: the module has no
 * error path for it.  The durable marker in Config finds an interrupted reset
 * either way (NP-FW-NVRAM-001 §3.4.1). */
volatile uint32_t *np_fr_hal_warm_reset_flags(void)
{
    if (!np_warm_n657_open(&NP_WARM_BUS)) {
        NP_PLATFORM_TRAP();
    }
    return (volatile uint32_t *)(uintptr_t)np_warm_n657_addr(NP_WARM_WORD_FACTORY_RESET);
}
