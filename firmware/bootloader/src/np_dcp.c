/*
 * NeurOne Bootloader — i.MX RT1062 DCP: one AES-128 block under the hidden key, and the key mux (OI-PRIV-32, NP-PRIV-ANALYSIS-004; REQ-RPMBK-08)
 *
 * Sources, what is unchecked and the call order: np_dcp.h. The sequences
 * follow NXP's SDK 2.16.0 fsl_dcp.c, cut to what one block on channel 0 needs:
 * no interrupts, no context switching (so no CONTEXT buffer), no SRAM or
 * payload key, no hashing.
 *
 * Not called by the device yet: np_rpmb_key_get() stays np_rpmb_key_unbuilt.c
 * until the brief §8's reference-manual checks are confirmed. --gc-sections
 * drops these functions from the image until a caller exists.
 */
#include <stdbool.h>
#include <stddef.h>
#include "np_dcp.h"

/* ── Device ops ──────────────────────────────────────────────────────────── */

static uint32_t dev_read(void *ctx, uintptr_t addr)
{
    (void)ctx;
    return *(volatile uint32_t *)addr;
}

static void dev_write(void *ctx, uintptr_t addr, uint32_t value)
{
    (void)ctx;
    *(volatile uint32_t *)addr = value;
}

static uint32_t dev_bus_addr(void *ctx, const void *p)
{
    (void)ctx;
    return (uint32_t)(uintptr_t)p;   /* 32-bit part: the bus sees CPU addresses */
}

static void dev_barrier(void *ctx)
{
    (void)ctx;
#if defined(__arm__)
    __asm volatile("dsb 0xF" ::: "memory");
    __asm volatile("isb 0xF" ::: "memory");
#endif
}

const np_dcp_ops_t *np_dcp_device_ops(void)
{
    static const np_dcp_ops_t DCP_DEVICE_OPS = { dev_read, dev_write, dev_bus_addr, dev_barrier, NULL };
    return &DCP_DEVICE_OPS;
}

/* ── Helpers ─────────────────────────────────────────────────────────────── */

static uint32_t rd(const np_dcp_ops_t *o, uintptr_t a) { return o->read(o->ctx, a); }
static void wr(const np_dcp_ops_t *o, uintptr_t a, uint32_t v) { o->write(o->ctx, a, v); }

static void wipe(volatile uint8_t *p, size_t n)
{
    for (size_t i = 0U; i < n; i++) {
        p[i] = 0U;
    }
}

/* dcp_clear_status(): write the IRQ bits to STAT_CLR and wait for them to go. */
static np_status_t clear_status(const np_dcp_ops_t *o)
{
    wr(o, NP_DCP_STAT_CLR, 0xFFU);
    for (uint32_t n = 0U; n < NP_DCP_POLL_LIMIT; n++) {
        if ((rd(o, NP_DCP_STAT) & NP_DCP_STAT_IRQ) == 0U) {
            return NP_OK;
        }
    }
    return NP_ERR_GENERIC;
}

/* ── Init ────────────────────────────────────────────────────────────────── */

np_status_t np_dcp_init(const np_dcp_ops_t *o)
{
    if (o == NULL) {
        return NP_ERR_INVALID_ARG;
    }
    wr(o, NP_CCM_CCGR0, rd(o, NP_CCM_CCGR0) | NP_CCM_CCGR0_CG5);
    wr(o, NP_DCP_CTRL, NP_DCP_CTRL_RESET);
    wr(o, NP_DCP_CTRL, NP_DCP_CTRL_DEFAULT);
    if ((rd(o, NP_DCP_CTRL) & NP_DCP_CTRL_PRESENT_CRYPTO) == 0U) {
        return NP_ERR_GENERIC;
    }
    if (clear_status(o) != NP_OK) {
        return NP_ERR_GENERIC;
    }
    wr(o, NP_DCP_CH0STAT_CLR, NP_DCP_CH0STAT_CLEAR_ALL);
    /* DCP_GetDefaultConfig() less context switching and the other channels. */
    wr(o, NP_DCP_CTRL, NP_DCP_CTRL_GATHER_RESIDUAL_WRITES);
    wr(o, NP_DCP_CHANNELCTRL, NP_DCP_CHANNELCTRL_CH0);
    return NP_OK;
}

/* ── The key mux ─────────────────────────────────────────────────────────── */

np_status_t np_dcp_select_device_key(const np_dcp_ops_t *o)
{
    if (o == NULL) {
        return NP_ERR_INVALID_ARG;
    }
    uint32_t gpr10 = rd(o, NP_IOMUXC_GPR_GPR10);
    if ((gpr10 & NP_GPR10_LOCK_DCPKEY) != 0U) {
        return NP_ERR_GENERIC;   /* locked since reset: SW_GP2 is out of reach */
    }
    wr(o, NP_IOMUXC_GPR_GPR3, rd(o, NP_IOMUXC_GPR_GPR3) & ~NP_GPR3_DCP_KEY_SEL);
    wr(o, NP_IOMUXC_GPR_GPR10, gpr10 | NP_GPR10_DCPKEY_OCOTP);
    if ((rd(o, NP_IOMUXC_GPR_GPR10) & NP_GPR10_DCPKEY_OCOTP) == 0U) {
        return NP_ERR_GENERIC;
    }
    return NP_OK;
}

np_status_t np_dcp_lock_snvs_key(const np_dcp_ops_t *o)
{
    if (o == NULL) {
        return NP_ERR_INVALID_ARG;
    }
    uint32_t gpr10 = rd(o, NP_IOMUXC_GPR_GPR10);
    /* The selection first, then the lock: one write would do, but a part that
     * applied the lock before the field would lock SW_GP2 in. */
    gpr10 &= ~NP_GPR10_DCPKEY_OCOTP;
    wr(o, NP_IOMUXC_GPR_GPR10, gpr10);
    wr(o, NP_IOMUXC_GPR_GPR10, gpr10 | NP_GPR10_LOCK_DCPKEY);
    uint32_t back = rd(o, NP_IOMUXC_GPR_GPR10);
    if ((back & NP_GPR10_DCPKEY_OCOTP) != 0U || (back & NP_GPR10_LOCK_DCPKEY) == 0U) {
        return NP_ERR_GENERIC;
    }
    return NP_OK;
}

/* ── One block ───────────────────────────────────────────────────────────── */

int32_t np_dcp_aes128_block(void *ctx, const uint8_t *input, uint8_t *output)
{
    const np_dcp_ops_t *o = (const np_dcp_ops_t *)ctx;
    if (output == NULL) {
        return -1;
    }
    if (o == NULL || input == NULL ||
        (input < output + 16 && output < input + 16)) {
        wipe(output, 16U);
        return -1;
    }

    uint32_t stat = rd(o, NP_DCP_STAT);
    if ((stat & NP_DCP_STAT_OTP_KEY_READY) == 0U || (stat & NP_DCP_STAT_CH0_BUSY) != 0U) {
        wipe(output, 16U);
        return -1;
    }

    np_dcp_packet_t pkt = {
        .next_cmd = 0U,
        .control0 = NP_DCP_CONTROL0_AES_ENC_OTP,
        .control1 = NP_DCP_CONTROL1_OTP_KEY,
        .src      = o->bus_addr(o->ctx, input),
        .dst      = o->bus_addr(o->ctx, output),
        .size     = 16U,
        .payload  = 0U,
        .status   = 0U,
    };

    wr(o, NP_DCP_CH0STAT_CLR, NP_DCP_CH0STAT_CLEAR_ALL);
    wr(o, NP_DCP_CH0CMDPTR, o->bus_addr(o->ctx, &pkt));
    o->barrier(o->ctx);
    wr(o, NP_DCP_CH0SEMA, 1U);

    int32_t rc = -1;
    bool done = false;
    for (uint32_t n = 0U; n < NP_DCP_POLL_LIMIT; n++) {
        if ((rd(o, NP_DCP_STAT) & NP_DCP_STAT_CH0_BUSY) == 0U) {
            uint32_t sema = rd(o, NP_DCP_CH0SEMA);
            uint32_t chst = rd(o, NP_DCP_CH0STAT);
            if ((sema & NP_DCP_CH0SEMA_VALUE) == 0U &&
                (chst & (NP_DCP_CH0STAT_ERROR_CODE | NP_DCP_CH0STAT_ERRORS)) == 0U) {
                rc = 0;
            }
            done = true;
            break;
        }
    }
    if (!done) {
        /* Timed out with the job possibly still running: stop the engine
         * (SFTRST and CLKGATE, DCP_Deinit()'s value) before the output is
         * wiped, so a late write cannot put cipher output back into it. The
         * caller must np_dcp_init() again before the next block. */
        wr(o, NP_DCP_CTRL, NP_DCP_CTRL_RESET);
    }

    (void)clear_status(o);
    if (rc != 0) {
        wr(o, NP_DCP_CH0STAT_CLR, NP_DCP_CH0STAT_CLEAR_ALL);
        wipe(output, 16U);
    }
    wipe((volatile uint8_t *)&pkt, sizeof pkt);
    return rc;
}
