/*
 * NeurOne Bootloader — i.MX RT1062 TRNG, device binding (OI-RESET-04, OI-SW02-03)
 * Document: NP-FW-EMMC-002 §A.3, NP-SW-001 REQ-SW02-20
 *
 * Binds np_trng.h's ops to the peripheral.  The bootloader links it for its
 * RPMB nonce (np_entropy_trng.c), and the application's platform layer links
 * the same source for its four TRNG seams (firmware/platform/src/
 * np_platform_trng.c).  One driver: the configuration, the read and both
 * layers of health tests are in np_trng.h and host-tested.
 *
 * The state lives in file-scope statics and nothing here takes a lock: one
 * caller at a time, as with np_emmc.c (OI-RESET-01).  A failure of either
 * layer of tests is sticky until reset (NIST SP 800-90B §4.3 item 2).
 */
#include "np_trng.h"

#define NP_TRNG_BASE            0x400CC000UL    /* MIMXRT1062.h TRNG_BASE */
/* CCM_CCGR6 CG6, kCLOCK_Trng (MCUXpresso SDK 2.16.0 fsl_clock.h); the
 * register address is np_emmc.c's, from MIMXRT1062.h CCM_BASE + 0x80. */
#define NP_TRNG_CCM_CCGR6       (*(volatile uint32_t *)(0x400FC000UL + 0x80U))
#define NP_TRNG_CCGR6_CG6       (0x3U << 12)

/* How long one 512-bit block may take, PROVISIONAL (UC-251): no measurement
 * of the generation time on this part exists.  The bound only turns a
 * peripheral that never finishes into an error; a block that is slow but
 * finishes is unaffected.  Polled in 1 ms spins sized for a 600 MHz core,
 * so on a slower clock the bound is longer, never shorter. */
#define NP_TRNG_BLOCK_TIMEOUT_MS 1000U
#define NP_TRNG_POLL_CYCLES      600000U

static uint32_t trng_read(void *ctx, uint32_t offset)
{
    (void)ctx;
    return *(volatile uint32_t *)(NP_TRNG_BASE + offset);
}

static void trng_write(void *ctx, uint32_t offset, uint32_t value)
{
    (void)ctx;
    *(volatile uint32_t *)(NP_TRNG_BASE + offset) = value;
}

static void trng_wait(void *ctx)
{
    (void)ctx;
    for (volatile uint32_t n = NP_TRNG_POLL_CYCLES; n > 0U; n--) {
        __asm volatile("nop");
    }
}

static const np_trng_ops_t NP_TRNG_OPS = { trng_read, trng_write, trng_wait, NULL };
static np_trng_health_t s_health;
static bool s_configured;

np_status_t np_trng_get(uint8_t *buf, size_t len)
{
    np_status_t st;
    if (!s_configured) {
        NP_TRNG_CCM_CCGR6 |= NP_TRNG_CCGR6_CG6;
        np_trng_configure(&NP_TRNG_OPS);
        s_configured = true;
    }
    if (!s_health.started) {
        st = np_trng_startup(&NP_TRNG_OPS, &s_health, NP_TRNG_BLOCK_TIMEOUT_MS);
        if (st != NP_OK) {
            return st;
        }
    }
    return np_trng_read(&NP_TRNG_OPS, &s_health, buf, len, NP_TRNG_BLOCK_TIMEOUT_MS);
}
