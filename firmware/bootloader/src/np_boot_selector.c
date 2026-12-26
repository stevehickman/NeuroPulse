/*
 * NeurOne Bootloader — boot bank selector, STM32N657
 * Document: NP-FW-EMMC-001 Rev 1 §8.2; NP-SW-CI-001 §4.19
 *
 * The BOOT word of np_warm_store.h.  Layout:
 *   [1:0]    bank             0 = A, 1 = B
 *   [7:2]    attempts         boots of the OTA candidate so far
 *   [8]      OTA pending      a trial is under way
 *   [16]     DFU forced       enter DFU whatever the banks hold
 *   [31:20]  magic            the word was written by this module
 *   others   0
 * Without the magic nothing is known: no trial, no DFU request, no running bank.
 * One word, so one store changes all of it, and a reset never finds half a change.
 */

#include "np_boot_selector.h"
#include "np_config.h"
#include "np_warm_store.h"

#define BOOT_BANK_MASK      0x00000003UL
#define BOOT_ATTEMPTS_SHIFT 2U
#define BOOT_ATTEMPTS_MASK  (0x3FUL << BOOT_ATTEMPTS_SHIFT)
#define BOOT_OTA_PENDING    (1UL << 8U)
#define BOOT_DFU_FORCED     (1UL << 16U)
#define BOOT_MAGIC_MASK     0xFFF00000UL
#define BOOT_MAGIC          0x4E500000UL    /* "NP" */

/* The fields, and 0 when nothing is known. */
static uint32_t fields(void)
{
    uint32_t w = np_warm_store_read(NP_WARM_WORD_BOOT);
    return ((w & BOOT_MAGIC_MASK) == BOOT_MAGIC) ? (w & ~BOOT_MAGIC_MASK) : 0U;
}

static bool known(void)
{
    return (np_warm_store_read(NP_WARM_WORD_BOOT) & BOOT_MAGIC_MASK) == BOOT_MAGIC;
}

static void write_fields(uint32_t f)
{
    np_warm_store_write(NP_WARM_WORD_BOOT, BOOT_MAGIC | f);
}

/* For a change that names no bank.  With nothing known there is nothing to clear
 * or count, and a write would turn "unknown" into "bank A". */
static void clear_fields(uint32_t mask)
{
    if (known()) {
        write_fields(fields() & ~mask);
    }
}

static uint32_t with_bank(uint32_t f, np_bank_t bank)
{
    return (f & ~BOOT_BANK_MASK) | (uint32_t)bank;
}

bool np_boot_selector_ready(void)
{
    return np_warm_store_open();
}

bool np_boot_selector_running_bank(np_bank_t *bank)
{
    if (!known()) {
        return false;
    }
    *bank = np_boot_selector_get_bank();
    return true;
}

np_bank_t np_boot_selector_get_bank(void)
{
    return ((fields() & BOOT_BANK_MASK) == (uint32_t)NP_BANK_B) ? NP_BANK_B : NP_BANK_A;
}

void np_boot_selector_set_bank(np_bank_t bank)
{
    write_fields(with_bank(fields(), bank));
}

np_bank_t np_boot_selector_other_bank(np_bank_t bank)
{
    return (bank == NP_BANK_A) ? NP_BANK_B : NP_BANK_A;
}

uint8_t np_boot_selector_get_attempts(void)
{
    return (uint8_t)((fields() & BOOT_ATTEMPTS_MASK) >> BOOT_ATTEMPTS_SHIFT);
}

bool np_boot_selector_inc_attempts(void)
{
    uint32_t attempts = np_boot_selector_get_attempts();

    /* Clamped so the field never overflows its 6 bits. */
    if (!known() || attempts >= NP_BOOT_MAX_ATTEMPTS) {
        return false;
    }
    uint32_t want = (fields() & ~BOOT_ATTEMPTS_MASK) | ((attempts + 1U) << BOOT_ATTEMPTS_SHIFT);
    write_fields(want);
    /* Read back (REQ-SW02-28 (e)): the store opened at this boot, but a word can
     * still refuse a write later (a tamper flag raised since).  A count it did
     * not keep would let the candidate run again at the same count. */
    return known() && fields() == want && (want & BOOT_OTA_PENDING) != 0U;
}

void np_boot_selector_clear_ota_pending(void)
{
    clear_fields(BOOT_OTA_PENDING | BOOT_ATTEMPTS_MASK);
}

void np_boot_selector_stage_ota(np_bank_t target)
{
    write_fields(with_bank(fields() & ~BOOT_ATTEMPTS_MASK, target) | BOOT_OTA_PENDING);
}

void np_boot_selector_confirm_boot(void)
{
    /* The bank is already the running one. */
    clear_fields(BOOT_OTA_PENDING | BOOT_ATTEMPTS_MASK);
}

bool np_boot_selector_ota_pending(void)
{
    return (fields() & BOOT_OTA_PENDING) != 0U;
}

bool np_boot_selector_dfu_forced(void)
{
    return (fields() & BOOT_DFU_FORCED) != 0U;
}

void np_boot_selector_clear_dfu_forced(void)
{
    clear_fields(BOOT_DFU_FORCED);
}

void np_boot_selector_rollback(np_bank_t stable_bank)
{
    write_fields(with_bank(fields() & ~(BOOT_OTA_PENDING | BOOT_ATTEMPTS_MASK), stable_bank));
}

bool np_boot_selector_reset_in_progress(void)
{
    return (np_warm_store_read(NP_WARM_WORD_RESET) & NP_WARM_RESET_IN_PROGRESS) != 0U;
}

void np_boot_selector_clear_reset_in_progress(void)
{
    np_warm_store_write(NP_WARM_WORD_RESET, 0U);
}
