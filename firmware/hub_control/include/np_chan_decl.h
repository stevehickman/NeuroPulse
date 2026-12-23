/*
 * NeurOne Hub Control Program — Electrical-Channel Declarations to the Safety MCU
 * Document: NP-FW-HUB-001 Rev 2 §5.4; NP-FW-MMSOCK-001 §5.3 C-1 (OI-MMSOCK-02)
 *
 * ── What this module is ──────────────────────────────────────────────────────
 *
 * The pure half of the runner's session-start geometry hand-off: scan a
 * verified descriptor and decide, for every electrical channel, the electrode
 * area, the waveform class and the phase duration the safety MCU must be told,
 * and which fail-closed geometry gates to arm. The runner then transmits it.
 *
 * It was inline in np_runner_run(), which is ARM-cross-only and reached by no
 * host test. It arms Class C gates, so it is extracted to be tested
 * (np_chan_decl_tests). No FreeRTOS dependency; no I/O.
 *
 * ── Two rules this module carries ────────────────────────────────────────────
 *
 *  1. Every channel given an area is SENT. Before extraction the area frame
 *     went out only when an HD-tDCS or tDCS command was present, so the fixed
 *     VNS (0.5 cm²), cervical-VNS (2 cm²) and BES/tACS areas were computed and
 *     then dropped in any other session — the MCU enforced its 25 cm² fallback
 *     instead: 50x looser than designed for the auricular clip. send_limits is
 *     now true whenever ANY channel carries an area.
 *
 *  2. Every channel whose area the MCU must not guess has its gate armed.
 *     HD-tDCS (CLIN_STIM, OI-CHARGE-03) and tDCS (OI-CHARGE-04) already did;
 *     BES/tACS now does too (OI-MMSOCK-02). Its area is the fixed pad's,
 *     TES_PAD_AREA_CM2 of the hardware profile — the pad is a fixed part of the product
 *     (OI-CHARGE-07's line, np_hub_config.h), and T1 tES stays on pads
 *     (NP-FW-MMSOCK-001 P-1). A tACS target on a T1-B lattice electrode would
 *     need that electrode's area instead, which arrives with a socket target
 *     (P-2) and is not expressible today.
 *
 * ── Where a fixed part's area comes from (OI-HWPROF-01 (1)) ─────────────────
 *
 * The BES/tACS pad, the auricular clip, the cervical collar and the HD-tDCS
 * electrode are fixed parts, so their areas are hardware design constants of
 * the helmet hardware version: hardware/profiles/hw-v<N>.json, read here
 * through np_hw_profiles.h, which scripts/sync-constants.ts writes from it.
 * The profile is the one for the version the descriptor was compiled for.
 * The apps compile and validate against the same file, so the area declared
 * to the safety MCU is the one the app checked the protocol against.
 *
 * IEC 62304 Class B — SW-02 hub control.
 */

#ifndef NP_CHAN_DECL_H
#define NP_CHAN_DECL_H

#include <stdbool.h>
#include <stdint.h>

#include "np_hub_types.h"

typedef struct {
    uint16_t area_mcm2[NP_SAFETY_MAX_CHANNELS];   /* 0 = keep MCU default          */
    uint8_t  wave_class[NP_SAFETY_MAX_CHANNELS];  /* NP_CHARGE_WAVE_* bits          */
    uint32_t phase_us[NP_SAFETY_MAX_CHANNELS];    /* longest declared phase         */

    bool geom_clin_stim;   /* arm NP_SESSION_STATUS_GEOM_REQUIRED  (OI-CHARGE-03)  */
    bool geom_tdcs;        /* arm NP_SESSION_STATUS_GEOM_REQ_TDCS  (OI-CHARGE-04)  */
    bool geom_bes;         /* arm NP_SESSION_STATUS_GEOM_REQ_BES   (OI-MMSOCK-02)  */

    bool send_limits;      /* some channel carries an area: send the area frame    */
    bool send_waveforms;   /* some electrical channel is commanded                 */
} np_chan_decl_t;

/*
 * The area declared for a fixed part when the descriptor's version has no
 * hardware profile, which load refuses before this is reached: the smallest
 * the u16 field carries (0 means "not declared", the MCU's 25 cm² default), so
 * the safety MCU's derived budget is the strictest it can reach. Fail closed.
 */
#define NP_CHAN_DECL_AREA_UNKNOWN_MCM2  1U

/*
 * np_chan_decl_admit — NP_HUB_OK when a hardware profile defines this
 * hardware version, NP_HUB_ERR_NO_LAYOUT when none does. The runner calls it
 * at load, beside the layout admission, with the helmet's version: a helmet
 * whose fixed electrode areas the hub cannot look up runs nothing. The status
 * is the layout refusal's because the cause and the remedy are the same: the
 * hub's firmware does not know this hardware version (its socket layout and
 * its profile come together), and the person is told to update it.
 */
np_hub_status_t np_chan_decl_admit(uint8_t hardware_version);

/*
 * np_chan_decl_check_profile — what a descriptor takes from the hardware profile for desc->hardware_version, checked
 * against that profile (the profile's figures are the ones the shared core compiles in):
 *   REQ-FWHUB-106 (the principal, 2026-12-09): every tDCS command carries exactly the profile's pad area
 *     (TES_PAD_AREA_CM2, in milli-cm² and floored, REQ-NPPS-05);
 *   REQ-FWHUB-135: every tDCS and BES/tACS command names sites the profile has (each code below tes_site_count,
 *     TES_SITES, REQ-NPPS-65).
 * NP_HUB_OK when all hold; NP_HUB_ERR_HW_PROFILE_MISMATCH when one does not.  The runner calls it at load, after
 * np_chan_decl_admit, so the profile exists (NP_HUB_ERR_NO_LAYOUT if not; a NULL desc is NP_HUB_ERR_INVALID_ARG).  A
 * descriptor compiled against a different copy of the profile is refused whole rather than enforced at its own figures: a
 * larger area is a looser charge budget than this helmet's pad allows, a smaller one is a stimulus the protocol's author
 * did not get, and a site code past the end of the list names a site nobody chose.  Two sites that are one site is
 * np_cmd_limits_check's (REQ-FWHUB-136), which runs at dispatch too.
 */
np_hub_status_t np_chan_decl_check_profile(const np_session_desc_t *desc);

/*
 * np_chan_decl_build — fill *out from a verified descriptor. Always writes
 * every field of *out. desc == NULL yields an empty declaration. A fixed
 * part's area is the hardware profile's for desc->hardware_version.
 */
void np_chan_decl_build(const np_session_desc_t *desc, np_chan_decl_t *out);

/*
 * np_chan_decl_half_period_us — one phase of a periodic waveform, µs, from its
 * frequency in milli-Hz: the exact half period, never clamped.  0 Hz, which the
 * hub refuses before this runs, returns UINT32_MAX (the longest phase, so the
 * safety MCU's verdict is the strictest). Above 500 kHz the exact value is under 1 us and is declared as 1. Exposed for the test.
 */
uint32_t np_chan_decl_half_period_us(uint32_t freq_mhz);

#endif /* NP_CHAN_DECL_H */
