/*
 * NeurOne — two words that survive a warm reset, STM32N657
 * Document: NP-SW-CI-001 §4.19; NP-SW-001 REQ-SW02-28; OI-FWHUB-55
 *
 * Which words, why there, and what a 0 means: np_warm_store.h.
 */

#include "np_warm_store.h"

#define NP_WARM_RTCAPBEN    (1UL << 17)     /* RCC_APB4ENR1, RCC_APB4ENSR1 */
#define NP_WARM_DBP         (1UL << 0)      /* PWR_DBPCR */

#ifndef NP_WARM_STORE_HOST_TEST

#include "np_platform_device.h"

_Static_assert(NP_WARM_RTCAPBEN == RCC_APB4ENR1_RTCAPBEN && NP_WARM_RTCAPBEN == RCC_APB4ENSR1_RTCAPBENS,
               "not ST's RTCAPBEN");
_Static_assert(NP_WARM_DBP == PWR_DBPCR_DBP, "not ST's DBP");

static volatile uint32_t *reg_addr(np_warm_reg_t reg)
{
    switch (reg) {
    case NP_WARM_REG_APB_ENABLE_SET: return &RCC->APB4ENSR1;
    case NP_WARM_REG_APB_ENABLE:     return &RCC->APB4ENR1;
    case NP_WARM_REG_DBPCR:          return &PWR->DBPCR;
    case NP_WARM_REG_TAMP_SR:        return &TAMP->SR;
    case NP_WARM_REG_WORD0:          return &TAMP->BKP8R;
    case NP_WARM_REG_WORD1:          return &TAMP->BKP9R;
    default:                         return &TAMP->BKP10R;
    }
}

static uint32_t rd(np_warm_reg_t reg)
{
    return *reg_addr(reg);
}

static void wr(np_warm_reg_t reg, uint32_t value)
{
    *reg_addr(reg) = value;
    __DSB();
}

volatile uint32_t *np_warm_store_reset_word(void)
{
    return reg_addr(NP_WARM_REG_WORD1);
}

#else

static uint32_t rd(np_warm_reg_t reg)                 { return np_host_warm_rd(reg); }
static void     wr(np_warm_reg_t reg, uint32_t value) { np_host_warm_wr(reg, value); }

#endif

uint32_t np_warm_store_read(np_warm_word_t word)
{
    return rd((np_warm_reg_t)((uint32_t)NP_WARM_REG_WORD0 + (uint32_t)word));
}

void np_warm_store_write(np_warm_word_t word, uint32_t value)
{
    wr((np_warm_reg_t)((uint32_t)NP_WARM_REG_WORD0 + (uint32_t)word), value);
}

bool np_warm_store_open(void)
{
    wr(NP_WARM_REG_APB_ENABLE_SET, NP_WARM_RTCAPBEN);
    if ((rd(NP_WARM_REG_APB_ENABLE) & NP_WARM_RTCAPBEN) == 0U) {
        return false;
    }
    wr(NP_WARM_REG_DBPCR, rd(NP_WARM_REG_DBPCR) | NP_WARM_DBP);
    if ((rd(NP_WARM_REG_DBPCR) & NP_WARM_DBP) == 0U) {
        return false;
    }
    if (rd(NP_WARM_REG_TAMP_SR) != 0U) {
        return false;
    }
    /* The complement of what is there, so an ignored write is always seen. */
    uint32_t probe = ~np_warm_store_read(NP_WARM_WORD_PROBE);
    np_warm_store_write(NP_WARM_WORD_PROBE, probe);
    return np_warm_store_read(NP_WARM_WORD_PROBE) == probe;
}
