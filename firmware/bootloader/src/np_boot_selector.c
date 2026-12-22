/*
 * NeurOne Bootloader — Boot Bank Selector (the warm-reset boot word)
 * Document: NP-FW-EMMC-001 Rev 1 §8.2; NP-SW-001 REQ-SW02-27
 *
 * The word is np_warm_word.h's NP_WARM_WORD_BOOT: SNVS_LPGPR0 on the i.MX RT1062,
 * TAMP_BKP8R on the STM32N657.  This file is the same on both.
 */

#include "np_boot_selector.h"
#include "np_config.h"
#include "np_warm_word.h"

/* ── Internal helpers ─────────────────────────────────────────────────────── */

static inline uint32_t snvs_read(void)
{
    return np_warm_word_read(NP_WARM_WORD_BOOT);
}

/* Clear the `clear` bits, set the `set` bits, write the word back.  True only  */
/* if the word reads back as written (np_warm_word_write()).                   */
/* noinline: one copy, each caller a tail call.  The RT1062 bootloader is at   */
/* its 48 KiB limit (_bl_max_size in its linker script); inlined, this added  */
/* 2 KiB, by moving .bss past a 2 KiB boundary.                               */
__attribute__((noinline)) static bool snvs_update(uint32_t clear, uint32_t set)
{
    return np_warm_word_write(NP_WARM_WORD_BOOT, (snvs_read() & ~clear) | set);
}

static inline uint32_t bank_bits(np_bank_t bank)
{
    return (bank == NP_BANK_B) ? NP_SNVS_BANK_B : NP_SNVS_BANK_A;
}

#define TRIAL_BITS  (NP_SNVS_OTA_PENDING | NP_SNVS_ATTEMPTS_MASK)

/* ── Public API ───────────────────────────────────────────────────────────── */

np_bank_t np_boot_selector_get_bank(void)
{
    uint32_t reg = snvs_read();
    return ((reg & NP_SNVS_BANK_MASK) == NP_SNVS_BANK_B) ? NP_BANK_B : NP_BANK_A;
}

void np_boot_selector_set_bank(np_bank_t bank)
{
    (void)snvs_update(NP_SNVS_BANK_MASK, bank_bits(bank));
}

np_bank_t np_boot_selector_other_bank(np_bank_t bank)
{
    return (bank == NP_BANK_A) ? NP_BANK_B : NP_BANK_A;
}

uint8_t np_boot_selector_get_attempts(void)
{
    uint32_t reg = snvs_read();
    return (uint8_t)((reg & NP_SNVS_ATTEMPTS_MASK) >> NP_SNVS_ATTEMPTS_SHIFT);
}

bool np_boot_selector_inc_attempts(void)
{
    uint32_t attempts = np_boot_selector_get_attempts();

    /* Clamp at NP_BOOT_MAX_ATTEMPTS so the field never overflows its 6 bits. */
    if (attempts < NP_BOOT_MAX_ATTEMPTS) {
        attempts++;
    }
    uint32_t field = (attempts << NP_SNVS_ATTEMPTS_SHIFT) & NP_SNVS_ATTEMPTS_MASK;

    /* Counted only if the word now holds the new count with the trial still   */
    /* pending (REQ-SW02-27 (c)).  A word that dropped the write would let     */
    /* the candidate run again and again at the same count.                   */
    return snvs_update(NP_SNVS_ATTEMPTS_MASK, field) &&
           (snvs_read() & TRIAL_BITS) == (NP_SNVS_OTA_PENDING | field);
}

void np_boot_selector_clear_ota_pending(void)
{
    (void)snvs_update(TRIAL_BITS, 0U);
}

void np_boot_selector_stage_ota(np_bank_t target)
{
    /* Target bank, attempt counter cleared, OTA_PENDING set. */
    (void)snvs_update(NP_SNVS_BANK_MASK | TRIAL_BITS, bank_bits(target) | NP_SNVS_OTA_PENDING);
}

void np_boot_selector_confirm_boot(void)
{
    /* Clear OTA_PENDING and attempt counter; BOOT_BANK is already the new bank. */
    (void)snvs_update(TRIAL_BITS, 0U);
}

bool np_boot_selector_ota_pending(void)
{
    return (snvs_read() & NP_SNVS_OTA_PENDING) != 0U;
}

bool np_boot_selector_dfu_forced(void)
{
    return (snvs_read() & NP_SNVS_DFU_FORCED) != 0U;
}

void np_boot_selector_clear_dfu_forced(void)
{
    (void)snvs_update(NP_SNVS_DFU_FORCED, 0U);
}

void np_boot_selector_rollback(np_bank_t stable_bank)
{
    /* Switch bank back to stable; clear OTA_PENDING and attempt counter. */
    (void)snvs_update(NP_SNVS_BANK_MASK | TRIAL_BITS, bank_bits(stable_bank));
}
