/*
 * NeurOne Bootloader — eMMC Driver (USDHC2)
 * Document: NP-FW-EMMC-001 Rev 1 §3, §8
 *
 * Drives the NXP i.MX RT1062 USDHC2 peripheral to access the 8 GB industrial
 * eMMC.  Supports:
 *   - Boot partition switching (hardware boot partitions 1/2 and user area)
 *   - Single and multi-block read/write
 *   - Write-with-readback verification for OTA bank programming
 *
 * Register map follows the i.MX RT1060 Reference Manual (Rev 3, §51).
 * Only the registers required by the bootloader are defined here; a full HAL
 * is not needed and would increase attack surface in boot-critical code.
 */

#include "np_emmc.h"
#include "np_emmc_sanitize.h"
#include "np_emmc_erase_range.h"
#include "np_emmc_rpmb.h"
#include "np_emmc_proto.h"
#include "np_usdhc_clock.h"
#include "np_config.h"

/* ── USDHC2 register map ──────────────────────────────────────────────────── */
#define USDHC2_BASE             NP_USDHC2_BASE

typedef struct {
    volatile uint32_t DS_ADDR;          /* 0x00 */
    volatile uint32_t BLK_ATT;         /* 0x04 */
    volatile uint32_t CMD_ARG;         /* 0x08 */
    volatile uint32_t CMD_XFR_TYP;     /* 0x0C */
    volatile uint32_t CMD_RSP0;        /* 0x10 */
    volatile uint32_t CMD_RSP1;        /* 0x14 */
    volatile uint32_t CMD_RSP2;        /* 0x18 */
    volatile uint32_t CMD_RSP3;        /* 0x1C */
    volatile uint32_t DATA_BUFF_ACC;   /* 0x20 */
    volatile uint32_t PRES_STATE;      /* 0x24 */
    volatile uint32_t PROT_CTRL;       /* 0x28 */
    volatile uint32_t SYS_CTRL;        /* 0x2C */
    volatile uint32_t INT_STATUS;      /* 0x30 */
    volatile uint32_t INT_STATUS_EN;   /* 0x34 */
    volatile uint32_t INT_SIGNAL_EN;   /* 0x38 */
    volatile uint32_t AUTOCMD12_ERR;   /* 0x3C */
    volatile uint32_t HOST_CTRL_CAP;   /* 0x40 */
    volatile uint32_t WTMK_LVL;        /* 0x44 */
    volatile uint32_t MIX_CTRL;        /* 0x48 */
    volatile uint32_t _pad0;           /* 0x4C */
    volatile uint32_t FORCE_EVENT;     /* 0x50 */
    volatile uint32_t ADMA_ERR_STATUS; /* 0x54 */
    volatile uint32_t ADMA_SYS_ADDR;   /* 0x58 */
    volatile uint32_t _pad1;           /* 0x5C */
    volatile uint32_t DLL_CTRL;        /* 0x60 */
    volatile uint32_t DLL_STATUS;      /* 0x64 */
    volatile uint32_t CLK_TUNE_CTRL;   /* 0x68 */
    volatile uint32_t _pad2[21];       /* 0x6C–0xBF */
    volatile uint32_t VEND_SPEC;       /* 0xC0 */
    volatile uint32_t MMC_BOOT;        /* 0xC4 */
    volatile uint32_t VEND_SPEC2;      /* 0xC8 */
    volatile uint32_t TUNING_CTRL;     /* 0xCC */
} usdhc_regs_t;

#define USDHC2 ((usdhc_regs_t *)USDHC2_BASE)

/* ── USDHC2 clock and pins (OI-RESET-01, REQ-SW02-19) ────────────────────── */
/* Register addresses and offsets from the vendored MIMXRT1062.h (CCM_BASE,   */
/* CCM_ANALOG_BASE, XTALOSC24M_BASE and their _Type layouts), checked against  */
/* it 2026-12-01.  The clock gate is CCM_CCGR6 CG2: MCUXpresso SDK 2.16.0     */
/* fsl_clock.h, kCLOCK_Usdhc2 = (6U << 8U) | CCM_CCGR6_CG2_SHIFT.             */
#define NP_CCM_BASE                 0x400FC000UL
#define NP_CCM_CSCMR1               (*(volatile uint32_t *)(NP_CCM_BASE + 0x1CU))
#define NP_CCM_CSCDR1               (*(volatile uint32_t *)(NP_CCM_BASE + 0x24U))
#define NP_CCM_CCGR6                (*(volatile uint32_t *)(NP_CCM_BASE + 0x80U))
#define NP_CCM_CCGR6_CG2            (0x3U << 4)     /* on in run and wait     */
#define NP_CCM_ANALOG_BASE          0x400D8000UL
#define NP_CCM_ANALOG_PLL_SYS       (*(volatile uint32_t *)(NP_CCM_ANALOG_BASE + 0x30U))
#define NP_CCM_ANALOG_PLL_SYS_NUM   (*(volatile uint32_t *)(NP_CCM_ANALOG_BASE + 0x50U))
#define NP_CCM_ANALOG_PLL_SYS_DENOM (*(volatile uint32_t *)(NP_CCM_ANALOG_BASE + 0x60U))
#define NP_CCM_ANALOG_PFD_528       (*(volatile uint32_t *)(NP_CCM_ANALOG_BASE + 0x100U))
#define NP_XTALOSC24M_LOWPWR_CTRL   (*(volatile uint32_t *)(NP_CCM_ANALOG_BASE + 0x270U))

/* The board's 24 MHz crystal, PROVISIONAL (UC-247): the RT1062 reference     */
/* design uses 24 MHz, and the clock tree's PLL arithmetic assumes it, but no */
/* NeurOne board exists to say so.  Used only while OSC_SEL selects the       */
/* crystal; a wrong figure here gives a wrong root, which is why it is a row. */
#define NP_BOARD_XTAL_HZ            24000000UL

/* USDHC2's pads, PROVISIONAL (UC-248).  The RT1062 offers USDHC2 on two pad  */
/* sets, GPIO_SD_B1 and GPIO_AD_B1 (MCUXpresso SDK 2.16.0 fsl_iomuxc.h), and   */
/* which one the eMMC is wired to is a board decision that has not been made. */
/* This table is the SD_B1 set, all ALT0, with the input-select (daisy)       */
/* registers fsl_iomuxc.h gives for each.  It must also be the set the boot   */
/* ROM boots from (eFuse BOOT_CFG), or the ROM and this driver disagree on    */
/* the card.  Pad electrical settings (SW_PAD_CTL) are not written: they are  */
/* the board's too, and the ROM's settings stand until it is designed.        */
typedef struct {
    uint32_t mux;       /* SW_MUX_CTL_PAD register                            */
    uint32_t input;     /* SELECT_INPUT register, 0 when the pad has none     */
    uint32_t daisy;     /* value for it                                       */
} np_usdhc_pad_t;

static const np_usdhc_pad_t NP_USDHC2_PADS[] = {
    { 0x401F81D4UL, 0x401F85F4UL, 0x0UL },  /* GPIO_SD_B1_00  DATA3           */
    { 0x401F81D8UL, 0x401F85F0UL, 0x0UL },  /* GPIO_SD_B1_01  DATA2           */
    { 0x401F81DCUL, 0x401F85ECUL, 0x0UL },  /* GPIO_SD_B1_02  DATA1           */
    { 0x401F81E0UL, 0x401F85E8UL, 0x0UL },  /* GPIO_SD_B1_03  DATA0           */
    { 0x401F81E4UL, 0x401F85DCUL, 0x0UL },  /* GPIO_SD_B1_04  CLK             */
    { 0x401F81E8UL, 0x401F85E4UL, 0x0UL },  /* GPIO_SD_B1_05  CMD             */
    { 0x401F81ECUL, 0x0UL,        0x0UL },  /* GPIO_SD_B1_06  RESET_B         */
    { 0x401F81F4UL, 0x401F85F8UL, 0x0UL },  /* GPIO_SD_B1_08  DATA4           */
    { 0x401F81F8UL, 0x401F85FCUL, 0x0UL },  /* GPIO_SD_B1_09  DATA5           */
    { 0x401F81FCUL, 0x401F8600UL, 0x0UL },  /* GPIO_SD_B1_10  DATA6           */
    { 0x401F8200UL, 0x401F8604UL, 0x0UL },  /* GPIO_SD_B1_11  DATA7           */
};
#define NP_USDHC2_PAD_ALT0          0x0UL

/* Selected USDHC register bit definitions */
#define USDHC_SYS_CTRL_RSTA         (1U << 24)  /* software reset all       */
#define USDHC_SYS_CTRL_RSTC         (1U << 25)  /* software reset cmd line  */
#define USDHC_SYS_CTRL_RSTD         (1U << 26)  /* software reset data      */
#define USDHC_PRES_STATE_CIHB       (1U << 0)   /* cmd inhibit              */
#define USDHC_PRES_STATE_CDIHB      (1U << 1)   /* data inhibit             */
#define USDHC_PRES_STATE_SDSTB      (1U << 3)   /* SD clock stable          */
#define USDHC_INT_STATUS_CC         (1U << 0)   /* command complete         */
#define USDHC_INT_STATUS_TC         (1U << 1)   /* transfer complete        */
#define USDHC_INT_STATUS_CTOE       (1U << 16)  /* command timeout error    */
#define USDHC_INT_STATUS_CCE        (1U << 17)  /* command CRC error        */
#define USDHC_INT_STATUS_CEBE       (1U << 18)  /* command end bit error    */
#define USDHC_INT_STATUS_CIE        (1U << 19)  /* command index error      */
#define USDHC_INT_STATUS_DTOE       (1U << 20)  /* data timeout error       */
#define USDHC_INT_STATUS_DEBE       (1U << 22)  /* data end bit error       */
#define USDHC_INT_STATUS_DMAE       (1U << 28)  /* DMA error                */
#define USDHC_INT_ERR_MASK          (USDHC_INT_STATUS_CTOE | USDHC_INT_STATUS_CCE | \
                                     USDHC_INT_STATUS_CEBE | USDHC_INT_STATUS_CIE | \
                                     USDHC_INT_STATUS_DTOE | USDHC_INT_STATUS_DEBE | \
                                     USDHC_INT_STATUS_DMAE)
/* RSPTYP, CMD_XFR_TYP[17:16] (MIMXRT1062.h): 00 none, 01 136-bit,
 * 10 48-bit, 11 48-bit with busy check. */
#define USDHC_CMD_XFR_TYP_RSPTYP_NONE  (0x0U << 16)
#define USDHC_CMD_XFR_TYP_RSPTYP_136   (0x1U << 16)
#define USDHC_CMD_XFR_TYP_RSPTYP_48    (0x2U << 16)
#define USDHC_CMD_XFR_TYP_RSPTYP_48B   (0x3U << 16)
#define USDHC_CMD_XFR_TYP_DPSEL        (1U << 21)   /* data present           */
#define USDHC_CMD_XFR_TYP_CICEN        (1U << 20)   /* cmd index check enable */
#define USDHC_CMD_XFR_TYP_CCCEN        (1U << 19)   /* cmd CRC check enable   */
#define USDHC_MIX_CTRL_DMAEN           (1U << 0)
#define USDHC_MIX_CTRL_BCEN            (1U << 1)    /* block count enable     */
#define USDHC_MIX_CTRL_AC12EN          (1U << 2)    /* auto CMD12 enable      */
#define USDHC_MIX_CTRL_DTDSEL          (1U << 4)    /* 1 = read               */
#define USDHC_MIX_CTRL_MSBSEL          (1U << 5)    /* multi-block select     */
#define USDHC_PROT_CTRL_DTW_4BIT       (0x1U << 1)  /* 4-bit data width       */
#define USDHC_PROT_CTRL_DTW_8BIT       (0x2U << 1)  /* 8-bit data width       */

/* eMMC commands */
#define CMD6_SWITCH             6U
#define CMD8_SEND_EXT_CSD       8U
#define CMD13_SEND_STATUS       13U
#define CMD16_SET_BLOCKLEN      16U
#define CMD17_READ_SINGLE       17U
#define CMD18_READ_MULTI        18U
#define CMD23_SET_BLOCK_COUNT   23U
#define CMD24_WRITE_SINGLE      24U
#define CMD25_WRITE_MULTI       25U

/* eMMC EXTCSD byte indices */
#define EXTCSD_PARTITION_CONFIG     179U    /* PARTITION_CONFIG byte          */
#define EXTCSD_BUS_WIDTH            183U    /* BUS_WIDTH byte                 */
#define EXTCSD_HS_TIMING            185U    /* HS_TIMING byte                 */

/* PARTITION_CONFIG field values */
#define EMMC_BOOT_ACK               (1U << 6)
#define EMMC_BOOT_PART_SHIFT        3U
#define EMMC_ACCESS_BOOT1           (1U)    /* access boot partition 1        */
#define EMMC_ACCESS_BOOT2           (2U)    /* access boot partition 2        */
#define EMMC_ACCESS_USER            (0U)    /* access user data area          */

/* ── Internal state ───────────────────────────────────────────────────────── */
static bool     s_emmc_initialized = false;
/* The card as identified (np_emmc_identify(), REQ-SW02-18): its RCA is 0     */
/* until CMD3, and no command that needs one is sent before then.            */
static np_emmc_card_t s_card       = { 0U, 0U, { 0U, 0U, 0U, 0U } };
/* EXT_CSD as read at init, for the switch bound (GENERIC_CMD6_TIME).         */
static uint8_t  s_init_ext_csd[NP_EMMC_EXT_CSD_SIZE];
static uint8_t  s_current_part     = 0xFFU; /* Track active partition         */

/* ── Internal helpers ─────────────────────────────────────────────────────── */

/* Spin-wait with a simple counter; suitable for bootloader where there is no  */
/* RTOS.  `cycles` is approximate Cortex-M7 loop iterations.                  */
static void delay_cycles(uint32_t cycles)
{
    volatile uint32_t n = cycles;
    while (n--) {
        __asm volatile("nop");
    }
}

/* Poll until a register bit matches expected, or timeout (loop iterations).  */
static bool poll_until(const volatile uint32_t *reg, uint32_t mask,
                        uint32_t expected, uint32_t timeout)
{
    while (timeout--) {
        if ((*reg & mask) == expected) {
            return true;
        }
    }
    return false;
}

/* Issue a single MMC command; no data transfer.                              */
/* cmd: command index; arg: argument; rsp_type: RSPTYP bits for CMD_XFR_TYP. */
/* Returns R1 response (CMD_RSP0) or 0 on error.                             */
static np_status_t send_cmd(uint32_t cmd, uint32_t arg, uint32_t rsp_type,
                             uint32_t *rsp0_out)
{
    /* Wait for CMD inhibit to clear */
    if (!poll_until(&USDHC2->PRES_STATE, USDHC_PRES_STATE_CIHB, 0U, 1000000U)) {
        return NP_ERR_TIMEOUT;
    }

    /* Clear status bits */
    USDHC2->INT_STATUS = 0xFFFFFFFFU;

    /* Set command argument and issue */
    USDHC2->CMD_ARG     = arg;
    USDHC2->CMD_XFR_TYP = (cmd << 24U) | rsp_type
                          | USDHC_CMD_XFR_TYP_CICEN | USDHC_CMD_XFR_TYP_CCCEN;

    /* Wait for command complete or error */
    if (!poll_until(&USDHC2->INT_STATUS,
                    USDHC_INT_STATUS_CC | USDHC_INT_ERR_MASK,
                    USDHC_INT_STATUS_CC, 1000000U)) {
        return NP_ERR_TIMEOUT;
    }

    if (USDHC2->INT_STATUS & USDHC_INT_ERR_MASK) {
        return NP_ERR_EMMC_READ;
    }

    if (rsp0_out) {
        *rsp0_out = USDHC2->CMD_RSP0;
    }
    return NP_OK;
}

/* ── The bus for np_emmc_proto.h (OI-RESET-01, REQ-SW02-18) ──────────────── */
/* One command of each response type the protocol uses.  Index and CRC checks */
/* follow the response: R1 and R1b both, R2 the CRC only, R3 neither (the OCR */
/* carries no valid CRC or index), no response no checks.                     */
static np_status_t bus_cmd(void *ctx, uint8_t index, uint32_t arg,
                           np_emmc_rsp_t rsp, uint32_t resp[4])
{
    (void)ctx;
    uint32_t xfr;
    switch (rsp) {
    case NP_EMMC_RSP_NONE: xfr = USDHC_CMD_XFR_TYP_RSPTYP_NONE; break;
    case NP_EMMC_RSP_R1:   xfr = USDHC_CMD_XFR_TYP_RSPTYP_48 | USDHC_CMD_XFR_TYP_CICEN | USDHC_CMD_XFR_TYP_CCCEN; break;
    case NP_EMMC_RSP_R1B:  xfr = USDHC_CMD_XFR_TYP_RSPTYP_48B | USDHC_CMD_XFR_TYP_CICEN | USDHC_CMD_XFR_TYP_CCCEN; break;
    case NP_EMMC_RSP_R2:   xfr = USDHC_CMD_XFR_TYP_RSPTYP_136 | USDHC_CMD_XFR_TYP_CCCEN; break;
    case NP_EMMC_RSP_R3:   xfr = USDHC_CMD_XFR_TYP_RSPTYP_48; break;
    default:               return NP_ERR_INVALID_ARG;
    }
    if (!poll_until(&USDHC2->PRES_STATE, USDHC_PRES_STATE_CIHB, 0U, 1000000U)) {
        return NP_ERR_TIMEOUT;
    }
    USDHC2->INT_STATUS  = 0xFFFFFFFFU;
    USDHC2->CMD_ARG     = arg;
    USDHC2->CMD_XFR_TYP = ((uint32_t)index << 24U) | xfr;
    if (!poll_until(&USDHC2->INT_STATUS, USDHC_INT_STATUS_CC | USDHC_INT_ERR_MASK,
                    USDHC_INT_STATUS_CC, 1000000U)) {
        return NP_ERR_TIMEOUT;
    }
    if (USDHC2->INT_STATUS & USDHC_INT_ERR_MASK) {
        return NP_ERR_EMMC_READ;
    }
    if (resp != NULL) {
        resp[0] = USDHC2->CMD_RSP0;
        resp[1] = USDHC2->CMD_RSP1;
        resp[2] = USDHC2->CMD_RSP2;
        resp[3] = USDHC2->CMD_RSP3;
    }
    return NP_OK;
}

static void bus_wait(void *ctx)
{
    (void)ctx;
    /* At least NP_EMMC_POLL_MS: each loop iteration is at least one cycle of */
    /* the 600 MHz core, so every bound built from it runs long, never short. */
    delay_cycles(600000U * NP_EMMC_POLL_MS);
}

static const np_emmc_bus_ops_t NP_EMMC_BUS = { bus_cmd, bus_wait, NULL };

static np_status_t read_ext_csd(uint8_t ext_csd[NP_EMMC_EXT_CSD_SIZE]);

/* USDHC2's clock gate on and its pads muxed (REQ-SW02-19).  The gate and the */
/* pads are USDHC2's alone; no other bit of CCGR6 is changed.                */
static void usdhc2_clock_gate_and_pads(void)
{
    NP_CCM_CCGR6 |= NP_CCM_CCGR6_CG2;
    for (uint32_t i = 0U; i < (uint32_t)(sizeof(NP_USDHC2_PADS) / sizeof(NP_USDHC2_PADS[0])); i++) {
        *(volatile uint32_t *)NP_USDHC2_PADS[i].mux = NP_USDHC2_PAD_ALT0;
        if (NP_USDHC2_PADS[i].input != 0UL) {
            *(volatile uint32_t *)NP_USDHC2_PADS[i].input = NP_USDHC2_PADS[i].daisy;
        }
    }
}

/* SD clock at or under max_hz from the USDHC2 root as the clock controller  */
/* reports it (np_usdhc_clock.h).  A root that cannot be determined, or one  */
/* no divider brings under max_hz, is refused: the card is never clocked at  */
/* a guessed rate (REQ-SW02-19 (c)).                                         */
static np_status_t set_sd_clock(uint32_t max_hz)
{
    np_usdhc_clk_regs_t r;
    np_usdhc_div_t      d;

    r.pll_sys       = NP_CCM_ANALOG_PLL_SYS;
    r.pll_sys_num   = NP_CCM_ANALOG_PLL_SYS_NUM;
    r.pll_sys_denom = NP_CCM_ANALOG_PLL_SYS_DENOM;
    r.pfd_528       = NP_CCM_ANALOG_PFD_528;
    r.cscmr1        = NP_CCM_CSCMR1;
    r.cscdr1        = NP_CCM_CSCDR1;
    r.lowpwr_ctrl   = NP_XTALOSC24M_LOWPWR_CTRL;
    if (!np_usdhc_div_select(np_usdhc2_root_hz(&r, NP_BOARD_XTAL_HZ), max_hz, &d)) {
        return NP_ERR_EMMC_INIT;
    }
    USDHC2->SYS_CTRL = (USDHC2->SYS_CTRL & ~(NP_USDHC_SDCLKFS_MASK | NP_USDHC_DVS_MASK)) | d.sys_ctrl_bits;
    if (!poll_until(&USDHC2->PRES_STATE, USDHC_PRES_STATE_SDSTB, USDHC_PRES_STATE_SDSTB, 1000000U)) {
        return NP_ERR_EMMC_INIT;
    }
    return NP_OK;
}

/* CMD6 SWITCH, result checked by CMD13 (np_emmc_switch()).                   */
static np_status_t extcsd_switch(uint8_t index, uint8_t value)
{
    return np_emmc_switch(&NP_EMMC_BUS, &s_card, index, value, np_emmc_cmd6_polls(s_init_ext_csd));
}

/* ── Public API ───────────────────────────────────────────────────────────── */

np_status_t np_emmc_init(void)
{
    np_status_t ret;

    if (s_emmc_initialized) {
        return NP_OK;
    }

    /* Clock gate on and pads routed to USDHC2 before the controller is      */
    /* touched (REQ-SW02-19).  Until 2026-12-01 no code did either, and the   */
    /* driver relied on the boot ROM having done both (OI-RESET-01).          */
    usdhc2_clock_gate_and_pads();

    /* Software reset all */
    USDHC2->SYS_CTRL |= USDHC_SYS_CTRL_RSTA;
    if (!poll_until(&USDHC2->SYS_CTRL, USDHC_SYS_CTRL_RSTA, 0U, 1000000U)) {
        return NP_ERR_EMMC_INIT;
    }

    /* Identification clock, at or under fOD = 400 kHz from the root as      */
    /* configured (REQ-SW02-19).  Until 2026-12-01 this wrote SDCLKFS 0xFF,   */
    /* which is not an encoding the field defines, against a 200 MHz root     */
    /* nothing set (OI-RESET-01).                                             */
    ret = set_sd_clock(NP_EMMC_FOD_MAX_HZ);
    if (ret != NP_OK) {
        return ret;
    }

    /* Identification (JESD84-B51 §6.4, REQ-SW02-18): CMD0, CMD1 until not    */
    /* busy with sector addressing, CMD2, CMD3, CMD7, then tran by CMD13.     */
    /* Until 2026-12-01 this sent CMD0, CMD1 and then CMD6, which is illegal  */
    /* outside tran, with an RCA of 0 (OI-RESET-01).                          */
    ret = np_emmc_identify(&NP_EMMC_BUS, &s_card);
    if (ret != NP_OK) {
        return NP_ERR_EMMC_INIT;
    }
    ret = read_ext_csd(s_init_ext_csd);
    if (ret != NP_OK) {
        return ret;
    }

    /* Switch to 8-bit data bus */
    ret = extcsd_switch(EXTCSD_BUS_WIDTH, 0x02U);  /* 0x02 = 8-bit           */
    if (ret != NP_OK) {
        return ret;
    }
    USDHC2->PROT_CTRL = (USDHC2->PROT_CTRL & ~(0x3U << 1U)) | USDHC_PROT_CTRL_DTW_8BIT;

    /* Enable high-speed timing */
    ret = extcsd_switch(EXTCSD_HS_TIMING, 0x01U);
    if (ret != NP_OK) {
        return ret;
    }

    /* Data clock, only after HS_TIMING is confirmed (JESD84-B51 §6.6.2.1):  */
    /* at or under 52 MHz on a device whose DEVICE_TYPE says 52 MHz, else     */
    /* 26 MHz (REQ-SW02-19).  Until 2026-12-01 the clock was raised before    */
    /* HS_TIMING, and the value written (SDCLKFS 1, DVS 0) divided by 2, not  */
    /* 4: 100 MHz from the 200 MHz root it assumed (OI-RESET-01).             */
    ret = set_sd_clock(np_emmc_fpp_max_hz(s_init_ext_csd));
    if (ret != NP_OK) {
        return ret;
    }

    /* Use the high-capacity erase group (JESD84-B51 §7.4.72), the only group  */
    /* size this bootloader can read; np_emmc_erase() checks every range       */
    /* against it and refuses all erases if this did not take (OI-PRIV-27 (g)). */
    ret = extcsd_switch((uint8_t)NP_EMMC_EXTCSD_ERASE_GROUP_DEF, NP_EMMC_ERASE_GROUP_DEF_ENABLE);
    if (ret != NP_OK) {
        return ret;
    }

    /* Set block length to 512 bytes */
    {
        uint32_t r[4];
        ret = bus_cmd(NULL, CMD16_SET_BLOCKLEN, NP_EMMC_SECTOR_SIZE, NP_EMMC_RSP_R1, r);
        if (ret != NP_OK) {
            return ret;
        }
        if ((r[0] & NP_EMMC_R1_ERROR_MASK) != 0U) {
            return NP_ERR_EMMC_INIT;
        }
    }

    s_emmc_initialized = true;
    s_current_part     = NP_EMMC_USER_AREA;
    return NP_OK;
}

np_status_t np_emmc_switch_partition(uint8_t part)
{
    if (s_current_part == part) {
        return NP_OK;
    }

    /* PARTITION_CONFIG: [5:3] = BOOT_PARTITION_ENABLE, [2:0] = PARTITION_ACCESS */
    /* For accessing a boot partition we set PARTITION_ACCESS = part.           */
    /* Boot partition enable bits and ACK bit are preserved from current state. */
    uint8_t cfg = (uint8_t)(part & 0x07U) | EMMC_BOOT_ACK;
    np_status_t ret = extcsd_switch(EXTCSD_PARTITION_CONFIG, cfg);
    if (ret == NP_OK) {
        s_current_part = part;
    }
    return ret;
}

/* One 512-byte data block in from a single-block read command (CMD17 at an  */
/* LBA, or CMD8 SEND_EXT_CSD with argument 0).                               */
static np_status_t read_one_block(uint32_t cmd, uint32_t arg, uint32_t *dst)
{
    const uint32_t words_per_block = NP_EMMC_SECTOR_SIZE / 4U;

    /* Wait for data inhibit to clear */
    if (!poll_until(&USDHC2->PRES_STATE, USDHC_PRES_STATE_CDIHB, 0U, 1000000U)) {
        return NP_ERR_TIMEOUT;
    }

    USDHC2->INT_STATUS   = 0xFFFFFFFFU;
    USDHC2->BLK_ATT      = (1U << 16U) | NP_EMMC_SECTOR_SIZE;  /* 1 block */
    USDHC2->MIX_CTRL     = USDHC_MIX_CTRL_DTDSEL;               /* read    */

    USDHC2->CMD_ARG      = arg;
    USDHC2->CMD_XFR_TYP  = (cmd << 24U)
                           | USDHC_CMD_XFR_TYP_RSPTYP_48
                           | USDHC_CMD_XFR_TYP_CICEN
                           | USDHC_CMD_XFR_TYP_CCCEN
                           | USDHC_CMD_XFR_TYP_DPSEL;

    /* Wait for command complete */
    if (!poll_until(&USDHC2->INT_STATUS,
                    USDHC_INT_STATUS_CC | USDHC_INT_ERR_MASK,
                    USDHC_INT_STATUS_CC, 1000000U)) {
        return NP_ERR_TIMEOUT;
    }
    if (USDHC2->INT_STATUS & USDHC_INT_ERR_MASK) {
        return NP_ERR_EMMC_READ;
    }

    /* Read 128 32-bit words from FIFO */
    for (uint32_t w = 0U; w < words_per_block; w++) {
        /* Poll buffer read ready (BRR) */
        if (!poll_until(&USDHC2->INT_STATUS, (1U << 5U), (1U << 5U), 1000000U)) {
            return NP_ERR_TIMEOUT;
        }
        *dst++ = USDHC2->DATA_BUFF_ACC;
    }

    /* Wait for transfer complete */
    if (!poll_until(&USDHC2->INT_STATUS,
                    USDHC_INT_STATUS_TC | USDHC_INT_ERR_MASK,
                    USDHC_INT_STATUS_TC, 1000000U)) {
        return NP_ERR_TIMEOUT;
    }
    return NP_OK;
}

np_status_t np_emmc_read(uint32_t lba, void *buf, uint32_t count)
{
    if (!buf || count == 0U) {
        return NP_ERR_INVALID_ARG;
    }

    uint32_t   *dst = (uint32_t *)buf;
    const uint32_t words_per_block = NP_EMMC_SECTOR_SIZE / 4U;

    for (uint32_t blk = 0U; blk < count; blk++) {
        np_status_t ret = read_one_block(CMD17_READ_SINGLE, lba + blk,
                                         dst + blk * words_per_block);
        if (ret != NP_OK) {
            return ret;
        }
    }

    return NP_OK;
}

np_status_t np_emmc_write(uint32_t lba, const void *buf, uint32_t count)
{
    if (!buf || count == 0U) {
        return NP_ERR_INVALID_ARG;
    }

    const uint32_t *src = (const uint32_t *)buf;
    uint32_t        words_per_block = NP_EMMC_SECTOR_SIZE / 4U;

    for (uint32_t blk = 0U; blk < count; blk++) {
        if (!poll_until(&USDHC2->PRES_STATE,
                        USDHC_PRES_STATE_CIHB | USDHC_PRES_STATE_CDIHB,
                        0U, 1000000U)) {
            return NP_ERR_TIMEOUT;
        }

        USDHC2->INT_STATUS  = 0xFFFFFFFFU;
        USDHC2->BLK_ATT     = (1U << 16U) | NP_EMMC_SECTOR_SIZE;
        USDHC2->MIX_CTRL    = 0U;               /* write, single block        */

        USDHC2->CMD_ARG     = lba + blk;
        USDHC2->CMD_XFR_TYP = (CMD24_WRITE_SINGLE << 24U)
                              | USDHC_CMD_XFR_TYP_RSPTYP_48
                              | USDHC_CMD_XFR_TYP_CICEN
                              | USDHC_CMD_XFR_TYP_CCCEN
                              | USDHC_CMD_XFR_TYP_DPSEL;

        if (!poll_until(&USDHC2->INT_STATUS,
                        USDHC_INT_STATUS_CC | USDHC_INT_ERR_MASK,
                        USDHC_INT_STATUS_CC, 1000000U)) {
            return NP_ERR_TIMEOUT;
        }
        if (USDHC2->INT_STATUS & USDHC_INT_ERR_MASK) {
            return NP_ERR_EMMC_WRITE;
        }
        /* CMD24's R1: an error bit (an address out of range, a protected     */
        /* block) refuses the write before any data (REQ-SW02-21).  Until      */
        /* 2026-12-03 the response was not read.                              */
        if ((USDHC2->CMD_RSP0 & NP_EMMC_R1_ERROR_MASK) != 0U) {
            return NP_ERR_EMMC_WRITE;
        }

        /* Write 128 32-bit words to FIFO */
        for (uint32_t w = 0U; w < words_per_block; w++) {
            /* Poll buffer write ready (BWR) */
            if (!poll_until(&USDHC2->INT_STATUS, (1U << 4U), (1U << 4U), 1000000U)) {
                return NP_ERR_TIMEOUT;
            }
            USDHC2->DATA_BUFF_ACC = *src++;
        }

        if (!poll_until(&USDHC2->INT_STATUS,
                        USDHC_INT_STATUS_TC | USDHC_INT_ERR_MASK,
                        USDHC_INT_STATUS_TC, 1000000U)) {
            return NP_ERR_TIMEOUT;
        }
        if (USDHC2->INT_STATUS & USDHC_INT_ERR_MASK) {
            return NP_ERR_EMMC_WRITE;
        }
    }

    return NP_OK;
}

np_status_t np_emmc_write_verify(uint32_t lba, const void *buf, uint32_t count)
{
    np_status_t ret = np_emmc_write(lba, buf, count);
    if (ret != NP_OK) {
        return ret;
    }

    /* Read back and compare byte-by-byte using SRAM scratch buffer.          */
    /* Process one sector at a time to keep SRAM usage to 512 bytes.          */
    static uint8_t s_verify_buf[NP_EMMC_SECTOR_SIZE];
    const uint8_t *expected = (const uint8_t *)buf;

    for (uint32_t blk = 0U; blk < count; blk++) {
        ret = np_emmc_read(lba + blk, s_verify_buf, 1U);
        if (ret != NP_OK) {
            return ret;
        }
        for (uint32_t b = 0U; b < NP_EMMC_SECTOR_SIZE; b++) {
            if (s_verify_buf[b] != expected[blk * NP_EMMC_SECTOR_SIZE + b]) {
                return NP_ERR_EMMC_WRITE;
            }
        }
    }

    return NP_OK;
}

np_status_t np_emmc_erase(uint32_t lba, uint32_t count)
{
    /* Whole erase groups only (REQ-SW02-17), each command's status checked  */
    /* and the erase waited by CMD13 within the §7.4.45 bound for that many  */
    /* groups (np_emmc_erase_run(), REQ-SW02-18).                             */
    static uint8_t s_erase_ext_csd[NP_EMMC_EXT_CSD_SIZE];
    np_status_t ret = read_ext_csd(s_erase_ext_csd);
    if (ret != NP_OK) {
        return ret;
    }
    return np_emmc_erase_run(&NP_EMMC_BUS, &s_card, s_erase_ext_csd, lba, count);
}

/* ── SANITIZE (OI-PRIV-27, NP-PRIV-ANALYSIS-004 H7) ───────────────────────── */
/* The transport for np_emmc_sanitize_run() (np_emmc_sanitize.h), which holds  */
/* the sequence and is host-tested.  These four do nothing but issue commands. */

/* CMD8 SEND_EXT_CSD: the erase range check and SANITIZE both read it.       */
/* ── Zeroing a range (R-6, R-7; OI-RESET-02, OI-RESET-03, REQ-SW02-21) ───── */
/* Chunks of 8 sectors from one 4 KiB block of zeros in flash.  Each chunk is */
/* followed by a CMD13 check (np_emmc_zero_run()) bounded by                  */
/* NP_EMMC_WRITE_TIMEOUT_MS, PROVISIONAL (UC-252): JESD84-B51 §6.6 gives only */
/* a typical program time, from CSD fields this driver does not read, and no  */
/* part is selected.  Too short fails a reset that would have finished, and   */
/* the reset is retried at the next boot; it is never reported done.          */
#define NP_EMMC_ZERO_CHUNK_SECTORS  8U
#define NP_EMMC_WRITE_TIMEOUT_MS    1000U
static const uint32_t NP_EMMC_ZEROS[NP_EMMC_ZERO_CHUNK_SECTORS * NP_EMMC_SECTOR_SIZE / 4U];

static np_status_t zero_write(void *ctx, uint32_t lba, uint32_t count)
{
    (void)ctx;
    return np_emmc_write(lba, NP_EMMC_ZEROS, count);
}

np_status_t np_emmc_zero(uint32_t lba, uint32_t count)
{
    if (!s_emmc_initialized) {
        return NP_ERR_EMMC_INIT;
    }
    return np_emmc_zero_run(&NP_EMMC_BUS, &s_card, zero_write, NULL, lba, count,
                            NP_EMMC_ZERO_CHUNK_SECTORS,
                            np_emmc_sanitize_max_polls(NP_EMMC_WRITE_TIMEOUT_MS, NP_EMMC_POLL_MS));
}

np_status_t np_emmc_read_ext_csd(uint8_t *ext_csd)
{
    if (!s_emmc_initialized) {
        return NP_ERR_EMMC_INIT;
    }
    return read_ext_csd(ext_csd);
}

static np_status_t read_ext_csd(uint8_t ext_csd[NP_EMMC_EXT_CSD_SIZE])
{
    /* Word-aligned buffer for the FIFO reads, then copied out byte-wise.    */
    static uint32_t s_ext_csd_words[NP_EMMC_EXT_CSD_SIZE / 4U];
    np_status_t ret = read_one_block(CMD8_SEND_EXT_CSD, 0U, s_ext_csd_words);
    if (ret != NP_OK) {
        return ret;
    }
    const uint8_t *src = (const uint8_t *)s_ext_csd_words;
    for (uint32_t b = 0U; b < NP_EMMC_EXT_CSD_SIZE; b++) {
        ext_csd[b] = src[b];
    }
    return NP_OK;
}

static np_status_t sanitize_read_ext_csd(void *ctx, uint8_t ext_csd[NP_EMMC_EXT_CSD_SIZE])
{
    (void)ctx;
    return read_ext_csd(ext_csd);
}

static np_status_t sanitize_switch(void *ctx, uint32_t cmd6_arg)
{
    (void)ctx;
    /* R1b: the card holds DAT0 busy for the whole SANITIZE.  Completion is   */
    /* taken from CMD13 status, never from this command's return.            */
    return send_cmd(CMD6_SWITCH, cmd6_arg, USDHC_CMD_XFR_TYP_RSPTYP_48B, NULL);
}

static np_status_t sanitize_status(void *ctx, uint32_t *r1)
{
    (void)ctx;
    return send_cmd(CMD13_SEND_STATUS, (uint32_t)s_card.rca << 16U,
                    USDHC_CMD_XFR_TYP_RSPTYP_48, r1);
}

static void sanitize_wait(void *ctx)
{
    (void)ctx;
    /* At least NP_EMMC_SANITIZE_POLL_MS: every loop iteration is at least   */
    /* one cycle of the 600 MHz core, so the wait is a floor, and the total  */
    /* bound can only run long, never cut a SANITIZE short.                  */
    delay_cycles(600000U * NP_EMMC_SANITIZE_POLL_MS);
}

np_status_t np_emmc_sanitize(void)
{
    const np_emmc_sanitize_ops_t ops = {
        .read_ext_csd = sanitize_read_ext_csd,
        .switch_cmd   = sanitize_switch,
        .send_status  = sanitize_status,
        .wait_poll    = sanitize_wait,
        .ctx          = NULL,
    };
    /* Issued with the user area selected, where the data partitions are.   */
    np_status_t ret = np_emmc_switch_partition(NP_EMMC_USER_AREA);
    if (ret != NP_OK) {
        return ret;
    }
    return np_emmc_sanitize_run(&ops,
        np_emmc_sanitize_max_polls(NP_EMMC_SANITIZE_TIMEOUT_MS, NP_EMMC_SANITIZE_POLL_MS));
}

/* The application links this driver for the factory reset's R-5 and R-7a    */
/* (OI-RESET-01) and builds it with NP_EMMC_WITHOUT_RPMB: the RPMB and the    */
/* rollback floor in it are the bootloader's (REQ-SW02-15, -16), and the      */
/* frame protocol's own seams (key, HMAC, entropy) are not the application's. */
#ifndef NP_EMMC_WITHOUT_RPMB
/* ── RPMB transport (OI-PRIV-32, NP-PRIV-ANALYSIS-004; REQ-SW02-16) ──────────── */
/* The two operations np_rpmb.c needs, each moving one 512-byte frame with the  */
/* RPMB partition selected (np_emmc_switch_partition(NP_EMMC_RPMB_ACCESS)).    */
/* Every check on what the device returns is in np_rpmb.c, which is            */
/* host-tested; these only issue commands. CMD23 then CMD25 / CMD18, as in     */
/* U-Boot's drivers/mmc/rpmb.c (sources and OI-SW02-02: np_emmc_rpmb.h).       */

#define RPMB_CMD23_RELIABLE     (1UL << 31)

/* Bound on the wait for TRAN after a frame write (UC-205, PROVISIONAL): the   */
/* same CMD13 poll count and spacing np_emmc_erase() uses. Nothing derives it  */
/* for an RPMB write: that time is the selected part's figure, and no part is  */
/* selected (OI-EMMC2-03). A bound is required, or a card that never leaves    */
/* PRG holds the boot path; running out is an error, so the floor is then      */
/* unreadable and every image refused (the fail-safe direction).              */
#define RPMB_WRITE_WAIT_POLLS   100000      /* PROVISIONAL: UC-205 */
#define RPMB_WRITE_WAIT_CYCLES  1000U       /* PROVISIONAL: UC-205 */

/* After a frame write the card may be programming (a reliable write holds it  */
/* in PRG): wait for TRAN before the next command, as np_emmc_erase() does.    */
static np_status_t rpmb_wait_tran(void)
{
    uint32_t rsp0;
    for (int i = 0; i < RPMB_WRITE_WAIT_POLLS; i++) {
        np_status_t ret = send_cmd(CMD13_SEND_STATUS, (uint32_t)s_card.rca << 16U,
                                   USDHC_CMD_XFR_TYP_RSPTYP_48, &rsp0);
        if (ret == NP_OK && (rsp0 & NP_EMMC_R1_ERROR_MASK) != 0U) {
            return NP_ERR_EMMC_WRITE;
        }
        if (ret == NP_OK && np_emmc_r1_state(rsp0) == NP_EMMC_R1_STATE_TRAN &&
            (rsp0 & NP_EMMC_R1_READY_FOR_DATA) != 0U) {
            return NP_OK;
        }
        delay_cycles(RPMB_WRITE_WAIT_CYCLES);
    }
    return NP_ERR_TIMEOUT;
}

static np_status_t rpmb_xfer(uint32_t *words, bool is_write, bool reliable)
{
    const uint32_t words_per_block = NP_RPMB_FRAME_SIZE / 4U;
    const uint32_t buf_ready = is_write ? (1U << 4U) : (1U << 5U);   /* BWR / BRR */

    np_status_t ret = send_cmd(CMD23_SET_BLOCK_COUNT,
                               1UL | (reliable ? RPMB_CMD23_RELIABLE : 0UL),
                               USDHC_CMD_XFR_TYP_RSPTYP_48, NULL);
    if (ret != NP_OK) {
        return ret;
    }
    if (!poll_until(&USDHC2->PRES_STATE,
                    USDHC_PRES_STATE_CIHB | USDHC_PRES_STATE_CDIHB, 0U, 1000000U)) {
        return NP_ERR_TIMEOUT;
    }

    USDHC2->INT_STATUS  = 0xFFFFFFFFU;
    USDHC2->BLK_ATT     = (1U << 16U) | NP_RPMB_FRAME_SIZE;
    /* Multi-block command with a block count from CMD23: no auto CMD12. */
    USDHC2->MIX_CTRL    = USDHC_MIX_CTRL_MSBSEL | USDHC_MIX_CTRL_BCEN
                          | (is_write ? 0U : USDHC_MIX_CTRL_DTDSEL);
    USDHC2->CMD_ARG     = 0U;
    USDHC2->CMD_XFR_TYP = ((is_write ? CMD25_WRITE_MULTI : CMD18_READ_MULTI) << 24U)
                          | USDHC_CMD_XFR_TYP_RSPTYP_48
                          | USDHC_CMD_XFR_TYP_CICEN
                          | USDHC_CMD_XFR_TYP_CCCEN
                          | USDHC_CMD_XFR_TYP_DPSEL;

    if (!poll_until(&USDHC2->INT_STATUS,
                    USDHC_INT_STATUS_CC | USDHC_INT_ERR_MASK,
                    USDHC_INT_STATUS_CC, 1000000U)) {
        return NP_ERR_TIMEOUT;
    }
    if (USDHC2->INT_STATUS & USDHC_INT_ERR_MASK) {
        return is_write ? NP_ERR_EMMC_WRITE : NP_ERR_EMMC_READ;
    }
    for (uint32_t w = 0U; w < words_per_block; w++) {
        if (!poll_until(&USDHC2->INT_STATUS, buf_ready, buf_ready, 1000000U)) {
            return NP_ERR_TIMEOUT;
        }
        if (is_write) {
            USDHC2->DATA_BUFF_ACC = words[w];
        } else {
            words[w] = USDHC2->DATA_BUFF_ACC;
        }
    }
    if (!poll_until(&USDHC2->INT_STATUS,
                    USDHC_INT_STATUS_TC | USDHC_INT_ERR_MASK,
                    USDHC_INT_STATUS_TC, 1000000U)) {
        return NP_ERR_TIMEOUT;
    }
    if (USDHC2->INT_STATUS & USDHC_INT_ERR_MASK) {
        return is_write ? NP_ERR_EMMC_WRITE : NP_ERR_EMMC_READ;
    }
    return is_write ? rpmb_wait_tran() : NP_OK;
}

static np_status_t rpmb_write_frame(void *ctx, const uint8_t frame[NP_RPMB_FRAME_SIZE],
                                    bool reliable)
{
    (void)ctx;
    /* Word-aligned copy for the FIFO; the frame's byte order is kept as is. */
    static uint32_t s_words[NP_RPMB_FRAME_SIZE / 4U];
    uint8_t *dst = (uint8_t *)s_words;
    for (uint32_t b = 0U; b < NP_RPMB_FRAME_SIZE; b++) {
        dst[b] = frame[b];
    }
    np_status_t ret = rpmb_xfer(s_words, true, reliable);
    np_rpmb_wipe(s_words, sizeof(s_words));
    return ret;
}

static np_status_t rpmb_read_frame(void *ctx, uint8_t frame[NP_RPMB_FRAME_SIZE])
{
    (void)ctx;
    static uint32_t s_words[NP_RPMB_FRAME_SIZE / 4U];
    np_status_t ret = rpmb_xfer(s_words, false, false);
    const uint8_t *src = (const uint8_t *)s_words;
    if (ret == NP_OK) {
        for (uint32_t b = 0U; b < NP_RPMB_FRAME_SIZE; b++) {
            frame[b] = src[b];
        }
    }
    np_rpmb_wipe(s_words, sizeof(s_words));
    return ret;
}

const np_rpmb_ops_t *np_emmc_rpmb_ops(void)
{
    static const np_rpmb_ops_t RPMB_USDHC_OPS = {
        .write_frame = rpmb_write_frame,
        .read_frame  = rpmb_read_frame,
        .ctx         = NULL,
    };
    return &RPMB_USDHC_OPS;
}
#endif /* NP_EMMC_WITHOUT_RPMB */
