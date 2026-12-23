/*
 * NeurOne Bootloader — the warm-reset store, STM32N657, NOT BUILT
 * Document: NP-SW-CI-001 §4.18; OI-FWHUB-55
 *
 * Stands in for np_boot_selector.c, whose two words are i.MX RT1062 registers.
 * On this part those addresses belong to something else.  The store that
 * replaces them is not chosen (TAMP backup registers or backup SRAM).
 *
 * np_boot_selector_ready() is false, and np_boot_main() stops on that before it
 * reads a bank.  It has to: the application learns which bank it runs from only
 * from this store, so without it the application would confirm the wrong bank,
 * or overwrite the one it is running from.  No other function here is reached.
 * Each stops the processor, so a call added by mistake cannot invent an answer.
 */

#include "np_boot_selector.h"

__attribute__((noreturn))
static void halt(void)
{
    __asm volatile("cpsid i" ::: "memory");
    for (;;) {
        __asm volatile("wfi");
    }
}

bool      np_boot_selector_ready(void)                          { return false; }
np_bank_t np_boot_selector_get_bank(void)                       { halt(); }
void      np_boot_selector_set_bank(np_bank_t bank)             { (void)bank; halt(); }
uint8_t   np_boot_selector_get_attempts(void)                   { halt(); }
void      np_boot_selector_inc_attempts(void)                   { halt(); }
void      np_boot_selector_clear_ota_pending(void)              { halt(); }
void      np_boot_selector_stage_ota(np_bank_t target)          { (void)target; halt(); }
void      np_boot_selector_confirm_boot(void)                   { halt(); }
bool      np_boot_selector_ota_pending(void)                    { halt(); }
bool      np_boot_selector_dfu_forced(void)                     { halt(); }
void      np_boot_selector_clear_dfu_forced(void)               { halt(); }
void      np_boot_selector_rollback(np_bank_t stable_bank)      { (void)stable_bank; halt(); }
bool      np_boot_selector_reset_in_progress(void)              { halt(); }
void      np_boot_selector_clear_reset_in_progress(void)        { halt(); }

/* Not a register read, so it works. */
np_bank_t np_boot_selector_other_bank(np_bank_t bank)
{
    return (bank == NP_BANK_A) ? NP_BANK_B : NP_BANK_A;
}
