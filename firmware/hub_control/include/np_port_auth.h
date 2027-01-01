/*
 * NeurOne Hub Control Program — each accessory slot's latest authentication verdict (REQ-FWHUB-142; OI-PRIV-123 (6))
 * Document: NP-FW-HUB-001 §6.12; ci/shdr/shdr_fleet_schema.sql accessory_port_auth; OI-PRIV-82 §11.5 R2
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * WHAT IT IS.  The fleet keeps one row per accessory slot, written for EVERY slot whether or not anything was ever
 * inserted, whose auth_failed is TRUE when the slot's most recent authentication failed (schema accessory_port_auth;
 * the ruling: a latest-state verdict for every port, in place of the per-insertion events, which stay on the helmet).
 * This module is that verdict on the hub: one bit per slot (NP_HUB_SLOT_MAX slots), set by a failed authentication and
 * cleared by a passed one, and nothing else: no count, no order, no accessory type.
 *
 * WHERE IT COMES FROM.  np_log_shdr_zone_auth() (np_session_log.c), which every authenticating driver already calls
 * once per insertion (np_mod_intranasal, np_mod_cvns), notes the result here before it writes its 0x83 record, so the
 * verdict and the helmet's own log cannot disagree.  A note changes RAM only and never blocks.
 *
 * KEPT IN CONFIG.  NP_CFG_FILE_PORT_AUTH, REPLICATED, 4 bytes (the mask, little-endian): a verdict lost at a reboot would
 * tell the fleet that a slot whose last authentication failed is fine.  np_port_auth_boot() reads it at bring-up and
 * np_port_auth_sync() writes it when it changed; the fleet record's builder syncs before it builds
 * (np_shdr_seq_store.c).  Config's erase at factory reset clears it.  A stored mask the load cannot read, or one with a
 * bit at or above NP_HUB_SLOT_MAX, leaves the verdicts UNKNOWN: the record then carries no accessory_port_auth section
 * (the fleet keeps the rows it had), rather than a row for every slot saying none failed.  While unknown, a note
 * changes nothing that is reported or written, because a mask built from notes alone would clear a failure that only
 * the unread store holds.  Unknown lasts until a later boot reads the store, a factory reset, or
 * np_port_auth_reset() (service).
 *
 * CONCURRENCY.  One writer context: the module registry's task, which runs every driver's detect() and init().  The
 * record builder reads the mask from another task; a 32-bit aligned load is single-copy atomic on Cortex-M, so it reads
 * the mask before or after a note, never a mix.
 */

#ifndef NP_PORT_AUTH_H
#define NP_PORT_AUTH_H

#include <stdbool.h>
#include <stdint.h>

#include "np_hub_types.h"

/* Bring-up: read the stored verdicts.  NP_HUB_OK, or NP_HUB_ERR_NOT_PRESENT for none stored (every slot passes);
 * any other status leaves them unknown. */
np_hub_status_t np_port_auth_boot(void);

/* An authentication of `slot` passed or failed.  A slot at or above NP_HUB_SLOT_MAX is ignored. */
void np_port_auth_note(uint8_t slot, bool pass);

/* The verdicts: bit s set when slot s's most recent authentication failed.  NP_HUB_OK with *failed_mask set, or
 * NP_HUB_ERR_NOT_PRESENT when they are unknown (*failed_mask 0). */
np_hub_status_t np_port_auth_get(uint32_t *failed_mask);

/* Write the verdicts if a note changed them since the last write.  NP_HUB_OK when nothing is left to write. */
np_hub_status_t np_port_auth_sync(void);

/* Forget every verdict and write the empty mask: the service action after a slot is repaired, and the host tests'
 * reboot.  Not a reboot itself: RAM is set to the mask written. */
np_hub_status_t np_port_auth_reset(void);

#ifdef NPTEST_HOST
/* A reboot: forget RAM, as a power cycle does, without reading the store. */
void np_port_auth_test_forget(void);
#endif

#endif /* NP_PORT_AUTH_H */
