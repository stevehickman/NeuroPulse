/*
 * NeurOne SW-02 — the STM32N657 eMMC driver, on a model of its registers and card
 * Document: NP-SW-CI-001 §4.20; NP-SW-001 REQ-SW02-17 to -19, -21, -29
 *
 * Runs the device's own np_emmc_sdmmc.c.  The model holds the clock controller, the
 * pins, the SDMMC and an eMMC with its state machine, partitions and EXT_CSD.  It
 * records a breach when the driver does something the part or the card forbids: a
 * register touched while the controller has no clock, a card clock over the limit of
 * the card's mode, a bus width the card is not in, a FIFO read while empty.
 *
 * Faults are injected at every command of an operation in turn.  Whatever is
 * injected, NP_OK must mean the data is right, and an error must leave no data.
 *
 * It does not prove the model is the part: it is written from the same manual pages
 * as the driver.  The register map is checked against ST's header where the driver
 * is compiled for the device.
 *
 * Return convention: 0 = PASS, non-zero = failure count.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Included, not linked, so each case can start from the state after a reset. */
#include "../../platform/src/np_emmc_sdmmc.c"

#include "np_rollback_store.h"
#include "np_rpmb_key.h"

static int g_fail;

#define CHECK(cond, msg)                                             \
    do {                                                             \
        if (!(cond)) {                                               \
            printf("FAIL [%s:%d] %s\n", __func__, __LINE__, (msg));  \
            g_fail++;                                                \
        }                                                            \
    } while (0)

/* ── The model ───────────────────────────────────────────────────────────── */

#define SECTORS   256U      /* per partition */
#define PARTS     3U        /* user, boot 1, boot 2; the RPMB holds frames */
#define R1_OUT_OF_RANGE  (1UL << 31)
#define R1_CC_ERROR      (1UL << 20)
#define R1_WP_VIOLATION  (1UL << 26)

typedef enum { C_IDLE = 0, C_READY = 1, C_IDENT = 2, C_STBY = 3, C_TRAN = 4, C_DATA = 5, C_RCV = 6, C_PRG = 7 } cstate_t;

typedef enum {
    F_NONE = 0,
    /* the response */
    F_NO_RESPONSE, F_RESPONSE_CRC, F_WRONG_INDEX, F_COMMAND_HANGS, F_R1_ERROR,
    F_COMMAND_LAST = F_R1_ERROR,
    /* the data */
    F_DATA_CRC, F_DATA_TIMEOUT, F_DATA_HANGS, F_DATA_SHORT, F_OVERRUN,
    /* what the card reports afterwards */
    F_PROGRAM_FAILS, F_STAYS_BUSY,
    F_COUNT
} fault_t;

static struct {
    uint32_t rcc[0x1300U / 4U];
    uint32_t pwr[0x40U / 4U];
    uint32_t syscfg[0x80U / 4U];
    uint32_t gpio[17][0x30U / 4U];
    uint32_t sd[0x84U / 4U];
    uint32_t ahb_hz;            /* what the AHB clock really is */
    uint32_t accesses;          /* to any register */
    uint32_t dma_stuck, reset_stuck, clock_stuck;
    const char *breach;

    /* the controller */
    uint32_t sta;
    bool     cpsm_hung, dpsm, dpsm_hung;
    uint32_t moved, total, toggle;

    /* the card */
    cstate_t state;
    uint32_t rca, status, busy, block_count, addr;
    uint8_t  ext_csd[512];
    uint8_t  nand[PARTS][SECTORS][512];
    uint8_t  rx[SECTORS * 512U];
    uint8_t  rpmb[512];
    bool     reading, sends_ext_csd, erased, sanitized, wrong_ext_csd_wide;
    uint32_t switch_error_at;   /* EXT_CSD index the card refuses to change, 0 none */
    uint32_t cmd0s;
    uint32_t cid[4];            /* as the controller gives it: bit 0 reads 0 */

    /* the fault */
    fault_t  fault;
    uint32_t fault_at;          /* the command to hit, counted from 1 */
    uint32_t commands;
    bool     hit;               /* the fault applied to the command it reached */
    bool     sticky;            /* and to every one after it */
    uint64_t waited_ms;
    char     trace[256];
} M;

np_board_emmc_t np_host_board;

static void breach(const char *what)
{
    if (M.breach == NULL) M.breach = what;
}

static uint32_t *reg32(uint32_t *base, uint32_t off) { return &base[off / 4U]; }

static uint32_t sd_bit(void)
{
    return (np_host_board.controller == NP_EMMC_CTRL_SDMMC1) ? NP_RCC_SDMMC1_BIT : NP_RCC_SDMMC2_BIT;
}

static uint32_t card_clock(void)
{
    uint32_t div = M.sd[1] & 0x3FFU;
    return (div == 0U) ? M.ahb_hz : M.ahb_hz / (2U * div);
}

static uint32_t r1_word(void)
{
    uint32_t w = ((uint32_t)M.state << 9) | M.status;
    if (M.state == C_TRAN) w |= NP_EMMC_R1_READY_FOR_DATA;
    M.status = 0U;
    return w;
}

static bool fault_now(fault_t f)
{
    bool now = M.fault == f && (M.sticky ? M.commands >= M.fault_at : M.commands == M.fault_at);
    if (now) M.hit = true;
    return now;
}

static uint8_t *sector(uint32_t lba)
{
    uint32_t part = M.ext_csd[179] & 7U;
    if (part >= PARTS || lba >= SECTORS) { breach("block outside the model"); return M.nand[0][0]; }
    return M.nand[part][lba];
}

/* The card's side of one command.  False: no response. */
static bool card_command(uint32_t idx, uint32_t arg, uint32_t resp[4], bool host_data, bool host_reads)
{
    size_t n = strlen(M.trace);
    if (n + 5U < sizeof M.trace) snprintf(M.trace + n, sizeof M.trace - n, "%u,", (unsigned)idx);

    if (M.state == C_PRG && M.busy == 0U) M.state = C_TRAN;
    resp[0] = r1_word();
    if (idx != 0U && idx != 13U && M.state == C_PRG) { breach("a command to a busy card"); return false; }

    switch (idx) {
    case 0:
        M.cmd0s++;
        M.state = C_IDLE; M.rca = 0U; M.status = 0U; M.busy = 0U; M.block_count = 0U;
        M.ext_csd[179] &= 0xF8U; M.ext_csd[183] = 0U; M.ext_csd[185] = 0U; M.ext_csd[175] = 0U;
        return true;
    case 1:
        if (M.state != C_IDLE) return false;
        resp[0] = 0xC0FF8080U; M.state = C_READY; return true;
    case 2:
        if (M.state != C_READY) return false;
        memcpy(resp, M.cid, sizeof M.cid);
        M.state = C_IDENT; return true;
    case 3:
        if (M.state != C_IDENT) return false;
        M.rca = arg >> 16; M.state = C_STBY; return true;
    case 7:
        if (M.state != C_STBY || (arg >> 16) != M.rca) return false;
        M.state = C_TRAN; return true;
    case 13:
        if (M.rca == 0U || (arg >> 16) != M.rca) return false;
        if (M.state == C_PRG && M.busy != UINT32_MAX) M.busy--;
        return true;
    default: break;
    }
    if (M.state != C_TRAN) return false;

    uint32_t blocks = M.block_count & 0xFFFFU;
    if (idx != 23U) M.block_count = 0U;
    switch (idx) {
    case 6: {
        uint32_t i = (arg >> 16) & 0xFFU;
        uint8_t  v = (uint8_t)(arg >> 8);
        if ((arg >> 24) != 3U) breach("CMD6 is not a byte write");
        if (i == M.switch_error_at) { M.status = NP_EMMC_R1_SWITCH_ERROR; }
        else if (i == 165U) { M.sanitized = true; }
        else {
            if (i == 179U && ((M.ext_csd[179] ^ v) & 0xF8U) != 0U) breach("the boot ROM's boot partition setting changed");
            M.ext_csd[i] = v;
        }
        M.state = C_PRG; M.busy = 2U; return true;
    }
    case 16: return arg == 512U;
    case 23: M.block_count = arg; return true;
    case 35: case 36: return true;
    case 38: if (arg != 0U) breach("CMD38 is not a plain erase");
             M.erased = true; M.state = C_PRG; M.busy = 2U; return true;
    case 8: case 17: case 18: case 24: case 25: {
        bool reads = idx == 8U || idx == 17U || idx == 18U;
        bool rpmb  = (M.ext_csd[179] & 7U) == 3U;
        uint32_t want = (idx == 18U || idx == 25U) ? blocks : 1U;
        if (!host_data || host_reads != reads) breach("the controller's data direction is not the command's");
        if (want == 0U || want * 512U != M.sd[NP_SDMMC_DLEN / 4U]) breach("the controller's length is not the card's count");
        if (rpmb && (idx == 17U || idx == 24U)) breach("a single-block command to the RPMB");
        if (M.sd[NP_SDMMC_DCTRL / 4U] & 1U) breach("DTEN set with CMDTRANS");
        uint32_t w = (M.sd[1] >> 14) & 3U;
        if (w != M.ext_csd[183]) breach("the controller's bus width is not the card's");
        if (idx != 8U && !rpmb && (arg >= SECTORS || want > SECTORS - arg)) { resp[0] |= R1_OUT_OF_RANGE; return true; }
        M.addr = arg; M.total = want * 512U; M.moved = 0U; M.reading = reads; M.sends_ext_csd = idx == 8U;
        M.state = reads ? C_DATA : C_RCV;
        M.dpsm = true;
        return true;
    }
    default: return false;
    }
}

static void issue(uint32_t cmd)
{
    uint32_t idx = cmd & 0x3FU, resp[4] = {0U, 0U, 0U, 0U};
    uint32_t hz  = card_clock();
    uint32_t max = (M.ext_csd[185] != 1U) ? 400000U : ((M.ext_csd[196] & 2U) != 0U) ? 52000000U : 26000000U;

    M.commands++;
    if ((M.sd[0] & 3U) != 3U) breach("a command with the controller's power off");
    if (idx != 0U && (hz > max || (max == 400000U && hz == max))) breach("the card clock is over the limit of the card's mode");
    if (M.sta & (NP_SDMMC_CMDREND | NP_SDMMC_CMDSENT | NP_SDMMC_CTIMEOUT)) breach("old flags not cleared before a command");
    if (fault_now(F_COMMAND_HANGS)) { M.cpsm_hung = true; return; }
    if (fault_now(F_NO_RESPONSE)) { M.sta |= (idx == 0U) ? NP_SDMMC_CMDSENT : NP_SDMMC_CTIMEOUT; return; }

    bool answered = card_command(idx, M.sd[NP_SDMMC_ARG / 4U], resp,
                                 (cmd & NP_SDMMC_CMDTRANS) != 0U,
                                 (M.sd[NP_SDMMC_DCTRL / 4U] & NP_SDMMC_DTDIR_READ) != 0U);
    uint32_t rsp = cmd & NP_SDMMC_RSP_LONG;
    if (rsp == NP_SDMMC_RSP_NONE) { M.sta |= NP_SDMMC_CMDSENT; return; }
    if (!answered) { M.sta |= NP_SDMMC_CTIMEOUT; return; }
    if (idx != 1U && fault_now(F_RESPONSE_CRC)) { M.sta |= NP_SDMMC_CCRCFAIL; return; }
    if (idx != 1U && idx != 2U && fault_now(F_R1_ERROR)) resp[0] |= R1_CC_ERROR;
    M.sd[NP_SDMMC_RESPCMD / 4U] = (idx == 1U || idx == 2U) ? 0x3FU : fault_now(F_WRONG_INDEX) ? idx ^ 1U : idx;
    for (int k = 0; k < 4; k++) M.sd[NP_SDMMC_RESP1 / 4U + k] = resp[k];
    M.sta |= NP_SDMMC_CMDREND;

    if (M.dpsm) {
        if (fault_now(F_DATA_HANGS)) M.dpsm_hung = true;
        if (fault_now(F_DATA_TIMEOUT)) { M.sta |= NP_SDMMC_DTIMEOUT; M.dpsm = false; }
    }
}

static void data_moved(void)
{
    if (M.moved == M.total / 2U) {
        if (fault_now(F_DATA_CRC))   { M.sta |= NP_SDMMC_DCRCFAIL; M.dpsm = false; return; }
        if (fault_now(F_OVERRUN))    { M.sta |= M.reading ? NP_SDMMC_RXOVERR : NP_SDMMC_TXUNDERR; M.dpsm = false; return; }
        if (fault_now(F_DATA_SHORT)) {      /* the controller stops early; the card is content */
            M.sta |= NP_SDMMC_DATAEND; M.dpsm = false; M.state = C_TRAN; return;
        }
    }
    if (M.moved != M.total) return;
    M.dpsm = false;
    M.sta |= NP_SDMMC_DATAEND;
    if (M.reading) {
        M.state = C_TRAN;
        if (fault_now(F_PROGRAM_FAILS)) M.status = R1_CC_ERROR;
        return;
    }
    M.state = C_PRG; M.busy = 1U;
    if (fault_now(F_STAYS_BUSY)) M.busy = UINT32_MAX;
    if (fault_now(F_PROGRAM_FAILS)) { M.status = R1_WP_VIOLATION; return; }
    if ((M.ext_csd[179] & 7U) == 3U) memcpy(M.rpmb, M.rx, 512U);
    else for (uint32_t s = 0U; s < M.total / 512U; s++) memcpy(sector(M.addr + s), &M.rx[s * 512U], 512U);
}

static uint32_t fifo_read(void)
{
    if (!M.dpsm || !M.reading || M.toggle % 3U == 0U) { breach("FIFO read while empty"); return 0U; }
    const uint8_t *src;
    uint8_t wide[512];
    if (M.sends_ext_csd) {
        memcpy(wide, M.ext_csd, 512U);
        if (M.wrong_ext_csd_wide && M.ext_csd[185] == 1U) wide[212] ^= 1U;
        src = &wide[M.moved];
    } else if ((M.ext_csd[179] & 7U) == 3U) {
        src = &M.rpmb[M.moved];
    } else {
        src = &sector(M.addr + M.moved / 512U)[M.moved % 512U];
    }
    uint32_t w = (uint32_t)src[0] | (uint32_t)src[1] << 8 | (uint32_t)src[2] << 16 | (uint32_t)src[3] << 24;
    M.moved += 4U;
    data_moved();
    return w;
}

static bool sd_reachable(uint32_t addr)
{
    uint32_t base = (np_host_board.controller == NP_EMMC_CTRL_SDMMC1) ? NP_N6_SDMMC1 : NP_N6_SDMMC2;
    if (addr < base || addr >= base + sizeof M.sd) { breach("a register of something else"); return false; }
    if ((M.rcc[NP_RCC_AHB5ENR / 4U] & sd_bit()) == 0U || (M.rcc[NP_RCC_AHB5RSTR / 4U] & sd_bit()) != 0U) {
        breach("the controller used with no clock or in reset"); return false;
    }
    return true;
}

uint32_t np_host_rd(uint32_t addr)
{
    M.accesses++;
    if (addr >= NP_N6_RCC && addr < NP_N6_RCC + sizeof M.rcc) return *reg32(M.rcc, addr - NP_N6_RCC);
    if (addr >= NP_N6_PWR && addr < NP_N6_PWR + sizeof M.pwr) return *reg32(M.pwr, addr - NP_N6_PWR);
    if (addr >= NP_N6_GPIOA && addr < NP_N6_GPIOA + 17U * 0x400U) {
        uint32_t p = (addr - NP_N6_GPIOA) / 0x400U;
        if ((M.rcc[NP_RCC_AHB4ENR / 4U] & (1U << p)) == 0U) breach("a port used with no clock");
        return *reg32(M.gpio[p], (addr - NP_N6_GPIOA) % 0x400U);
    }
    if (!sd_reachable(addr)) return 0U;
    uint32_t off = addr & 0xFFU;
    if (off == NP_SDMMC_FIFO) return fifo_read();
    if (off != NP_SDMMC_STA) return *reg32(M.sd, off);
    uint32_t s = M.sta;
    if (M.cpsm_hung) s |= NP_SDMMC_CPSMACT;
    if (M.dpsm) s |= NP_SDMMC_DPSMACT;
    M.toggle++;
    bool stall = M.toggle % 3U == 0U || M.dpsm_hung;     /* the FIFO is not always ready */
    if (!M.dpsm || !M.reading || stall) s |= NP_SDMMC_RXFIFOE;
    if (M.dpsm && !M.reading && stall)  s |= NP_SDMMC_TXFIFOF;
    return s;
}

void np_host_wr(uint32_t addr, uint32_t v)
{
    M.accesses++;
    if (addr >= NP_N6_RCC && addr < NP_N6_RCC + sizeof M.rcc) {
        switch (addr - NP_N6_RCC) {
        case NP_RCC_AHB5RSTSR:
            if (M.reset_stuck) return;
            M.rcc[NP_RCC_AHB5RSTR / 4U] |= v;
            memset(M.sd, 0, sizeof M.sd);
            M.sta = 0U; M.cpsm_hung = M.dpsm = M.dpsm_hung = false;
            break;
        case NP_RCC_AHB5RSTCR: M.rcc[NP_RCC_AHB5RSTR / 4U] &= ~v; break;
        case NP_RCC_AHB5ENSR:  if (!M.clock_stuck) M.rcc[NP_RCC_AHB5ENR / 4U] |= v; break;
        case NP_RCC_APB4ENSR2: M.rcc[NP_RCC_APB4ENR2 / 4U] |= v; break;
        case NP_RCC_AHB4ENSR:  M.rcc[NP_RCC_AHB4ENR / 4U] |= v; break;
        case NP_RCC_CCIPR8:
            if ((M.rcc[NP_RCC_AHB5RSTR / 4U] & sd_bit()) == 0U) breach("the clock source changed under a running controller");
            M.rcc[NP_RCC_CCIPR8 / 4U] = v; break;
        default: breach("a clock register the driver does not own"); break;
        }
        return;
    }
    if (addr >= NP_N6_PWR && addr < NP_N6_PWR + sizeof M.pwr) {
        uint32_t *r = reg32(M.pwr, addr - NP_N6_PWR);
        if ((M.rcc[NP_RCC_AHB4ENR / 4U] & NP_RCC_PWR_BIT) == 0U) breach("PWR used with no clock");
        if ((v & 0x07000000U) != 0U) breach("the 1.8 V range set: this damages the part");
        /* The ready flags (bits 16 and 17) never set, whatever is asked: the part's
         * monitoring of these supplies does not work (ES0620 Rev 5, §2.2.29, p. 14). */
        *r = v & ~0x30000U;
        return;
    }
    if (addr >= NP_N6_SYSCFG && addr < NP_N6_SYSCFG + sizeof M.syscfg) {
        if ((M.rcc[NP_RCC_APB4ENR2 / 4U] & NP_RCC_SYSCFG_BIT) == 0U) breach("SYSCFG used with no clock");
        /* A compensation register takes a write only once its supply is declared valid
         * (ES0620 Rev 5, §2.2.19, p. 11). */
        const uint32_t off = addr - NP_N6_SYSCFG;
        const bool taken = off == NP_SYSCFG_VDDCCCR ||
            (off == NP_SYSCFG_VDDIO4CCCR && (M.pwr[NP_PWR_SVMCR1 / 4U] & NP_PWR_VDDIO4SV) != 0U) ||
            (off == NP_SYSCFG_VDDIO5CCCR && (M.pwr[NP_PWR_SVMCR2 / 4U] & NP_PWR_VDDIO5SV) != 0U) ||
            (off == NP_SYSCFG_VDDIO2CCCR && (M.pwr[NP_PWR_SVMCR3 / 4U] & NP_PWR_VDDIO2SV) != 0U) ||
            (off == NP_SYSCFG_VDDIO3CCCR && (M.pwr[NP_PWR_SVMCR3 / 4U] & NP_PWR_VDDIO3SV) != 0U);
        if (taken) *reg32(M.syscfg, off) = v;
        return;
    }
    if (addr >= NP_N6_GPIOA && addr < NP_N6_GPIOA + 17U * 0x400U) {
        *reg32(M.gpio[(addr - NP_N6_GPIOA) / 0x400U], (addr - NP_N6_GPIOA) % 0x400U) = v; return;
    }
    if (!sd_reachable(addr)) return;
    uint32_t off = addr & 0xFFU;
    switch (off) {
    case NP_SDMMC_ICR: M.sta &= ~v; break;
    case NP_SDMMC_CMD: *reg32(M.sd, off) = v; if (v & NP_SDMMC_CPSMEN) issue(v); break;
    case NP_SDMMC_IDMACTRL: *reg32(M.sd, off) = v | M.dma_stuck; break;
    case NP_SDMMC_FIFO:
        if (!M.dpsm || M.reading || M.dpsm_hung) { breach("FIFO written with no transfer running"); break; }
        for (int b = 0; b < 4; b++) M.rx[M.moved + (uint32_t)b] = (uint8_t)(v >> (8 * b));
        M.moved += 4U;
        data_moved();
        break;
    default: *reg32(M.sd, off) = v; break;
    }
}

void np_host_wait_ms(uint32_t ms) { M.waited_ms += ms; }

/* ── Set-up ──────────────────────────────────────────────────────────────── */

#define PLL_ON_HSE  (NP_RCC_PLLSEL_HSE | (1UL << NP_RCC_DIVM_POS) | (25UL << NP_RCC_DIVN_POS))   /* 1200 MHz */
#define PLL_OUT     (NP_RCC_PDIVEN | NP_RCC_PDIV_BOTH_1 | NP_RCC_MODSSDIS)

/* The application's clocks (np_clock_n657.h): bus 400 MHz from PLL1, AHB 200 MHz. */
static void clocks_of_the_application(void)
{
    M.rcc[NP_RCC_SR / 4U]        = NP_RCC_HSI | NP_RCC_HSE | NP_RCC_PLL1;
    M.rcc[NP_RCC_CFGR1 / 4U]     = NP_RCC_SWS_FIELDS;
    M.rcc[NP_RCC_CFGR2 / 4U]     = NP_RCC_HPRE_DIV2;
    M.rcc[NP_RCC_IC2CFGR / 4U]   = 2UL << NP_RCC_ICINT_POS;
    M.rcc[NP_RCC_DIVENR / 4U]    = NP_RCC_IC2EN;
    M.rcc[NP_RCC_PLL1CFGR1 / 4U] = PLL_ON_HSE;
    M.rcc[NP_RCC_PLL1CFGR3 / 4U] = PLL_OUT;
    M.ahb_hz = 200000000U;
}

static void fill(uint8_t *p, uint32_t tag)
{
    for (uint32_t i = 0U; i < 512U; i++) p[i] = (uint8_t)(tag * 31U + i * 7U + (i >> 8) + 1U);
}

/* CRC7 of the model's CID by plain long division, not by the driver's code. */
static uint8_t crc7_long_division(void)
{
    uint8_t bits[127] = {0};                        /* 120 bits, then seven zeros */
    for (unsigned i = 0U; i < 120U; i++) bits[i] = (uint8_t)((M.cid[i / 32U] >> (31U - i % 32U)) & 1U);
    for (unsigned i = 0U; i < 120U; i++) {
        if (bits[i]) { bits[i] ^= 1U; bits[i + 4U] ^= 1U; bits[i + 7U] ^= 1U; }     /* x^7 + x^3 + 1 */
    }
    uint8_t r = 0U;
    for (unsigned i = 120U; i < 127U; i++) r = (uint8_t)(r << 1 | bits[i]);
    return r;
}

/* A made-up board: these pins are for the model and are nobody's design.  Ten pins on
 * one supply (VDDIO5 has only six, so its board has four data lines). */
static void set_pins(np_emmc_io_supply_t s)
{
    static const char *const PINS[] = {
        [NP_EMMC_IO_VDD]    = "A0A1A2A3A4A5A6A7Q3Q4", [NP_EMMC_IO_VDDIO2] = "O0O5P0P1P2P3P4P5P8P9",
        [NP_EMMC_IO_VDDIO3] = "N0N1N2N3N4N5N6N7N8N9", [NP_EMMC_IO_VDDIO4] = "C1C6C7C8C9C:C;C<H2H9",
        [NP_EMMC_IO_VDDIO5] = "C0C2C3C4C5E4" };
    memset(np_host_board.pins, 0, sizeof np_host_board.pins);
    np_host_board.io_supply = s;
    np_host_board.io_supply_up_first = s != NP_EMMC_IO_VDD;
    np_host_board.width     = (s == NP_EMMC_IO_VDDIO5) ? 4U : 8U;
    for (unsigned i = 0U; i < strlen(PINS[s]) / 2U; i++)
        /* ':', ';' and '<' follow '9': pins 10, 11 and 12 */
        np_host_board.pins[i] = (np_board_pin_t){ PINS[s][2U * i], (uint8_t)(PINS[s][2U * i + 1U] - '0'), 11U, 1U, 2U };
}

static void power_on(void)
{
    memset(&M, 0, sizeof M);
    clocks_of_the_application();
    M.ext_csd[179] = 0x48U;     /* boot from boot partition 1, with acknowledge */
    M.ext_csd[192] = 8U;  M.ext_csd[196] = 0x57U; M.ext_csd[214] = 0xE9U;
    M.ext_csd[224] = 2U;  M.ext_csd[223] = 1U;    M.ext_csd[248] = 5U;
    M.ext_csd[231] = 0x55U; M.ext_csd[16] = 0x01U;
    for (uint32_t p = 0U; p < PARTS; p++)
        for (uint32_t s = 0U; s < SECTORS; s++) fill(M.nand[p][s], p * 1000U + s);
    M.cid[0] = 0x15010038U; M.cid[1] = 0x47544634U; M.cid[2] = 0x52061234U; M.cid[3] = 0x5678A900U;
    M.cid[3] |= (uint32_t)crc7_long_division() << 1;
    /* The boot ROM has used the card and the controller. */
    M.state = C_TRAN; M.rca = 7U; M.ext_csd[183] = 0U; M.ext_csd[185] = 0U;

    memset(&np_host_board, 0, sizeof np_host_board);
    np_host_board.controller = NP_EMMC_CTRL_SDMMC2;
    set_pins(NP_EMMC_IO_VDDIO4);

    s_ready = false; s_part = 0U; s_card_hz = 0U;
    memset(s_ext_csd, 0, sizeof s_ext_csd);
    memset(&s_card, 0, sizeof s_card);
}

static void started(void)
{
    power_on();
    if (np_emmc_init() != NP_OK) { printf("FAIL: the model does not start\n"); exit(1); }
    M.commands = 0U; M.trace[0] = '\0'; M.waited_ms = 0U; M.cmd0s = 0U;
}

static bool zeroed(const uint8_t *p, uint32_t n)
{
    for (uint32_t i = 0U; i < n; i++) if (p[i] != 0U) return false;
    return true;
}

/* ── The board ───────────────────────────────────────────────────────────── */

/* @verifies REQ-SW02-29#a */
static void test_nothing_is_touched_until_the_board_is_declared(void)
{
    const np_board_emmc_t shipped = NP_BOARD_EMMC_INIT;
    uint8_t buf[512];
    power_on();
    np_host_board = shipped;
    CHECK(np_emmc_init() == NP_ERR_EMMC_INIT, "the board as shipped is refused");
    memset(buf, 0xA5, sizeof buf);
    CHECK(np_emmc_read(0U, buf, 1U) == NP_ERR_EMMC_INIT && zeroed(buf, 512U), "a read fails and clears its buffer");
    memset(buf, 0xA5, sizeof buf);
    CHECK(np_emmc_read_ext_csd(buf) == NP_ERR_EMMC_INIT && zeroed(buf, 512U), "so does EXT_CSD");
    memset(buf, 0xA5, sizeof buf);
    CHECK(np_emmc_rpmb_ops()->read_frame(NULL, buf) == NP_ERR_EMMC_INIT && zeroed(buf, 512U), "and an RPMB frame");
    CHECK(np_emmc_write(0U, buf, 1U) == NP_ERR_EMMC_INIT && np_emmc_write_verify(0U, buf, 1U) == NP_ERR_EMMC_INIT &&
          np_emmc_erase(0U, 2048U) == NP_ERR_EMMC_INIT && np_emmc_zero(0U, 8U) == NP_ERR_EMMC_INIT &&
          np_emmc_sanitize() == NP_ERR_EMMC_INIT && np_emmc_switch_partition(0U) == NP_ERR_EMMC_INIT &&
          np_emmc_rpmb_ops()->write_frame(NULL, buf, false) == NP_ERR_EMMC_INIT, "every other call fails");
    CHECK(M.accesses == 0U, "no register was read or written");
}

/* @verifies REQ-SW02-29#a */
static void test_an_incomplete_board_is_refused(void)
{
    static const char *const WHAT[] = { "no controller", "no supply", "no width", "a width of 2", "a missing data pin",
        "no port of that name", "pin 16", "function 16", "one pin used twice", "no such pull", "no such speed",
        "a supply the board does not promise is up" };
    for (unsigned i = 0U; i < sizeof WHAT / sizeof WHAT[0]; i++) {
        power_on();
        np_board_emmc_t *b = &np_host_board;
        switch (i) {
        case 0: b->controller = NP_EMMC_CTRL_NOT_CHOSEN; break;
        case 1: b->io_supply = NP_EMMC_IO_NOT_CHOSEN; break;
        case 2: b->width = 0U; break;
        case 3: b->width = 2U; break;
        case 4: b->pins[NP_EMMC_PIN_D0 + 7].port = 0; break;
        case 5: b->pins[0].port = 'I'; break;
        case 6: b->pins[0].pin = 16U; break;
        case 7: b->pins[0].af = 16U; break;
        case 8: b->pins[1] = b->pins[0]; break;
        case 9: b->pins[2].pull = 2U; break;
        case 10: b->pins[2].speed = 4U; break;
        default: b->io_supply_up_first = false; break;
        }
        CHECK(np_emmc_init() == NP_ERR_EMMC_INIT && M.accesses == 0U, WHAT[i]);
    }
}

/* @verifies REQ-SW02-29#a */
static void test_the_pins_must_be_on_the_declared_supply(void)
{
    /* DS14791 Rev 12, Table 18 and p. 112, as bit masks per port; every other pin is on VDD. */
    static const struct { char port; uint32_t v2, v3, v4, v5, unknown; } LIST[] = {
        { 'A', 0U, 0U, 0U, 0U, 0U },      { 'B', 0U, 0U, 0U, 0U, 0U }, { 'C', 0U, 0U, 0x1FC2U, 0x3DU, 0xE000U },
        { 'D', 0U, 0U, 0U, 0U, 0U },      { 'E', 0U, 0U, 0U, 0x10U, 0U },  { 'F', 0U, 0U, 0U, 0U, 0U },
        { 'G', 0U, 0U, 0U, 0U, 0U },      { 'H', 0U, 0U, 0x204U, 0U, 3U }, { 'N', 0U, 0x1FFFU, 0U, 0U, 0U },
        { 'O', 0x3FU, 0U, 0U, 0U, 0U },   { 'P', 0xFFFFU, 0U, 0U, 0U, 0U }, { 'Q', 0U, 0U, 0U, 0U, 0U } };
    for (unsigned i = 0U; i < sizeof LIST / sizeof LIST[0]; i++) {
        for (uint8_t p = 0U; p < 16U; p++) {
            const uint32_t b = 1UL << p;
            np_emmc_io_supply_t want = (LIST[i].v2 & b) ? NP_EMMC_IO_VDDIO2 : (LIST[i].v3 & b) ? NP_EMMC_IO_VDDIO3 :
                (LIST[i].v4 & b) ? NP_EMMC_IO_VDDIO4 : (LIST[i].v5 & b) ? NP_EMMC_IO_VDDIO5 :
                (LIST[i].unknown & b) ? NP_EMMC_IO_NOT_CHOSEN : NP_EMMC_IO_VDD;
            CHECK(np_board_pin_supply(LIST[i].port, p) == want, "the datasheet's list");
        }
    }
    for (int s = NP_EMMC_IO_VDD; s <= NP_EMMC_IO_VDDIO5; s++) {
        for (int other = NP_EMMC_IO_VDD; other <= NP_EMMC_IO_VDDIO5; other++) {
            power_on();
            set_pins((np_emmc_io_supply_t)s);
            np_host_board.io_supply = (np_emmc_io_supply_t)other;
            CHECK((np_emmc_init() == NP_OK) == (s == other) && (s == other || M.accesses == 0U),
                  "pins on another supply are refused before a register is touched");
        }
    }
    power_on();
    np_host_board.pins[0] = (np_board_pin_t){ 'H', 0U, 11U, 1U, 2U };
    CHECK(np_emmc_init() == NP_ERR_EMMC_INIT && M.accesses == 0U, "so is a pin on none of these supplies");
}

/* ── Start-up ────────────────────────────────────────────────────────────── */

/* @verifies REQ-SW02-18#a,b REQ-SW02-19#c REQ-SW02-29#b */
static void test_start_up(void)
{
    static const uint8_t WIDTHS[] = { 1U, 4U, 8U };
    for (unsigned i = 0U; i < 3U; i++) {
        for (int ctrl = NP_EMMC_CTRL_SDMMC1; ctrl <= NP_EMMC_CTRL_SDMMC2; ctrl++) {
            power_on();
            np_host_board.width = WIDTHS[i];
            np_host_board.controller = (np_emmc_ctrl_t)ctrl;
            CHECK(np_emmc_init() == NP_OK && M.breach == NULL, "starts from a card the boot ROM has used");
            if (M.breach) printf("  breach: %s\n", M.breach);
            CHECK(strncmp(M.trace, "0,1,2,3,7,13,16,8,", 18) == 0, "CMD0 first, then identification");
            CHECK(M.ext_csd[183] == i && M.ext_csd[185] == 1U && M.ext_csd[175] == 1U, "width, timing and erase group are set");
            CHECK(card_clock() == 50000000U, "50 MHz from a 200 MHz input");
            CHECK(s_part == NP_EMMC_USER_AREA && M.ext_csd[179] == 0x48U, "the user area, with the boot ROM's setting kept");
            CHECK((M.sd[NP_SDMMC_CLKCR / 4U] & NP_SDMMC_HWFC_EN) != 0U && M.sd[NP_SDMMC_IDMACTRL / 4U] == 0U &&
                  M.sd[NP_SDMMC_MASK / 4U] == 0U, "flow control on, DMA and interrupts off");
        }
    }
    CHECK(M.gpio[2][NP_GPIO_AFR0 / 4U] == 0xBB0000B0U && M.gpio[2][NP_GPIO_AFR0 / 4U + 1U] == 0xBBBBBU &&
          M.gpio[2][0] == 0x02AAA008U, "port C's eight pins are the alternate function");
    CHECK(M.gpio[7][NP_GPIO_AFR0 / 4U] == 0x00000B00U && M.gpio[7][NP_GPIO_AFR0 / 4U + 1U] == 0xB0U &&
          M.gpio[7][0] == 0x80020U, "port H's two too");
    CHECK(M.pwr[NP_PWR_SVMCR1 / 4U] == NP_PWR_VDDIO4SV, "the pins' supply is declared valid");
    uint32_t n = M.commands;
    CHECK(np_emmc_init() == NP_OK && M.commands == n, "a second call does nothing");

    static const struct { np_emmc_io_supply_t s; uint32_t reg, bit, cccr; } SUP[] = {
        { NP_EMMC_IO_VDD, NP_PWR_SVMCR3, 0U, NP_SYSCFG_VDDCCCR },
        { NP_EMMC_IO_VDDIO2, NP_PWR_SVMCR3, 0x100U, NP_SYSCFG_VDDIO2CCCR },
        { NP_EMMC_IO_VDDIO3, NP_PWR_SVMCR3, 0x200U, NP_SYSCFG_VDDIO3CCCR },
        { NP_EMMC_IO_VDDIO4, NP_PWR_SVMCR1, 0x100U, NP_SYSCFG_VDDIO4CCCR },
        { NP_EMMC_IO_VDDIO5, NP_PWR_SVMCR2, 0x100U, NP_SYSCFG_VDDIO5CCCR } };
    for (unsigned i = 0U; i < 5U; i++) {
        power_on();
        set_pins(SUP[i].s);
        CHECK(np_emmc_init() == NP_OK && M.breach == NULL && M.pwr[SUP[i].reg / 4U] == SUP[i].bit, "each supply sets its own bit");
        for (uint32_t off = 0U; off < sizeof M.syscfg; off += 4U) {
            CHECK(M.syscfg[off / 4U] == ((off == SUP[i].cccr) ? 0x287U : 0U), "and ST's fixed compensation, for that supply only");
        }
    }
}

/* @verifies REQ-SW02-19#c */
static void test_a_slow_card_stays_at_26_mhz(void)
{
    power_on();
    M.ext_csd[196] = 0x01U;
    CHECK(np_emmc_init() == NP_OK && M.breach == NULL && card_clock() == 25000000U, "DEVICE_TYPE without 52 MHz: 25 MHz");
}

/* @verifies REQ-SW02-19#a,c REQ-SW02-29#b */
static void test_start_up_fails_closed(void)
{
    power_on(); M.rcc[NP_RCC_SR / 4U] = 0U;
    CHECK(np_emmc_init() == NP_ERR_EMMC_INIT && M.commands == 0U, "a clock that cannot be determined: no command is sent");
    CHECK((M.rcc[NP_RCC_AHB5RSTR / 4U] & sd_bit()) != 0U, "and the controller is left in reset");
    power_on(); M.dma_stuck = 1U;
    CHECK(np_emmc_init() == NP_ERR_EMMC_INIT && M.commands == 0U, "a DMA that reads back on");
    power_on(); M.reset_stuck = 1U;
    CHECK(np_emmc_init() == NP_ERR_EMMC_INIT && M.commands == 0U, "a reset that does not take");
    power_on(); M.clock_stuck = 1U;
    CHECK(np_emmc_init() == NP_ERR_EMMC_INIT && M.commands == 0U, "a clock gate that does not open");
    static const struct { np_emmc_io_supply_t s; uint32_t reg, bit; } LOW[] = {
        { NP_EMMC_IO_VDD, NP_PWR_SVMCR3, 1U << 24 },
        { NP_EMMC_IO_VDDIO2, NP_PWR_SVMCR3, 1U << 25 }, { NP_EMMC_IO_VDDIO3, NP_PWR_SVMCR3, 1U << 26 },
        { NP_EMMC_IO_VDDIO4, NP_PWR_SVMCR1, 1U << 24 }, { NP_EMMC_IO_VDDIO5, NP_PWR_SVMCR2, 1U << 24 } };
    for (unsigned i = 0U; i < 5U; i++) {
        power_on(); set_pins(LOW[i].s); M.pwr[LOW[i].reg / 4U] = LOW[i].bit;
        CHECK(np_emmc_init() == NP_ERR_EMMC_INIT && M.breach == NULL && M.pwr[LOW[i].reg / 4U] == LOW[i].bit,
              "a supply already in the 1.8 V range is refused, and nothing is written");
    }
    power_on(); M.wrong_ext_csd_wide = true;
    CHECK(np_emmc_init() == NP_ERR_EMMC_INIT, "EXT_CSD that differs at the final width and speed");
    static const uint32_t SW[] = { 175U, 183U, 185U };
    for (unsigned i = 0U; i < 3U; i++) {
        power_on(); M.switch_error_at = SW[i];
        CHECK(np_emmc_init() == NP_ERR_EMMC_INIT && !s_ready, "a switch the card refuses");
    }
    M.switch_error_at = 0U;
    CHECK(np_emmc_init() == NP_OK, "a later call can succeed");
}

/* ── Faults at every command ─────────────────────────────────────────────── */

typedef struct { np_status_t ret; uint8_t *buf; } run_t;
typedef np_status_t (*op_t)(uint8_t *buf);

static np_status_t op_init(uint8_t *b)   { (void)b; return np_emmc_init(); }
static np_status_t op_read1(uint8_t *b)  { return np_emmc_read(9U, b, 1U); }
static np_status_t op_read5(uint8_t *b)  { return np_emmc_read(20U, b, 5U); }
static np_status_t op_write1(uint8_t *b) { return np_emmc_write(9U, b, 1U); }
static np_status_t op_write5(uint8_t *b) { return np_emmc_write(20U, b, 5U); }
static np_status_t op_verify(uint8_t *b) { return np_emmc_write_verify(20U, b, 5U); }
static np_status_t op_ext(uint8_t *b)    { return np_emmc_read_ext_csd(b); }
static np_status_t op_part(uint8_t *b)   { (void)b; return np_emmc_switch_partition(NP_EMMC_BOOT_PART_2); }

/* Every rule that must hold whatever was injected. */
static void after_fault(np_status_t ret, uint32_t k, int f)
{
    if (M.breach) { printf("  fault %d at command %u: %s\n", f, (unsigned)k, M.breach); CHECK(false, "a rule was broken"); }
    CHECK(M.waited_ms < 10000U, "the operation is bounded");
    (void)ret;
    /* The driver never believes it is in a partition the card is not in. */
    CHECK(!s_ready || s_part == (M.ext_csd[179] & 7U), "the driver knows the partition");
    CHECK((M.ext_csd[179] & 0xF8U) == 0x48U, "the boot ROM's setting is kept");
}

/* @verifies REQ-SW02-29#c,d REQ-SW02-18#c */
static void test_a_fault_at_every_command(void)
{
    static const struct { const char *name; op_t op; uint32_t lba, n; bool reads, writes; } OPS[] = {
        { "init",             op_init,   0U,  0U, false, false },
        { "read 1",           op_read1,  9U,  1U, true,  false },
        { "read 5",           op_read5,  20U, 5U, true,  false },
        { "write 1",          op_write1, 9U,  1U, false, true  },
        { "write 5",          op_write5, 20U, 5U, false, true  },
        { "write and verify", op_verify, 20U, 5U, false, true  },
        { "EXT_CSD",          op_ext,    0U,  0U, false, false },
        { "partition",        op_part,   0U,  0U, false, false },
    };
    static uint8_t buf[5U * 512U], want[5U * 512U];
    unsigned injected = 0U, refused = 0U;

    for (unsigned o = 0U; o < sizeof OPS / sizeof OPS[0]; o++) {
        if (OPS[o].op == op_init) power_on(); else started();
        for (uint32_t s = 0U; s < 5U; s++) fill(&buf[s * 512U], 5000U + s);
        CHECK(OPS[o].op(buf) == NP_OK && M.breach == NULL, OPS[o].name);
        const uint32_t steps = M.commands;

        for (int f = F_NONE + 1; f < F_COUNT; f++) {
            for (uint32_t k = 1U; k <= steps; k++) {
                if (OPS[o].op == op_init) power_on(); else started();
                M.fault = (fault_t)f; M.fault_at = k;
                for (uint32_t s = 0U; s < 5U; s++) {
                    fill(&want[s * 512U], (OPS[o].reads ? OPS[o].lba : 5000U) + s);
                    fill(&buf[s * 512U], 5000U + s);
                }
                np_status_t ret = OPS[o].op(buf);
                if (!M.hit) continue;
                injected++;
                refused += (ret != NP_OK) ? 1U : 0U;
                after_fault(ret, k, f);
                if (OPS[o].reads) {
                    CHECK(ret == NP_OK ? memcmp(buf, want, OPS[o].n * 512U) == 0 : zeroed(buf, OPS[o].n * 512U),
                          "a read gives the right data, or an error and none");
                }
                if (OPS[o].writes && ret == NP_OK) {
                    CHECK(memcmp(M.nand[0][OPS[o].lba], want, OPS[o].n * 512U) == 0, "a write reported good is in the card");
                }
                if (OPS[o].op == op_ext) {
                    CHECK(ret == NP_OK ? memcmp(buf, M.ext_csd, 512U) == 0 : zeroed(buf, 512U), "EXT_CSD is right or cleared");
                }
                if (f >= F_DATA_CRC && f != F_STAYS_BUSY) CHECK(ret != NP_OK, "no data fault is ever reported good");
                if (f <= F_COMMAND_LAST && k == 1U && (OPS[o].reads || OPS[o].writes)) {
                    CHECK(ret != NP_OK, "no bad answer to the first command (CMD17, CMD23 or CMD24) is accepted");
                }
                if (f == F_STAYS_BUSY) CHECK(ret == NP_ERR_TIMEOUT, "a card that stays busy is a time-out");
                if (OPS[o].op != op_init && OPS[o].op != op_part && ret != NP_OK) {
                    uint8_t one[512], exp[512];
                    fill(exp, 100U);
                    CHECK(np_emmc_read(100U, one, 1U) == NP_OK && memcmp(one, exp, 512U) == 0,
                          "one fault does not stop the next read");
                }
            }
        }
    }
    CHECK(injected > 300U && refused > 200U, "the faults reached the commands");
}

/* @verifies REQ-SW02-29#d */
static void test_a_card_that_does_not_come_back(void)
{
    uint8_t b[512];
    started();
    M.fault = F_NO_RESPONSE; M.fault_at = 1U; M.sticky = true;
    CHECK(np_emmc_read(9U, b, 1U) != NP_OK && zeroed(b, 512U) && !s_ready, "the driver gives up");
    uint32_t n = M.commands;
    CHECK(np_emmc_write(9U, b, 1U) == NP_ERR_EMMC_INIT && np_emmc_switch_partition(0U) == NP_ERR_EMMC_INIT &&
          M.commands == n, "and sends nothing more");
    M.fault = F_NONE;
    CHECK(np_emmc_init() == NP_OK && np_emmc_read(9U, b, 1U) == NP_OK, "until it is started again");
    CHECK(M.breach == NULL, "no rule was broken");
}

/* ── Partitions ──────────────────────────────────────────────────────────── */

/* @verifies REQ-SW02-29#e */
static void test_partitions(void)
{
    uint8_t b[512], w[512];
    started();
    for (uint8_t p = 1U; p <= 2U; p++) {
        CHECK(np_emmc_switch_partition(p) == NP_OK && M.ext_csd[179] == (0x48U | p), "only the access bits change");
        fill(w, p * 1000U + 4U);
        CHECK(np_emmc_read(4U, b, 1U) == NP_OK && memcmp(b, w, 512U) == 0, "the read comes from that partition");
    }
    CHECK(np_emmc_switch_partition(4U) == NP_ERR_INVALID_ARG && s_part == 2U, "no such partition");
    CHECK(np_emmc_switch_partition(NP_EMMC_USER_AREA) == NP_OK && M.breach == NULL, "back to the user area");

    M.switch_error_at = 179U;
    CHECK(np_emmc_switch_partition(1U) != NP_OK, "a switch the card refuses");
    fill(w, 4U);
    CHECK(np_emmc_read(4U, b, 1U) == NP_OK && memcmp(b, w, 512U) == 0 && M.cmd0s == 1U, "leaves the user area, after a restart");
    M.switch_error_at = 0U;

    /* A block failure outside the user area comes back to the same partition. */
    CHECK(np_emmc_switch_partition(2U) == NP_OK, "boot partition 2");
    M.commands = 0U; M.fault = F_DATA_CRC; M.fault_at = 1U;
    CHECK(np_emmc_read(4U, b, 1U) == NP_ERR_EMMC_READ && s_part == 2U && (M.ext_csd[179] & 7U) == 2U, "a failed read there");
    fill(w, 2004U);
    CHECK(np_emmc_read(4U, b, 1U) == NP_OK && memcmp(b, w, 512U) == 0, "and the next one is from there");
    CHECK(M.breach == NULL, "no rule was broken");
}

/* Fakes for np_rollback_store_rpmb.c: one frame out, one frame in, no checks. */
static bool g_rpmb_seen;
np_status_t np_rpmb_key_get(uint8_t key[32]) { memset(key, 7, 32U); return NP_OK; }
void np_rpmb_wipe(void *p, size_t n) { memset(p, 0, n); }
np_status_t np_rpmb_read_block(const np_rpmb_ops_t *ops, const uint8_t key[NP_RPMB_KEY_SIZE], uint16_t address,
                               uint8_t data[NP_RPMB_DATA_SIZE])
{
    uint8_t f[512] = {0};
    (void)key; (void)address;
    g_rpmb_seen = (M.ext_csd[179] & 7U) == 3U;
    np_rpmb_put16(f, NP_RPMB_OFF_REQ_RESP, NP_RPMB_REQ_DATA_READ);
    np_status_t ret = ops->write_frame(ops->ctx, f, false);
    if (ret == NP_OK) ret = ops->read_frame(ops->ctx, f);
    memcpy(data, &f[NP_RPMB_OFF_DATA], NP_RPMB_DATA_SIZE);
    return ret;
}
np_status_t np_rpmb_write_block(const np_rpmb_ops_t *ops, const uint8_t key[NP_RPMB_KEY_SIZE], uint16_t address,
                                const uint8_t data[NP_RPMB_DATA_SIZE])
{
    (void)ops; (void)key; (void)address; (void)data;
    return NP_ERR_GENERIC;
}

/* @verifies REQ-SW02-29#e */
static void test_the_rpmb_is_never_left_selected(void)
{
    uint32_t floor;
    uint8_t  b[512], w[512];
    fill(w, 9U);
    started();
    CHECK(np_rollback_store_read(&floor) == NP_ERR_ROLLBACK_STORE && g_rpmb_seen, "the store reached the RPMB (the model holds no record)");
    CHECK((M.ext_csd[179] & 7U) == 0U && M.breach == NULL, "and left the user area selected");
    const uint32_t steps = M.commands;
    for (int f = F_NONE + 1; f < F_COUNT; f++) {
        for (uint32_t k = 1U; k <= steps; k++) {
            started();
            M.fault = (fault_t)f; M.fault_at = k;
            (void)np_rollback_store_read(&floor);
            after_fault(NP_OK, k, f);
            /* Either the user area is back, or no block can be read or written. */
            np_status_t ret = np_emmc_read(9U, b, 1U);
            CHECK(ret == NP_OK ? memcmp(b, w, 512U) == 0 : zeroed(b, 512U), "a read never comes from another partition");
            CHECK(ret == NP_OK, "and one fault never costs the card");
        }
    }
    /* A card that is gone from command k on: nothing can be read, from anywhere. */
    for (uint32_t k = 1U; k <= steps; k++) {
        started();
        M.fault = F_NO_RESPONSE; M.fault_at = k; M.sticky = true;
        CHECK(np_rollback_store_read(&floor) != NP_OK && !s_ready, "the floor is unreadable and the driver has stopped");
        CHECK(np_emmc_read(9U, b, 1U) == NP_ERR_EMMC_INIT && zeroed(b, 512U), "so no partition can be read by mistake");
        CHECK(M.breach == NULL, "no rule was broken");
    }
}

/* @verifies REQ-SW02-29#f */
static void test_the_rpmb_transport(void)
{
    const np_rpmb_ops_t *ops = np_emmc_rpmb_ops();
    uint8_t f[512], g[512];
    started();
    fill(f, 1U);
    np_rpmb_put16(f, NP_RPMB_OFF_REQ_RESP, NP_RPMB_REQ_DATA_WRITE);
    CHECK(ops->write_frame(NULL, f, true) == NP_ERR_EMMC_INIT && ops->read_frame(NULL, g) == NP_ERR_EMMC_INIT &&
          M.commands == 0U, "refused while the user area is selected");
    CHECK(np_emmc_switch_partition(NP_EMMC_RPMB_ACCESS) == NP_OK, "select");
    M.trace[0] = '\0';
    CHECK(ops->write_frame(NULL, f, true) == NP_OK && memcmp(M.rpmb, f, 512U) == 0 && strncmp(M.trace, "23,25,13,", 9) == 0,
          "CMD23, CMD25, then the card's status");
    M.trace[0] = '\0';
    CHECK(ops->read_frame(NULL, g) == NP_OK && memcmp(g, f, 512U) == 0 && strcmp(M.trace, "23,18,") == 0, "CMD23, CMD18");
    CHECK(np_emmc_read(0U, g, 1U) == NP_ERR_EMMC_INIT && np_emmc_write(0U, f, 1U) == NP_ERR_EMMC_INIT, "no block command to the RPMB");

    np_rpmb_put16(f, NP_RPMB_OFF_REQ_RESP, NP_RPMB_REQ_KEY_PROGRAM);
    uint32_t n = M.commands;
    CHECK(ops->write_frame(NULL, f, true) == NP_ERR_INVALID_ARG && ops->write_frame(NULL, f, false) == NP_ERR_INVALID_ARG &&
          M.commands == n, "a key-programming frame is never sent");
    CHECK(M.breach == NULL, "no rule was broken");
}

/* ── Arguments, large transfers, erase, zero, SANITIZE ───────────────────── */

/* @verifies REQ-SW02-29#c */
static void test_arguments_and_addresses(void)
{
    static uint8_t b[SECTORS * 512U];
    started();
    CHECK(np_emmc_read(0U, NULL, 1U) == NP_ERR_INVALID_ARG && np_emmc_read(0U, b, 0U) == NP_ERR_INVALID_ARG &&
          np_emmc_write(0U, NULL, 1U) == NP_ERR_INVALID_ARG && np_emmc_write(0U, b, 0U) == NP_ERR_INVALID_ARG &&
          np_emmc_read_ext_csd(NULL) == NP_ERR_INVALID_ARG, "no buffer, or no blocks");
    memset(b, 0xA5, sizeof b);
    CHECK(np_emmc_read(UINT32_MAX, b, 2U) == NP_ERR_INVALID_ARG && zeroed(b, 1024U) && b[1024] == 0xA5U, "a range that wraps");
    b[0] = 0xA5U;
    CHECK(np_emmc_read(0U, b, UINT32_MAX / 512U + 1U) == NP_ERR_INVALID_ARG && b[0] == 0xA5U, "a size over 32 bits is no buffer");
    CHECK(M.commands == 0U, "nothing was sent for any of them");
    CHECK(np_emmc_read(SECTORS, b, 1U) == NP_ERR_EMMC_READ && zeroed(b, 512U), "an address past the end, on the card's word");
    CHECK(np_emmc_write(SECTORS, b, 1U) == NP_ERR_EMMC_WRITE, "for a write too");

    CHECK(np_emmc_read(0U, b, SECTORS) == NP_OK && memcmp(b, M.nand[0], sizeof b) == 0, "a whole partition in one call");
    CHECK(np_emmc_write(1U, &b[1], 3U) == NP_OK && memcmp(M.nand[0][1], &b[1], 1536U) == 0, "from an odd address");
    CHECK(M.breach == NULL, "no rule was broken");
}

/* @verifies REQ-SW02-29#d */
static void test_a_write_the_card_drops_is_found_by_verify(void)
{
    uint8_t b[512];
    started();
    fill(b, 77U);
    CHECK(np_emmc_write_verify(3U, b, 1U) == NP_OK, "a good write verifies");
    M.commands = 0U;
    M.fault = F_PROGRAM_FAILS; M.fault_at = 1U;
    fill(b, 78U);
    CHECK(np_emmc_write_verify(3U, b, 1U) == NP_ERR_EMMC_WRITE, "a write the card reports as failed is reported");
}

/* @verifies REQ-SW02-17#a,b REQ-SW02-18#d REQ-SW02-13#a REQ-SW02-21#a */
static void test_erase_zero_and_sanitize(void)
{
    started();
    CHECK(np_emmc_erase(0U, 2048U) == NP_OK && M.erased, "a whole 1 MiB group is erased");
    M.erased = false;
    CHECK(np_emmc_erase(1U, 2048U) == NP_ERR_EMMC_ERASE_UNALIGNED && !M.erased, "a range off the group is refused");
    M.ext_csd[175] = 0U;
    CHECK(np_emmc_erase(0U, 2048U) == NP_ERR_EMMC_ERASE_UNALIGNED && !M.erased, "an unknown group is refused");

    CHECK(np_emmc_zero(10U, 21U) == NP_OK && zeroed(M.nand[0][10], 21U * 512U) && M.nand[0][9][0] != 0U &&
          M.nand[0][31][1] != 0U, "exactly the range is zeroed");
    M.commands = 0U; M.fault = F_PROGRAM_FAILS; M.fault_at = 2U;
    CHECK(np_emmc_zero(40U, 16U) == NP_ERR_EMMC_WRITE, "a failed chunk fails the whole step");
    M.fault = F_NONE;

    CHECK(np_emmc_switch_partition(1U) == NP_OK && np_emmc_sanitize() == NP_OK && M.sanitized && s_part == 0U,
          "SANITIZE runs from the user area");
    M.sanitized = false; M.ext_csd[231] = 0U;
    CHECK(np_emmc_sanitize() == NP_ERR_EMMC_SANITIZE_UNSUPPORTED && !M.sanitized, "a card without it: no success, no other erase");
    M.ext_csd[231] = 0x40U; M.switch_error_at = 165U;
    CHECK(np_emmc_sanitize() == NP_ERR_EMMC_WRITE, "a card that refuses it");
    CHECK(M.breach == NULL, "no rule was broken");
}

/* @verifies REQ-SW02-29#g */
static void test_the_cid(void)
{
    /* Field by field (JESD84-B51 §7.2): manufacturer 0x15, device type 1, OEM 0, name
     * "8GTF4R", revision 0x06, serial 0x12345678, date 0xA9, CRC7.  A made-up serial, not
     * a CID read from a part. */
    static const uint8_t WANT[15] = { 0x15U, 0x01U, 0x00U, '8', 'G', 'T', 'F', '4', 'R', 0x06U,
                                      0x12U, 0x34U, 0x56U, 0x78U, 0xA9U };
    static const uint8_t CMD0_BITS[5] = { 0x40U, 0U, 0U, 0U, 0U }, CMD17_BITS[5] = { 0x51U, 0U, 0U, 0U, 0U };
    uint8_t cid[16];
    CHECK(np_emmc_crc7(CMD0_BITS, 5U) == 0x4AU && np_emmc_crc7(CMD17_BITS, 5U) == 0x2AU, "CRC7 of CMD0 and CMD17, the published values");

    power_on();
    memset(cid, 0xA5, sizeof cid);
    CHECK(np_emmc_read_cid(cid) == NP_ERR_EMMC_INIT && zeroed(cid, 16U), "refused and cleared before start-up");
    started();
    CHECK(np_emmc_read_cid(cid) == NP_OK && memcmp(cid, WANT, 15U) == 0, "most significant byte first");
    CHECK(cid[0] == 0x15U, "the manufacturer ID is cid[0]");
    CHECK(cid[15] == (uint8_t)(crc7_long_division() << 1 | 1U), "cid[15] is the CRC and the constant 1");
    CHECK(M.commands == 0U && np_emmc_read_cid(NULL) == NP_ERR_INVALID_ARG, "no command is sent");

    static const uint8_t ORDER[2][4] = { { 3U, 2U, 1U, 0U }, { 1U, 0U, 3U, 2U } };
    const uint32_t w[4] = { M.cid[0], M.cid[1], M.cid[2], M.cid[3] };
    for (unsigned o = 0U; o < 2U; o++) {
        uint32_t x[4];
        for (unsigned i = 0U; i < 4U; i++) x[i] = w[ORDER[o][i]];
        CHECK(!np_emmc_cid_bytes(x, cid), "words in another order are refused");
    }
    uint32_t y[4];
    for (unsigned i = 0U; i < 4U; i++) y[i] = w[i] >> 24 | (w[i] >> 8 & 0xFF00U) | (w[i] << 8 & 0xFF0000U) | w[i] << 24;
    CHECK(!np_emmc_cid_bytes(y, cid), "so are bytes in another order");
    for (unsigned b = 1U; b < 128U; b++) {
        uint32_t z[4] = { w[0], w[1], w[2], w[3] };
        z[3U - b / 32U] ^= 1UL << (b % 32U);
        CHECK(!np_emmc_cid_bytes(z, cid), "and any one wrong bit");
    }
    /* A blank CID passes its own CRC (0 for zeros, 0x7F for ones), so it needs a rule. */
    static const uint8_t ZEROS15[15] = { 0U };
    uint8_t ones[15];
    memset(ones, 0xFF, sizeof ones);
    CHECK(np_emmc_crc7(ZEROS15, 15U) == 0U && np_emmc_crc7(ones, 15U) == 0x7FU, "the CRC cannot see a blank CID");
    for (unsigned i = 0U; i < 4U; i++) {
        const uint32_t v = (i < 2U) ? 0U : UINT32_MAX;
        const uint32_t z[4] = { v, v, v, v ^ (i & 1U) };
        CHECK(!np_emmc_cid_bytes(z, cid), "all zeros or all ones is no CID, whatever its last bit");
        power_on();
        memcpy(M.cid, z, sizeof M.cid);
        CHECK(np_emmc_init() == NP_OK, "a blank CID does not stop the card");
        memset(cid, 0xA5, sizeof cid);
        CHECK(np_emmc_read_cid(cid) == NP_ERR_EMMC_READ && zeroed(cid, 16U), "and is never given out");
    }
    power_on();
    M.cid[1] ^= 0x100U;
    CHECK(np_emmc_init() == NP_OK, "a damaged CID does not stop the card");
    memset(cid, 0xA5, sizeof cid);
    CHECK(np_emmc_read_cid(cid) == NP_ERR_EMMC_READ && zeroed(cid, 16U), "but is never given out");
}

/* ── The clock ───────────────────────────────────────────────────────────── */

static np_ahb_clk_regs_t clk_app(void)
{
    np_ahb_clk_regs_t r;
    memset(&r, 0, sizeof r);
    r.sr = NP_RCC_HSI | NP_RCC_HSE | NP_RCC_PLL1; r.cfgr1 = NP_RCC_SWS_FIELDS; r.cfgr2 = NP_RCC_HPRE_DIV2;
    r.ic2cfgr = 2UL << NP_RCC_ICINT_POS; r.divenr = NP_RCC_IC2EN;
    r.pll[0][0] = PLL_ON_HSE; r.pll[0][2] = PLL_OUT;
    return r;
}

/* @verifies REQ-SW02-19#a */
static void test_the_input_clock(void)
{
    np_ahb_clk_regs_t r = clk_app();
    CHECK(np_ahb_max_hz(&r) == 200000000U, "the application's AHB: 200 MHz");
    for (uint32_t n = 1U; n < 4U; n++) {
        r = clk_app();
        memcpy(r.pll[n], r.pll[0], sizeof r.pll[0]); memset(r.pll[0], 0, sizeof r.pll[0]);
        r.sr = NP_RCC_HSE | (NP_RCC_PLL1 << n); r.ic2cfgr |= n << NP_RCC_ICSEL_POS;
        CHECK(np_ahb_max_hz(&r) == 200000000U, "the same from PLL2, PLL3 or PLL4");
    }
    r = clk_app(); r.cfgr1 = 0U; r.cfgr2 = 0U;
    CHECK(np_ahb_max_hz(&r) == 67200000U, "the internal oscillator counts 5% fast");
    r.hsicfgr = 3UL << NP_RCC_HSIDIV_POS;
    CHECK(np_ahb_max_hz(&r) == 8400000U, "divided by 8");
    r = clk_app(); r.cfgr1 = 2UL << NP_RCC_SYSSWS_POS;
    CHECK(np_ahb_max_hz(&r) == NP_BOARD_HSE_HZ / 2U, "straight from the crystal");
    r = clk_app(); r.pll[0][0] = (4UL << NP_RCC_DIVM_POS) | (75UL << NP_RCC_DIVN_POS);
    CHECK(np_ahb_max_hz(&r) == 210000000U, "1200 MHz from the internal oscillator: 210, not 200");
    r = clk_app(); r.pll[0][1] = 1U;
    CHECK(np_ahb_max_hz(&r) == 208000000U, "a fractional factor is rounded up");
    r = clk_app(); r.pll[0][2] = NP_RCC_PDIVEN | NP_RCC_MODSSDIS | (3UL << 24) | (2UL << 27);
    CHECK(np_ahb_max_hz(&r) == 33333334U, "both post-dividers, rounded up");

    static const char *const WHY[] = { "PLL not locked", "divider off", "PLL bypassed", "PLL output off", "spread spectrum on",
        "no DIVM", "no DIVN", "no PDIV1", "no PDIV2", "crystal not ready", "PLL from the MSI", "PLL from the I2S pin", "bus from the MSI" };
    for (unsigned i = 0U; i < sizeof WHY / sizeof WHY[0]; i++) {
        r = clk_app();
        switch (i) {
        case 0: r.sr &= ~NP_RCC_PLL1; break;
        case 1: r.divenr = 0U; break;
        case 2: r.pll[0][0] |= NP_RCC_PLLBYP; break;
        case 3: r.pll[0][2] &= ~NP_RCC_PDIVEN; break;
        case 4: r.pll[0][2] &= ~NP_RCC_MODSSDIS; break;
        case 5: r.pll[0][0] &= ~NP_RCC_DIVM_FIELD; break;
        case 6: r.pll[0][0] &= ~NP_RCC_DIVN_FIELD; break;
        case 7: r.pll[0][2] &= ~(7UL << NP_RCC_PDIV1_POS); break;
        case 8: r.pll[0][2] &= ~(7UL << NP_RCC_PDIV2_POS); break;
        case 9: r.sr &= ~NP_RCC_HSE; break;
        case 10: r.pll[0][0] = (r.pll[0][0] & ~NP_RCC_PLLSEL_FIELD) | (1UL << 28); break;
        case 11: r.pll[0][0] |= 3UL << 28; break;
        default: r.cfgr1 = 1UL << NP_RCC_SYSSWS_POS; break;
        }
        CHECK(np_ahb_max_hz(&r) == 0U, WHY[i]);
    }
    r = clk_app(); r.sr = 0U; r.cfgr1 = 0U;
    CHECK(np_ahb_max_hz(&r) == 0U, "the internal oscillator not ready");
}

/* @verifies REQ-SW02-19#b */
static void test_the_divider(void)
{
    static const uint32_t IN[]  = { 1U, 399999U, 400000U, 400001U, 8000000U, 48000000U, 51999999U, 52000001U, 67200000U,
                                    104000000U, 104000001U, 200000000U, 210000000U, 400000000U, 800000000U };
    static const uint32_t MAX[] = { NP_EMMC_FOD_MAX_HZ, NP_EMMC_FPP_BC_MAX_HZ, NP_EMMC_FPP_HS_MAX_HZ };
    np_sdmmc_div_t d;
    for (unsigned i = 0U; i < sizeof IN / sizeof IN[0]; i++) {
        for (unsigned j = 0U; j < 3U; j++) {
            CHECK(np_sdmmc_div_select(IN[i], MAX[j], &d) && d.clkdiv <= 1023U, "a divider exists");
            /* The clock must not exceed the limit, and one step less must. */
            uint64_t by = (d.clkdiv == 0U) ? 1U : 2U * d.clkdiv, less = (d.clkdiv <= 1U) ? 1U : 2U * (d.clkdiv - 1U);
            CHECK(IN[i] <= MAX[j] * by && (d.clkdiv == 0U || IN[i] > MAX[j] * less), "never over the limit, never slower than needed");
            CHECK(d.card_hz * by >= IN[i] && d.card_hz <= MAX[j], "the reported clock is an upper bound within the limit");
        }
    }
    CHECK(!np_sdmmc_div_select(0U, MAX[0], &d) && !np_sdmmc_div_select(IN[0], 0U, &d) &&
          !np_sdmmc_div_select(818400001U, MAX[0], &d) && np_sdmmc_div_select(818400000U, MAX[0], &d) && d.clkdiv == 1023U,
          "an unknown clock, no limit, or one no divider reaches is refused");
}

int main(void)
{
    test_nothing_is_touched_until_the_board_is_declared();
    test_an_incomplete_board_is_refused();
    test_the_pins_must_be_on_the_declared_supply();
    test_start_up();
    test_a_slow_card_stays_at_26_mhz();
    test_start_up_fails_closed();
    test_a_fault_at_every_command();
    test_a_card_that_does_not_come_back();
    test_partitions();
    test_the_rpmb_is_never_left_selected();
    test_the_rpmb_transport();
    test_arguments_and_addresses();
    test_a_write_the_card_drops_is_found_by_verify();
    test_erase_zero_and_sanitize();
    test_the_cid();
    test_the_input_clock();
    test_the_divider();
    if (g_fail != 0) { printf("FAILED (%d)\n", g_fail); return 1; }
    printf("OK\n");
    return 0;
}
