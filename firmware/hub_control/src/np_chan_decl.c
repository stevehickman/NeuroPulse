/*
 * NeurOne Hub Control Program — Electrical-Channel Declarations to the Safety MCU
 * Document: NP-FW-HUB-001 Rev 2 §5.4; NP-FW-MMSOCK-001 §5.3 C-1 (OI-MMSOCK-02)
 *
 * See np_chan_decl.h. Extracted from np_runner_run() so the logic that arms
 * the safety MCU's geometry gates is host-tested (np_chan_decl_tests).
 * IEC 62304 Class B — SW-02 hub control.
 */

#include "np_chan_decl.h"
#include <string.h>

#include "../../common/include/np_hw_profiles.h"   /* OI-HWPROF-01 (1): each version's electrode areas, generated from hardware/profiles */

np_hub_status_t np_chan_decl_admit(uint8_t hardware_version)
{
    return (np_hw_profile_find(hardware_version) != NULL) ? NP_HUB_OK : NP_HUB_ERR_NO_LAYOUT;
}

np_hub_status_t np_chan_decl_check_profile(const np_session_desc_t *desc)
{
    if (desc == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    const np_hw_profile_t *hw = np_hw_profile_find(desc->hardware_version);
    if (hw == NULL) {
        return NP_HUB_ERR_NO_LAYOUT;
    }
    for (uint8_t i = 0U; i < desc->cmd_count; i++) {
        const np_session_cmd_t *c = &desc->cmds[i];
        if (c->mod_type == NP_MOD_TDCS && c->params_len >= sizeof(np_mod_tdcs_params_t)) {
            const np_mod_tdcs_params_t *p = (const np_mod_tdcs_params_t *)(const void *)c->params;
            /* REQ-FWHUB-106: the pad area is the profile's. */
            if (p->electrode_area_mcm2 != hw->tes_pad_area_mcm2) {
                return NP_HUB_ERR_HW_PROFILE_MISMATCH;
            }
            /* REQ-FWHUB-135: each site is one of the profile's.  The core writes no other code, so one past the end was
             * compiled against another site list, and the hub would drive a site nobody chose. */
            if (p->anode_site >= hw->tes_site_count || p->cathode_site >= hw->tes_site_count) {
                return NP_HUB_ERR_HW_PROFILE_MISMATCH;
            }
        } else if (c->mod_type == NP_MOD_BES_TACS && c->params_len >= sizeof(np_mod_bes_tacs_params_t)) {
            const np_mod_bes_tacs_params_t *p = (const np_mod_bes_tacs_params_t *)(const void *)c->params;
            if (p->site_a >= hw->tes_site_count || p->site_b >= hw->tes_site_count) {
                return NP_HUB_ERR_HW_PROFILE_MISMATCH;
            }
        }
    }
    return NP_HUB_OK;
}

/*
 * np_chan_decl_half_period_us — the duration of ONE phase of a periodic waveform, in µs,
 * from its frequency in milli-Hz.
 *
 *   f Hz = freq_mhz / 1000, half period = 1/(2f) s = 500e6 / freq_mhz µs
 *
 * e.g. 0.5 Hz (freq_mhz = 500) → 1,000,000 µs; 40 Hz → 12,500 µs.
 *
 * The value is the exact half period: nothing is clamped (NP_CHARGE_MAX_PHASE_US is removed: the principal,
 * 2026-11-11).  It needs no bound here.  The frequency is 32 bits (the clinical tACS block, OI-UINT16-01), so for any
 * frequency above zero the result is at most 500,000,000 us (at 1 mHz), which fits the wire's 32-bit phase_us with
 * room to spare, and the safety MCU proves at compile time that its per-phase arithmetic cannot overflow for any
 * 32-bit phase.  Above 500 kHz the exact half period is under 1 us, which a whole-microsecond field cannot carry;
 * it is declared as 1 us, never 0, because 0 means "not declared".
 *
 * A zero frequency is a division by zero, not a phase.  The hub refuses it before this runs (REQ-FWHUB-78 (j): at
 * load and in the driver), so this is a guard for a descriptor that somehow got past both, and it answers with the
 * LONGEST phase the field can carry.  Longest phase means largest per-phase charge, so the safety MCU's verdict is
 * the strictest it can reach and the channel is cut: the guard fails closed.
 */
uint32_t np_chan_decl_half_period_us(uint32_t freq_mhz)
{
    if (freq_mhz == 0U) {
        return UINT32_MAX;
    }
    const uint32_t us = 500000000UL / freq_mhz;
    return (us == 0U) ? 1U : us;
}

/*
 * declare_phase — record a channel's phase duration, keeping the LONGEST when
 * several commands land on one channel.  Longest phase means largest per-phase
 * charge at a given amplitude, so keeping the maximum is the strict reading —
 * the same rule, in the opposite direction, as taking the SMALLEST declared
 * electrode area.  (The safety MCU applies this max independently; doing it
 * here too means the transmitted frame already says what the MCU will
 * conclude, so the two sides never disagree about what was declared.)
 */
static void declare_phase(uint32_t *phase_us, uint8_t channel, uint32_t us)
{
    if (us > phase_us[channel]) {
        phase_us[channel] = us;
    }
}

void np_chan_decl_build(const np_session_desc_t *desc, np_chan_decl_t *out)
{
    memset(out, 0, sizeof *out);
    if (desc == NULL) {
        return;
    }

    /* OI-HWPROF-01 (1): a fixed part's area is the hardware profile's, for the version the descriptor was compiled for
     * (load has held it equal to the helmet's, SWR-HV-08).  Load refuses a version with no profile (np_chan_decl_admit),
     * so a descriptor that reaches here has one.  One that somehow does not is answered with the SMALLEST area the field
     * carries, never 0: 0 means "keep the MCU default", a 25 cm² pad, 50x looser than the auricular clip.  The smallest
     * area is the smallest charge budget, so the safety MCU's verdict is the strictest it can reach and the channel is
     * cut: the guard fails closed, as np_chan_decl_half_period_us() does for a zero frequency. */
    const np_hw_profile_t *hw = np_hw_profile_find(desc->hardware_version);
    const uint16_t tes_area  = (hw != NULL) ? hw->tes_pad_area_mcm2 : NP_CHAN_DECL_AREA_UNKNOWN_MCM2;
    const uint16_t vns_area  = (hw != NULL) ? hw->vns_electrode_area_mcm2 : NP_CHAN_DECL_AREA_UNKNOWN_MCM2;
    const uint16_t cvns_area = (hw != NULL) ? hw->cervical_vns_electrode_area_mcm2 : NP_CHAN_DECL_AREA_UNKNOWN_MCM2;
    const uint16_t hd_area   = (hw != NULL) ? hw->hd_tdcs_electrode_area_mcm2 : NP_CHAN_DECL_AREA_UNKNOWN_MCM2;

    for (uint8_t i = 0U; i < desc->cmd_count; i++) {
        const np_session_cmd_t *c = &desc->cmds[i];
        if (c->mod_type == NP_MOD_HD_TDCS &&
            c->params_len >= sizeof(np_mod_hd_tdcs_params_t)) {
            const np_mod_hd_tdcs_params_t *p =
                (const np_mod_hd_tdcs_params_t *)(const void *)c->params;
            if (p->montage == NP_HD_MONTAGE_RING_4X1 ||
                p->montage == NP_HD_MONTAGE_BILATERAL_4X1) {
                out->area_mcm2[NP_SAFETY_CH_CLIN_STIM] = hd_area;
                out->geom_clin_stim = true;
            }
            /* HD-tDCS is DC — the per-session budget applies to it. */
            out->wave_class[NP_SAFETY_CH_CLIN_STIM] |= NP_CHARGE_WAVE_DC;
            out->send_waveforms = true;
        } else if (c->mod_type == NP_MOD_TDCS &&
                   c->params_len >= sizeof(np_mod_tdcs_params_t)) {
            const np_mod_tdcs_params_t *p =
                (const np_mod_tdcs_params_t *)(const void *)c->params;
            out->geom_tdcs = true;
            if (p->electrode_area_mcm2 > 0U &&
                (out->area_mcm2[NP_SAFETY_CH_TDCS] == 0U ||
                 p->electrode_area_mcm2 < out->area_mcm2[NP_SAFETY_CH_TDCS])) {
                out->area_mcm2[NP_SAFETY_CH_TDCS] = p->electrode_area_mcm2;
            }
            out->wave_class[NP_SAFETY_CH_TDCS] |= NP_CHARGE_WAVE_DC;
            out->send_waveforms = true;
        } else if (c->mod_type == NP_MOD_BES_TACS &&
                   c->params_len >= sizeof(np_mod_bes_tacs_params_t)) {
            const np_mod_bes_tacs_params_t *p =
                (const np_mod_bes_tacs_params_t *)(const void *)c->params;
            /* OI-MMSOCK-02: the pad is a fixed product part, so its area is
             * a device constant (OI-CHARGE-07) — but the MCU is no longer left
             * to assume it: the gate is armed and the area always sent.      */
            out->area_mcm2[NP_SAFETY_CH_BES_TACS] = tes_area;
            out->geom_bes = true;
            out->wave_class[NP_SAFETY_CH_BES_TACS] |=
                (p->waveform == NP_BES_WAVE_SINE) ? NP_CHARGE_WAVE_SINE
                                    : NP_CHARGE_WAVE_PULSE;
            declare_phase(out->phase_us, NP_SAFETY_CH_BES_TACS,
                          np_chan_decl_half_period_us(p->freq_mhz));
            out->send_waveforms = true;
        } else if (c->mod_type == NP_MOD_CLIN_TACS &&
                   c->params_len >= sizeof(np_mod_clin_tacs_params_t)) {
            const np_mod_clin_tacs_params_t *p =
                (const np_mod_clin_tacs_params_t *)(const void *)c->params;
            /* Shares CLIN_STIM with HD-tDCS; classes OR together and the
             * MCU runs both checks.  Declares no geometry of its own, so
             * it never arms the OI-CHARGE-03 gate (unchanged behaviour). */
            out->wave_class[NP_SAFETY_CH_CLIN_STIM] |=
                (p->waveform == NP_CLIN_TACS_WAVE_SINE) ? NP_CHARGE_WAVE_SINE
                                    : NP_CHARGE_WAVE_PULSE;
            declare_phase(out->phase_us, NP_SAFETY_CH_CLIN_STIM,
                          np_chan_decl_half_period_us(p->freq_mhz));
            out->send_waveforms = true;
        } else if (c->mod_type == NP_MOD_VNS_HRV &&
                   c->params_len >= sizeof(np_mod_vns_hrv_params_t)) {
            const np_mod_vns_hrv_params_t *p =
                (const np_mod_vns_hrv_params_t *)(const void *)c->params;
            uint32_t pw = (p->pulse_width_us == 0U)
                            ? 250UL : (uint32_t)p->pulse_width_us;
            out->area_mcm2[NP_SAFETY_CH_VNS_HRV] = vns_area;
            out->wave_class[NP_SAFETY_CH_VNS_HRV] |= NP_CHARGE_WAVE_PULSE;
            declare_phase(out->phase_us, NP_SAFETY_CH_VNS_HRV, pw);
            out->send_waveforms = true;
        } else if (c->mod_type == NP_MOD_CVNS &&
                   c->params_len >= sizeof(np_mod_cvns_params_t)) {
            const np_mod_cvns_params_t *p =
                (const np_mod_cvns_params_t *)(const void *)c->params;
            uint32_t pw = (p->pulse_width_us == 0U)
                            ? 250UL : (uint32_t)p->pulse_width_us;
            out->area_mcm2[NP_SAFETY_CH_CVNS] = cvns_area;
            out->wave_class[NP_SAFETY_CH_CVNS] |= NP_CHARGE_WAVE_PULSE;
            declare_phase(out->phase_us, NP_SAFETY_CH_CVNS, pw);
            out->send_waveforms = true;
        } else {
            /* modality drives no electrode */
        }
    }

    /* Rule 1 (np_chan_decl.h): any channel with an area is sent. Before the
     * extraction only an HD-tDCS or tDCS session sent the frame, and the fixed
     * VNS / cervical-VNS / BES areas were silently dropped everywhere else. */
    for (uint8_t ch = 0U; ch < NP_SAFETY_MAX_CHANNELS; ch++) {
        if (out->area_mcm2[ch] != 0U) {
            out->send_limits = true;
        }
    }
    /* A gated channel whose area is 0 (a tDCS command declaring none) still
     * needs the frame so the other channels' areas land; its own gate stays
     * shut because the MCU never receives a non-zero area for it. */
    if (out->geom_clin_stim || out->geom_tdcs || out->geom_bes) {
        out->send_limits = true;
    }
}
