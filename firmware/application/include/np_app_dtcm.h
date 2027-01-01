/*
 * NeurOne SW-02 Application — DTCM-resident data
 * Document: NP-SW-CI-001 §4.12 (closes OI-SWCI-42)
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * The rationale for what lives in DTCM, and why the zeroing below is this
 * image's job rather than the vendored startup's, is in np_app_dtcm.c.
 */

#ifndef NP_APP_DTCM_H
#define NP_APP_DTCM_H

/*
 * Zero the .dtcm_bss region (__dtcm_bss_start__ .. __dtcm_bss_end__).
 *
 * Called by main() before anything reads a static in the region.  ST's startup
 * clears only _sbss .. _ebss, so anything placed in DTCM as zero-initialised
 * storage is uninitialised until this runs.
 *
 * Safe to call exactly once and only before the scheduler starts: it writes
 * the whole region, including ucHeap.
 */
void np_app_dtcm_bss_clear(void);

#endif /* NP_APP_DTCM_H */
