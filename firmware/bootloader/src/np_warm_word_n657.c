/*
 * NeurOne Bootloader — the warm-reset words on the STM32N657
 * Document: NP-SW-001 REQ-SW02-27; OI-FWHUB-55
 *
 * The map, its sources and its limits are np_warm_word_n657.h's.  Every register
 * access goes through np_warm_n657_bus(), so the host test runs this same code on
 * a model of the backup domain.
 */

#include <stddef.h>

#include "np_warm_word_n657.h"

uint32_t np_warm_n657_addr(np_warm_word_t w)
{
    return (w == NP_WARM_WORD_BOOT) ? NP_N657_TAMP_BKPR(NP_WARM_N657_BKP_BOOT)
                                    : NP_N657_TAMP_BKPR(NP_WARM_N657_BKP_FACTORY_RESET);
}

bool np_warm_n657_open(const np_warm_n657_bus_t *bus)
{
    if (bus == NULL) {
        return false;
    }

    /* The bus clock: a system reset turns it off.  The read of APB4ENR1 is the
     * delay ST's LL_APB4_GRP1_EnableClock() makes after the write, and the check. */
    bus->write(NP_N657_RCC_APB4ENSR1, NP_N657_RCC_RTCAPB);
    if ((bus->read(NP_N657_RCC_APB4ENR1) & NP_N657_RCC_RTCAPB) == 0U) {
        return false;
    }

    /* Write access: a system reset protects the backup domain again. */
    bus->write(NP_N657_PWR_DBPCR, NP_N657_PWR_DBP);
    return (bus->read(NP_N657_PWR_DBPCR) & NP_N657_PWR_DBP) != 0U;
}

uint32_t np_warm_word_read(np_warm_word_t w)
{
    const np_warm_n657_bus_t *bus = np_warm_n657_bus();
    if (!np_warm_n657_open(bus)) {
        return 0U;
    }
    return bus->read(np_warm_n657_addr(w));
}

bool np_warm_word_write(np_warm_word_t w, uint32_t value)
{
    const np_warm_n657_bus_t *bus = np_warm_n657_bus();
    if (!np_warm_n657_open(bus)) {
        return false;
    }
    uint32_t addr = np_warm_n657_addr(w);
    bus->write(addr, value);
    return bus->read(addr) == value;
}
