/*
 * NeurOne Hub Control Program — what is fitted where, for the fleet record (REQ-FWHUB-154; OI-PRIV-123 (6))
 * Document: NP-FW-HUB-001 §6.12; ci/shdr/shdr_fleet_schema.sql module_inventory; OI-PRIV-82 Q5 A
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * WHAT IT IS.  The record's module_inventory rows, read from the module map (np_module_map.h): one row for every socket
 * the helmet has, an empty one included, so the number of rows is the helmet's and not what is fitted.  A module is
 * named by its module_ref, never its UID, and noted in the helmet's own table as it is named (np_modref_book_note()), so
 * a prediction about it can be resolved after it is taken out (REQ-FWHUB-143).
 *
 * ALL OR NOTHING.  A reference that cannot be made leaves the whole inventory unread: a fitted socket reported empty
 * would tell the fleet that the module was taken out.  So does a lattice not wholly polled since boot, because the map
 * answers "empty" for a socket nobody has asked yet.
 *
 * NOT CALLED YET: nothing polls the lattice (np_hexmap_poll_socket(), OI-HUB-C15), and no hub image links the Rust
 * library module_ref needs (np_module_ref.h), so this file is not in the device build either.
 */

#ifndef NP_SHDR_INVENTORY_H
#define NP_SHDR_INVENTORY_H

#include <stdbool.h>

#include "np_shdr_record.h"

/*
 * Fill rows[] and *inv.  `polled`: every socket has been polled since boot.
 *   NP_HUB_OK                   *inv names rows[0 .. inv->n)
 *   NP_HUB_ERR_NOT_PRESENT      not polled, or the map has no geometry
 *   NP_HUB_ERR_CMD_TOO_MANY     more sockets than NP_SHDR_MODULE_ROWS_MAX
 *   anything else               a module_ref could not be made or kept: np_modref_book_note()'s status
 * On any refusal *inv is zeroed, and a record is built without the section (np_shdr_record_build()'s inv NULL).
 */
np_hub_status_t np_shdr_inventory_read(bool polled, np_shdr_module_row_t rows[NP_SHDR_MODULE_ROWS_MAX],
                                       np_shdr_inventory_t *inv);

#endif /* NP_SHDR_INVENTORY_H */
