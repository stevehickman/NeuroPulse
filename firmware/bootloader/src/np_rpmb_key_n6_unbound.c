/*
 * NeurOne Bootloader — RPMB key source on the STM32N657: the device binding, NOT BOUND (OI-PRIV-32, NP-PRIV-ANALYSIS-004; REQ-RPMBK-01 (a))
 *
 * The register binding of np_rpmb_key_n6_ops_t (BSEC, SAES, the eMMC CID, the
 * development OTP word) is written against ST's stm32n657xx.h and
 * stm32n6xx_hal_cryp.h, which the platform foundation change vendors. They are
 * not in the tree yet, and they are not copied here (CLAUDE.md §20: one home
 * per file). Until the binding replaces this file, there is no binding: the
 * key source refuses, np_rpmb_key_get() fails, and the device refuses every
 * OTA and DFU image (fail closed), as the stub before it did.
 *
 * The binding's change also calls np_rpmb_key_n6_seal() at the hand-over,
 * and hands over only when it returns NP_OK (REQ-RPMBK-09 (d)).
 */
#include <stddef.h>
#include "np_rpmb_key_n6.h"

const np_rpmb_key_n6_ops_t *np_rpmb_key_n6_device_ops(void)
{
    return NULL;
}
