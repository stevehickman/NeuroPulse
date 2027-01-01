/*
 * NeurOne Hub Control Program — what is fitted where, for the fleet record (REQ-FWHUB-154; OI-PRIV-123 (6))
 * Document: NP-FW-HUB-001 §6.12
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * See np_shdr_inventory.h.
 */

#include "np_shdr_inventory.h"

#include <string.h>

#include "np_modref_book.h"
#include "np_module_map.h"

_Static_assert(NP_MODULE_REF_UID_LEN == NP_HEXMAP_UID_LEN, "one UID length");

/* The part type the schema names, or NULL for a kind it does not. */
static const char *part_type(uint16_t socket_id)
{
    switch (np_module_map_pbm_kind(socket_id)) {
    case NP_MOD_PBM_BASE:  return "T1-A-PBM-BASE";
    case NP_MOD_PBM_SMART: return "ZM-1064-SMART";
    default:               break;
    }
    for (uint16_t el = 0u; el < NP_HEXMAP_MAX_ELEMENTS; el++) {
        np_physical_loc_t loc;
        const np_hex_addr_t a = { .socket_id = (uint8_t)socket_id, .element_id = (uint8_t)el };
        if (np_module_map_resolve(a, &loc) != NP_HUB_OK) {
            break;
        }
        if (loc.elem_type == NP_ELEM_DUAL_ELECTRODE) {
            return "T1-B-DUAL-ELEC";
        }
    }
    return NULL;
}

np_hub_status_t np_shdr_inventory_read(bool polled, np_shdr_module_row_t rows[NP_SHDR_MODULE_ROWS_MAX],
                                       np_shdr_inventory_t *inv)
{
    const uint16_t sockets = np_module_map_socket_count();
    size_t n = 0u;

    if (rows == NULL || inv == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    memset(inv, 0, sizeof *inv);
    if (!polled) {
        return NP_HUB_ERR_NOT_PRESENT;
    }
    for (uint16_t id = 0u; id < sockets; id++) {
        np_module_uid_t uid;
        if (!np_module_map_address_valid(id)) {
            continue;   /* not wired in this shell */
        }
        if (n == NP_SHDR_MODULE_ROWS_MAX) {
            return NP_HUB_ERR_CMD_TOO_MANY;
        }
        np_shdr_module_row_t *m = &rows[n++];
        memset(m, 0, sizeof *m);
        m->socket_number = (uint16_t)(id + 1u);   /* NUMBER-1: the index is 0-based, the number is not */
        if (np_module_map_socket_uid(id, &uid) != NP_HUB_OK) {
            continue;   /* empty */
        }
        const np_hub_status_t st = np_modref_book_note(uid.b, m->module_ref);
        if (st != NP_HUB_OK) {
            return st;
        }
        m->fitted = true;
        m->part_type = part_type(id);
    }
    if (n == 0u) {
        return NP_HUB_ERR_NOT_PRESENT;
    }
    inv->rows = rows;
    inv->n = n;
    return NP_HUB_OK;
}
