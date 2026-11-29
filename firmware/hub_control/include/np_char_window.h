/*
 * NeurOne Hub Control Program — whether this helmet's characterisation window has ended (REQ-FWHUB-99)
 * Document: NP-FW-HUB-001 §2.5, §10.1; NP-FW-EMMC-002 §H.3.4; NP-MOD-ID-001 §7.3
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 * Open item: OI-NVRAM-26 (NP-FW-NVRAM-001 §13): the warranty owner's prompt 1 needs the app to learn the window ended.
 *
 * The hub decides the end of the §H window in firmware (the build gate and the record budget) and, until this module,
 * told nobody.  CHAR_WINDOW (0x0023) is the one place the app learns it: a READ of 3 bytes, on an encrypted link only
 * (NP_GATT_PROP_ENC; CLAUDE.md §23):
 *
 *     [0..1]  programme id, little-endian (NP_ACCEL_CHAR_PROGRAMME_ID: the hub's current programme, a build constant)
 *     [2]     NP_GATT_CHAR_WINDOW_ENDED, or NP_GATT_CHAR_WINDOW_NOT_ENDED
 *
 * The decision is np_accel_char_window_ended() over the enrolment record the Config partition holds.  An enrolment
 * record that cannot be read reports not ended: doubt never reaches the app as an end, because an end cannot be taken
 * back there (REQ-SHDR-09 (b)) and collection is closed by np_accel_char_window_open() whatever this says.
 *
 * WHAT IT CARRIES, AND WHAT IT DOES NOT.  A build constant and one bit about the helmet.  "Not ended" covers never
 * enrolled, open, withdrawn and unreadable alike, so a read does not say whether a helmet was ever enrolled unless its
 * window has ended.  Nothing about any user: no session, no count, no epoch, no record sequence, no time.  What it does
 * say, the fleet already learns from the §H records the SHDR path carries (programme id, epoch, a record sequence that
 * reaches the budget).  Who may read it is the open question every encrypted SHDR-class characteristic has: an
 * encrypted link is not the warranty owner's link (OI-PRIV-33 (NP-PRIV-ANALYSIS-004), as for WARRANTY_TOKEN).
 *
 * No state: each read takes the record afresh, so nothing is held in RAM and nothing is written.
 */

#ifndef NP_CHAR_WINDOW_H
#define NP_CHAR_WINDOW_H

#include <stddef.h>
#include <stdint.h>

#include "np_accel_shdr.h"
#include "np_hub_types.h"

/* The CHAR_WINDOW value for an enrolment record, without I/O; enr is NULL when the record could not be read.  Writes
 * NP_GATT_CHAR_WINDOW_LEN bytes.  NP_HUB_ERR_INVALID_ARG for a NULL buffer or length, or a buffer shorter than that. */
np_hub_status_t np_char_window_encode(const np_accel_char_enrolment_t *enr, uint8_t *buf, size_t cap, size_t *len_out);

/* GATT read handler for CHAR_WINDOW (np_gatt_server.c's table): reads the enrolment record and encodes it. */
np_hub_status_t np_char_window_read(uint8_t *buf, size_t cap, size_t *len_out);

#endif /* NP_CHAR_WINDOW_H */
