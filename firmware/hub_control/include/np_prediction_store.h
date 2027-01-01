/*
 * NeurOne Hub Control Program — the fleet's predicted faults, kept on the helmet (REQ-FWHUB-150; OI-PRIV-126)
 * Document: NP-FW-HUB-001 §6.14; NP-INFRA-001 §3.3g; NP-SW-001 §6.3.11 (SWR-PF-02, SWR-PF-04)
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * WHAT IT IS.  The fleet answers a helmet's upload with the faults it predicts for that helmet, as one list
 * (NP-PREDICTIONS-V1, common/npps-core/src/predictions.rs).  The app that uploaded hands the list to the hub, which
 * keeps it so that EVERY app that connects shows the same predictions (the user's answer Q3 A, 2026-12-29), whoever
 * uploaded.  The hub decides nothing from it: a prediction is never safety-critical and no session depends on one.
 *
 * REPLACED WHOLE.  np_pred_replace() checks the whole list by the form's rules before it touches the store, writes it as
 * one file, and only then changes what is served.  A list that breaks a rule, or a write that fails, leaves the set held
 * before.  An empty list is a list: it means the fleet predicts nothing, which is not "no list was ever received".
 *
 * WHO WRITES.  Only the admin pairing (the warranty owner's, §2.6: the pairing whose app uploads the record), and only
 * over the encrypted BLE link.  The caller says both, and the caller is the secure channel's session (OI-SIMFW-71): an
 * operation that needs an authenticated sender travels in a record of that session, never as a bare GATT write (§2.5).
 * The session is not built, so NOTHING CALLS np_pred_replace() YET, and there is no GATT write that would reach it.
 *
 * WHO READS.  Any pairing, over an encrypted link: np_pred_read_page() and np_pred_select_page() are the
 * PREDICTED_FAULTS row of the GATT table.  The value is longer than an attribute can be, so it is served in pages.
 *
 * WHAT IS SERVED (NP-HELMET-PREDICTIONS-V1, the core's predictions.rs has the layout): whether a list was ever received;
 * for each MODULE entry, what this helmet knows of the module; then the list as it came.  The fleet names a module only
 * by module_ref, which the hub alone can resolve (REQ-FWHUB-143): to the socket it is fitted in, or to the UID of one
 * not fitted.  The resolution is made when page 0 is selected, so a module moved since the last connection is right.
 * The resolver is a hook (np_pred_set_resolver; np_prediction_resolve.h is the hub's), so this file needs neither the
 * module map nor the module book.  Without one, every module reads as unknown and the app shows none of those entries
 * (SWR-PF-04 (c)).
 *
 * WHERE.  A file of its own on the SHDR partition, so a factory reset clears it (R-6, NP-FW-EMMC-002 §B.3).  The
 * stored form is a CRC-32 of the list and the list.  A boot that may not mount SHDR (np_factory_reset_boot_permits_data)
 * neither reads nor writes it, and a stored set that cannot be read or is damaged is UNKNOWN: the read is refused rather
 * than answered "never received".  The next list replaces it.
 *
 * PRIVACY.  SHDR: a part, a fault and a model version.  The list has no field for a date, a count or an era
 * (REQ-SHDR-27 (c)).  A UID leaves the hub only here, to an app on an encrypted link, for a module not fitted; it is
 * never in the fleet record (MODREF-01).
 *
 * RAM.  The longest list is 35,706 bytes, held twice: the one served, and the next one while it is written.
 *
 * CONCURRENCY.  Boot runs before the scheduler and the GATT handlers run in the BLE host's task, so there is one user
 * today.  The session that will call np_pred_replace() from another task has to take a lock around it.
 */

#ifndef NP_PREDICTION_STORE_H
#define NP_PREDICTION_STORE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "np_hub_types.h"
#include "np_pairing_table.h"   /* np_pairing_role_t */
#include "np_transport.h"       /* np_transport_src_t */

/* ── NP-PREDICTIONS-V1, as common/npps-core/src/predictions.rs defines it ────────────────────────────────────────── */
#define NP_PRED_HEADER_LEN      6u     /* 'N' 'P' 'P' 'F', the format, the count */
#define NP_PRED_FORMAT          1u
#define NP_PRED_MAX_ENTRIES     255u   /* the count is one byte (UC-470) */
#define NP_PRED_PART_TYPE_MAX   24u
#define NP_PRED_FAULT_TYPE_MAX  64u
#define NP_PRED_MODEL_MAX       32u
#define NP_PRED_REF_LEN         16u    /* NP_MODULE_REF_LEN */
#define NP_PRED_SOCKET_MAX      128u
#define NP_PRED_SLOT_MAX        32767u
#define NP_PRED_MAX_ENTRY_LEN   (1u + NP_PRED_REF_LEN + 1u + NP_PRED_PART_TYPE_MAX + 1u + NP_PRED_FAULT_TYPE_MAX + \
                                 1u + NP_PRED_MODEL_MAX)
#define NP_PRED_LIST_MAX        (NP_PRED_HEADER_LEN + NP_PRED_MAX_ENTRIES * NP_PRED_MAX_ENTRY_LEN)
#define NP_PRED_STORE_MAX       (4u + NP_PRED_LIST_MAX)   /* CRC-32, little-endian, and the list */

/* ── What the hub knows of a module ──────────────────────────────────────────────────────────────────────────────── */
#define NP_PRED_UID_LEN         8u     /* NP_MODULE_REF_UID_LEN */
#define NP_PRED_RESOLUTION_LEN  (1u + NP_PRED_UID_LEN)

typedef enum {
    NP_PRED_MODULE_UNKNOWN    = 0,   /* value: zeros */
    NP_PRED_MODULE_FITTED     = 1,   /* value: the socket NUMBER (1-based), 2 bytes big-endian, then zeros */
    NP_PRED_MODULE_NOT_FITTED = 2,   /* value: the module's UID */
} np_pred_module_t;

typedef np_pred_module_t (*np_pred_resolver_fn)(const uint8_t ref[NP_PRED_REF_LEN], uint8_t value[NP_PRED_UID_LEN]);

/* ── API ─────────────────────────────────────────────────────────────────────────────────────────────────────────── */

/* Bring-up: read the stored set.  `shdr_permitted` false (the boot check refused SHDR) touches nothing and leaves the
 * set unknown and unwritable until the next boot.
 *   NP_HUB_OK              a set is held
 *   NP_HUB_ERR_NOT_PRESENT none was ever received
 *   anything else          the set is unknown */
np_hub_status_t np_pred_boot(bool shdr_permitted);

/* Whether `list` is an NP-PREDICTIONS-V1 list, whole: NP_HUB_OK, NP_HUB_ERR_BAD_MAGIC, NP_HUB_ERR_BAD_VERSION, or
 * NP_HUB_ERR_INVALID_ARG for everything else the form refuses.  Pure. */
np_hub_status_t np_pred_list_check(const uint8_t *list, size_t len);

/* Replace the set with `list` (not retained).
 *   NP_HUB_OK                     the store holds it, and it is served.  A list equal to the one held writes nothing
 *   NP_HUB_ERR_TRANSPORT_REFUSED  the sender is not the admin pairing over the encrypted BLE link
 *   np_pred_list_check()'s        the list is refused whole
 *   the store's                   it was not written
 * On anything but NP_HUB_OK the set served is the one served before. */
np_hub_status_t np_pred_replace(np_transport_src_t src, np_pairing_role_t role, const uint8_t *list, size_t len);

/* How a MODULE entry is resolved; NULL (the default) resolves none. */
void np_pred_set_resolver(np_pred_resolver_fn fn);

/* ── The PREDICTED_FAULTS characteristic (np_gatt_server.c) ────────────────────────────────────────────────────────
 * WRITE: a page number, 2 bytes little-endian.  Page 0 also builds the served set anew.  A page past the end is refused
 * (NP_HUB_ERR_INVALID_ARG) and the page selected before stays.
 * READ: the selected page (page 0 when none was selected on this link):
 *   [0..3] the CRC-32 of the whole served set, [4..5] its length, [6..7] this page's number, all little-endian, then up
 *   to NP_GATT_PREDICTED_FAULTS_PAGE_BYTES bytes of it.
 * The app joins the pages and checks them against the CRC, so pages of two sets are never read as one.
 * An unknown set refuses both (NP_HUB_ERR_STORE_IO). */
np_hub_status_t np_pred_select_page(const uint8_t *data, size_t len);
np_hub_status_t np_pred_read_page(uint8_t *buf, size_t cap, size_t *len_out);

/* The link ended: the next one starts at page 0, built anew. */
void np_pred_link_ended(void);

/* ── Seam: a file of its own on the SHDR partition ─────────────────────────────────────────────────────────────────
 * Read: the whole file into buf[0 .. *len_out), NP_HUB_ERR_NOT_PRESENT when there is none, NP_HUB_ERR_STORE_IO when it
 * cannot be read or is longer than `cap`.  Write: replaces the whole file and is durable when it returns NP_HUB_OK; a
 * power loss part way leaves the previous one.  Each opens and closes the file within the call (OI-LFS-06).  Trapped in
 * np_platform_stub.c until the board's file layer exists (OI-LOG-05..07). */
extern np_hub_status_t np_pred_hal_read(uint8_t *buf, size_t cap, size_t *len_out);
extern np_hub_status_t np_pred_hal_write(const uint8_t *buf, size_t len);

#endif /* NP_PREDICTION_STORE_H */
