/*
 * NeurOne Hub Control Program — the helmet's own table from module_ref to module UID (REQ-FWHUB-143; OI-PRIV-123 (8))
 * Document: NP-FW-HUB-001 §6.12; NP-MOD-ID-001 §4.1, §4.3; the user's answer of 2026-12-26 (module naming A, with the
 *           look-up of a module no longer fitted)
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * WHAT IT IS.  A fleet prediction names a module by module_ref, HMAC(the helmet's key, its UID) (REQ-FWHUB-141), the
 * reference the fleet saw from this helmet.  A module still fitted is found by hashing the fitted modules' UIDs.  One
 * that has been taken out cannot be: module_ref is a one-way hash, so nothing, the hub included, can get the UID back
 * from it.  So the hub keeps, ON THE HELMET, a table of every module_ref it has given out and the UID it was given
 * for, and a prediction for a reference not fitted now is looked up here: the app then tells the warranty owner the
 * module ID to look for among the modules they keep, and a test bench reads modules until one matches (the bench is
 * hardware being designed elsewhere).  The fleet never learns a UID, so nothing is linked that module_ref does not
 * already link.
 *
 * WHAT IT HOLDS.  Up to NP_MODREF_BOOK_ENTRIES pairs (module_ref, UID), each with the order in which it was first
 * noted.  Latest state, no history: a module noted again changes nothing, and when the table is full the entry first
 * noted longest ago is replaced.  A fitted module never needs the look-up, so losing an old entry costs only the
 * look-up of a module that left the helmet long ago.  NP_MODREF_BOOK_ENTRIES is UC-459.
 *
 * WHERE.  Config, NP_CFG_FILE_MODREF_BOOK, REPLICATED: one record of the whole table, rewritten when an entry is
 * added.  Config's erase at factory reset clears it, with the key whose references it resolves (NP-MOD-ID-001 §4.3),
 * so references made before a reset resolve to nothing after it.  np_modref_book_clear() empties it for a change of
 * owner that is not a factory reset (NOT CALLED: how the hub learns of a transfer is OI-PRIV-119).  A table the store
 * cannot read is UNKNOWN: nothing is looked up or added until a later boot reads it, a factory reset, or a clear.
 *
 * THE UID IS DEVICE DATA.  A module's UID says which part it is, nothing about who wears it (SHDR, CLAUDE.md §5.1),
 * and it stays on the helmet and the owner's app: never in the fleet record (MODREF-01).
 *
 * NOT CALLED YET: no module is fitted through it, as module_ref is not (REQ-FWHUB-141), and the return of predictions
 * is OI-PRIV-120.
 */

#ifndef NP_MODREF_BOOK_H
#define NP_MODREF_BOOK_H

#include <stdint.h>

#include "np_hub_types.h"
#include "np_module_ref.h"

#define NP_MODREF_BOOK_ENTRIES   128u   /* UC-459: 80 sockets in v1, and room for as many modules again kept aside */
#define NP_MODREF_BOOK_ENTRY_LEN (NP_MODULE_REF_LEN + NP_MODULE_REF_UID_LEN + 4u)    /* ref, UID, first-noted order */
#define NP_MODREF_BOOK_BYTES     (8u + NP_MODREF_BOOK_ENTRIES * NP_MODREF_BOOK_ENTRY_LEN)   /* 3,592 */

/* Bring-up: read the table.  NP_HUB_OK, or NP_HUB_ERR_NOT_PRESENT for none stored (an empty table); any other status
 * leaves it unknown. */
np_hub_status_t np_modref_book_boot(void);

/* A module with this UID is fitted: derive its module_ref (np_module_ref_of()) and, if the table does not hold it,
 * add it and write the table.  *ref_out (if not NULL) is the module_ref.  The derivation's status, the store's on a
 * failed write (the entry stays in RAM and is written with the next), or NP_HUB_ERR_NOT_PRESENT when unknown. */
np_hub_status_t np_modref_book_note(const uint8_t uid[NP_MODULE_REF_UID_LEN], uint8_t ref_out[NP_MODULE_REF_LEN]);

/* The UID a module_ref was given for.  NP_HUB_OK with *uid_out; NP_HUB_ERR_NOT_PRESENT when the table does not hold
 * it, or is unknown (*uid_out zeroed). */
np_hub_status_t np_modref_book_lookup(const uint8_t ref[NP_MODULE_REF_LEN], uint8_t uid_out[NP_MODULE_REF_UID_LEN]);

/* Empty the table and write it (a change of owner without a factory reset; see above).  Makes an unknown table known. */
np_hub_status_t np_modref_book_clear(void);

#ifdef NPTEST_HOST
void np_modref_book_test_forget(void);   /* a reboot: forget RAM, without reading the store */
#endif

#endif /* NP_MODREF_BOOK_H */
