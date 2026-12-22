/*
 * NeurOne Bootloader — i.MX RT1062 DCP: one AES-128 block under the hidden key, and the key mux (OI-PRIV-32, NP-PRIV-ANALYSIS-004; REQ-RPMBK-08)
 * Document: NP-REG-UPG-001 §7.10; docs/human-input/oi-priv-32-rpmb-key-source.md §2.2, §8
 *
 * The principal chose the RPMB key source on 2026-12-20 (the brief §8, Q1 A):
 * a 128-bit TRNG secret fused into SW_GP2, used only inside the DCP, from
 * which the key derivation (np_rpmb_key_derive(), REQ-RPMBK-07, no_std Rust)
 * computes the RPMB key one AES-128 block at a time. This is that block, and
 * the two key-mux moves around it. It is register access, so it stays in C
 * (CLAUDE.md §22; the brief §5).
 *
 * ── Sources ─────────────────────────────────────────────────────────────────
 * Register offsets and fields: the vendored MIMXRT1062.h (DCP_Type,
 * IOMUXC_GPR_Type, CCM_CCGR0). The work packet, its control bits and the
 * schedule and wait sequences: NXP MCUXpresso SDK 2.16.0 drivers/dcp
 * (fsl_dcp.h dcp_work_packet_t; fsl_dcp.c DCP_Init(),
 * DCP_AES_EncryptEcbNonBlocking(), dcp_schedule_work(),
 * DCP_WaitForChannelComplete(), dcp_get_channel_status()), read 2026-12-21,
 * not vendored. The DCP clock gate: the same SDK's
 * devices/MIMXRT1062/drivers/fsl_clock.h, kCLOCK_Dcp = CCGR0 CG5. The key-mux
 * selection: the SDK's evkmimxrt1060 DCP example (DCP_OTPKeySelect()).
 *
 * ── What is NOT checked (the reference manual was not reachable) ────────────
 *   - That IOMUXC_GPR_GPR10 LOCK_DCPKEY_OCOTP_OR_KEYMUX (bit 20) holds until
 *     reset, so no later software can move the mux back to SW_GP2. The header
 *     says only "Field is locked (read access only)". np_dcp_lock_snvs_key()
 *     reads the field back after setting it, which proves the write took, not
 *     that it cannot be undone. The host test models a sticky lock.
 *   - That the DCP, as a bus master, reaches the bootloader's OCRAM2 stack
 *     (the work packet and both buffers live there). The bootloader runs with
 *     the D-cache off (np_main.c, NP-SW-CI-001 §4.14), so no cache maintenance
 *     is needed if it does.
 *   - Which 128 bits of SW_GP2 the DCP takes with GPR3 DCP_KEY_SEL = 0. The
 *     header says GPR3 picks half of the SNVS master key; the SDK example uses
 *     it for the OCOTP source too and speaks of a 256-bit OCOTP key, which
 *     SW_GP2's 128 bits contradict (the brief §2.2).
 *   - That SW_GP2_RLOCK leaves this DCP path open. Tried 2026-12-21 and not
 *     confirmed either; the check sheet for all three points is the key-source
 *     brief §9 (docs/human-input/oi-priv-32-rpmb-key-source.md). Found there:
 *     SW_GP2 is also one of BEE's key sources (BEE_KEYn_SEL = 11), so the
 *     field holds the RPMB secret only if neither fuse ever selects it.
 *
 * ── Call order (the caller is not built; np_rpmb_key_get() stays the failing
 *    stub until the brief §8's checks are confirmed) ──────────────────────────
 *   np_dcp_init();                  clock on, reset, channel 0 only
 *   np_dcp_select_device_key();     mux -> SW_GP2 (refused if already locked)
 *   np_rpmb_key_derive(np_dcp_aes128_block, ops, cid, key);
 *   np_dcp_lock_snvs_key();         mux -> SNVS master key, locked, read back
 * and the bootloader hands over only if the lock reads back. Every path out,
 * success or error, ends with np_dcp_lock_snvs_key(): an application that
 * found the mux on SW_GP2 could derive the RPMB key itself.
 */
#ifndef NP_DCP_H
#define NP_DCP_H

#include <stdint.h>
#include "np_types.h"
#include "np_config.h"   /* NP_IOMUXC_GPR_BASE */

/* ── Addresses (vendored MIMXRT1062.h) ───────────────────────────────────── */
#define NP_DCP_BASE                 0x402FC000UL   /* DCP_BASE */
#define NP_CCM_CCGR0                (0x400FC000UL + 0x68U)  /* CCM_BASE + CCGR0 */

#define NP_DCP_CTRL                 (NP_DCP_BASE + 0x000U)
#define NP_DCP_STAT                 (NP_DCP_BASE + 0x010U)
#define NP_DCP_STAT_CLR             (NP_DCP_BASE + 0x018U)
#define NP_DCP_CHANNELCTRL          (NP_DCP_BASE + 0x020U)
#define NP_DCP_CH0CMDPTR            (NP_DCP_BASE + 0x100U)
#define NP_DCP_CH0SEMA              (NP_DCP_BASE + 0x110U)
#define NP_DCP_CH0STAT              (NP_DCP_BASE + 0x120U)
#define NP_DCP_CH0STAT_CLR          (NP_DCP_BASE + 0x128U)
#define NP_IOMUXC_GPR_GPR3          (NP_IOMUXC_GPR_BASE + 0x0CU)
#define NP_IOMUXC_GPR_GPR10         (NP_IOMUXC_GPR_BASE + 0x28U)

/* ── Fields ──────────────────────────────────────────────────────────────── */
#define NP_CCM_CCGR0_CG5            (0x3U << 10)       /* kCLOCK_Dcp, on in all modes */
#define NP_DCP_CTRL_RESET           0xF0800000U        /* DCP_Init(): "reset value" */
#define NP_DCP_CTRL_DEFAULT         0x30800000U        /* DCP_Init(): "default value" */
#define NP_DCP_CTRL_GATHER_RESIDUAL_WRITES  0x00800000U
#define NP_DCP_CTRL_PRESENT_CRYPTO  0x20000000U
#define NP_DCP_STAT_IRQ             0x0000000FU
#define NP_DCP_STAT_CH0_BUSY        0x00010000U        /* READY_CHANNELS bit 0: kDCP_Channel0 */
#define NP_DCP_STAT_OTP_KEY_READY   0x10000000U
#define NP_DCP_CHANNELCTRL_CH0      0x00000001U
#define NP_DCP_CH0SEMA_VALUE        0x00FF0000U
#define NP_DCP_CH0STAT_ERRORS       0x0000007EU        /* HASH_MISMATCH .. ERROR_PAGEFAULT, bits 1-6 */
#define NP_DCP_CH0STAT_ERROR_CODE   0x00FF0000U
/* What a channel-status clear writes to CH0STAT_CLR. NXP's
 * dcp_clear_channel_status() writes 0xFF, which leaves ERROR_CODE (bits 23:16)
 * standing; this clears it too, so a failed job cannot leave a code behind for
 * the next one to be judged by. */
#define NP_DCP_CH0STAT_CLEAR_ALL    0x00FF00FFU
#define NP_GPR3_DCP_KEY_SEL         0x00000010U        /* 0: bits [127:0] */
#define NP_GPR10_DCPKEY_OCOTP       0x00000010U        /* 1: SW_GP2, 0: SNVS master key */
#define NP_GPR10_LOCK_DCPKEY        0x00100000U        /* locks the bit above */

/* Work packet control words (fsl_dcp.c DCP_AES_EncryptEcbNonBlocking() with
 * keySlot = kDCP_OtpKey and no byte or word swap): CIPHER_ENCRYPT (bit 8),
 * ENABLE_CIPHER (bit 5), DECR_SEMAPHORE (bit 1), OTP_KEY (bit 10); and
 * KEY_SELECT = 0xFF (the OTP key) with CIPHER_SELECT 0 (AES-128) and
 * CIPHER_MODE 0 (ECB). */
#define NP_DCP_CONTROL0_AES_ENC_OTP 0x00000522U
#define NP_DCP_CONTROL1_OTP_KEY     0x0000FF00U

/* The DCP work packet (fsl_dcp.h dcp_work_packet_t), eight words. */
typedef struct {
    uint32_t next_cmd;
    uint32_t control0;
    uint32_t control1;
    uint32_t src;
    uint32_t dst;
    uint32_t size;
    uint32_t payload;
    uint32_t status;
} np_dcp_packet_t;

/* How many status reads one block may take before it is a timeout,
 * PROVISIONAL (UC-420): no measurement of the DCP's AES time on this part
 * exists. The bound only turns a DCP that never finishes into an error. */
#define NP_DCP_POLL_LIMIT           100000U

/* Register access, so the sequence can be run on a host against a model. */
typedef struct {
    uint32_t (*read)(void *ctx, uintptr_t addr);
    void     (*write)(void *ctx, uintptr_t addr, uint32_t value);
    /* The 32-bit address the DCP uses for a buffer in memory. */
    uint32_t (*bus_addr)(void *ctx, const void *p);
    /* Data and instruction barrier before a job starts (dcp_schedule_work()). */
    void     (*barrier)(void *ctx);
    void *ctx;
} np_dcp_ops_t;

/* The device's ops (np_dcp.c); host tests pass their own. */
const np_dcp_ops_t *np_dcp_device_ops(void);

/* Clock on, reset, every status cleared, channel 0 enabled and no other, no
 * context switching (one packet, one channel). NP_ERR_GENERIC if the DCP does
 * not report the crypto block present, or its status does not clear. */
np_status_t np_dcp_init(const np_dcp_ops_t *ops);

/* Point the DCP's OTP key at SW_GP2 (GPR10 bit 4 = 1, GPR3 bit 4 = 0) and read
 * it back. Refused, changing nothing, if the mux is already locked. */
np_status_t np_dcp_select_device_key(const np_dcp_ops_t *ops);

/* Point the DCP's OTP key back at the SNVS master key, set the lock, and read
 * both back. NP_OK only if the selection reads SNVS and the lock reads set. */
np_status_t np_dcp_lock_snvs_key(const np_dcp_ops_t *ops);

/* One AES-128 ECB encryption of the 16 bytes at `input` into the 16 bytes at
 * `output` under the DCP's OTP key, whichever the mux selects. `ctx` is a
 * const np_dcp_ops_t *, so this is an np_aes128_block_fn (np_rpmb_kdf.h). 0 on
 * success. Anything else on a null or overlapping buffer, an OTP key not
 * ready, a busy channel, a DCP error or a timeout; the 16 bytes at `output`
 * (when non-null) are then wiped. */
int32_t np_dcp_aes128_block(void *ctx, const uint8_t *input, uint8_t *output);

#endif /* NP_DCP_H */
