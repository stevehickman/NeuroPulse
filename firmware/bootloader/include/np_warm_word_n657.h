/*
 * NeurOne Bootloader — the warm-reset words on the STM32N657: TAMP backup registers
 * Document: NP-SW-001 REQ-SW02-27; OI-FWHUB-55
 *
 * The two words of np_warm_word.h live in the TAMP peripheral's backup registers.
 * The code is written against a register read and a register write, so the host
 * test runs it on a model of the backup domain (np_bootloader_warm_word_tests.c).
 * The device passes the real bus (firmware/platform/src/np_platform_warm_word.c),
 * which also checks every address and bit below against ST's header at compile
 * time.
 *
 * ── Why the TAMP backup registers ───────────────────────────────────────────
 *
 * They are in the backup domain, which a system reset does not reset.  A backup
 * domain reset happens on RCC_BDCR's software reset, on VDD or VBAT power-on after
 * both were off, and a tamper detection resets the backup registers (ST
 * stm32n6xx_hal_rtc.c v1.4.0, lines 39-46, read 2026-12-22, not vendored).  So they
 * keep their value across a watchdog or software reset and lose it on a power
 * removal, which is what both words need (np_warm_word.h).  ST's own manual
 * (RM0486) could not be read in this session; the claim is to be checked there and
 * on the bench (`OI-FWHUB-59`).
 *
 * The other candidate, the backup SRAM, is also cleared by a tamper (RM0486 Table 33,
 * p. 291), needs its own clock and power switch, and is 8 KiB for two words.
 *
 * ── Why registers 8 and 9 ──────────────────────────────────────────────────
 *
 * Once the boot hardware key is locked (TAMP_SECCFGR.BHKLOCK), TAMP_BKP0R to
 * TAMP_BKP7R read as 0 and ignore writes (stm32n6xx_hal_rtc_ex.c v1.4.0, lines
 * 138-141 and 1886-1887).  A boot word there would read "no trial pending" on
 * every boot after the lock, and a dropped attempt count is exactly the failure
 * this word exists to prevent.  8 and 9 are the first two registers outside that
 * range.  Nothing else in this repository uses a TAMP backup register.
 *
 * ── Access ─────────────────────────────────────────────────────────────────
 *
 * After a system reset the backup domain is write-protected until PWR_DBPCR.DBP is
 * set (stm32n6xx_hal_pwr.c v1.4.0, lines 163-166, 195-198), and the TAMP registers
 * are reached through the RTCAPB bus clock, enabled by writing RCC_APB4ENSR1 and
 * reading RCC_APB4ENR1 back (stm32n6xx_ll_bus.h v1.4.0, LL_APB4_GRP1_EnableClock).
 * A system reset clears both, so every access opens them again.  Write access is
 * left open: nothing in this firmware uses the RTC, and the registers it would
 * expose are these words and TAMP's configuration, which the boot hardware key's
 * own lock protects.
 *
 * Neither the bootloader nor the application sets TAMP_CR2.BKBLOCK or arms a tamper
 * input.  If one ever does, the words read 0 (no trial, no reset running), which is
 * the power-removal case every caller already handles, and an attempt count that
 * does not read back stops the trial (REQ-SW02-27 (c)).
 */

#ifndef NP_WARM_WORD_N657_H
#define NP_WARM_WORD_N657_H

#include <stdbool.h>
#include <stdint.h>

#include "np_warm_word.h"

/* ── The map ─────────────────────────────────────────────────────────────── */
#define NP_WARM_N657_BKP_BOOT            8U   /* TAMP_BKP8R */
#define NP_WARM_N657_BKP_FACTORY_RESET   9U   /* TAMP_BKP9R */
#define NP_WARM_N657_BKP_COUNT          32U   /* TAMP_BKP0R..TAMP_BKP31R */
#define NP_WARM_N657_BKP_BHK_LAST        7U   /* BKP0R..BKP7R: unusable once BHKLOCK is set */

_Static_assert(NP_WARM_N657_BKP_BOOT > NP_WARM_N657_BKP_BHK_LAST &&
               NP_WARM_N657_BKP_FACTORY_RESET > NP_WARM_N657_BKP_BHK_LAST,
               "a warm-reset word in the boot hardware key's registers reads 0 once the key is locked");
_Static_assert(NP_WARM_N657_BKP_BOOT != NP_WARM_N657_BKP_FACTORY_RESET, "one register, two words");
_Static_assert(NP_WARM_N657_BKP_BOOT < NP_WARM_N657_BKP_COUNT &&
               NP_WARM_N657_BKP_FACTORY_RESET < NP_WARM_N657_BKP_COUNT, "no such backup register");

/* ── Secure addresses and fields (checked against ST's header in the platform) ── */
/* Secure, because the bootloader and the application run in the Secure state    */
/* (NP-SW-CI-001 §4.16.2).                                                         */
#define NP_N657_RCC_BASE        0x56028000UL
#define NP_N657_PWR_BASE        0x56024800UL
#define NP_N657_TAMP_BASE       0x56004400UL

#define NP_N657_RCC_APB4ENR1    (NP_N657_RCC_BASE + 0x0274UL)
#define NP_N657_RCC_APB4ENSR1   (NP_N657_RCC_BASE + 0x0A74UL)   /* write 1 to set an APB4ENR1 bit */
#define NP_N657_RCC_RTCAPB      (1UL << 17)
#define NP_N657_PWR_DBPCR       (NP_N657_PWR_BASE + 0x002CUL)
#define NP_N657_PWR_DBP         (1UL << 0)
#define NP_N657_TAMP_BKPR(i)    (NP_N657_TAMP_BASE + 0x0100UL + 4UL * (uint32_t)(i))

/* The bus the words are reached through.  The device's reads and writes the
 * address; a host test's is a model. */
typedef struct {
    uint32_t (*read)(uint32_t addr);
    void     (*write)(uint32_t addr, uint32_t value);
} np_warm_n657_bus_t;

/* The bus np_warm_word_read() and np_warm_word_write() use.  Defined by the device
 * binding (np_platform_warm_word.c) or by a host test. */
const np_warm_n657_bus_t *np_warm_n657_bus(void);

/* The word's register address. */
uint32_t np_warm_n657_addr(np_warm_word_t w);

/* Open the bus clock and write access.  False if either does not read back as
 * open: the caller then reads 0 and reports a write as dropped. */
bool np_warm_n657_open(const np_warm_n657_bus_t *bus);

#endif /* NP_WARM_WORD_N657_H */
