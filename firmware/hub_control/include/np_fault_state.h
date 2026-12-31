/*
 * NeurOne Hub Control Program — the helmet's faults as latest state (REQ-FWHUB-151; OI-PRIV-123 (6))
 * Document: NP-FW-HUB-001 §6.12; ci/shdr/shdr_fleet_schema.sql fault_log; OI-PRIV-82 §11.5
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * WHAT IT IS.  The fleet's fault_log is latest state, one row per fault with a per-helmet fault_seq and whether it was
 * cleared (REQ-SHDR-24 (a)).  The hub's own 0x82 records are a log: one per occurrence, with a session count, and they
 * stay on the helmet.  This module is what the row is written from: one entry per KIND of fault (the module type and
 * the fault code, as 0x82 names them), numbered in the order each kind first happened.  A fault that happens again
 * while its entry stands changes nothing, so the table counts neither occurrences nor sessions; it holds no slot, no
 * socket and no time.
 *
 * HOW LONG A FAULT STANDS.  Until a service action clears it (np_fault_state_clear()).  It does not clear itself when
 * the part next works: the fleet would see the flag fall and rise with the part's use, which is activity (OI-PRIV-82
 * Q2 A), and no part but an accessory slot has a passing verdict to clear it by (np_port_auth.h).  A cleared kind that
 * happens again is a new entry with a new fault_seq, so a repair that did not hold shows as two rows.
 *
 * WHERE IT COMES FROM.  np_session_log.c notes each fault as it moves from the fault queue into the 0x82 log, in task
 * context and under the logger lock, so the table and the log cannot disagree: a fault the full queue refused
 * (np_log_shdr_fault_dropped()) is in neither.
 *
 * KEPT IN CONFIG.  NP_CFG_FILE_FAULT_STATE, REPLICATED: a fault forgotten at a reboot would tell the fleet nothing
 * failed.  np_fault_state_boot() reads it at bring-up, before the first fault is drained, and np_log_flush() writes it
 * when it changed, which is once per new kind of fault.  Config's erase at factory reset clears it.  A stored table the
 * load cannot read, or refuses by its form, leaves the faults UNKNOWN: a note changes nothing, nothing is written over
 * it, and the fleet record will carry no fault_log section, never one saying nothing failed.
 *
 * HOW MANY.  NP_FAULT_STATE_ENTRIES is computed: as many entries as one replicated Config record holds
 * (NP_CFG_REPLICA_MAX_PAYLOAD).  When full, the cleared entry with the lowest fault_seq gives up its place, or with
 * none cleared the standing one with the lowest; the fleet keeps the row it already has for it.
 *
 * CONCURRENCY.  Every call but np_fault_state_boot() is made under the logger lock (np_log_lock()).
 *
 * NOT IN THE FLEET RECORD YET.  Its rows would make a record longer than the one 1 KiB bucket every upload is today;
 * how long a record may be is the principal's (docs/human-input/oi-priv-123-fleet-record-length.md).
 */

#ifndef NP_FAULT_STATE_H
#define NP_FAULT_STATE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "np_hub_types.h"

#define NP_FAULT_STATE_RECORD_MAX 256u /* NP_CFG_REPLICA_MAX_PAYLOAD (np_fault_state.c asserts it; that header needs lfs.h) */
#define NP_FAULT_STATE_HDR_LEN    8u   /* format, entry count, two zero bytes, the next fault_seq */
#define NP_FAULT_STATE_ENTRY_LEN  7u   /* fault_seq, module type, code, cleared */
#define NP_FAULT_STATE_ENTRIES    ((NP_FAULT_STATE_RECORD_MAX - NP_FAULT_STATE_HDR_LEN) / NP_FAULT_STATE_ENTRY_LEN)
#define NP_FAULT_STATE_BYTES      (NP_FAULT_STATE_HDR_LEN + NP_FAULT_STATE_ENTRIES * NP_FAULT_STATE_ENTRY_LEN)
#define NP_FAULT_STATE_FORMAT     1u
#define NP_FAULT_STATE_SEQ_MAX    2147483647u   /* fault_log.fault_seq is a signed INTEGER */

typedef struct {
    uint32_t fault_seq;   /* 0 up, in the order the helmet first met each kind of fault */
    uint8_t  mod_type;    /* np_hub_mod_type_t, as 0x82's */
    uint8_t  code;        /* 0x82's */
    bool     cleared;
} np_fault_state_entry_t;

/* Bring-up: read the table.  NP_HUB_OK, or NP_HUB_ERR_NOT_PRESENT for none stored (no fault); any other status leaves
 * the faults unknown. */
np_hub_status_t np_fault_state_boot(void);

/* A fault of `mod_type` with `code` was logged.  Changes RAM only.  Ignored while unknown, and when fault_seq has no
 * number left, which is never wrapped. */
void np_fault_state_note(uint8_t mod_type, uint8_t code);

/* The entries, in ascending fault_seq, up to `max`; *n_out is how many there are.  NP_HUB_OK, or
 * NP_HUB_ERR_NOT_PRESENT with *n_out 0 while they are unknown, or NP_HUB_ERR_INVALID_ARG for a NULL argument. */
np_hub_status_t np_fault_state_get(np_fault_state_entry_t *out, size_t max, size_t *n_out);

/* Service repaired the standing fault of this kind: mark it cleared and write the table.  NP_HUB_ERR_NOT_PRESENT when
 * no such fault stands, or the faults are unknown; else the store's status.  NOT CALLED YET: no service command reaches
 * the hub. */
np_hub_status_t np_fault_state_clear(uint8_t mod_type, uint8_t code);

/* Write the table if it changed since the last write.  NP_HUB_OK when nothing is left to write. */
np_hub_status_t np_fault_state_sync(void);

#ifdef NPTEST_HOST
/* A reboot: forget RAM, as a power cycle does, without reading the store. */
void np_fault_state_test_forget(void);
#endif

#endif /* NP_FAULT_STATE_H */
