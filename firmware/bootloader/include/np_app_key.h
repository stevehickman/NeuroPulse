/*
 * NeurOne — the hub application's own hardware key (REQ-FWHUB-149; OI-PRIV-127 Q2 K1)
 * Document: NP-FW-NVRAM-001 §3.6
 *
 * The bootloader derives the RPMB key at one hide protection level and raises the
 * level before the application runs (np_rpmb_key_n6.h).  The part gives the
 * application a different hidden key at the level it is left at, which the
 * bootloader's level cannot be reached from.  This is the one key made from it so
 * far: the seal of the retained store.
 *
 * The same register binding and the same refusals as the RPMB key's
 * (REQ-RPMBK-10, -12): a part that is not closed, a hidden key that is invalid or
 * locked, another level or epoch, a failed self-test, or any engine error gives no
 * key, never a default one.  So a level the bench finds to be another (OI-SEC-06)
 * shows as a store that cannot be read, not as a weaker key.
 *
 * NeurOne cannot make this key.  A replaced processor, or a tamper that clears the
 * hidden key (OI-SEC-05), makes every record sealed under it unreadable for good.
 *
 * SAES has no lock (OI-FWHUB-65): np_platform_retained.c says who may call this, and when.
 */
#ifndef NP_APP_KEY_H
#define NP_APP_KEY_H

#include <stdint.h>

#include "np_rpmb_kdf.h"        /* np_aes128_block_fn */
#include "np_rpmb_key_n6.h"

/* The level np_rpmb_key_n6_seal() leaves the part at. */
#define NP_APP_KEY_HDPL     (NP_RPMB_KEY_HDPL + 1U)

/* The retained store's key: NP_OK only with all 32 bytes in `key`; any other return
 * leaves it wiped.  The caller wipes its copy. */
np_status_t np_app_key_retained(uint8_t key[32]);

/* The same over a given binding (np_app_key_retained() supplies the device's). */
np_status_t np_app_key_n6_retained(const np_rpmb_key_n6_ops_t *ops, uint8_t key[32]);

/* common/npps-boot (src/retained.rs): the key from the block operation; 0 with it. */
extern int32_t np_retained_key_derive(np_aes128_block_fn aes128, void *ctx, uint8_t key[32]);

#endif /* NP_APP_KEY_H */
