/*
 * NeurOne SW-02 Platform Layer — the eMMC driver, STM32N657 (SDMMC)
 * Document: NP-SW-CI-001 §4.20; NP-SW-001 REQ-SW02-13, -16 to -19, -21, -29
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * One source for both images.  The eMMC's own sequences are in np_emmc_proto.h,
 * np_emmc_sanitize.h and np_emmc_erase_range.h; the clock is in np_sdmmc_clock.h;
 * this file is the controller.  IT HAS NEVER RUN ON THE PART.
 *
 * NOT RUNNABLE YET: np_emmc_init() fails until the board's controller and pins are
 * declared (np_board_emmc.h, OI-FWHUB-62).
 *
 * ── The CPU moves the data, not the controller's DMA ────────────────────────
 *
 * The DMA would need its security attributes set in RIFSC, could not be assumed to
 * reach a buffer in DTCM, and would be wrong the day the D-cache is turned on.
 * Hardware flow control stops the card's clock when the FIFO cannot keep up, so a
 * task switch in the middle of a block does not lose data.
 *
 * ── After a failed transfer or partition switch ─────────────────────────────
 *
 * The card may still be sending, waiting for data or busy.  So the driver resets
 * the controller, starts the card again from CMD0, and returns the error.  After a
 * failed transfer the same partition is selected again; after a failed switch it is
 * the user area.  If the restart fails too, every call fails until np_emmc_init()
 * succeeds.  A read that fails clears its whole buffer.
 *
 * ── One caller ──────────────────────────────────────────────────────────────
 *
 * No lock is taken (OI-RESET-01).
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "np_board_emmc.h"
#include "np_config.h"
#include "np_emmc.h"
#include "np_emmc_erase_range.h"
#include "np_emmc_proto.h"
#include "np_emmc_rpmb.h"
#include "np_emmc_sanitize.h"
#include "np_sdmmc_clock.h"
#include "np_sdmmc_n657.h"

/* ── Register access ─────────────────────────────────────────────────────── */

#ifdef NP_EMMC_HOST_TEST
/* np_emmc_sdmmc_tests.c: a model of the registers and of the card. */
extern uint32_t np_host_rd(uint32_t addr);
extern void     np_host_wr(uint32_t addr, uint32_t value);
extern void     np_host_wait_ms(uint32_t ms);
extern np_board_emmc_t np_host_board;
#define BOARD         np_host_board
#define POLLS_PER_MS  100UL

static uint32_t rd(uint32_t addr)             { return np_host_rd(addr); }
static void wr(uint32_t addr, uint32_t value) { np_host_wr(addr, value); }
static void wait_ms(uint32_t ms)              { np_host_wait_ms(ms); }
#else
#include "np_platform_device.h"

static const np_board_emmc_t BOARD = NP_BOARD_EMMC_INIT;

/* A register poll takes at least one CPU cycle, and the CPU never runs faster than
 * NP_CLK_CPU_HZ.  So a bound counted this way runs long, never short. */
#define POLLS_PER_MS  (NP_CLK_CPU_HZ / 1000UL)

static uint32_t rd(uint32_t addr)
{
    return *(volatile uint32_t *)addr;
}

static void wr(uint32_t addr, uint32_t value)
{
    *(volatile uint32_t *)addr = value;
}

static void wait_ms(uint32_t ms)
{
    for (volatile uint32_t n = ms * POLLS_PER_MS; n != 0U; n--) {
    }
}

/* ── np_sdmmc_n657.h and np_sdmmc_clock.h against ST's header ────────────── */
#define SAME(ours, st)  _Static_assert((ours) == (st), #ours " is not ST's " #st)
SAME(NP_N6_RCC, RCC_BASE_S);        SAME(NP_N6_PWR, PWR_BASE_S);
SAME(NP_N6_SDMMC1, SDMMC1_BASE_S);  SAME(NP_N6_SDMMC2, SDMMC2_BASE_S);
SAME(NP_N6_GPIOA, GPIOA_BASE_S);
SAME(NP_N6_GPIOA + 7U * NP_N6_GPIO_STRIDE, GPIOH_BASE_S);
SAME(NP_N6_GPIOA + 13U * NP_N6_GPIO_STRIDE, GPION_BASE_S);
SAME(NP_N6_GPIOA + 16U * NP_N6_GPIO_STRIDE, GPIOQ_BASE_S);
SAME(1UL << ('A' - 'A'), RCC_AHB4ENSR_GPIOAENS);  SAME(1UL << ('H' - 'A'), RCC_AHB4ENSR_GPIOHENS);
SAME(1UL << ('N' - 'A'), RCC_AHB4ENSR_GPIONENS);  SAME(1UL << ('Q' - 'A'), RCC_AHB4ENSR_GPIOQENS);
#define RCC_REG(r)  SAME(NP_RCC_##r, offsetof(RCC_TypeDef, r))
RCC_REG(CCIPR8);   RCC_REG(AHB4ENR);  RCC_REG(AHB5ENR);  RCC_REG(AHB5RSTR); RCC_REG(AHB5RSTSR);
RCC_REG(AHB4ENSR); RCC_REG(AHB5ENSR); RCC_REG(AHB5RSTCR); RCC_REG(HSICFGR);
RCC_REG(SR);       RCC_REG(CFGR1);    RCC_REG(CFGR2);    RCC_REG(IC2CFGR);  RCC_REG(DIVENR);
RCC_REG(PLL1CFGR1); RCC_REG(PLL1CFGR2); RCC_REG(PLL1CFGR3);
SAME(NP_RCC_PLL1CFGR1 + NP_RCC_PLL_STRIDE, offsetof(RCC_TypeDef, PLL2CFGR1));
SAME(NP_RCC_PLL1CFGR1 + 2U * NP_RCC_PLL_STRIDE, offsetof(RCC_TypeDef, PLL3CFGR1));
SAME(NP_RCC_PLL1CFGR3 + 3U * NP_RCC_PLL_STRIDE, offsetof(RCC_TypeDef, PLL4CFGR3));
SAME(NP_RCC_SDMMC1_BIT, RCC_AHB5ENSR_SDMMC1ENS);   SAME(NP_RCC_SDMMC2_BIT, RCC_AHB5ENSR_SDMMC2ENS);
SAME(NP_RCC_SDMMC1_BIT, RCC_AHB5RSTSR_SDMMC1RSTS); SAME(NP_RCC_SDMMC2_BIT, RCC_AHB5RSTCR_SDMMC2RSTC);
SAME(NP_RCC_SDMMC1SEL, RCC_CCIPR8_SDMMC1SEL);      SAME(NP_RCC_SDMMC2SEL, RCC_CCIPR8_SDMMC2SEL);
SAME(NP_RCC_HSIDIV_POS, RCC_HSICFGR_HSIDIV_Pos);   SAME(NP_RCC_HPRE_POS, RCC_CFGR2_HPRE_Pos);
SAME(NP_RCC_PDIV1_POS, RCC_PLL1CFGR3_PLL1PDIV1_Pos); SAME(NP_RCC_PDIV2_POS, RCC_PLL1CFGR3_PLL1PDIV2_Pos);
SAME(NP_RCC_ICSEL_POS, RCC_IC2CFGR_IC2SEL_Pos);    SAME(NP_RCC_PLL1 << 3, RCC_SR_PLL4RDY);
SAME(NP_PWR_SVMCR1, offsetof(PWR_TypeDef, SVMCR1)); SAME(NP_PWR_SVMCR2, offsetof(PWR_TypeDef, SVMCR2));
SAME(NP_PWR_SVMCR3, offsetof(PWR_TypeDef, SVMCR3));
SAME(NP_RCC_PWR_BIT, RCC_AHB4ENSR_PWRENS);
#define IO_SUPPLY(n, reg) \
    SAME(NP_PWR_VDDIO##n##SV, PWR_##reg##_VDDIO##n##SV); \
    SAME(NP_SYSCFG_VDDIO##n##CCCR, offsetof(SYSCFG_TypeDef, VDDIO##n##CCCR)); \
    SAME(NP_SYSCFG_CCCR_FIXED, SYSCFG_VDDIO##n##CCCR_CS | (7UL << SYSCFG_VDDIO##n##CCCR_RANSRC_Pos) | \
                               (8UL << SYSCFG_VDDIO##n##CCCR_RAPSRC_Pos)); \
    SAME(NP_PWR_VDDIO##n##VRSEL, PWR_##reg##_VDDIO##n##VRSEL)
SAME(NP_N6_SYSCFG, SYSCFG_BASE_S);  SAME(NP_SYSCFG_VDDCCCR, offsetof(SYSCFG_TypeDef, VDDCCCR));
SAME(NP_RCC_SYSCFG_BIT, RCC_APB4ENSR2_SYSCFGENS);
RCC_REG(APB4ENR2); RCC_REG(APB4ENSR2);
SAME(NP_PWR_VDDIOVRSEL, PWR_SVMCR3_VDDIOVRSEL);
IO_SUPPLY(2, SVMCR3); IO_SUPPLY(3, SVMCR3); IO_SUPPLY(4, SVMCR1); IO_SUPPLY(5, SVMCR2);
SAME(NP_GPIO_MODER, offsetof(GPIO_TypeDef, MODER));     SAME(NP_GPIO_OTYPER, offsetof(GPIO_TypeDef, OTYPER));
SAME(NP_GPIO_OSPEEDR, offsetof(GPIO_TypeDef, OSPEEDR)); SAME(NP_GPIO_PUPDR, offsetof(GPIO_TypeDef, PUPDR));
SAME(NP_GPIO_AFR0, offsetof(GPIO_TypeDef, AFR));
#define SD_REG(r)  SAME(NP_SDMMC_##r, offsetof(SDMMC_TypeDef, r))
SD_REG(POWER);  SD_REG(CLKCR); SD_REG(ARG);  SD_REG(CMD);  SD_REG(RESPCMD); SD_REG(RESP1); SD_REG(DTIMER);
SD_REG(DLEN);   SD_REG(DCTRL); SD_REG(STA);  SD_REG(ICR);  SD_REG(MASK);    SD_REG(IDMACTRL); SD_REG(FIFO);
SAME(NP_SDMMC_RESP1 + 12U, offsetof(SDMMC_TypeDef, RESP4));
SAME(NP_SDMMC_PWR_ON, SDMMC_POWER_PWRCTRL);        SAME(NP_SDMMC_CLKDIV_MAX, SDMMC_CLKCR_CLKDIV);
SAME(NP_SDMMC_WIDBUS_4, SDMMC_CLKCR_WIDBUS_0);     SAME(NP_SDMMC_WIDBUS_8, SDMMC_CLKCR_WIDBUS_1);
SAME(NP_SDMMC_HWFC_EN, SDMMC_CLKCR_HWFC_EN);       SAME(NP_SDMMC_CMDTRANS, SDMMC_CMD_CMDTRANS);
SAME(NP_SDMMC_RSP_SHORT, SDMMC_CMD_WAITRESP_0);    SAME(NP_SDMMC_RSP_NOCRC, SDMMC_CMD_WAITRESP_1);
SAME(NP_SDMMC_RSP_LONG, SDMMC_CMD_WAITRESP);       SAME(NP_SDMMC_CPSMEN, SDMMC_CMD_CPSMEN);
SAME(NP_SDMMC_DTDIR_READ, SDMMC_DCTRL_DTDIR);      SAME(9UL << SDMMC_DCTRL_DBLOCKSIZE_Pos, NP_SDMMC_BLOCK_512);
SAME(NP_SDMMC_DLEN_MAX, SDMMC_DLEN_DATALENGTH);
#define SD_STA(b)  SAME(NP_SDMMC_##b, SDMMC_STA_##b)
SD_STA(CCRCFAIL); SD_STA(DCRCFAIL); SD_STA(CTIMEOUT); SD_STA(DTIMEOUT); SD_STA(TXUNDERR); SD_STA(RXOVERR);
SD_STA(CMDREND);  SD_STA(CMDSENT);  SD_STA(DATAEND);  SD_STA(DABORT);   SD_STA(DPSMACT);  SD_STA(CPSMACT);
SD_STA(TXFIFOF);  SD_STA(RXFIFOE);  SD_STA(IDMATE);
SAME(NP_SDMMC_ICR_ALL,
     SDMMC_ICR_CCRCFAILC | SDMMC_ICR_DCRCFAILC | SDMMC_ICR_CTIMEOUTC | SDMMC_ICR_DTIMEOUTC |
     SDMMC_ICR_TXUNDERRC | SDMMC_ICR_RXOVERRC | SDMMC_ICR_CMDRENDC | SDMMC_ICR_CMDSENTC |
     SDMMC_ICR_DATAENDC | SDMMC_ICR_DHOLDC | SDMMC_ICR_DBCKENDC | SDMMC_ICR_DABORTC |
     SDMMC_ICR_BUSYD0ENDC | SDMMC_ICR_SDIOITC | SDMMC_ICR_ACKFAILC | SDMMC_ICR_ACKTIMEOUTC |
     SDMMC_ICR_VSWENDC | SDMMC_ICR_CKSTOPC | SDMMC_ICR_IDMATEC | SDMMC_ICR_IDMABTCC);
#endif /* NP_EMMC_HOST_TEST */

/* ── The card ────────────────────────────────────────────────────────────── */

#define CMD8_SEND_EXT_CSD        8U
#define CMD16_SET_BLOCKLEN       16U
#define CMD17_READ_SINGLE        17U
#define CMD18_READ_MULTI         18U
#define CMD23_SET_BLOCK_COUNT    23U
#define CMD24_WRITE_SINGLE       24U
#define CMD25_WRITE_MULTI        25U
#define CMD23_RELIABLE_WRITE     (1UL << 31)

#define EXTCSD_PARTITION_CONFIG  179U
#define EXTCSD_BUS_WIDTH         183U
#define EXTCSD_HS_TIMING         185U
#define EXTCSD_REV               192U
#define EXTCSD_SEC_COUNT         212U   /* 4 bytes */
#define PARTITION_ACCESS_MASK    0x07U

/* The most blocks one command can move: CMD23 counts them in 16 bits, and that many
 * fit the controller's length register. */
#define MAX_BLOCKS               0xFFFFUL
_Static_assert(MAX_BLOCKS * NP_EMMC_SECTOR_SIZE <= NP_SDMMC_DLEN_MAX, "a full CMD23 count fits DLEN");
_Static_assert(NP_RPMB_FRAME_SIZE == NP_EMMC_SECTOR_SIZE, "an RPMB frame is one block");

/* PROVISIONAL (UC-440): the longest wait for a block the card has been asked to
 * read.  The figure is the selected part's, and no part is selected. */
#define NP_EMMC_READ_TIMEOUT_MS  1000UL
/* PROVISIONAL (UC-252): the longest wait for the card to program what it was sent. */
#define NP_EMMC_WRITE_TIMEOUT_MS 1000UL

/* A command and its longest response: 48 bits out, 64 clocks for the response to
 * start (after which the controller times out), 136 bits back. */
#define COMMAND_CARD_CLOCKS      (48UL + 64UL + 136UL)

static bool           s_ready;          /* the card is up, in the partition s_part */
static uint8_t        s_part;
static np_emmc_card_t s_card;
static uint8_t        s_ext_csd[NP_EMMC_EXT_CSD_SIZE];
static uint32_t       s_card_hz;        /* the card clock's highest possible frequency */

/* ── The controller ──────────────────────────────────────────────────────── */

static uint32_t sd_base(void)
{
    return (BOARD.controller == NP_EMMC_CTRL_SDMMC1) ? NP_N6_SDMMC1 : NP_N6_SDMMC2;
}

static uint32_t sd_rd(uint32_t reg)
{
    return rd(sd_base() + reg);
}

/* The controller needs several AHB clocks between two writes to a control register
 * (seven for CLKCR and CMD, RM0486 pp. 1436, 1438).  A read takes at least one. */
static void sd_wr(uint32_t reg, uint32_t value)
{
    wr(sd_base() + reg, value);
    for (int i = 0; i < 8; i++) {
        (void)sd_rd(NP_SDMMC_STA);
    }
}

static void modify(uint32_t addr, uint32_t clear, uint32_t set)
{
    wr(addr, (rd(addr) & ~clear) | set);
}

/* The supply of the pins: declare it valid, which connects them (RM0486 p. 367), and set
 * its output compensation.  NOTHING HERE CAN TELL WHETHER THE SUPPLY IS UP: the part's monitor for
 * these supplies does not work (ES0620 Rev 5, §2.2.29), so the board declares that it is
 * (np_board_emmc.h).  Refused in the 1.8 V range, which this driver does not support. */
static np_status_t io_supply_start(void)
{
    uint32_t reg, sv, vrsel, cccr;
    switch (BOARD.io_supply) {
    case NP_EMMC_IO_VDDIO2:
        reg = NP_PWR_SVMCR3; sv = NP_PWR_VDDIO2SV; vrsel = NP_PWR_VDDIO2VRSEL; cccr = NP_SYSCFG_VDDIO2CCCR; break;
    case NP_EMMC_IO_VDDIO3:
        reg = NP_PWR_SVMCR3; sv = NP_PWR_VDDIO3SV; vrsel = NP_PWR_VDDIO3VRSEL; cccr = NP_SYSCFG_VDDIO3CCCR; break;
    case NP_EMMC_IO_VDDIO4:
        reg = NP_PWR_SVMCR1; sv = NP_PWR_VDDIO4SV; vrsel = NP_PWR_VDDIO4VRSEL; cccr = NP_SYSCFG_VDDIO4CCCR; break;
    case NP_EMMC_IO_VDDIO5:
        reg = NP_PWR_SVMCR2; sv = NP_PWR_VDDIO5SV; vrsel = NP_PWR_VDDIO5VRSEL; cccr = NP_SYSCFG_VDDIO5CCCR; break;
    default:    /* VDD, which has no "valid" bit */
        reg = NP_PWR_SVMCR3; sv = 0U; vrsel = NP_PWR_VDDIOVRSEL; cccr = NP_SYSCFG_VDDCCCR; break;
    }
    wr(NP_N6_RCC + NP_RCC_AHB4ENSR, NP_RCC_PWR_BIT);
    (void)rd(NP_N6_RCC + NP_RCC_AHB4ENR);
    if ((rd(NP_N6_PWR + reg) & vrsel) != 0U) {
        return NP_ERR_EMMC_INIT;
    }
    if (sv != 0U) {
        modify(NP_N6_PWR + reg, 0U, sv);
    }

    /* After "valid", or the write is lost (§2.2.19, p. 11).  Not checked: it affects the
     * clock's shape, and a card that suffers from it fails its CRC checks. */
    wr(NP_N6_RCC + NP_RCC_APB4ENSR2, NP_RCC_SYSCFG_BIT);
    (void)rd(NP_N6_RCC + NP_RCC_APB4ENR2);
    wr(NP_N6_SYSCFG + cccr, NP_SYSCFG_CCCR_FIXED);
    return NP_OK;
}

/* The pins, their supply, and the controller's clock.  The clock source is the AHB
 * clock, selected while the controller is still held in reset. */
static np_status_t controller_start(void)
{
    const bool     first = (BOARD.controller == NP_EMMC_CTRL_SDMMC1);
    const uint32_t bit   = first ? NP_RCC_SDMMC1_BIT : NP_RCC_SDMMC2_BIT;
    const uint32_t sel   = first ? NP_RCC_SDMMC1SEL : NP_RCC_SDMMC2SEL;

    wr(NP_N6_RCC + NP_RCC_AHB5RSTSR, bit);
    if ((rd(NP_N6_RCC + NP_RCC_AHB5RSTR) & bit) == 0U) {
        return NP_ERR_EMMC_INIT;
    }

    if (io_supply_start() != NP_OK) {
        return NP_ERR_EMMC_INIT;
    }

    for (unsigned i = 0U; i < (unsigned)NP_EMMC_PIN_D0 + BOARD.width; i++) {
        const np_board_pin_t *p = &BOARD.pins[i];
        const uint32_t port = (uint32_t)np_board_port_index(p->port);
        const uint32_t gpio = NP_N6_GPIOA + port * NP_N6_GPIO_STRIDE;
        const uint32_t two  = 2U * p->pin;
        const uint32_t four = 4U * (p->pin % 8U);

        wr(NP_N6_RCC + NP_RCC_AHB4ENSR, 1UL << port);
        (void)rd(NP_N6_RCC + NP_RCC_AHB4ENR);
        modify(gpio + NP_GPIO_AFR0 + 4U * (p->pin / 8U), 0xFUL << four, (uint32_t)p->af << four);
        modify(gpio + NP_GPIO_OSPEEDR, 3UL << two, (uint32_t)p->speed << two);
        modify(gpio + NP_GPIO_PUPDR, 3UL << two, (uint32_t)p->pull << two);
        modify(gpio + NP_GPIO_OTYPER, 1UL << p->pin, 0U);
        modify(gpio + NP_GPIO_MODER, 3UL << two, NP_GPIO_MODE_AF << two);
    }

    /* Source 0, the reset value, for a second reason: with another source selected, a
     * software reset can leave the boot ROM without this clock, and the helmet then does
     * not start (ES0620 Rev 5, §2.2.22, p. 12).  A switch works only while the old and the
     * new source both run (§2.2.23), so this must come before anything stops the old one. */
    modify(NP_N6_RCC + NP_RCC_CCIPR8, sel, 0U);
    wr(NP_N6_RCC + NP_RCC_AHB5ENSR, bit);
    if ((rd(NP_N6_RCC + NP_RCC_CCIPR8) & sel) != 0U ||
        (rd(NP_N6_RCC + NP_RCC_AHB5ENR) & bit) == 0U) {
        return NP_ERR_EMMC_INIT;
    }
    wr(NP_N6_RCC + NP_RCC_AHB5RSTCR, bit);
    if ((rd(NP_N6_RCC + NP_RCC_AHB5RSTR) & bit) != 0U) {
        return NP_ERR_EMMC_INIT;
    }

    sd_wr(NP_SDMMC_MASK, 0U);               /* polled: no interrupt */
    sd_wr(NP_SDMMC_IDMACTRL, 0U);           /* no DMA */
    return (sd_rd(NP_SDMMC_IDMACTRL) == 0U) ? NP_OK : NP_ERR_EMMC_INIT;
}

/* Back into reset, so a controller that failed drives nothing. */
static void controller_stop(void)
{
    wr(NP_N6_RCC + NP_RCC_AHB5RSTSR,
       (BOARD.controller == NP_EMMC_CTRL_SDMMC1) ? NP_RCC_SDMMC1_BIT : NP_RCC_SDMMC2_BIT);
}

/* The card clock at or under max_hz, from the AHB clock as RCC reads now, and the
 * bus width in data lines.  Refused when the clock cannot be determined. */
static np_status_t set_bus(uint32_t max_hz, uint32_t width)
{
    np_ahb_clk_regs_t r;
    np_sdmmc_div_t    d;

    r.sr      = rd(NP_N6_RCC + NP_RCC_SR);
    r.cfgr1   = rd(NP_N6_RCC + NP_RCC_CFGR1);
    r.cfgr2   = rd(NP_N6_RCC + NP_RCC_CFGR2);
    r.hsicfgr = rd(NP_N6_RCC + NP_RCC_HSICFGR);
    r.ic2cfgr = rd(NP_N6_RCC + NP_RCC_IC2CFGR);
    r.divenr  = rd(NP_N6_RCC + NP_RCC_DIVENR);
    for (uint32_t n = 0U; n < 4U; n++) {
        for (uint32_t k = 0U; k < 3U; k++) {
            r.pll[n][k] = rd(NP_N6_RCC + NP_RCC_PLL1CFGR1 + n * NP_RCC_PLL_STRIDE + 4U * k);
        }
    }
    if (!np_sdmmc_div_select(np_ahb_max_hz(&r), max_hz, &d)) {
        return NP_ERR_EMMC_INIT;
    }
    const uint32_t clkcr = d.clkdiv | NP_SDMMC_HWFC_EN |
                           ((width == 8U) ? NP_SDMMC_WIDBUS_8 : (width == 4U) ? NP_SDMMC_WIDBUS_4 : 0U);
    sd_wr(NP_SDMMC_CLKCR, clkcr);
    if (sd_rd(NP_SDMMC_CLKCR) != clkcr) {
        return NP_ERR_EMMC_INIT;
    }
    s_card_hz = d.card_hz;
    return NP_OK;
}

/* One command and its response.  `trans` starts the data phase set up before it. */
static np_status_t command(uint8_t index, uint32_t arg, np_emmc_rsp_t rsp, uint32_t trans, uint32_t resp[4])
{
    uint32_t wait;
    uint32_t done = NP_SDMMC_CMDREND;
    switch (rsp) {
    case NP_EMMC_RSP_NONE: wait = NP_SDMMC_RSP_NONE;  done = NP_SDMMC_CMDSENT; break;
    case NP_EMMC_RSP_R1:
    case NP_EMMC_RSP_R1B:  wait = NP_SDMMC_RSP_SHORT; break;    /* busy is read with CMD13 */
    case NP_EMMC_RSP_R2:   wait = NP_SDMMC_RSP_LONG;  break;
    case NP_EMMC_RSP_R3:   wait = NP_SDMMC_RSP_NOCRC; done |= NP_SDMMC_CCRCFAIL; break;    /* R3 has no CRC */
    default:               return NP_ERR_INVALID_ARG;
    }
    if ((sd_rd(NP_SDMMC_STA) & NP_SDMMC_CPSMACT) != 0U) {
        return NP_ERR_TIMEOUT;
    }
    sd_wr(NP_SDMMC_ICR, NP_SDMMC_ICR_ALL);
    sd_wr(NP_SDMMC_ARG, arg);
    wr(sd_base() + NP_SDMMC_CMD, (uint32_t)index | trans | wait | NP_SDMMC_CPSMEN);

    /* The controller ends every command itself; this bound is for one that does not. */
    const uint32_t polls = (POLLS_PER_MS * 1000UL / s_card_hz + 1UL) * COMMAND_CARD_CLOCKS;
    uint32_t sta = 0U;
    for (uint32_t i = 0U; i < polls; i++) {
        sta = sd_rd(NP_SDMMC_STA);
        if ((sta & (done | NP_SDMMC_CTIMEOUT | NP_SDMMC_CCRCFAIL)) != 0U && (sta & NP_SDMMC_CPSMACT) == 0U) {
            break;
        }
    }
    if ((sta & NP_SDMMC_CPSMACT) != 0U || (sta & NP_SDMMC_CTIMEOUT) != 0U) {
        return NP_ERR_TIMEOUT;
    }
    if ((sta & done) == 0U) {
        return ((sta & NP_SDMMC_CCRCFAIL) != 0U) ? NP_ERR_EMMC_READ : NP_ERR_TIMEOUT;
    }
    if ((rsp == NP_EMMC_RSP_R1 || rsp == NP_EMMC_RSP_R1B) && sd_rd(NP_SDMMC_RESPCMD) != index) {
        return NP_ERR_EMMC_READ;            /* an answer to some other command */
    }
    for (uint32_t k = 0U; k < 4U; k++) {
        resp[k] = (rsp == NP_EMMC_RSP_NONE) ? 0U : sd_rd(NP_SDMMC_RESP1 + 4U * k);
    }
    return NP_OK;
}

static np_status_t bus_cmd(void *ctx, uint8_t index, uint32_t arg, np_emmc_rsp_t rsp, uint32_t resp[4])
{
    (void)ctx;
    return command(index, arg, rsp, 0U, resp);
}

static void bus_wait(void *ctx)
{
    (void)ctx;
    wait_ms(NP_EMMC_POLL_MS);
}

static const np_emmc_bus_ops_t BUS = { bus_cmd, bus_wait, NULL };

static np_status_t r1_command(uint8_t index, uint32_t arg)
{
    uint32_t r[4];
    np_status_t ret = command(index, arg, NP_EMMC_RSP_R1, 0U, r);
    if (ret == NP_OK && (r[0] & NP_EMMC_R1_ERROR_MASK) != 0U) {
        ret = NP_ERR_EMMC_WRITE;
    }
    return ret;
}

/* One data command: `blocks` blocks into `in`, or out of `out`.  NP_OK only when every
 * byte moved and the controller saw every block's CRC pass. */
static np_status_t transfer(uint8_t index, uint32_t arg, uint32_t blocks, uint8_t *in, const uint8_t *out)
{
    const np_status_t failed     = (in != NULL) ? NP_ERR_EMMC_READ : NP_ERR_EMMC_WRITE;
    const uint32_t    timeout_ms = (in != NULL) ? NP_EMMC_READ_TIMEOUT_MS : NP_EMMC_WRITE_TIMEOUT_MS;
    uint32_t          left       = blocks * NP_EMMC_SECTOR_SIZE;
    uint32_t          idle       = 0U;
    uint32_t          r[4];

    if ((sd_rd(NP_SDMMC_STA) & NP_SDMMC_DPSMACT) != 0U) {
        return failed;
    }
    sd_wr(NP_SDMMC_DCTRL, 0U);
    sd_wr(NP_SDMMC_DTIMER, (s_card_hz / 1000UL + 1UL) * timeout_ms);
    sd_wr(NP_SDMMC_DLEN, left);
    sd_wr(NP_SDMMC_DCTRL, NP_SDMMC_BLOCK_512 | ((in != NULL) ? NP_SDMMC_DTDIR_READ : 0U));

    np_status_t ret = command(index, arg, NP_EMMC_RSP_R1, NP_SDMMC_CMDTRANS, r);
    if (ret != NP_OK) {
        return ret;
    }
    if ((r[0] & NP_EMMC_R1_ERROR_MASK) != 0U) {
        return failed;                      /* refused, before any data */
    }

    for (;;) {
        const uint32_t sta = sd_rd(NP_SDMMC_STA);

        if ((sta & NP_SDMMC_DATA_ERRORS) != 0U) {
            return ((sta & NP_SDMMC_DTIMEOUT) != 0U) ? NP_ERR_TIMEOUT : failed;
        }
        /* The FIFO may be used only while the data path is active (RM0486 p. 1455), and
         * only in whole words. */
        const bool active = (sta & NP_SDMMC_DPSMACT) != 0U;
        if (in != NULL && active && left != 0U && (sta & NP_SDMMC_RXFIFOE) == 0U) {
            const uint32_t w = sd_rd(NP_SDMMC_FIFO);
            for (uint32_t b = 0U; b < 4U; b++) {
                *in++ = (uint8_t)(w >> (8U * b));
            }
            left -= 4U;
            idle = 0U;
        } else if (out != NULL && active && left != 0U && (sta & (NP_SDMMC_TXFIFOF | NP_SDMMC_DATAEND)) == 0U) {
            wr(sd_base() + NP_SDMMC_FIFO, (uint32_t)out[0] | ((uint32_t)out[1] << 8U) |
                                          ((uint32_t)out[2] << 16U) | ((uint32_t)out[3] << 24U));
            out += 4;
            left -= 4U;
            idle = 0U;
        } else if ((sta & NP_SDMMC_DATAEND) != 0U) {
            return (left == 0U) ? NP_OK : failed;
        } else if (++idle > 2UL * timeout_ms * POLLS_PER_MS) {
            return NP_ERR_TIMEOUT;          /* the controller's own timer did not fire */
        }
    }
}

/* The card's own verdict on what it was just sent or asked for. */
static np_status_t card_confirms(np_status_t failed)
{
    np_status_t ret = np_emmc_wait_tran(&BUS, &s_card,
        np_emmc_sanitize_max_polls(NP_EMMC_WRITE_TIMEOUT_MS, NP_EMMC_POLL_MS));
    return (ret == NP_ERR_EMMC_WRITE) ? failed : ret;
}

static np_status_t load_ext_csd(uint8_t ext_csd[NP_EMMC_EXT_CSD_SIZE])
{
    np_status_t ret = transfer(CMD8_SEND_EXT_CSD, 0U, 1U, ext_csd, NULL);
    return (ret == NP_OK) ? card_confirms(NP_ERR_EMMC_READ) : ret;
}

static np_status_t ext_csd_switch(uint8_t index, uint8_t value)
{
    return np_emmc_switch(&BUS, &s_card, index, value, np_emmc_cmd6_polls(s_ext_csd));
}

/* ── Bring-up ────────────────────────────────────────────────────────────── */

static np_status_t bring_up_steps(void)
{
    static uint8_t s_again[NP_EMMC_EXT_CSD_SIZE];
    np_status_t    ret = controller_start();

    /* Identification: one data line, below 400 kHz (RM0486 p. 1436).  After power-on the
     * controller is disabled for 74 card clocks (p. 1433), which one poll interval covers
     * at any card clock over 7.4 kHz. */
    if (ret == NP_OK) ret = set_bus(NP_EMMC_FOD_MAX_HZ - 1UL, 1U);
    if (ret != NP_OK) {
        return ret;
    }
    sd_wr(NP_SDMMC_POWER, NP_SDMMC_PWR_ON);
    wait_ms(NP_EMMC_POLL_MS);

    ret = np_emmc_identify(&BUS, &s_card);
    if (ret == NP_OK) ret = r1_command(CMD16_SET_BLOCKLEN, NP_EMMC_SECTOR_SIZE);
    if (ret == NP_OK) ret = load_ext_csd(s_ext_csd);

    /* The erase group this driver can read (REQ-SW02-17), then the bus: width and
     * timing in the card, and the clock only after the card confirmed the timing. */
    if (ret == NP_OK) ret = ext_csd_switch((uint8_t)NP_EMMC_EXTCSD_ERASE_GROUP_DEF, NP_EMMC_ERASE_GROUP_DEF_ENABLE);
    if (ret == NP_OK && BOARD.width != 1U) {
        ret = ext_csd_switch(EXTCSD_BUS_WIDTH, (BOARD.width == 8U) ? 2U : 1U);
    }
    if (ret == NP_OK) ret = ext_csd_switch(EXTCSD_HS_TIMING, 1U);
    if (ret == NP_OK) ret = set_bus(np_emmc_fpp_max_hz(s_ext_csd), BOARD.width);

    /* Read EXT_CSD again at the final width and speed.  Its fixed fields must match,
     * or the bus does not work as configured. */
    if (ret == NP_OK) ret = load_ext_csd(s_again);
    if (ret != NP_OK) {
        return ret;
    }
    if (s_again[EXTCSD_REV] != s_ext_csd[EXTCSD_REV] ||
        s_again[NP_EMMC_EXTCSD_DEVICE_TYPE] != s_ext_csd[NP_EMMC_EXTCSD_DEVICE_TYPE] ||
        memcmp(&s_again[EXTCSD_SEC_COUNT], &s_ext_csd[EXTCSD_SEC_COUNT], 4U) != 0) {
        return NP_ERR_EMMC_INIT;
    }
    memcpy(s_ext_csd, s_again, sizeof(s_ext_csd));
    return NP_OK;
}

/* PARTITION_CONFIG also says which boot partition the boot ROM reads the bootloader
 * from, and those bits are kept through a power cycle.  Only the access bits change. */
static np_status_t select_partition(uint8_t part)
{
    static uint8_t s_check[NP_EMMC_EXT_CSD_SIZE];
    const uint8_t  now  = s_ext_csd[EXTCSD_PARTITION_CONFIG];
    const uint8_t  want = (uint8_t)((now & (uint8_t)~PARTITION_ACCESS_MASK) | part);

    if (now != want) {
        np_status_t ret = ext_csd_switch(EXTCSD_PARTITION_CONFIG, want);
        if (ret == NP_OK) ret = load_ext_csd(s_check);
        if (ret != NP_OK) {
            return ret;
        }
        if (s_check[EXTCSD_PARTITION_CONFIG] != want) {
            return NP_ERR_EMMC_WRITE;
        }
        s_ext_csd[EXTCSD_PARTITION_CONFIG] = want;
    }
    s_part = part;
    return NP_OK;
}

/* The card from CMD0, in the given partition; or nothing, and the controller in reset.
 * CMD0 returns the card to the user area, but that is read from the card. */
static np_status_t bring_up(uint8_t part)
{
    s_card  = (np_emmc_card_t){ 0U, 0U, { 0U, 0U, 0U, 0U } };
    s_ready = bring_up_steps() == NP_OK && select_partition(part) == NP_OK;
    if (!s_ready) {
        controller_stop();
        return NP_ERR_EMMC_INIT;
    }
    return NP_OK;
}

np_status_t np_emmc_init(void)
{
    if (s_ready) {
        return NP_OK;
    }
    if (!np_board_emmc_ok(&BOARD)) {
        return NP_ERR_EMMC_INIT;            /* before any register is touched */
    }
    return bring_up(NP_EMMC_USER_AREA);
}

/* ── Partitions ──────────────────────────────────────────────────────────── */

np_status_t np_emmc_switch_partition(uint8_t part)
{
    if (!s_ready) {
        return NP_ERR_EMMC_INIT;
    }
    if (part > NP_EMMC_RPMB_ACCESS) {
        return NP_ERR_INVALID_ARG;
    }
    np_status_t ret = select_partition(part);
    if (ret != NP_OK) {
        (void)bring_up(NP_EMMC_USER_AREA);
    }
    return ret;
}

/* The RPMB takes frames only. */
static bool blocks_allowed(void)
{
    return s_ready && s_part != NP_EMMC_RPMB_ACCESS;
}

/* ── Blocks ──────────────────────────────────────────────────────────────── */

static bool range_ok(uint32_t lba, uint32_t count)
{
    return count != 0U && count <= UINT32_MAX / NP_EMMC_SECTOR_SIZE && lba <= UINT32_MAX - (count - 1U);
}

static np_status_t move_blocks(uint32_t lba, uint32_t count, uint8_t *in, const uint8_t *out)
{
    np_status_t ret = NP_OK;
    while (ret == NP_OK && count != 0U) {
        const uint32_t n = (count < MAX_BLOCKS) ? count : MAX_BLOCKS;
        if (n > 1U) {
            ret = r1_command(CMD23_SET_BLOCK_COUNT, n);
        }
        if (ret == NP_OK) {
            const uint8_t cmd = (in != NULL) ? ((n > 1U) ? CMD18_READ_MULTI : CMD17_READ_SINGLE)
                                             : ((n > 1U) ? CMD25_WRITE_MULTI : CMD24_WRITE_SINGLE);
            ret = transfer(cmd, lba, n, in, out);
        }
        if (ret == NP_OK) {
            ret = card_confirms((in != NULL) ? NP_ERR_EMMC_READ : NP_ERR_EMMC_WRITE);
        }
        lba   += n;
        count -= n;
        if (in != NULL)  in  += n * NP_EMMC_SECTOR_SIZE;
        if (out != NULL) out += n * NP_EMMC_SECTOR_SIZE;
    }
    if (ret != NP_OK) {
        (void)bring_up(s_part);
    }
    return ret;
}

np_status_t np_emmc_read(uint32_t lba, void *buf, uint32_t count)
{
    if (buf == NULL || count == 0U || count > UINT32_MAX / NP_EMMC_SECTOR_SIZE) {
        return NP_ERR_INVALID_ARG;          /* no real buffer is that large: left alone */
    }
    np_status_t ret = !range_ok(lba, count) ? NP_ERR_INVALID_ARG
                    : !blocks_allowed()     ? NP_ERR_EMMC_INIT
                    : move_blocks(lba, count, (uint8_t *)buf, NULL);
    if (ret != NP_OK) {
        memset(buf, 0, count * NP_EMMC_SECTOR_SIZE);
    }
    return ret;
}

np_status_t np_emmc_write(uint32_t lba, const void *buf, uint32_t count)
{
    if (buf == NULL || !range_ok(lba, count)) {
        return NP_ERR_INVALID_ARG;
    }
    return blocks_allowed() ? move_blocks(lba, count, NULL, (const uint8_t *)buf) : NP_ERR_EMMC_INIT;
}

np_status_t np_emmc_write_verify(uint32_t lba, const void *buf, uint32_t count)
{
    static uint8_t s_verify[NP_EMMC_SECTOR_SIZE];
    np_status_t    ret = np_emmc_write(lba, buf, count);

    for (uint32_t blk = 0U; ret == NP_OK && blk < count; blk++) {
        ret = np_emmc_read(lba + blk, s_verify, 1U);
        if (ret == NP_OK &&
            memcmp(s_verify, (const uint8_t *)buf + blk * NP_EMMC_SECTOR_SIZE, NP_EMMC_SECTOR_SIZE) != 0) {
            ret = NP_ERR_EMMC_WRITE;
        }
    }
    return ret;
}

np_status_t np_emmc_read_ext_csd(uint8_t *ext_csd)
{
    if (ext_csd == NULL) {
        return NP_ERR_INVALID_ARG;
    }
    np_status_t ret = NP_ERR_EMMC_INIT;
    if (s_ready) {
        ret = load_ext_csd(ext_csd);
        if (ret != NP_OK) {
            (void)bring_up(s_part);
        }
    }
    if (ret != NP_OK) {
        memset(ext_csd, 0, NP_EMMC_EXT_CSD_SIZE);
    }
    return ret;
}

np_status_t np_emmc_read_cid(uint8_t cid[16])
{
    if (cid == NULL) {
        return NP_ERR_INVALID_ARG;
    }
    np_status_t ret = !s_ready                             ? NP_ERR_EMMC_INIT
                    : !np_emmc_cid_bytes(s_card.cid, cid) ? NP_ERR_EMMC_READ
                    : NP_OK;
    if (ret != NP_OK) {
        memset(cid, 0, 16U);
    }
    return ret;
}

/* ── Erase, zero, SANITIZE ───────────────────────────────────────────────── */

np_status_t np_emmc_erase(uint32_t lba, uint32_t count)
{
    static uint8_t s_now[NP_EMMC_EXT_CSD_SIZE];

    if (!blocks_allowed()) {
        return NP_ERR_EMMC_INIT;
    }
    np_status_t ret = np_emmc_read_ext_csd(s_now);
    return (ret == NP_OK) ? np_emmc_erase_run(&BUS, &s_card, s_now, lba, count) : ret;
}

/* 4 KiB of zeros at a time (R-6, R-7; REQ-SW02-21). */
#define ZERO_CHUNK_SECTORS  8U
static const uint8_t ZEROS[ZERO_CHUNK_SECTORS * NP_EMMC_SECTOR_SIZE];

static np_status_t zero_write(void *ctx, uint32_t lba, uint32_t count)
{
    (void)ctx;
    return np_emmc_write(lba, ZEROS, count);
}

np_status_t np_emmc_zero(uint32_t lba, uint32_t count)
{
    if (!blocks_allowed()) {
        return NP_ERR_EMMC_INIT;
    }
    return np_emmc_zero_run(&BUS, &s_card, zero_write, NULL, lba, count, ZERO_CHUNK_SECTORS,
                            np_emmc_sanitize_max_polls(NP_EMMC_WRITE_TIMEOUT_MS, NP_EMMC_POLL_MS));
}

static np_status_t sanitize_read_ext_csd(void *ctx, uint8_t ext_csd[NP_EMMC_EXT_CSD_SIZE])
{
    (void)ctx;
    return np_emmc_read_ext_csd(ext_csd);
}

static np_status_t sanitize_switch(void *ctx, uint32_t cmd6_arg)
{
    (void)ctx;
    return r1_command(NP_EMMC_CMD6_SWITCH, cmd6_arg);   /* completion is read with CMD13 */
}

static np_status_t sanitize_status(void *ctx, uint32_t *r1)
{
    uint32_t    r[4];
    np_status_t ret = bus_cmd(ctx, NP_EMMC_CMD13_SEND_STATUS, (uint32_t)s_card.rca << 16U, NP_EMMC_RSP_R1, r);
    if (ret == NP_OK) {
        *r1 = r[0];
    }
    return ret;
}

np_status_t np_emmc_sanitize(void)
{
    static const np_emmc_sanitize_ops_t OPS = {
        sanitize_read_ext_csd, sanitize_switch, sanitize_status, bus_wait, NULL,
    };
    np_status_t ret = np_emmc_switch_partition(NP_EMMC_USER_AREA);
    if (ret != NP_OK) {
        return ret;
    }
    return np_emmc_sanitize_run(&OPS,
        np_emmc_sanitize_max_polls(NP_EMMC_SANITIZE_TIMEOUT_MS, NP_EMMC_SANITIZE_POLL_MS));
}

/* ── RPMB: one frame at a time; np_rpmb.c holds every check on its contents ─ */

static np_status_t rpmb_frame(uint32_t count_arg, uint8_t *in, const uint8_t *out)
{
    if (!s_ready || s_part != NP_EMMC_RPMB_ACCESS) {
        return NP_ERR_EMMC_INIT;
    }
    np_status_t ret = r1_command(CMD23_SET_BLOCK_COUNT, count_arg);
    if (ret == NP_OK) {
        ret = transfer((in != NULL) ? CMD18_READ_MULTI : CMD25_WRITE_MULTI, 0U, 1U, in, out);
    }
    if (ret == NP_OK && out != NULL) {
        ret = card_confirms(NP_ERR_EMMC_WRITE);
    }
    if (ret != NP_OK) {
        (void)bring_up(s_part);
    }
    return ret;
}

static np_status_t rpmb_write_frame(void *ctx, const uint8_t frame[NP_RPMB_FRAME_SIZE], bool reliable)
{
    (void)ctx;
    /* The key can be written once in the card's life.  That is a provisioning step
     * (OI-PRIV-32), and this driver never does it. */
    if (np_rpmb_get16(frame, NP_RPMB_OFF_REQ_RESP) == NP_RPMB_REQ_KEY_PROGRAM) {
        return NP_ERR_INVALID_ARG;
    }
    return rpmb_frame(1UL | (reliable ? CMD23_RELIABLE_WRITE : 0UL), NULL, frame);
}

static np_status_t rpmb_read_frame(void *ctx, uint8_t frame[NP_RPMB_FRAME_SIZE])
{
    (void)ctx;
    np_status_t ret = rpmb_frame(1UL, frame, NULL);
    if (ret != NP_OK) {
        memset(frame, 0, NP_RPMB_FRAME_SIZE);
    }
    return ret;
}

const np_rpmb_ops_t *np_emmc_rpmb_ops(void)
{
    static const np_rpmb_ops_t OPS = { rpmb_write_frame, rpmb_read_frame, NULL };
    return &OPS;
}
