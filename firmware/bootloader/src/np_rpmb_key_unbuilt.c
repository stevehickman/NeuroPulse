/*
 * NeurOne Bootloader — RPMB key source, device build, NOT BUILT (OI-PRIV-32, NP-PRIV-ANALYSIS-004)
 *
 * The key source is decided but not built (the principal, 2026-12-20,
 * docs/human-input/oi-priv-32-rpmb-key-source.md §8: option A, derived on the
 * i.MX RT1062 from a TRNG secret fused into SW_GP2 and the eMMC CID, through the
 * DCP). It waits on three reference-manual checks, the DCP/OCOTP driver and the
 * no_std Rust derivation (OI-SW02-01). Until then this always fails, so the RPMB floor is unreadable and
 * np_rollback_admit() refuses every image: the device installs no OTA update
 * and accepts no DFU image (fail closed, REQ-RPMBK-01 (a)).
 *
 * It is deliberately not replaced by a fixed, all-zero or build-time key, in
 * any build, test mode or bench mode (REQ-RPMBK-01 (b)): anyone who knows the
 * key can write a lower floor, and a key programmed into an eMMC can never be
 * changed.
 */
#include "np_rpmb_key.h"

np_status_t np_rpmb_key_get(uint8_t key[32])
{
    if (key != NULL) {
        for (size_t i = 0U; i < 32U; i++) {
            key[i] = 0U;
        }
    }
    return NP_ERR_ROLLBACK_STORE;
}
