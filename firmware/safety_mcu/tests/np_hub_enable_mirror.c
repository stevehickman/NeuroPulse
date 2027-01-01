/*
 * NeurOne — hub-side enable-word mirror (test support only)
 * Document: NP-HW-HUB-001 Rev 3 §7.2
 *
 * The enable bits and channel indices both processors use are ONE definition in
 * common/include/np_spi_wire_types.h, so there is no cross-side agreement to
 * test.  What this translation unit still exports is what only the hub holds —
 * the fixed electrode areas of every hardware profile (np_hw_profiles.h,
 * OI-HWPROF-01 (1)) and the audio enable — read in a TU that sees only the hub's
 * headers, as plain data for np_safety_spi_proto_tests.c to pin (fail-safe
 * direction; audio not gated).
 *
 * Test support only.  Not part of any firmware image; the Class C safety MCU
 * never includes a hub header.
 */

#include <stdint.h>

#include "../../hub_control/include/np_hub_config.h"
#include "../../common/include/np_hw_profiles.h"

#include "np_hub_enable_mirror.h"

/* The electrode areas of the fixed parts, from every hardware profile the hub
 * carries (OI-CHARGE-07, OI-HWPROF-01 (1)).  Exported so the proto test can pin
 * the fail-safe DIRECTION for every version: each must be > 0 (or the MCU falls
 * back to the permissive 25 cm² default) and <= the 25 cm² default (a larger
 * area is a larger charge budget, which may only be justified by a
 * measurement).  min > max means no profile was found. */
void np_hub_fixed_area_range(uint16_t *min_out, uint16_t *max_out)
{
    uint16_t lo = UINT16_MAX;
    uint16_t hi = 0U;
    for (uint8_t v = 1U; v <= 15U; v++) {
        const np_hw_profile_t *p = np_hw_profile_find(v);
        if (p == NULL) {
            continue;
        }
        const uint16_t areas[] = { p->tes_pad_area_mcm2, p->vns_electrode_area_mcm2,
                                   p->cervical_vns_electrode_area_mcm2, p->hd_tdcs_electrode_area_mcm2 };
        for (size_t i = 0U; i < (sizeof areas / sizeof areas[0]); i++) {
            lo = (areas[i] < lo) ? areas[i] : lo;
            hi = (areas[i] > hi) ? areas[i] : hi;
        }
    }
    *min_out = lo;
    *max_out = hi;
}

/* Audio is deliberately NOT safety-MCU gated; the hub encodes that as 0 and the
 * session runner skips the enable request.  Pinned so it cannot quietly become
 * a real bit without this test noticing.                                      */
const uint16_t NP_HUB_EN_AUDIO = (uint16_t)NP_SAFETY_EN_AUDIO;
