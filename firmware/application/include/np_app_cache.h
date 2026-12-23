/*
 * NeurOne SW-02 Application — the L1 cache state this image is built for
 * Document: NP-SW-CI-001 §4.14 (closes OI-SWCI-45), §4.16
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * The Cortex-M55 in this part has both L1 caches.  This image runs with:
 *
 *   I-cache  ON    np_app_cache_init() turns it on.  ST's SystemInit() does not
 *                  (the RT1062's did).
 *   D-cache  OFF   nothing in this repository turns it on, and
 *                  np_app_cache_init() halts if it is on.
 *
 * ── The D-cache can be on at entry, and that is not repaired here ───────────
 *
 * The boot ROM uses the D-cache unless a fuse says not to (OTP_WORD11 bit 0,
 * no_data_cache = 0: "DCACHE used by boot ROM", RM0486 p. 235).  So the boot
 * loader must clean and disable it before it jumps.  If it did not, the image it
 * copied may still be partly in the cache and not in RAM, and nothing done from
 * inside the running image can prove otherwise.  This image halts instead, which
 * stops the heartbeat and lets the safety MCU cut every stimulation enable line
 * (CLAUDE.md §4.2).
 *
 * ── Why the D-cache stays off (NP-SW-CI-001 §4.14.3) ────────────────────────
 *
 * Turning it on needs, together: MPU attributes for every DMA buffer, cache
 * maintenance around every DMA transfer, a hand-over contract with the boot
 * loader, and a board to measure the gain on.  None exists.  DMA without them
 * reads and writes stale data silently.  The FreeRTOS heap, and so every task
 * stack, is in DTCM, which no cache decision affects.
 *
 * Set NP_SW02_DCACHE_ENABLED to 1 only as the last line of the change that adds
 * all four; the host tests and the CI image census fail until then.
 */

#ifndef NP_APP_CACHE_H
#define NP_APP_CACHE_H

#ifdef __cplusplus
extern "C" {
#endif

/* 1 = on while the image runs, 0 = off. */
#define NP_SW02_ICACHE_ENABLED  1
#define NP_SW02_DCACHE_ENABLED  0

/*
 * Halt if the D-cache is on; then turn the I-cache on and check that it is.
 * The first statement of main().  It reads no static, so it does not depend on
 * np_app_dtcm_bss_clear() having run.
 */
void np_app_cache_init(void);

#ifdef __cplusplus
}
#endif

#endif /* NP_APP_CACHE_H */
