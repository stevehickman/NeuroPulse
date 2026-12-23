/*
 * NeurOne SW-02 Platform Layer — the random number driver, STM32N657
 * Document: NP-SW-001 REQ-SW02-20; NP-FW-EMMC-002 §A.3
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * Gives np_rng_n657.h the real registers and proves its register map against
 * ST's header.  Linked by both the bootloader and the application, each with its
 * own state.  It has never run on the part.
 */

#include <stddef.h>
#include <stdint.h>

#include "np_clock_n657.h"
#include "np_platform_device.h"
#include "np_rng_n657.h"
#include "np_trng.h"

#define NP_CHECK(ours, st)  _Static_assert((ours) == (st), #ours " is not ST's " #st)
NP_CHECK(NP_RNG_RCC_RSTR,  offsetof(RCC_TypeDef, AHB3RSTR));
NP_CHECK(NP_RNG_RCC_ENR,   offsetof(RCC_TypeDef, AHB3ENR));
NP_CHECK(NP_RNG_RCC_RSTSR, offsetof(RCC_TypeDef, AHB3RSTSR));
NP_CHECK(NP_RNG_RCC_ENSR,  offsetof(RCC_TypeDef, AHB3ENSR));
NP_CHECK(NP_RNG_RCC_RSTCR, offsetof(RCC_TypeDef, AHB3RSTCR));
NP_CHECK(NP_RNG_RCC_BIT,   RCC_AHB3RSTR_RNGRST);
NP_CHECK(NP_RNG_RCC_BIT,   RCC_AHB3ENR_RNGEN);
NP_CHECK(NP_RNG_RCC_BIT,   RCC_AHB3RSTSR_RNGRSTS);
NP_CHECK(NP_RNG_RCC_BIT,   RCC_AHB3ENSR_RNGENS);
NP_CHECK(NP_RNG_RCC_BIT,   RCC_AHB3RSTCR_RNGRSTC);
NP_CHECK(NP_RNG_CR,        offsetof(RNG_TypeDef, CR));
NP_CHECK(NP_RNG_SR,        offsetof(RNG_TypeDef, SR));
NP_CHECK(NP_RNG_DR,        offsetof(RNG_TypeDef, DR));
NP_CHECK(NP_RNG_NSCR,      offsetof(RNG_TypeDef, RESERVED));
NP_CHECK(NP_RNG_HTCR,      offsetof(RNG_TypeDef, HTCR));
NP_CHECK(NP_RNG_CR_RNGEN,  RNG_CR_RNGEN);
NP_CHECK(NP_RNG_CR_IE,     RNG_CR_IE);
NP_CHECK(NP_RNG_CR_CED,    RNG_CR_CED);
NP_CHECK(NP_RNG_CR_ARDIS,  RNG_CR_ARDIS);
NP_CHECK(NP_RNG_CR_NISTC,  RNG_CR_NISTC);
NP_CHECK(NP_RNG_CR_CONFIG3(0xFU),  RNG_CR_RNG_CONFIG3);
NP_CHECK(NP_RNG_CR_CONFIG2(7U),    RNG_CR_RNG_CONFIG2);
NP_CHECK(NP_RNG_CR_CLKDIV(0xFU),   RNG_CR_CLKDIV);
/* The manual prints CONFIG1 two bits wider than ST's mask.  C's value fits both. */
NP_CHECK(NP_RNG_CR_CONFIG1(1U) * 0x3FU, RNG_CR_RNG_CONFIG1);
_Static_assert((NP_RNG_CR_CONFIG1(0xFU) & ~RNG_CR_RNG_CONFIG1) == 0U, "C's CONFIG1 does not fit ST's field");
NP_CHECK(NP_RNG_CR_CONDRST, RNG_CR_CONDRST);
NP_CHECK(NP_RNG_CR_LOCK,    RNG_CR_CONFIGLOCK);
NP_CHECK(NP_RNG_SR_DRDY,    RNG_SR_DRDY);
NP_CHECK(NP_RNG_SR_ERRORS,  RNG_SR_CECS | RNG_SR_SECS | RNG_SR_CEIS | RNG_SR_SEIS);
_Static_assert(NP_CLK_CPU_HZ <= NP_RNG_MAX_CPU_HZ,
               "a faster CPU makes the waits in np_rng_n657.h shorter than ST's");

static uintptr_t address(np_rng_block_t block, uint32_t offset)
{
    return (uintptr_t)((block == NP_RNG_BLOCK_RCC) ? RCC_BASE_S : RNG_BASE_S) + offset;
}

static uint32_t reg_rd(void *ctx, np_rng_block_t block, uint32_t offset)
{
    (void)ctx;
    return *(volatile uint32_t *)address(block, offset);
}

static void reg_wr(void *ctx, np_rng_block_t block, uint32_t offset, uint32_t value)
{
    (void)ctx;
    *(volatile uint32_t *)address(block, offset) = value;
}

static np_rng_t s_rng = { .rd = reg_rd, .wr = reg_wr };

np_status_t np_trng_start(void)
{
    return np_rng_start(&s_rng);
}

np_status_t np_trng_get(uint8_t *buf, size_t len)
{
    return np_rng_get(&s_rng, buf, len);
}
