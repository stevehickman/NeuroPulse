/*
 * NeurOne Hub Control — Electrical-Channel Declaration Host Tests
 * Document: NP-FW-HUB-001 Rev 2 §5.4; NP-FW-MMSOCK-001 §5.3 C-1 (OI-MMSOCK-02)
 *
 * np_chan_decl_build() decides which electrode areas, waveform classes and
 * phase durations the safety MCU is told at session start, and which of its
 * fail-closed geometry gates to arm. Until it was extracted from
 * np_runner_run() nothing tested it. The properties that matter:
 *
 *   - BES/tACS arms its own geometry gate and always sends its pad area
 *     (OI-MMSOCK-02);
 *   - ANY channel with an area is sent — the VNS / cervical-VNS / BES areas
 *     used to be dropped unless the session also held tDCS or HD-tDCS, so the
 *     MCU enforced its 25 cm² fallback on a 0.5 cm² auricular clip;
 *   - tDCS arms its gate even when it declares no area, and the smallest
 *     declared area wins (OI-CHARGE-04);
 *   - clinical tACS arms no gate (it shares CLIN_STIM and declares none).
 *
 * No FreeRTOS, no hardware. IEC 62304 Class B — SW-02 hub control.
 */

#include <stdio.h>
#include <string.h>

#include "../include/np_chan_decl.h"
#include "../include/np_cmd_limits.h"   /* REQ-FWHUB-78 (j): the frequency floors */
#include "../../common/include/np_hw_profiles.h"   /* REQ-FWHUB-104: each version's fixed electrode areas */

static int g_failures = 0;

static void check(int cond, const char *name)
{
    if (cond) {
        printf("PASS: %s\n", name);
    } else {
        printf("FAIL: %s\n", name);
        g_failures++;
    }
}

static np_session_desc_t g_desc;

/* The profile the cases below are read against: version 1's, the descriptor's version unless a case says otherwise. */
static const np_hw_profile_t *v1(void)
{
    return np_hw_profile_find(1U);
}

static void reset(void)
{
    memset(&g_desc, 0, sizeof g_desc);
    g_desc.hardware_version = 1U;   /* a loaded descriptor always carries one (SWR-HV-08) */
}

static void add(np_hub_mod_type_t t, const void *params, uint16_t len)
{
    np_session_cmd_t *c = &g_desc.cmds[g_desc.cmd_count++];
    c->mod_type    = t;
    c->slot_id     = NP_HUB_SLOT_NONE;
    c->target_kind = NP_PROTO_TARGET_SLOT;
    c->params_len  = len;
    memcpy(c->params, params, len);
}

static void add_bes_at(uint8_t site_a, uint8_t site_b, uint16_t freq_mhz, uint8_t waveform)
{
    np_mod_bes_tacs_params_t p;
    memset(&p, 0, sizeof p);
    p.site_a = site_a; p.site_b = site_b;
    p.freq_mhz = freq_mhz; p.amplitude_ua = 1000U; p.waveform = waveform;
    add(NP_MOD_BES_TACS, &p, sizeof p);
}

static void add_bes(uint16_t freq_mhz, uint8_t waveform)
{
    add_bes_at(NP_HW_V1_TES_SITE_F3, NP_HW_V1_TES_SITE_F4, freq_mhz, waveform);
}

static void add_tdcs_at(uint8_t anode_site, uint8_t cathode_site, uint16_t area_mcm2)
{
    np_mod_tdcs_params_t p;
    memset(&p, 0, sizeof p);
    p.anode_site = anode_site; p.cathode_site = cathode_site;
    p.current_ua = 2000U; p.ramp_s = 30U; p.electrode_area_mcm2 = area_mcm2;
    add(NP_MOD_TDCS, &p, sizeof p);
}

static void add_tdcs(uint16_t area_mcm2)
{
    add_tdcs_at(NP_HW_V1_TES_SITE_F3, NP_HW_V1_TES_SITE_FP2, area_mcm2);
}

static void add_cvns(uint16_t pw_us)
{
    np_mod_cvns_params_t p;
    memset(&p, 0, sizeof p);
    p.freq_mhz = 25000U; p.amplitude_ua = 2000U; p.pulse_width_us = pw_us;
    add(NP_MOD_CVNS, &p, sizeof p);
}

static void add_vns(uint16_t pw_us)
{
    np_mod_vns_hrv_params_t p;
    memset(&p, 0, sizeof p);
    p.freq_mhz = 25000U; p.amplitude_ua = 2000U; p.pulse_width_us = pw_us;
    add(NP_MOD_VNS_HRV, &p, sizeof p);
}

/* @verifies REQ-FWHUB-36 REQ-FWHUB-37 */
static void test_bes_arms_its_gate_and_sends_its_area(void)
{
    np_chan_decl_t d;
    reset();
    add_bes(40000U, NP_BES_WAVE_SINE);   /* 40 Hz, the only electrical command */
    np_chan_decl_build(&g_desc, &d);
    check(d.geom_bes, "BES/tACS arms GEOM_REQ_BES (OI-MMSOCK-02)");
    check(!d.geom_tdcs && !d.geom_clin_stim, "BES/tACS arms no other gate");
    check(d.area_mcm2[NP_SAFETY_CH_BES_TACS] == v1()->tes_pad_area_mcm2,
          "BES/tACS area is the fixed pad constant");
    check(d.send_limits, "BES-only session SENDS the area frame (was dropped)");
    check(d.wave_class[NP_SAFETY_CH_BES_TACS] == NP_CHARGE_WAVE_SINE,
          "sine waveform declared as SINE");
    check(d.phase_us[NP_SAFETY_CH_BES_TACS] == 12500UL, "40 Hz -> 12,500 us phase");
    check(d.send_waveforms, "waveform frame sent");
}

/* @verifies REQ-FWHUB-37 */
static void test_vns_only_session_sends_its_area(void)
{
    np_chan_decl_t d;
    reset();
    add_vns(0U);                    /* 0 -> 250 us default */
    np_chan_decl_build(&g_desc, &d);
    check(d.area_mcm2[NP_SAFETY_CH_VNS_HRV] == v1()->vns_electrode_area_mcm2,
          "VNS area is the 0.5 cm² clip constant");
    check(d.send_limits,
          "VNS-only session SENDS the area frame — else the MCU enforces 25 cm² (50x loose)");
    check(!d.geom_bes && !d.geom_tdcs && !d.geom_clin_stim, "VNS arms no geometry gate");
    check(d.phase_us[NP_SAFETY_CH_VNS_HRV] == 250UL, "VNS default pulse width 250 us");
}

/* @verifies REQ-FWHUB-37 */
static void test_vns_authored_pulse_width_reaches_the_safety_declaration(void)
{
    np_chan_decl_t d;
    /* 300 and 500 us do not fit the old 8-bit field; both are declared as written, not truncated. */
    reset();
    add_vns(300U);
    np_chan_decl_build(&g_desc, &d);
    check(d.phase_us[NP_SAFETY_CH_VNS_HRV] == 300UL, "VNS 300 us pulse width declared as authored");
    reset();
    add_vns(500U);
    np_chan_decl_build(&g_desc, &d);
    check(d.phase_us[NP_SAFETY_CH_VNS_HRV] == 500UL, "VNS 500 us pulse width declared as authored");
}

/* @verifies REQ-FWHUB-37 */
static void test_cvns_only_session_sends_its_area(void)
{
    np_chan_decl_t d;
    np_mod_cvns_params_t p;
    reset();
    memset(&p, 0, sizeof p);
    p.freq_mhz = 25000U; p.amplitude_ua = 2000U; p.pulse_width_us = 1000U;
    add(NP_MOD_CVNS, &p, sizeof p);
    np_chan_decl_build(&g_desc, &d);
    check(d.area_mcm2[NP_SAFETY_CH_CVNS] == v1()->cervical_vns_electrode_area_mcm2 && d.send_limits,
          "cervical-VNS-only session sends its area");
}

/* @verifies REQ-FWHUB-37 */
static void test_tdcs_rules_unchanged(void)
{
    np_chan_decl_t d;
    reset();
    add_tdcs(0U);                   /* declares no area */
    np_chan_decl_build(&g_desc, &d);
    check(d.geom_tdcs && d.area_mcm2[NP_SAFETY_CH_TDCS] == 0U,
          "tDCS with no area: gate armed, area left 0 (MCU never grants TDCS)");
    check(d.send_limits, "tDCS with no area still sends the frame");

    reset();
    add_tdcs(35000U);
    add_tdcs(25000U);
    add_tdcs(30000U);
    np_chan_decl_build(&g_desc, &d);
    check(d.area_mcm2[NP_SAFETY_CH_TDCS] == 25000U, "tDCS: smallest declared area wins");
    check(!d.geom_bes, "tDCS does not arm the BES gate");
}

/* @verifies REQ-FWHUB-37 */
static void test_hd_and_clinical_tacs(void)
{
    np_chan_decl_t d;
    np_mod_hd_tdcs_params_t hd;
    np_mod_clin_tacs_params_t ct;

    reset();
    memset(&ct, 0, sizeof ct);
    ct.freq_mhz = 10000U; ct.amplitude_ua = 2000U; ct.waveform = NP_CLIN_TACS_WAVE_SINE;
    add(NP_MOD_CLIN_TACS, &ct, sizeof ct);
    np_chan_decl_build(&g_desc, &d);
    check(!d.geom_clin_stim && !d.send_limits,
          "clinical tACS alone: no gate, no area frame (declares no geometry)");
    check(d.send_waveforms, "clinical tACS: waveform frame sent");
    check(d.phase_us[NP_SAFETY_CH_CLIN_STIM] == 50000UL, "clinical tACS at 10 Hz declares a 50,000 us phase");

    /* The frequency is 32 bits (OI-UINT16-01): one above 65.535 Hz must declare its own half period, not the one a
     * 16-bit truncation would (70 Hz truncated to 4464 mHz would declare 112,000 us instead of 7,142 us). */
    reset();
    ct.freq_mhz = 70000U;
    add(NP_MOD_CLIN_TACS, &ct, sizeof ct);
    np_chan_decl_build(&g_desc, &d);
    check(d.phase_us[NP_SAFETY_CH_CLIN_STIM] == 500000000UL / 70000UL,
          "clinical tACS above 65.535 Hz declares its true half period, not a truncated frequency's");

    reset();
    memset(&hd, 0, sizeof hd);
    hd.montage = NP_HD_MONTAGE_RING_4X1; hd.current_ua = 2000U; hd.ramp_s = 30U;
    add(NP_MOD_HD_TDCS, &hd, sizeof hd);
    np_chan_decl_build(&g_desc, &d);
    check(d.geom_clin_stim &&
          d.area_mcm2[NP_SAFETY_CH_CLIN_STIM] == v1()->hd_tdcs_electrode_area_mcm2,
          "HD-tDCS ring: CLIN_STIM gate armed with the 3.5 mm electrode area");
}

/* @verifies REQ-FWHUB-36 */
static void test_mixed_session_arms_each_gate_independently(void)
{
    np_chan_decl_t d;
    reset();
    add_tdcs(35000U);
    add_bes(6000U, NP_BES_WAVE_BIPHASIC_SQUARE);   /* 6 Hz */
    add_vns(200U);
    np_chan_decl_build(&g_desc, &d);
    check(d.geom_tdcs && d.geom_bes && !d.geom_clin_stim,
          "tDCS + BES session arms exactly the tDCS and BES gates");
    check(d.area_mcm2[NP_SAFETY_CH_TDCS] == 35000U &&
          d.area_mcm2[NP_SAFETY_CH_BES_TACS] == v1()->tes_pad_area_mcm2 &&
          d.area_mcm2[NP_SAFETY_CH_VNS_HRV] == v1()->vns_electrode_area_mcm2,
          "each channel carries its own area");
    check(d.wave_class[NP_SAFETY_CH_BES_TACS] == NP_CHARGE_WAVE_PULSE,
          "square waveform declared as PULSE");
}

/* @verifies REQ-FWHUB-37 */
static void test_nothing_electrical(void)
{
    np_chan_decl_t d;
    np_mod_pbm_base_params_t p;
    reset();
    memset(&p, 0, sizeof p);
    p.cur_a = 0x40U;
    add(NP_MOD_PBM_BASE, &p, sizeof p);
    np_chan_decl_build(&g_desc, &d);
    check(!d.send_limits && !d.send_waveforms && !d.geom_bes && !d.geom_tdcs &&
          !d.geom_clin_stim, "PBM-only session declares nothing");

    np_chan_decl_build(NULL, &d);
    check(!d.send_limits && !d.send_waveforms, "NULL descriptor declares nothing");

    reset();
    {
        uint8_t shortp[2] = { 0, 0 };
        add(NP_MOD_BES_TACS, shortp, sizeof shortp);   /* truncated params */
    }
    np_chan_decl_build(&g_desc, &d);
    check(!d.geom_bes && !d.send_limits,
          "a BES command with truncated params is ignored, not half-read");
}

/* REQ-FWHUB-104: a fixed part's area is the hardware profile's, for the version the descriptor was compiled for, and the
 * profile is generated from hardware/profiles, the file the apps compile against.  Every version with a profile declares
 * that profile's areas; a version without one is refused at load, and a descriptor that reached the scan anyway declares
 * the smallest area the field carries (never 0, which is the MCU's 25 cm² default), with every gate still armed. */
/* @verifies REQ-FWHUB-104 */
static void test_fixed_areas_are_the_profile_of_the_descriptors_version(void)
{
    np_chan_decl_t d;
    unsigned profiled = 0U;
    np_mod_hd_tdcs_params_t hd;
    memset(&hd, 0, sizeof hd);
    hd.montage = NP_HD_MONTAGE_RING_4X1; hd.current_ua = 2000U; hd.ramp_s = 30U;

    check(v1() != NULL, "hardware version 1 has a profile");
    check(v1()->tes_pad_area_mcm2 == NP_HW_V1_TES_PAD_AREA_MCM2 &&
          NP_HW_V1_TES_PAD_AREA_MCM2 == (uint16_t)(NP_HW_V1_TES_PAD_AREA_CM2 * 1000.0f),
          "version 1's tES pad area is the generated figure, in milli-cm²");

    for (uint16_t v = 0U; v <= 16U; v++) {
        const np_hw_profile_t *p = np_hw_profile_find((uint8_t)v);
        reset();
        g_desc.hardware_version = (uint8_t)v;
        add_bes(6000U, NP_BES_WAVE_BIPHASIC_SQUARE);
        add_vns(200U);
        add_cvns(0U);
        add(NP_MOD_HD_TDCS, &hd, sizeof hd);
        np_chan_decl_build(&g_desc, &d);
        const uint16_t want_tes  = (p != NULL) ? p->tes_pad_area_mcm2 : NP_CHAN_DECL_AREA_UNKNOWN_MCM2;
        const uint16_t want_vns  = (p != NULL) ? p->vns_electrode_area_mcm2 : NP_CHAN_DECL_AREA_UNKNOWN_MCM2;
        const uint16_t want_cvns = (p != NULL) ? p->cervical_vns_electrode_area_mcm2 : NP_CHAN_DECL_AREA_UNKNOWN_MCM2;
        const uint16_t want_hd   = (p != NULL) ? p->hd_tdcs_electrode_area_mcm2 : NP_CHAN_DECL_AREA_UNKNOWN_MCM2;
        if (d.area_mcm2[NP_SAFETY_CH_BES_TACS] != want_tes || d.area_mcm2[NP_SAFETY_CH_VNS_HRV] != want_vns ||
            d.area_mcm2[NP_SAFETY_CH_CVNS] != want_cvns || d.area_mcm2[NP_SAFETY_CH_CLIN_STIM] != want_hd ||
            !d.geom_bes || !d.geom_clin_stim || !d.send_limits) {
            printf("  version %u: tes %u vns %u cvns %u hd %u\n", (unsigned)v, d.area_mcm2[NP_SAFETY_CH_BES_TACS],
                   d.area_mcm2[NP_SAFETY_CH_VNS_HRV], d.area_mcm2[NP_SAFETY_CH_CVNS], d.area_mcm2[NP_SAFETY_CH_CLIN_STIM]);
            check(0, "a fixed part's area is the profile's for the descriptor's version, or the smallest the field carries");
        }
        check((np_chan_decl_admit((uint8_t)v) == NP_HUB_OK) == (p != NULL),
              "load admits a version exactly when a profile defines it");
        if (p != NULL) {
            profiled++;
        }
    }
    check(profiled >= 1U, "at least one version is admitted");
    check(np_chan_decl_admit(0U) == NP_HUB_ERR_NO_LAYOUT, "version 0 is refused with the no-layout status (no profile, and outside 1..15)");
    check(NP_CHAN_DECL_AREA_UNKNOWN_MCM2 > 0U, "the area for an unknown version is never 0, the MCU's 25 cm² default");
}

/* @verifies REQ-FWHUB-106 */
static void test_a_tdcs_area_other_than_the_profiles_is_refused(void)
{
    const uint16_t pad = v1()->tes_pad_area_mcm2;

    reset();
    add_tdcs(pad);
    check(np_chan_decl_check_profile(&g_desc) == NP_HUB_OK, "the profile's pad area is admitted");

    reset();
    add_tdcs((uint16_t)(pad + 1U));
    check(np_chan_decl_check_profile(&g_desc) == NP_HUB_ERR_HW_PROFILE_MISMATCH,
          "a larger area than the profile's (a looser charge budget) is refused");

    reset();
    add_tdcs((uint16_t)(pad - 1U));
    check(np_chan_decl_check_profile(&g_desc) == NP_HUB_ERR_HW_PROFILE_MISMATCH,
          "a smaller area than the profile's is refused too: it was compiled against another copy of the profile");

    reset();
    add_tdcs(35000U);   /* the area every shipped protocol declared before REQ-NPPS-05 took it out of the grammar */
    check(np_chan_decl_check_profile(&g_desc) == NP_HUB_ERR_HW_PROFILE_MISMATCH, "a pre-profile 35 cm² descriptor is refused");

    reset();
    add_tdcs(pad);
    add_tdcs((uint16_t)(pad + 1U));
    check(np_chan_decl_check_profile(&g_desc) == NP_HUB_ERR_HW_PROFILE_MISMATCH, "one mismatched tDCS command refuses the whole protocol");

    reset();
    add_bes(10000U, 0U);
    add_vns(200U);
    add_cvns(250U);
    check(np_chan_decl_check_profile(&g_desc) == NP_HUB_OK, "a protocol with no tDCS command is not refused: the others carry no area");

    reset();
    g_desc.hardware_version = 0U;
    add_tdcs(pad);
    check(np_chan_decl_check_profile(&g_desc) == NP_HUB_ERR_NO_LAYOUT, "a version with no profile is the no-layout refusal, not a mismatch");
    check(np_chan_decl_check_profile(NULL) == NP_HUB_ERR_INVALID_ARG, "no descriptor is an invalid argument");
    check(NP_HUB_ERR_HW_PROFILE_MISMATCH != NP_HUB_ERR_NO_LAYOUT && NP_HUB_ERR_HW_PROFILE_MISMATCH != NP_HUB_ERR_OUTSIDE_LIMIT,
          "the mismatch has a status of its own");
}

/* A site code past the end of the profile's TES_SITES was compiled against another site list, so the hub would drive a
 * site nobody chose.  Load refuses the protocol whole, as it does a pad area from another copy of the profile. */
/* @verifies REQ-FWHUB-135 */
static void test_a_site_the_profile_does_not_have_is_refused(void)
{
    const uint8_t n = v1()->tes_site_count;
    check(n == NP_HW_V1_TES_SITE_COUNT && n > 1U, "version 1's profile carries its site count (TES_SITES)");
    const uint16_t pad = v1()->tes_pad_area_mcm2;

    reset();
    add_tdcs_at((uint8_t)(n - 1U), 0U, pad);
    add_bes_at(0U, (uint8_t)(n - 1U), 10000U, 0U);
    check(np_chan_decl_check_profile(&g_desc) == NP_HUB_OK, "the profile's first and last sites are admitted");

    reset();
    add_tdcs_at(n, NP_HW_V1_TES_SITE_F3, pad);
    check(np_chan_decl_check_profile(&g_desc) == NP_HUB_ERR_HW_PROFILE_MISMATCH,
          "a tDCS anode one past the profile's last site is refused");

    reset();
    add_tdcs_at(NP_HW_V1_TES_SITE_F3, 0xFFU, pad);
    check(np_chan_decl_check_profile(&g_desc) == NP_HUB_ERR_HW_PROFILE_MISMATCH,
          "a tDCS cathode at a code the profile does not have is refused");

    reset();
    add_bes_at(n, NP_HW_V1_TES_SITE_F4, 10000U, 0U);
    check(np_chan_decl_check_profile(&g_desc) == NP_HUB_ERR_HW_PROFILE_MISMATCH,
          "a BES pad one past the profile's last site is refused");

    reset();
    add_bes_at(NP_HW_V1_TES_SITE_F3, 0xFFU, 10000U, 0U);
    check(np_chan_decl_check_profile(&g_desc) == NP_HUB_ERR_HW_PROFILE_MISMATCH,
          "a BES pad at a code the profile does not have is refused");

    reset();
    add_tdcs(pad);
    add_bes_at(NP_HW_V1_TES_SITE_F3, n, 10000U, 0U);
    check(np_chan_decl_check_profile(&g_desc) == NP_HUB_ERR_HW_PROFILE_MISMATCH,
          "one command naming a site the profile does not have refuses the whole protocol");
}

/* @verifies REQ-FWHUB-37 */
static void test_half_period(void)
{
    check(np_chan_decl_half_period_us(500U) == 1000000UL, "0.5 Hz -> 1,000,000 us");
    check(np_chan_decl_half_period_us(40000U) == 12500UL, "40 Hz -> 12,500 us");
    check(np_chan_decl_half_period_us(1000000000U) == 1UL, "a half period under 1 us is declared as 1, never 0 (0 = not declared)");
    check(np_chan_decl_half_period_us(0U) == UINT32_MAX,
          "0 Hz -> the longest phase the field carries (the strictest verdict; the hub refuses 0 Hz first)");
    check(np_chan_decl_half_period_us(1U) == 500000000UL,
          "1 mHz -> 500,000,000 us, the true half period (it used to be clamped to 2 s)");
    check(np_chan_decl_half_period_us(249U) == 2008032UL,
          "0.249 Hz -> 2,008,032 us, the true half period above the old 2 s clamp");
}

/* REQ-FWHUB-78 (j).  The phase the hub declares to the safety MCU is the true half period for every frequency, and
 * the hub refuses the frequencies outside the stated ranges (and 0 Hz, which has no half period).  The 2 s clamp
 * both processors once applied is removed (the principal, 2026-11-11), so nothing declared is ever shortened.
 * Exhaustive: every value the 16-bit milli-hertz field can carry, for both modalities that declare a half period. */
/* @verifies REQ-FWHUB-78#j */
static void test_every_frequency_declares_its_true_half_period_and_the_ranges_are_refused(void)
{
    unsigned bes_admitted = 0U, tacs_admitted = 0U, untrue = 0U, below_floor_admitted = 0U;

    for (uint32_t f = 0U; f <= 0xFFFFU; f++) {
        if (f != 0U && np_chan_decl_half_period_us(f) != 500000000UL / f) { untrue++; }

        np_mod_bes_tacs_params_t b;
        memset(&b, 0, sizeof b);
        b.site_a = NP_HW_V1_TES_SITE_F3; b.site_b = NP_HW_V1_TES_SITE_F4;
        b.freq_mhz = (uint16_t)f; b.amplitude_ua = 500U;
        const bool bes_ok = (np_cmd_limits_check(NP_MOD_BES_TACS, &b, sizeof b) == NP_HUB_OK);

        np_mod_clin_tacs_params_t t;
        memset(&t, 0, sizeof t);
        t.freq_mhz = f; t.amplitude_ua = 500U;
        const bool tacs_ok = (np_cmd_limits_check(NP_MOD_CLIN_TACS, &t, sizeof t) == NP_HUB_OK);

        if (bes_ok)  { bes_admitted++; }
        if (tacs_ok) { tacs_admitted++; }
        if (f < NP_BES_FREQ_MHZ_MIN && bes_ok) { below_floor_admitted++; }
        if (f == 0U && tacs_ok) { below_floor_admitted++; }
    }
    check(untrue == 0U, "every frequency above zero declares exactly 500e6 / f us: nothing is clamped");
    check(bes_admitted == (NP_BES_FREQ_MHZ_MAX - NP_BES_FREQ_MHZ_MIN + 1U),
          "BES/tACS: exactly the frequencies from 0.5 Hz to 40 Hz are admitted");
    check(tacs_admitted == (0xFFFFU - NP_CLIN_TACS_FREQ_MHZ_MIN + 1U),
          "clinical tACS: every frequency above 0 Hz is admitted (the 0.5 Hz floor was an unsourced default, UC-082)");
    check(below_floor_admitted == 0U, "BES/tACS admits nothing below 0.5 Hz, and clinical tACS admits no 0 Hz");
    check(np_chan_decl_half_period_us((uint16_t)NP_BES_FREQ_MHZ_MIN) == 1000000UL,
          "the floor, 0.5 Hz, declares 1 s");
}

int main(void)
{
    test_bes_arms_its_gate_and_sends_its_area();
    test_vns_only_session_sends_its_area();
    test_vns_authored_pulse_width_reaches_the_safety_declaration();
    test_cvns_only_session_sends_its_area();
    test_tdcs_rules_unchanged();
    test_hd_and_clinical_tacs();
    test_mixed_session_arms_each_gate_independently();
    test_nothing_electrical();
    test_half_period();
    test_fixed_areas_are_the_profile_of_the_descriptors_version();
    test_a_tdcs_area_other_than_the_profiles_is_refused();
    test_a_site_the_profile_does_not_have_is_refused();
    test_every_frequency_declares_its_true_half_period_and_the_ranges_are_refused();

    if (g_failures != 0) {
        printf("\n%d FAILURE(S)\n", g_failures);
        return 1;
    }
    printf("\nAll channel-declaration tests passed.\n");
    return 0;
}
