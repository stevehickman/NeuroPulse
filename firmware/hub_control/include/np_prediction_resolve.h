/*
 * NeurOne Hub Control Program — which module a prediction names (REQ-FWHUB-150 (e), REQ-FWHUB-143; OI-PRIV-126)
 * Document: NP-FW-HUB-001 §6.14
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * The resolver np_prediction_store.h takes: a module_ref the fleet named, to the socket NUMBER the module is fitted in
 * now, or to the UID of one that is not fitted, from the module book (np_modref_book.h) and the module map
 * (np_module_map.h).  The book is asked first: it gives the UID, and the map says where that UID is.  A module the book
 * no longer holds may still be fitted (a full book drops its oldest entry), so the fitted modules' own references are
 * compared next; each is derived once and kept until its socket holds another module.  Anything else is unknown.
 *
 * NOT INSTALLED YET.  The reference is Rust, in common/npps-boot, which no hub image links (np_module_ref.h), so no image
 * calls np_pred_resolve_install(); the host test does.
 */

#ifndef NP_PREDICTION_RESOLVE_H
#define NP_PREDICTION_RESOLVE_H

#include "np_prediction_store.h"

np_pred_module_t np_pred_resolve(const uint8_t ref[NP_PRED_REF_LEN], uint8_t value[NP_PRED_UID_LEN]);

/* np_pred_set_resolver(np_pred_resolve), after np_modref_book_boot(). */
void np_pred_resolve_install(void);

#endif /* NP_PREDICTION_RESOLVE_H */
