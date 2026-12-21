/*
 * NeurOne Bootloader — DCP block and key mux, host tests (OI-PRIV-32, NP-PRIV-ANALYSIS-004)
 * Requirement: REQ-RPMBK-08 (NP-REG-UPG-001 §7.10)
 *
 * Runs the real np_dcp.c against a register model:
 *   - the DCP's control, status, channel 0 command, semaphore and status
 *     registers; a write of 1 to CH0SEMA runs the packet at once, records it,
 *     and "encrypts" with a stand-in cipher (XOR with a 16-byte key). No AES is
 *     written in C (CLAUDE.md §22): the test checks which key and which packet,
 *     not the cipher;
 *   - IOMUXC_GPR GPR3 and GPR10, with GPR10's lock modelled as sticky: once
 *     LOCK_DCPKEY is set, writes to the selection bit are ignored. That the
 *     silicon behaves so is unchecked (np_dcp.h); the test pins what the driver
 *     does given it;
 *   - a bus-address table, because host pointers do not fit the DCP's 32 bits.
 * Switches make the model fail each way the driver must refuse.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "np_dcp.h"

static int g_fail;
#define CHECK(c, m) do { if (c) { printf("PASS: %s\n", m); } else { printf("FAIL: %s (%s:%d)\n", m, __FILE__, __LINE__); g_fail++; } } while (0)

/* ── Model ───────────────────────────────────────────────────────────────── */

static const uint8_t KEY_SWGP2[16] = { 0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88,0x99,0xAA,0xBB,0xCC,0xDD,0xEE,0xF0,0x01 };
static const uint8_t KEY_SNVS[16]  = { 0xA5,0x5A,0xA5,0x5A,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0A,0x0B,0x0C };

typedef struct {
    uint32_t ccgr0, ctrl, stat, chanctrl, cmdptr, sema, ch0stat, gpr3, gpr10;
    int ctrl_resets;
    int jobs;
    np_dcp_packet_t last;
    const void *ptrs[8];
    int nptrs;
    int barriers;
    /* failure switches */
    bool no_crypto, irq_stuck, otp_not_ready, busy_before, never_finishes,
         error_code, error_bit, sema_stuck, lock_not_kept, select_not_kept;
} model_t;

static model_t M;

static void model_reset(void)
{
    memset(&M, 0, sizeof M);
}

static const void *resolve(uint32_t token)
{
    uint32_t i = token - 0x1000U;
    return (i < (uint32_t)M.nptrs) ? M.ptrs[i] : NULL;
}

static uint32_t m_bus_addr(void *ctx, const void *p)
{
    (void)ctx;
    for (int i = 0; i < M.nptrs; i++) {
        if (M.ptrs[i] == p) return 0x1000U + (uint32_t)i;
    }
    M.ptrs[M.nptrs] = p;
    return 0x1000U + (uint32_t)M.nptrs++;
}

static void run_job(void)
{
    const np_dcp_packet_t *pkt = resolve(M.cmdptr);
    M.jobs++;
    if (pkt == NULL) { M.ch0stat |= 0x08U; return; }
    M.last = *pkt;
    if (M.never_finishes) { M.stat |= NP_DCP_STAT_CH0_BUSY; return; }
    if (M.error_code) { M.ch0stat |= 0x00420000U; }
    if (M.error_bit) { M.ch0stat |= 0x10U; }
    if (!M.sema_stuck) M.sema = 0U; else M.sema = 0x00010000U;
    const uint8_t *in = resolve(pkt->src);
    uint8_t *out = (uint8_t *)(uintptr_t)resolve(pkt->dst);
    const uint8_t *k = (M.gpr10 & NP_GPR10_DCPKEY_OCOTP) ? KEY_SWGP2 : KEY_SNVS;
    if (in && out) {
        for (int i = 0; i < 16; i++) out[i] = (uint8_t)(in[i] ^ k[i]);
    }
    M.stat |= 0x1U;   /* channel 0 IRQ, as completion raises it */
}

static uint32_t m_read(void *ctx, uintptr_t a)
{
    (void)ctx;
    switch (a) {
    case NP_CCM_CCGR0:        return M.ccgr0;
    case NP_DCP_CTRL:         return M.no_crypto ? (M.ctrl & ~NP_DCP_CTRL_PRESENT_CRYPTO) : (M.ctrl | NP_DCP_CTRL_PRESENT_CRYPTO);
    case NP_DCP_STAT:         return M.stat | (M.otp_not_ready ? 0U : NP_DCP_STAT_OTP_KEY_READY) | (M.busy_before ? NP_DCP_STAT_CH0_BUSY : 0U);
    case NP_DCP_CHANNELCTRL:  return M.chanctrl;
    case NP_DCP_CH0SEMA:      return M.sema;
    case NP_DCP_CH0STAT:      return M.ch0stat;
    case NP_IOMUXC_GPR_GPR3:  return M.gpr3;
    case NP_IOMUXC_GPR_GPR10: return M.gpr10;
    default:                  return 0U;
    }
}

static void m_write(void *ctx, uintptr_t a, uint32_t v)
{
    (void)ctx;
    switch (a) {
    case NP_CCM_CCGR0:        M.ccgr0 = v; break;
    case NP_DCP_CTRL:         M.ctrl = v; if (v == NP_DCP_CTRL_RESET) M.ctrl_resets++; break;
    case NP_DCP_STAT_CLR:     if (!M.irq_stuck) M.stat &= ~(v & NP_DCP_STAT_IRQ); break;
    case NP_DCP_CHANNELCTRL:  M.chanctrl = v; break;
    case NP_DCP_CH0CMDPTR:    M.cmdptr = v; break;
    case NP_DCP_CH0SEMA:      M.sema = v << 16; if (v == 1U) run_job(); break;
    case NP_DCP_CH0STAT_CLR:  M.ch0stat &= ~v; break;
    case NP_IOMUXC_GPR_GPR3:  M.gpr3 = v; break;
    case NP_IOMUXC_GPR_GPR10: {
        uint32_t lock = M.gpr10 & NP_GPR10_LOCK_DCPKEY;
        uint32_t sel  = v & NP_GPR10_DCPKEY_OCOTP;
        if (lock) sel = M.gpr10 & NP_GPR10_DCPKEY_OCOTP;          /* sticky lock */
        if (M.select_not_kept) sel = M.gpr10 & NP_GPR10_DCPKEY_OCOTP;
        uint32_t newlock = M.lock_not_kept ? 0U : ((v & NP_GPR10_LOCK_DCPKEY) | lock);
        M.gpr10 = (v & ~(NP_GPR10_DCPKEY_OCOTP | NP_GPR10_LOCK_DCPKEY)) | sel | newlock;
        break;
    }
    default: break;
    }
}

static void m_barrier(void *ctx) { (void)ctx; M.barriers++; }

static const np_dcp_ops_t OPS = { m_read, m_write, m_bus_addr, m_barrier, NULL };

static const uint8_t IN[16] = { 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15 };

static bool is_xor(const uint8_t *out, const uint8_t *k)
{
    for (int i = 0; i < 16; i++) if (out[i] != (uint8_t)(IN[i] ^ k[i])) return false;
    return true;
}

static bool is_zero(const uint8_t *p)
{
    for (int i = 0; i < 16; i++) if (p[i] != 0U) return false;
    return true;
}

/* ── Tests ───────────────────────────────────────────────────────────────── */

/* @verifies REQ-RPMBK-08#e */
static void test_init_enables_clock_and_channel_0_only(void)
{
    model_reset();
    CHECK(np_dcp_init(&OPS) == NP_OK, "init succeeds on a part with the crypto block");
    CHECK((M.ccgr0 & NP_CCM_CCGR0_CG5) == NP_CCM_CCGR0_CG5, "the DCP clock gate (CCGR0 CG5) is on");
    CHECK(M.ctrl_resets == 1, "the DCP is reset once, as DCP_Init() does");
    CHECK(M.ctrl == NP_DCP_CTRL_GATHER_RESIDUAL_WRITES, "context switching and caching stay off, no interrupts");
    CHECK(M.chanctrl == NP_DCP_CHANNELCTRL_CH0, "channel 0 is enabled and no other");

    model_reset();
    M.no_crypto = true;
    CHECK(np_dcp_init(&OPS) != NP_OK, "a part without the crypto block is refused");

    model_reset();
    M.irq_stuck = true;
    M.stat = 0x1U;   /* a channel IRQ left standing */
    CHECK(np_dcp_init(&OPS) != NP_OK, "status that will not clear is refused");
    CHECK(np_dcp_init(NULL) != NP_OK, "a null ops table is refused");
}

/* @verifies REQ-RPMBK-08#a,c */
static void test_block_uses_sw_gp2_after_select_with_the_sdk_packet(void)
{
    uint8_t out[16];
    model_reset();
    (void)np_dcp_init(&OPS);
    M.gpr3 = NP_GPR3_DCP_KEY_SEL;
    CHECK(np_dcp_select_device_key(&OPS) == NP_OK, "selecting SW_GP2 succeeds on an unlocked mux");
    CHECK((M.gpr10 & NP_GPR10_DCPKEY_OCOTP) != 0U, "GPR10 bit 4 selects SW_GP2");
    CHECK((M.gpr3 & NP_GPR3_DCP_KEY_SEL) == 0U, "GPR3 DCP_KEY_SEL is cleared (bits [127:0])");

    CHECK(np_dcp_aes128_block((void *)&OPS, IN, out) == 0, "one block succeeds");
    CHECK(is_xor(out, KEY_SWGP2), "the block ran under the SW_GP2 key");
    CHECK(M.jobs == 1, "exactly one job was started");
    CHECK(M.last.control0 == 0x522U, "control0 is CIPHER_ENCRYPT | ENABLE_CIPHER | DECR_SEMAPHORE | OTP_KEY");
    CHECK(M.last.control1 == 0xFF00U, "control1 is KEY_SELECT 0xFF, AES-128, ECB");
    CHECK(M.last.size == 16U && M.last.next_cmd == 0U && M.last.payload == 0U, "one 16-byte block, no chain, no payload key");
    CHECK(resolve(M.last.src) == IN && resolve(M.last.dst) == out, "the packet points at the caller's buffers");
    CHECK(M.barriers == 1, "a barrier separates the packet from the start");
}

/* @verifies REQ-RPMBK-08#d */
static void test_lock_returns_the_mux_to_snvs_and_holds(void)
{
    uint8_t out[16];
    model_reset();
    (void)np_dcp_init(&OPS);
    (void)np_dcp_select_device_key(&OPS);
    CHECK(np_dcp_lock_snvs_key(&OPS) == NP_OK, "locking succeeds and reads back");
    CHECK((M.gpr10 & NP_GPR10_DCPKEY_OCOTP) == 0U, "the mux reads SNVS after the lock");
    CHECK((M.gpr10 & NP_GPR10_LOCK_DCPKEY) != 0U, "the lock bit reads set");

    CHECK(np_dcp_aes128_block((void *)&OPS, IN, out) == 0 && is_xor(out, KEY_SNVS),
          "after the lock a block runs under the SNVS master key, as the application would see it");

    /* An application writing the mux back after the lock gets nowhere (the
     * modelled sticky lock), and the driver itself refuses to try. */
    m_write(NULL, NP_IOMUXC_GPR_GPR10, M.gpr10 | NP_GPR10_DCPKEY_OCOTP);
    CHECK((M.gpr10 & NP_GPR10_DCPKEY_OCOTP) == 0U, "a write to the locked field changes nothing (model)");
    CHECK(np_dcp_select_device_key(&OPS) != NP_OK, "selecting SW_GP2 on a locked mux is refused");

    model_reset();
    (void)np_dcp_select_device_key(&OPS);
    M.lock_not_kept = true;
    CHECK(np_dcp_lock_snvs_key(&OPS) != NP_OK, "a lock that does not read back is an error");

    model_reset();
    M.gpr10 = NP_GPR10_DCPKEY_OCOTP | NP_GPR10_LOCK_DCPKEY;   /* locked onto SW_GP2 by someone else */
    CHECK(np_dcp_lock_snvs_key(&OPS) != NP_OK, "a mux locked onto SW_GP2 is an error, never a success");
    CHECK(np_dcp_lock_snvs_key(NULL) != NP_OK, "a null ops table is refused");
}

/* @verifies REQ-RPMBK-08#c */
static void test_select_refused_when_locked_or_not_kept(void)
{
    model_reset();
    M.gpr10 = NP_GPR10_LOCK_DCPKEY;
    uint32_t before = M.gpr10, gpr3 = M.gpr3 = NP_GPR3_DCP_KEY_SEL;
    CHECK(np_dcp_select_device_key(&OPS) != NP_OK, "a mux locked since reset is refused");
    CHECK(M.gpr10 == before && M.gpr3 == gpr3, "and nothing was written");

    model_reset();
    M.select_not_kept = true;
    CHECK(np_dcp_select_device_key(&OPS) != NP_OK, "a selection that does not read back is an error");
    CHECK(np_dcp_select_device_key(NULL) != NP_OK, "a null ops table is refused");
}

/* @verifies REQ-RPMBK-08#b */
static void test_block_refuses_and_wipes(void)
{
    uint8_t out[16];
    uint8_t buf[24];

    model_reset(); (void)np_dcp_init(&OPS);
    memset(out, 0xEE, sizeof out);
    CHECK(np_dcp_aes128_block(NULL, IN, out) != 0 && is_zero(out), "null ops: refused, output wiped");
    memset(out, 0xEE, sizeof out);
    CHECK(np_dcp_aes128_block((void *)&OPS, NULL, out) != 0 && is_zero(out), "null input: refused, output wiped");
    CHECK(np_dcp_aes128_block((void *)&OPS, IN, NULL) != 0, "null output: refused");
    memset(buf, 0xEE, sizeof buf);
    CHECK(np_dcp_aes128_block((void *)&OPS, buf, buf + 8) != 0 && is_zero(buf + 8) && M.jobs == 0,
          "overlapping buffers: refused before any job");

    model_reset(); (void)np_dcp_init(&OPS);
    M.otp_not_ready = true; memset(out, 0xEE, sizeof out);
    CHECK(np_dcp_aes128_block((void *)&OPS, IN, out) != 0 && is_zero(out) && M.jobs == 0, "OTP key not ready: refused, no job");

    model_reset(); (void)np_dcp_init(&OPS);
    M.busy_before = true; memset(out, 0xEE, sizeof out);
    CHECK(np_dcp_aes128_block((void *)&OPS, IN, out) != 0 && is_zero(out) && M.jobs == 0, "channel already busy: refused, no job");

    model_reset(); (void)np_dcp_init(&OPS);
    M.error_code = true; memset(out, 0xEE, sizeof out);
    CHECK(np_dcp_aes128_block((void *)&OPS, IN, out) != 0 && is_zero(out), "a DCP error code: refused, the bytes it wrote wiped");
    CHECK((M.ch0stat & NP_DCP_CH0STAT_ERROR_CODE) == 0U, "and the channel status is cleared");

    model_reset(); (void)np_dcp_init(&OPS);
    M.error_bit = true; memset(out, 0xEE, sizeof out);
    CHECK(np_dcp_aes128_block((void *)&OPS, IN, out) != 0 && is_zero(out), "a DCP error bit: refused and wiped");

    model_reset(); (void)np_dcp_init(&OPS);
    M.sema_stuck = true; memset(out, 0xEE, sizeof out);
    CHECK(np_dcp_aes128_block((void *)&OPS, IN, out) != 0 && is_zero(out), "a semaphore left non-zero: refused and wiped");

    model_reset(); (void)np_dcp_init(&OPS);
    int resets = M.ctrl_resets;
    M.never_finishes = true; memset(out, 0xEE, sizeof out);
    CHECK(np_dcp_aes128_block((void *)&OPS, IN, out) != 0 && is_zero(out), "a job that never finishes: a timeout, wiped");
    CHECK(M.ctrl_resets == resets + 1, "the engine is reset before the wipe, so no late write lands");
}

/* @verifies REQ-RPMBK-08#a */
static void test_block_leaves_no_packet_or_status_behind(void)
{
    uint8_t out[16];
    model_reset(); (void)np_dcp_init(&OPS);
    CHECK(np_dcp_aes128_block((void *)&OPS, IN, out) == 0, "a block succeeds");
    CHECK((M.stat & NP_DCP_STAT_IRQ) == 0U, "the completion IRQ status is cleared");
    CHECK(np_dcp_aes128_block((void *)&OPS, IN, out) == 0 && M.jobs == 2, "a second block runs on the same channel");
}

int main(void)
{
    test_init_enables_clock_and_channel_0_only();
    test_block_uses_sw_gp2_after_select_with_the_sdk_packet();
    test_lock_returns_the_mux_to_snvs_and_holds();
    test_select_refused_when_locked_or_not_kept();
    test_block_refuses_and_wipes();
    test_block_leaves_no_packet_or_status_behind();
    if (g_fail != 0) {
        printf("FAILED (%d)\n", g_fail);
        return 1;
    }
    printf("OK\n");
    return 0;
}
