/*
 * NeurOne Bootloader — RPMB key source, device build, NOT BUILT (OI-PRIV-32, NP-PRIV-ANALYSIS-004)
 *
 * The key source is decided and not built (the principal, 2026-12-20,
 * docs/human-input/oi-priv-32-rpmb-key-source.md §8, Q1 A): derived on the
 * i.MX RT1062 through the DCP from a secret the unit burns into SW_GP2, bound to
 * the eMMC's CID. It waits on the reference-manual checks in that brief,
 * OI-SW02-01 (the language, which the derivation follows), OI-SW02-03 (the TRNG)
 * and a DCP and OCOTP driver. Until it is built, this always fails, so the RPMB floor is unreadable and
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
