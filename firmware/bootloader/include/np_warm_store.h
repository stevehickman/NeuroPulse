/*
 * NeurOne — two words that survive a warm reset, STM32N657
 * Document: NP-SW-CI-001 §4.19; NP-SW-001 REQ-SW02-28; OI-FWHUB-55
 *
 * One driver for the bootloader and the application (np_warm_store.c).
 *
 *   BOOT   the OTA trial and the bank that is running (np_boot_selector.c)
 *   RESET  factory reset in progress (np_factory_reset.c)
 *
 * ── Where ───────────────────────────────────────────────────────────────────
 *
 * TAMP backup registers 8 to 10.  A system reset leaves them alone (RM0486 Rev 5
 * p. 3103), and the hardware erases the ordinary RAMs (p. 291).  Registers 0 to 7
 * are left free: they are the slots for a hardware boot key (p. 3066).  Backup
 * SRAM was the other candidate.  It has ECC and needs initialising, and nothing
 * here needs its size.
 *
 * ── What clears them ────────────────────────────────────────────────────────
 *
 * A power loss, because the headset has no battery, and a confirmed tamper.
 * While any tamper flag is set they also read as 0 and take no write (pp. 3063,
 * 3103).  So 0 always means "nothing is known", and every user of a word treats
 * that as a power loss:
 *   - BOOT carries a magic.  Without it there is no trial and no known running
 *     bank, and the last confirmed bank boots (REQ-SW02-24).
 *   - RESET 0 is "no flag".  The durable marker in Config then finds an
 *     interrupted reset (np_factory_reset_boot_check()).
 */
#ifndef NP_WARM_STORE_H
#define NP_WARM_STORE_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    NP_WARM_WORD_BOOT  = 0,     /* TAMP_BKP8R  */
    NP_WARM_WORD_RESET = 1,     /* TAMP_BKP9R  */
    NP_WARM_WORD_PROBE = 2,     /* TAMP_BKP10R: np_warm_store_open()'s own */
} np_warm_word_t;

/* The registers the driver touches, by name, so a host test can model them. */
typedef enum {
    NP_WARM_REG_APB_ENABLE_SET, /* RCC_APB4ENSR1 */
    NP_WARM_REG_APB_ENABLE,     /* RCC_APB4ENR1  */
    NP_WARM_REG_DBPCR,          /* PWR_DBPCR     */
    NP_WARM_REG_TAMP_SR,        /* TAMP_SR       */
    NP_WARM_REG_WORD0,          /* TAMP_BKP8R; the other words follow it */
    NP_WARM_REG_WORD1,
    NP_WARM_REG_WORD2,
} np_warm_reg_t;

/* Turn on the bus clock and write access, and prove that a word can be written.
 * Write access is lost at every system reset (PWR_DBPCR, p. 393), so each image
 * calls this before it uses a word.  False when a step does not take, or a tamper
 * flag is set: no word may then be used. */
bool np_warm_store_open(void);

/* After np_warm_store_open().  A word is written in one store, so a reset leaves
 * the old value or the new one. */
uint32_t np_warm_store_read(np_warm_word_t word);
void     np_warm_store_write(np_warm_word_t word, uint32_t value);

#ifndef NP_WARM_STORE_HOST_TEST
/* The RESET word's address, for np_fr_hal_warm_reset_flags(). */
volatile uint32_t *np_warm_store_reset_word(void);
#else
/* Host tests: the test's model of the registers. */
uint32_t np_host_warm_rd(np_warm_reg_t reg);
void     np_host_warm_wr(np_warm_reg_t reg, uint32_t value);
#endif

#endif /* NP_WARM_STORE_H */
