/*
 * NeurOne Hub Control — Stimulation Driver Slot-Dispatch Host Tests
 *
 * np_mod_stim.c drives BES/tACS and tDCS from one piece of silicon across two
 * slots (NP_HUB_SLOT_BES_TACS / NP_HUB_SLOT_TDCS). Until the socket-addressing
 * migration it had no probe-table entry at all, so nothing ever called it and
 * its slot handling was never exercised: state_for_slot() ignored its argument
 * and returned the BES state for both slots, and detect() discriminated on
 * NP_HUB_SLOT_EEG + 1 — a slot number the driver was never assigned.
 *
 * These tests pin the property that matters: the SLOT decides which
 * stimulation channel is driven. Getting it wrong means DC priming parameters
 * delivered as an AC waveform, so it is not a thing to leave to inspection.
 *
 * No FreeRTOS, no hardware — the stim HAL and the safety/log seams are stubbed.
 * IEC 62304 Class B — SW-02 hub control.
 */

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "../include/np_hub_types.h"
#include "../include/np_stim_xcheck.h"
#include "../include/np_ramp_plan.h"
#include "../../common/include/np_hw_profiles.h"   /* REQ-FWHUB-133: the sites are the profile's TES_SITES codes */

/* The doubles below define symbols declared in np_sw02_platform_hal.h.
 * Including it is what makes drift from the production contract a compile
 * error on the DEFINITION side as well as the caller side (OI-SWCI-40,
 * following OI-SWCI-18 on the SW-01 side). */
#include "np_sw02_platform_hal.h"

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

/* ── Driver under test ────────────────────────────────────────────────────────── */

np_hub_status_t np_mod_stim_detect(uint8_t slot, np_hub_mod_type_t *type_out);
np_hub_status_t np_mod_stim_init(uint8_t slot);
np_hub_status_t np_mod_stim_control(uint8_t slot, const void *params, uint16_t len);
np_hub_status_t np_mod_stim_telemetry(uint8_t slot, np_telem_record_t *out);
np_hub_status_t np_mod_stim_shutdown(uint8_t slot);
void     np_mod_stim_tick(uint32_t now_ms);
bool     np_mod_stim_tdcs_pause(void);
void     np_mod_stim_tdcs_ramp(np_ramp_report_t *out);
uint32_t np_mod_stim_tdcs_ramp_up_ms(const void *params, uint16_t len);

/* ── HAL + seam stubs: record what the driver asked the hardware to do ────────── */

/* Sites are TES_SITES codes of hardware version 1 (np_hw_profiles.h, generated from hardware/profiles/hw-v1.json). */
enum {
    SITE_F3 = NP_HW_V1_TES_SITE_F3, SITE_F4 = NP_HW_V1_TES_SITE_F4,
    SITE_P3 = NP_HW_V1_TES_SITE_P3, SITE_P4 = NP_HW_V1_TES_SITE_P4,
    SITE_FP2 = NP_HW_V1_TES_SITE_FP2, SITE_C3 = NP_HW_V1_TES_SITE_C3,
};

static int      g_dac_set_calls,  g_dac_stop_calls;
static int      g_dc_ramp_calls;
static uint16_t g_dac_freq_mhz,   g_dac_amp_ua;
static uint16_t g_dc_target_ua,   g_dc_ramp_s;
static uint16_t g_enabled_bits,   g_disabled_bits;
/* The sites the last call of each kind named, in the order it named them (REQ-FWHUB-133, REQ-FWHUB-134). */
static uint8_t  g_dac_set_a,  g_dac_set_b;
static uint8_t  g_dac_stop_a, g_dac_stop_b;
static uint8_t  g_dc_anode,   g_dc_cathode;
static uint8_t  g_read_a,     g_read_b;

static void reset_stubs(void)
{
    g_dac_set_calls = g_dac_stop_calls = g_dc_ramp_calls = 0;
    g_dac_freq_mhz = g_dac_amp_ua = 0;
    g_dc_target_ua = g_dc_ramp_s = 0;
    g_enabled_bits = g_disabled_bits = 0;
    g_dac_set_a = g_dac_set_b = g_dac_stop_a = g_dac_stop_b = 0xFFU;
    g_dc_anode = g_dc_cathode = g_read_a = g_read_b = 0xFFU;
}

np_hub_status_t np_mod_stim_hal_dac_set(uint8_t site_a, uint8_t site_b, uint8_t waveform,
                                        uint16_t freq_mhz, uint16_t amp_ua)
{
    (void)waveform;
    g_dac_set_calls++;
    g_dac_set_a    = site_a;
    g_dac_set_b    = site_b;
    g_dac_freq_mhz = freq_mhz;
    g_dac_amp_ua   = amp_ua;
    return NP_HUB_OK;
}

np_hub_status_t np_mod_stim_hal_dac_stop(uint8_t site_a, uint8_t site_b)
{
    g_dac_stop_calls++;
    g_dac_stop_a = site_a;
    g_dac_stop_b = site_b;
    return NP_HUB_OK;
}

np_hub_status_t np_mod_stim_hal_dc_set(uint8_t anode_site, uint8_t cathode_site, uint16_t current_ua)
{
    (void)anode_site; (void)cathode_site; (void)current_ua; return NP_HUB_OK;
}

np_hub_status_t np_mod_stim_hal_dc_ramp(uint8_t anode_site, uint8_t cathode_site,
                                        uint16_t target_ua, uint16_t ramp_s)
{
    g_dc_ramp_calls++;
    g_dc_anode     = anode_site;
    g_dc_cathode   = cathode_site;
    g_dc_target_ua = target_ua;
    g_dc_ramp_s    = ramp_s;
    return NP_HUB_OK;
}

float    np_mod_stim_hal_read_impedance(uint8_t site_a, uint8_t site_b) { g_read_a = site_a; g_read_b = site_b; return 5.0f; }
float    np_mod_stim_hal_read_current(uint8_t site_a, uint8_t site_b)   { g_read_a = site_a; g_read_b = site_b; return 500.0f; }
uint32_t np_mod_stim_hal_read_charge(uint8_t site_a, uint8_t site_b)    { g_read_a = site_a; g_read_b = site_b; return 10U; }

void np_safety_spi_request_enable(uint16_t bits)  { g_enabled_bits  |= bits; }
void np_safety_spi_request_disable(uint16_t bits) { g_disabled_bits |= bits; }

/* OI-CHARGE-05 (c): spy on the per-channel commanded-current publish.  This is
 * the hub half of OI-CHARGE-01 — until 2026-09-15 nothing published a current,
 * so the safety MCU's accumulate loop never ran and the charge interlock
 * enforced nothing.  The publish is what makes it live, so it is asserted
 * rather than merely stubbed. */
static uint16_t g_chan_ua[NP_SAFETY_MAX_CHANNELS];
void np_safety_spi_set_channel_current(uint8_t channel, uint32_t current_ua)
{
    if (channel < NP_SAFETY_MAX_CHANNELS) { g_chan_ua[channel] = current_ua; }
}

void np_log_shdr_fault(uint8_t slot, uint8_t mod_type, uint8_t code, uint32_t t)
{
    (void)slot; (void)mod_type; (void)code; (void)t;
}

/* ── Tests ────────────────────────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-59 */
static void test_detect_is_per_slot(void)
{
    np_hub_mod_type_t t = NP_MOD_NONE;

    check(np_mod_stim_detect(NP_HUB_SLOT_BES_TACS, &t) == NP_HUB_OK &&
          t == NP_MOD_BES_TACS,
          "detect: the BES slot reports NP_MOD_BES_TACS");

    t = NP_MOD_NONE;
    check(np_mod_stim_detect(NP_HUB_SLOT_TDCS, &t) == NP_HUB_OK &&
          t == NP_MOD_TDCS,
          "detect: the tDCS slot reports NP_MOD_TDCS");

    t = NP_MOD_NONE;
    check(np_mod_stim_detect(NP_HUB_SLOT_AUDIO, &t) == NP_HUB_ERR_NOT_PRESENT,
          "detect: a slot this driver does not own reports NOT_PRESENT");
}

/*
 * The core property. A tDCS command must reach the DC ramp path, not the AC
 * waveform path — those carry different parameter structs at the same offsets,
 * so a misrouted tDCS command would feed current_ua into freq_mhz.
 */
/* @verifies REQ-FWHUB-59 */
static void test_control_routes_by_slot(void)
{
    np_mod_stim_init(NP_HUB_SLOT_BES_TACS);

    /* tACS: 10 Hz, 800 µA, sinusoidal between F3 and F4. */
    np_mod_bes_tacs_params_t bes;
    memset(&bes, 0, sizeof bes);
    bes.site_a = SITE_F3; bes.site_b = SITE_F4;
    bes.freq_mhz       = 10000U;
    bes.amplitude_ua   = 800U;

    reset_stubs();
    check(np_mod_stim_control(NP_HUB_SLOT_BES_TACS, &bes, sizeof bes) == NP_HUB_OK,
          "control: a BES command on the BES slot is accepted");
    check(g_dac_set_calls == 1 && g_dc_ramp_calls == 0,
          "control: BES drives the AC waveform path, not the DC ramp");
    check(g_dac_freq_mhz == 10000U && g_dac_amp_ua == 800U,
          "control: BES parameters reach the DAC unmangled");
    check(g_enabled_bits == NP_SAFETY_EN_BES_TACS,
          "control: BES requests the BES safety-MCU enable bit only");

    /* tDCS: 1500 µA with a 60 s ramp, anode P3 and cathode P4. */
    np_mod_tdcs_params_t tdcs;
    memset(&tdcs, 0, sizeof tdcs);
    tdcs.anode_site = SITE_P3; tdcs.cathode_site = SITE_P4;
    tdcs.current_ua     = 1500U;
    tdcs.ramp_s         = 60U;
    tdcs.electrode_area_mcm2 = 35000U;   /* OI-CHARGE-04: 35 cm² sponge pad */

    reset_stubs();
    check(np_mod_stim_control(NP_HUB_SLOT_TDCS, &tdcs, sizeof tdcs) == NP_HUB_OK,
          "control: a tDCS command on the tDCS slot is accepted");
    check(g_dc_ramp_calls == 1 && g_dac_set_calls == 0,
          "control: tDCS drives the DC ramp path, not the AC waveform");
    check(g_dc_target_ua == 1500U && g_dc_ramp_s == 60U,
          "control: tDCS parameters reach the ramp unmangled");
    check(g_enabled_bits == NP_SAFETY_EN_TDCS,
          "control: tDCS requests the tDCS safety-MCU enable bit only");
}

/* @verifies REQ-FWHUB-59 */
static void test_stop_uses_the_right_channel(void)
{
    np_mod_stim_init(NP_HUB_SLOT_BES_TACS);

    np_mod_tdcs_params_t tdcs;
    memset(&tdcs, 0, sizeof tdcs);
    tdcs.anode_site = SITE_P3; tdcs.cathode_site = SITE_P4;
    tdcs.current_ua     = 1000U;
    tdcs.ramp_s         = 30U;
    tdcs.electrode_area_mcm2 = 35000U;
    np_mod_stim_control(NP_HUB_SLOT_TDCS, &tdcs, sizeof tdcs);

    reset_stubs();
    check(np_mod_stim_control(NP_HUB_SLOT_TDCS, NULL, 0U) == NP_HUB_OK,
          "stop: a tDCS stop is accepted");
    check(g_disabled_bits == NP_SAFETY_EN_TDCS,
          "stop: a tDCS stop de-requests the tDCS bit, not the BES bit");
    check(g_dc_ramp_calls == 1 && g_dac_stop_calls == 0,
          "stop: a tDCS stop asks the DC output for a ramp to zero, not the AC waveform for a stop");
}

/* Independent state: stopping one channel must not stop the other. */
/* @verifies REQ-FWHUB-59 */
static void test_channels_hold_independent_state(void)
{
    np_mod_stim_init(NP_HUB_SLOT_BES_TACS);

    np_mod_bes_tacs_params_t bes;
    memset(&bes, 0, sizeof bes);
    bes.site_a = SITE_F3; bes.site_b = SITE_F4;
    bes.freq_mhz = 10000U;
    bes.amplitude_ua = 500U;
    np_mod_stim_control(NP_HUB_SLOT_BES_TACS, &bes, sizeof bes);

    np_mod_tdcs_params_t tdcs;
    memset(&tdcs, 0, sizeof tdcs);
    tdcs.anode_site = SITE_P3; tdcs.cathode_site = SITE_P4;
    tdcs.current_ua = 1000U;
    tdcs.ramp_s = 30U;
    tdcs.electrode_area_mcm2 = 35000U;
    np_mod_stim_control(NP_HUB_SLOT_TDCS, &tdcs, sizeof tdcs);

    /* Stop tDCS only; BES must still be active, so its stop must still act. */
    np_mod_stim_control(NP_HUB_SLOT_TDCS, NULL, 0U);

    reset_stubs();
    np_mod_stim_control(NP_HUB_SLOT_BES_TACS, NULL, 0U);
    check(g_dac_stop_calls == 1 && g_disabled_bits == NP_SAFETY_EN_BES_TACS,
          "state: stopping tDCS left BES running, and its own stop still acts");
}

/*
 * Exact length, not "at least". A payload that is not exactly the struct is a
 * producer disagreeing about the wire contract; reinterpreting it delivers the
 * wrong parameters. This is what pins the core's encode_bes to 8 bytes
 * (REQ-FWHUB-133 put the two site codes where the three-pair code was) —
 * np_mod_bes_tacs_params_t is packed and has no alignment padding.
 */
/* @verifies REQ-FWHUB-59 */
static void test_param_length_is_exact(void)
{
    np_mod_stim_init(NP_HUB_SLOT_BES_TACS);

    check(sizeof(np_mod_bes_tacs_params_t) == 8U,
          "layout: np_mod_bes_tacs_params_t is 8 bytes (packed, no padding; two site codes)");
    check(sizeof(np_mod_tdcs_params_t) == 8U,
          "layout: np_mod_tdcs_params_t is 8 bytes (OI-CHARGE-04 added "
          "electrode_area_mcm2; REQ-FWHUB-133 named the anode and cathode "
          "sites; the core's encode_tdcs is pinned to this)");

    uint8_t buf[16];
    memset(buf, 0, sizeof buf);

    check(np_mod_stim_control(NP_HUB_SLOT_BES_TACS, buf,
                              sizeof(np_mod_bes_tacs_params_t) + 1U)
          == NP_HUB_ERR_INVALID_ARG,
          "length: an over-long BES payload is refused, not truncated");
    check(np_mod_stim_control(NP_HUB_SLOT_BES_TACS, buf,
                              sizeof(np_mod_bes_tacs_params_t) - 1U)
          == NP_HUB_ERR_INVALID_ARG,
          "length: a short BES payload is refused");
    check(np_mod_stim_control(NP_HUB_SLOT_TDCS, buf,
                              sizeof(np_mod_tdcs_params_t) + 1U)
          == NP_HUB_ERR_INVALID_ARG,
          "length: an over-long tDCS payload is refused");
}

/* @verifies REQ-FWHUB-59 */
static void test_unowned_slot_is_refused(void)
{
    np_mod_bes_tacs_params_t bes;
    memset(&bes, 0, sizeof bes);
    bes.site_a = SITE_F3; bes.site_b = SITE_F4;
    check(np_mod_stim_control(NP_HUB_SLOT_VISUAL, &bes, sizeof bes)
          == NP_HUB_ERR_INVALID_ARG,
          "control: a slot this driver does not own is refused");
}

/* ── Sites: the command's own two, in its own order ──────────────────────────── */

/* The three-pair code let a command name only F3-F4, P3-P4 or Fz-Pz, with a polarity byte saying which end was the
 * anode, and the compiler wrote any other pair as F3-F4.  A tDCS command now names its anode and its cathode, and the
 * driver hands the hardware both in that order, so the same two sites the other way round are the opposite current. */
/* @verifies REQ-FWHUB-133 REQ-FWHUB-134 */
static void test_tdcs_sites_reach_the_hal_anode_first(void)
{
    np_mod_stim_init(NP_HUB_SLOT_TDCS);
    np_stim_xcheck_clear();

    np_mod_tdcs_params_t t;
    memset(&t, 0, sizeof t);
    t.anode_site = SITE_F4; t.cathode_site = SITE_F3;      /* clinical-35: anode F4, cathode F3 */
    t.current_ua = 2000U; t.ramp_s = 30U; t.electrode_area_mcm2 = 35000U;

    reset_stubs();
    check(np_mod_stim_control(NP_HUB_SLOT_TDCS, &t, sizeof t) == NP_HUB_OK &&
          g_dc_anode == SITE_F4 && g_dc_cathode == SITE_F3,
          "sites: a tDCS command's anode and cathode reach the ramp as the command named them");
    (void)np_mod_stim_control(NP_HUB_SLOT_TDCS, NULL, 0U);

    t.anode_site = SITE_F3; t.cathode_site = SITE_F4;      /* the same two sites, the other way round */
    reset_stubs();
    check(np_mod_stim_control(NP_HUB_SLOT_TDCS, &t, sizeof t) == NP_HUB_OK &&
          g_dc_anode == SITE_F3 && g_dc_cathode == SITE_F4,
          "sites: swapping the two sites swaps the anode and the cathode the hardware is given");

    np_telem_record_t r;
    memset(&r, 0, sizeof r);
    (void)np_mod_stim_telemetry(NP_HUB_SLOT_TDCS, &r);
    check(g_read_a == SITE_F3 && g_read_b == SITE_F4,
          "sites: telemetry reads the running command's two sites, anode first");
    (void)np_mod_stim_control(NP_HUB_SLOT_TDCS, NULL, 0U);
}

/* @verifies REQ-FWHUB-133 REQ-FWHUB-134 */
static void test_bes_sites_reach_the_hal_as_carried(void)
{
    np_mod_stim_init(NP_HUB_SLOT_BES_TACS);
    np_stim_xcheck_clear();

    np_mod_bes_tacs_params_t bes;
    memset(&bes, 0, sizeof bes);
    bes.site_a = SITE_C3; bes.site_b = SITE_FP2;
    bes.freq_mhz = 10000U; bes.amplitude_ua = 500U;

    reset_stubs();
    check(np_mod_stim_control(NP_HUB_SLOT_BES_TACS, &bes, sizeof bes) == NP_HUB_OK &&
          g_dac_set_a == SITE_C3 && g_dac_set_b == SITE_FP2,
          "sites: a BES command's two sites reach the waveform DAC as carried");
    reset_stubs();
    (void)np_mod_stim_control(NP_HUB_SLOT_BES_TACS, NULL, 0U);
    check(g_dac_stop_calls == 1 && g_dac_stop_a == SITE_C3 && g_dac_stop_b == SITE_FP2,
          "sites: a BES stop names the two sites the running command drove");
}

/* Two pads at one site are no pair and an anode and a cathode at one site are no current path.  The check is the
 * driver's own as well as load's, so a descriptor the core did not make still starts nothing. */
/* @verifies REQ-FWHUB-136 */
static void test_one_site_twice_is_refused_and_starts_nothing(void)
{
    np_mod_stim_init(NP_HUB_SLOT_BES_TACS);
    np_stim_xcheck_clear();
    reset_stubs(); memset(g_chan_ua, 0, sizeof g_chan_ua);

    np_mod_bes_tacs_params_t bes;
    memset(&bes, 0, sizeof bes);
    bes.site_a = SITE_F3; bes.site_b = SITE_F3;
    bes.freq_mhz = 10000U; bes.amplitude_ua = 500U;
    check(np_mod_stim_control(NP_HUB_SLOT_BES_TACS, &bes, sizeof bes) == NP_HUB_ERR_INVALID_ARG,
          "one site: a BES command with both pads at F3 is refused");

    np_mod_tdcs_params_t t;
    memset(&t, 0, sizeof t);
    t.anode_site = SITE_C3; t.cathode_site = SITE_C3;
    t.current_ua = 1000U; t.ramp_s = 30U; t.electrode_area_mcm2 = 35000U;
    check(np_mod_stim_control(NP_HUB_SLOT_TDCS, &t, sizeof t) == NP_HUB_ERR_INVALID_ARG,
          "one site: a tDCS command with its anode and its cathode both at C3 is refused");
    check(np_mod_stim_tdcs_ramp_up_ms(&t, sizeof t) == 0U,
          "one site: and the runner is told it has no ramp to wait for");
    check(g_dac_set_calls == 0 && g_dc_ramp_calls == 0 && g_enabled_bits == 0U &&
          g_chan_ua[NP_SAFETY_CH_BES_TACS] == 0U && g_chan_ua[NP_SAFETY_CH_TDCS] == 0U,
          "one site: nothing was driven, enabled or published to the safety MCU");
}

/* The stop's ramp-down passed polarity 0 ("anode at the pair's first site") whatever the command had said, so stopping
 * a command whose anode was the pair's second site asked the hardware for a ramp-down with the poles reversed. */
/* @verifies REQ-FWHUB-137 */
static void test_tdcs_ramp_downs_keep_the_commands_poles(void)
{
    np_mod_stim_init(NP_HUB_SLOT_TDCS);
    np_stim_xcheck_clear();

    np_mod_tdcs_params_t t;
    memset(&t, 0, sizeof t);
    t.anode_site = SITE_FP2; t.cathode_site = SITE_C3;     /* clinical-36: anode Fp2, cathode C3 */
    t.current_ua = 2000U; t.ramp_s = 30U; t.electrode_area_mcm2 = 35000U;
    np_mod_stim_tick(0U);
    (void)np_mod_stim_control(NP_HUB_SLOT_TDCS, &t, sizeof t);
    np_mod_stim_tick(31000U);   /* ramp-up done */

    reset_stubs();
    check(np_mod_stim_tdcs_pause() && g_dc_ramp_calls == 1 && g_dc_target_ua == 0U &&
          g_dc_anode == SITE_FP2 && g_dc_cathode == SITE_C3,
          "poles: a pause ramps down between the command's own anode and cathode");

    np_mod_stim_tick(41000U);   /* 10 s into the ramp-down */
    np_mod_tdcs_params_t swapped = t;
    swapped.anode_site = SITE_C3; swapped.cathode_site = SITE_FP2;
    check(np_mod_stim_tdcs_ramp_up_ms(&swapped, sizeof swapped) == 30000U,
          "poles: the opposite current is not a resume of the ramp-down: it ramps up in full");
    check(np_mod_stim_tdcs_ramp_up_ms(&t, sizeof t) == 10000U,
          "poles: the same command is (it reverses the 10 s the ramp-down covered)");

    reset_stubs();
    check(np_mod_stim_control(NP_HUB_SLOT_TDCS, &t, sizeof t) == NP_HUB_OK &&
          g_dc_anode == SITE_FP2 && g_dc_cathode == SITE_C3 && g_dc_ramp_s == 10U,
          "poles: a resume ramps back up the same way round");

    reset_stubs();
    (void)np_mod_stim_control(NP_HUB_SLOT_TDCS, NULL, 0U);
    check(g_dc_ramp_calls == 1 && g_dc_target_ua == 0U &&
          g_dc_anode == SITE_FP2 && g_dc_cathode == SITE_C3,
          "poles: a stop asks for its ramp to zero between the command's own anode and cathode");
}

/* OI-FMEA-09: the driver hands the cross-check the same number it publishes
 * to the safety MCU and drives (the commanded one: above the limit a command
 * is refused, REQ-FWHUB-78), and tells it how long a tDCS decrease ramps.
 * The real np_stim_xcheck.c is linked, so this proves the wiring end to end;
 * np_stim_xcheck_tests owns the comparison itself. */
static np_telem_record_t stim_rec(np_hub_mod_type_t type, float delivered_ua)
{
    np_telem_record_t r;
    memset(&r, 0, sizeof r);
    r.mod_type = type;
    r.data.stim.current_ua = delivered_ua;
    return r;
}

/* @verifies REQ-FWHUB-41 */
static void test_driver_feeds_the_cross_check(void)
{
    np_mod_stim_init(NP_HUB_SLOT_BES_TACS);
    np_stim_xcheck_clear();

    /* BES commanded at the 1 mA limit: the check's bound is 1 mA. */
    np_mod_bes_tacs_params_t bes;
    memset(&bes, 0, sizeof bes);
    bes.site_a = SITE_F3; bes.site_b = SITE_F4;
    bes.freq_mhz     = 10000U;
    bes.amplitude_ua = 1000U;
    check(np_mod_stim_control(NP_HUB_SLOT_BES_TACS, &bes, sizeof bes) == NP_HUB_OK,
          "xcheck wiring: BES at exactly 1 mA is accepted");

    np_telem_record_t over = stim_rec(NP_MOD_BES_TACS, 1500.0f);
    bool raised = false;
    for (uint32_t t = 1000U; t <= 3000U; t += 1000U) {
        raised = np_stim_xcheck_observe(&over, t) || raised;
    }
    check(raised && np_stim_xcheck_latched(NP_SAFETY_CH_BES_TACS),
          "xcheck wiring: 1.5 mA delivered against the 1 mA BES command "
          "is flagged");

    /* What a tDCS stop tells the cross-check: test_after_a_tdcs_stop_the_bound_is_zero_once_the_line_is_cut. */
}

/* Snapshots of `delivered_ua` on the tDCS channel, NP_RUNNER_TELEM_INTERVAL_MS apart from t0 as the runner takes them: the
 * 1-based index of the one that raised the divergence flag, or 0 if none of the `n` did. */
static unsigned tdcs_snapshot_that_flags(float delivered_ua, uint32_t t0, unsigned n)
{
    np_telem_record_t r = stim_rec(NP_MOD_TDCS, delivered_ua);
    for (unsigned i = 0U; i < n; i++) {
        if (np_stim_xcheck_observe(&r, t0 + i * NP_RUNNER_TELEM_INTERVAL_MS)) { return i + 1U; }
    }
    return 0U;
}


/* ── Limits refuse; they do not clamp (REQ-FWHUB-78) ─────────────────────────── */

static void start_tdcs_at_steady(uint32_t t0);

/* BES at 5 mA used to be driven, published and cross-checked as 1 mA. */
/* @verifies REQ-FWHUB-78#a,f */
static void test_bes_above_the_limit_is_refused_and_starts_nothing(void)
{
    np_mod_stim_init(NP_HUB_SLOT_BES_TACS);
    np_stim_xcheck_clear();
    reset_stubs(); memset(g_chan_ua, 0, sizeof g_chan_ua);

    np_mod_bes_tacs_params_t bes;
    memset(&bes, 0, sizeof bes);
    bes.site_a = SITE_F3; bes.site_b = SITE_F4;
    bes.freq_mhz     = 10000U;
    bes.amplitude_ua = 1001U;
    check(np_mod_stim_control(NP_HUB_SLOT_BES_TACS, &bes, sizeof bes) == NP_HUB_ERR_INVALID_ARG,
          "BES limit: 1001 uA is refused");
    bes.amplitude_ua = 5000U;
    check(np_mod_stim_control(NP_HUB_SLOT_BES_TACS, &bes, sizeof bes) == NP_HUB_ERR_INVALID_ARG,
          "BES limit: 5 mA is refused, not driven as 1 mA");
    check(g_dac_set_calls == 0 && g_enabled_bits == 0U && g_chan_ua[NP_SAFETY_CH_BES_TACS] == 0U,
          "BES limit: the DAC was not written, no enable requested, no current published to the safety MCU");
    /* The refused command set no bound: a stop afterwards finds nothing active and touches nothing. */
    check(np_mod_stim_control(NP_HUB_SLOT_BES_TACS, NULL, 0U) == NP_HUB_OK && g_dac_stop_calls == 0,
          "BES limit: the driver is still idle (a stop has nothing to stop)");

    bes.amplitude_ua = 1000U;
    check(np_mod_stim_control(NP_HUB_SLOT_BES_TACS, &bes, sizeof bes) == NP_HUB_OK &&
          g_dac_amp_ua == 1000U && g_chan_ua[NP_SAFETY_CH_BES_TACS] == 1000U,
          "BES limit: exactly 1 mA is accepted, driven and published as authored");
}

/* @verifies REQ-FWHUB-78#f */
static void test_a_refused_bes_command_leaves_a_running_one_as_it_was(void)
{
    np_mod_stim_init(NP_HUB_SLOT_BES_TACS);
    np_stim_xcheck_clear();
    reset_stubs(); memset(g_chan_ua, 0, sizeof g_chan_ua);

    np_mod_bes_tacs_params_t bes;
    memset(&bes, 0, sizeof bes);
    bes.site_a = SITE_F3; bes.site_b = SITE_F4;
    bes.freq_mhz     = 10000U;
    bes.amplitude_ua = 600U;
    (void)np_mod_stim_control(NP_HUB_SLOT_BES_TACS, &bes, sizeof bes);
    reset_stubs();                                /* the published-current spy keeps the driver's 600 */

    bes.amplitude_ua = 3000U;
    check(np_mod_stim_control(NP_HUB_SLOT_BES_TACS, &bes, sizeof bes) == NP_HUB_ERR_INVALID_ARG,
          "BES running: a later command above the limit is refused");
    check(g_dac_set_calls == 0 && g_dac_stop_calls == 0 && g_disabled_bits == 0U &&
          g_chan_ua[NP_SAFETY_CH_BES_TACS] == 600U,
          "BES running: the DAC, the enable and the published current are untouched");
    /* The cross-check still holds the running command's 600 uA as its bound: 900 uA delivered is over it. */
    np_telem_record_t over = stim_rec(NP_MOD_BES_TACS, 900.0f);
    bool raised = false;
    for (uint32_t t = 1000U; t <= 3000U; t += 1000U) {
        raised = np_stim_xcheck_observe(&over, t) || raised;
    }
    check(raised, "BES running: the cross-check's bound is still the running command's, not the refused one's");
    check(np_mod_stim_control(NP_HUB_SLOT_BES_TACS, NULL, 0U) == NP_HUB_OK && g_dac_stop_calls == 1,
          "BES running: the running command is still the driver's to stop");
}

/* The driver had no frequency limit: any value the field could carry reached the DAC, and below 0.25 Hz the phase
 * declared to the safety MCU was clamped shorter than the one driven (np_chan_decl_tests). */
/* @verifies REQ-FWHUB-78#j,f */
static void test_bes_frequency_outside_its_range_is_refused_and_starts_nothing(void)
{
    np_mod_stim_init(NP_HUB_SLOT_BES_TACS);
    np_stim_xcheck_clear();
    reset_stubs(); memset(g_chan_ua, 0, sizeof g_chan_ua);

    np_mod_bes_tacs_params_t bes;
    memset(&bes, 0, sizeof bes);
    bes.site_a = SITE_F3; bes.site_b = SITE_F4;
    bes.amplitude_ua = 500U;

    bes.freq_mhz = 499U;
    check(np_mod_stim_control(NP_HUB_SLOT_BES_TACS, &bes, sizeof bes) == NP_HUB_ERR_INVALID_ARG, "BES frequency: 0.499 Hz is refused");
    bes.freq_mhz = 0U;
    check(np_mod_stim_control(NP_HUB_SLOT_BES_TACS, &bes, sizeof bes) == NP_HUB_ERR_INVALID_ARG, "BES frequency: 0 Hz (DC) is refused");
    bes.freq_mhz = 40001U;
    check(np_mod_stim_control(NP_HUB_SLOT_BES_TACS, &bes, sizeof bes) == NP_HUB_ERR_INVALID_ARG, "BES frequency: 40.001 Hz is refused");
    check(g_dac_set_calls == 0 && g_enabled_bits == 0U && g_chan_ua[NP_SAFETY_CH_BES_TACS] == 0U,
          "BES frequency: the DAC was not written, no enable requested, no current published");

    bes.freq_mhz = 500U;
    check(np_mod_stim_control(NP_HUB_SLOT_BES_TACS, &bes, sizeof bes) == NP_HUB_OK && g_dac_freq_mhz == 500U,
          "BES frequency: exactly 0.5 Hz is accepted and driven as authored");
    bes.freq_mhz = 40000U;
    check(np_mod_stim_control(NP_HUB_SLOT_BES_TACS, &bes, sizeof bes) == NP_HUB_OK && g_dac_freq_mhz == 40000U,
          "BES frequency: exactly 40 Hz is accepted and driven as authored");
    (void)np_mod_stim_control(NP_HUB_SLOT_BES_TACS, NULL, 0U);
}

/* tDCS at 3 mA used to be ramped, published and cross-checked as 2 mA; a 10 s ramp used to run as 30 s. */
/* @verifies REQ-FWHUB-78#b,f */
static void test_tdcs_outside_its_limits_is_refused_and_starts_nothing(void)
{
    np_mod_stim_init(NP_HUB_SLOT_TDCS);
    np_stim_xcheck_clear();
    reset_stubs(); memset(g_chan_ua, 0, sizeof g_chan_ua);

    np_mod_tdcs_params_t t;
    memset(&t, 0, sizeof t);
    t.anode_site = SITE_P3; t.cathode_site = SITE_P4; t.ramp_s = 30U; t.electrode_area_mcm2 = 35000U;

    t.current_ua = 2001U;
    check(np_mod_stim_control(NP_HUB_SLOT_TDCS, &t, sizeof t) == NP_HUB_ERR_INVALID_ARG, "tDCS limit: 2001 uA is refused");
    t.current_ua = 3000U;
    check(np_mod_stim_control(NP_HUB_SLOT_TDCS, &t, sizeof t) == NP_HUB_ERR_INVALID_ARG,
          "tDCS limit: 3 mA is refused, not ramped to 2 mA");
    check(np_mod_stim_tdcs_ramp_up_ms(&t, sizeof t) == 0U,
          "tDCS limit: the runner is told a refused command has no ramp to wait for");

    t.current_ua = 1000U; t.ramp_s = 29U;
    check(np_mod_stim_control(NP_HUB_SLOT_TDCS, &t, sizeof t) == NP_HUB_ERR_INVALID_ARG, "tDCS ramp: 29 s is refused");
    t.ramp_s = 0U;
    check(np_mod_stim_control(NP_HUB_SLOT_TDCS, &t, sizeof t) == NP_HUB_ERR_INVALID_ARG,
          "tDCS ramp: 0 s is refused, not lengthened to 30 s");
    check(np_mod_stim_tdcs_ramp_up_ms(&t, sizeof t) == 0U, "tDCS ramp: and has no ramp to wait for");

    check(g_dc_ramp_calls == 0 && g_enabled_bits == 0U && g_chan_ua[NP_SAFETY_CH_TDCS] == 0U,
          "tDCS limit: no ramp was commanded, no enable requested, no current published to the safety MCU");
    np_ramp_report_t r;
    np_mod_stim_tdcs_ramp(&r);
    check(r.phase == NP_RAMP_NONE && !np_mod_stim_tdcs_pause(),
          "tDCS limit: no ramp is modelled and there is nothing to pause");

    t.current_ua = 2000U; t.ramp_s = 30U;
    check(np_mod_stim_control(NP_HUB_SLOT_TDCS, &t, sizeof t) == NP_HUB_OK &&
          g_dc_target_ua == 2000U && g_dc_ramp_s == 30U && g_chan_ua[NP_SAFETY_CH_TDCS] == 2000U,
          "tDCS limit: exactly 2 mA with exactly a 30 s ramp is accepted, ramped and published as authored");
    check(np_mod_stim_tdcs_ramp_up_ms(&t, sizeof t) == 30000U, "tDCS limit: and its ramp is the 30 s authored");
    (void)np_mod_stim_control(NP_HUB_SLOT_TDCS, NULL, 0U);
}

/* @verifies REQ-FWHUB-78#f */
static void test_a_refused_tdcs_command_leaves_a_running_one_as_it_was(void)
{
    start_tdcs_at_steady(1000U);                  /* 2 mA, 30 s ramp, at steady state */
    reset_stubs();                                /* the published-current spy keeps the driver's 2000 */

    np_mod_tdcs_params_t t;
    memset(&t, 0, sizeof t);
    t.anode_site = SITE_P3; t.cathode_site = SITE_P4; t.current_ua = 2500U; t.ramp_s = 30U; t.electrode_area_mcm2 = 35000U;
    check(np_mod_stim_control(NP_HUB_SLOT_TDCS, &t, sizeof t) == NP_HUB_ERR_INVALID_ARG,
          "tDCS running: a later command above the limit is refused");
    check(g_dc_ramp_calls == 0 && g_disabled_bits == 0U && g_chan_ua[NP_SAFETY_CH_TDCS] == 2000U,
          "tDCS running: no ramp was commanded, the enable is held and the published current is the running one");
    check(np_mod_stim_tdcs_pause() && g_dc_ramp_calls == 1 && g_dc_target_ua == 0U && g_dc_ramp_s == 30U,
          "tDCS running: the running command still ramps down from its own 2 mA on a pause");
    (void)np_mod_stim_control(NP_HUB_SLOT_TDCS, NULL, 0U);
}

/* ── tDCS pause: ramp down at the slope, reverse on an early resume (SWR-SS-05) ─ */

static np_mod_tdcs_params_t tdcs_2ma(void)
{
    np_mod_tdcs_params_t t;
    memset(&t, 0, sizeof t);
    t.anode_site = SITE_P3; t.cathode_site = SITE_P4; t.current_ua = 2000U; t.ramp_s = 30U; t.electrode_area_mcm2 = 35000U;
    return t;
}

static void start_tdcs_at_steady(uint32_t t0)
{
    np_mod_stim_init(NP_HUB_SLOT_TDCS);
    np_stim_xcheck_clear();
    reset_stubs();
    np_mod_tdcs_params_t t = tdcs_2ma();
    np_mod_stim_tick(t0);
    np_mod_stim_control(NP_HUB_SLOT_TDCS, &t, sizeof t);
    np_mod_stim_tick(t0 + 31000U);   /* ramp-up done */
}

/* @verifies SWR-SS-05 */
static void test_tdcs_pause_ramps_down_with_the_enable_held(void)
{
    start_tdcs_at_steady(1000U);
    np_ramp_report_t r;
    np_mod_stim_tdcs_ramp(&r);
    check(r.phase == NP_RAMP_NONE, "tDCS pause: steady is not a ramp");

    reset_stubs();
    check(np_mod_stim_tdcs_pause(), "tDCS pause: a running tDCS ramps down");
    check(g_dc_ramp_calls == 1 && g_dc_target_ua == 0U && g_dc_ramp_s == 30U,
          "tDCS pause: from full level the ramp-down takes the full 30 s, at the slope of the ramp-up");
    check((g_disabled_bits & NP_SAFETY_EN_TDCS) == 0U, "tDCS pause: the enable is not withdrawn while it ramps down");
    check(g_chan_ua[NP_SAFETY_CH_TDCS] == 2000U, "tDCS pause: the published commanded current stays at the target (the strict bound)");

    np_mod_stim_tick(1000U + 31000U + 10000U);
    np_mod_stim_tdcs_ramp(&r);
    check(r.phase == NP_RAMP_DOWN && r.pct == 33U && r.remaining_ms == 20000U, "tDCS pause: the ramp-down reports its percent and time left");

    np_mod_stim_tick(1000U + 31000U + 30000U);
    check((g_disabled_bits & NP_SAFETY_EN_TDCS) != 0U && g_chan_ua[NP_SAFETY_CH_TDCS] == 0U,
          "tDCS pause: the enable is withdrawn when the current reaches zero");
    np_mod_stim_tdcs_ramp(&r);
    check(r.phase == NP_RAMP_NONE, "tDCS pause: and nothing ramps after that");
}

/* @verifies SWR-SS-05 */
static void test_tdcs_pause_part_way_up_ramps_down_from_where_it_got_to(void)
{
    np_mod_stim_init(NP_HUB_SLOT_TDCS);
    reset_stubs();
    np_mod_tdcs_params_t t = tdcs_2ma();
    np_mod_stim_tick(0U);
    np_mod_stim_control(NP_HUB_SLOT_TDCS, &t, sizeof t);
    np_mod_stim_tick(15000U);   /* half way up: 1 mA */
    reset_stubs();
    check(np_mod_stim_tdcs_pause() && g_dc_ramp_s == 15U, "tDCS pause: half way up, the ramp-down takes 15 s");
}

/* @verifies SWR-SS-05 */
static void test_tdcs_resume_during_the_ramp_down_reverses_it(void)
{
    start_tdcs_at_steady(0U);
    np_mod_stim_tick(40000U);
    (void)np_mod_stim_tdcs_pause();
    np_mod_stim_tick(50000U);   /* 10 s down: about 1.33 mA */
    np_mod_tdcs_params_t t = tdcs_2ma();
    check(np_mod_stim_tdcs_ramp_up_ms(&t, sizeof t) == 10000U, "tDCS resume: the plan sees only the distance the ramp-down covered (10 s)");
    reset_stubs();
    check(np_mod_stim_control(NP_HUB_SLOT_TDCS, &t, sizeof t) == NP_HUB_OK, "tDCS resume: the command is accepted");
    check(g_dc_target_ua == 2000U && g_dc_ramp_s == 10U, "tDCS resume: it ramps back up in 10 s, not the full 30 s");
    np_ramp_report_t r;
    np_mod_stim_tdcs_ramp(&r);
    check(r.phase == NP_RAMP_UP && r.remaining_ms == 10000U, "tDCS resume: the ramp reports as a ramp-up with 10 s to go");
    np_mod_stim_tick(60000U);
    np_mod_stim_tdcs_ramp(&r);
    check(r.phase == NP_RAMP_NONE, "tDCS resume: it is steady again after that");
}

/* @verifies SWR-SS-05 */
static void test_tdcs_resume_after_the_ramp_down_ended_is_a_full_ramp_up(void)
{
    start_tdcs_at_steady(0U);
    np_mod_stim_tick(40000U);
    (void)np_mod_stim_tdcs_pause();
    np_mod_stim_tick(80000U);   /* well past the 30 s ramp-down */
    np_mod_tdcs_params_t t = tdcs_2ma();
    check(np_mod_stim_tdcs_ramp_up_ms(&t, sizeof t) == 30000U, "tDCS resume: after the ramp-down ended the plan sees the full 30 s");
    reset_stubs();
    (void)np_mod_stim_control(NP_HUB_SLOT_TDCS, &t, sizeof t);
    check(g_dc_ramp_s == 30U, "tDCS resume: and the hardware ramps for the full 30 s");
}

/* @verifies SWR-SS-05 */
static void test_tdcs_stop_during_the_ramp_down_still_cuts_at_once(void)
{
    start_tdcs_at_steady(0U);
    (void)np_mod_stim_tdcs_pause();
    reset_stubs();
    np_mod_stim_control(NP_HUB_SLOT_TDCS, NULL, 0U);
    check((g_disabled_bits & NP_SAFETY_EN_TDCS) != 0U, "tDCS stop: a stop during the ramp-down withdraws the enable at once");
}

/* ── What the cross-check is told of a tDCS stop (OI-FMEA-09, REQ-FWHUB-41) ──────────────────────────────────────────────
 *
 * A stop withdraws the tDCS enable request in the same call, so the safety MCU takes the line away at its next heartbeat.
 * Until then the channel may still deliver its previous level, so the first snapshot after the stop is bounded by it.
 * After that the bound is the commanded zero: a channel still delivering is a driver the cut did not stop, the stuck-on
 * case of FMEA-M03-02, and NP_STIM_XCHECK_CONSECUTIVE snapshots of it raise the flag.  The cross-check used to be told
 * of a 30 s ramp to zero, which the stop never runs, and held the previous level that long, and into the next session. */

/* @verifies REQ-FWHUB-41 */
static void test_after_a_tdcs_stop_the_bound_is_zero_once_the_line_is_cut(void)
{
    start_tdcs_at_steady(0U);
    check(tdcs_snapshot_that_flags(2000.0f, 31000U, 3U) == 0U, "stop bound: at steady state, 2 mA delivered is within the 2 mA command");
    np_mod_stim_tick(34000U);
    np_mod_stim_control(NP_HUB_SLOT_TDCS, NULL, 0U);
    check(tdcs_snapshot_that_flags(1900.0f, 35000U, 1U + NP_STIM_XCHECK_CONSECUTIVE) == 1U + NP_STIM_XCHECK_CONSECUTIVE,
          "stop bound: 1.9 mA still delivered after a tDCS stop is held for the first snapshot only, then flagged after CONSECUTIVE more");
}

/* @verifies REQ-FWHUB-41 */
static void test_a_stop_during_a_pause_ends_the_ramp_bound_at_the_cut(void)
{
    start_tdcs_at_steady(0U);
    np_mod_stim_tick(40000U);
    (void)np_mod_stim_tdcs_pause();                                  /* a 30 s ramp-down with the enable held */
    check(tdcs_snapshot_that_flags(1900.0f, 41000U, 5U) == 0U,
          "pause bound: through the pause's ramp-down the previous level stays the bound (a pause ramps)");
    np_mod_stim_tick(46000U);
    np_mod_stim_control(NP_HUB_SLOT_TDCS, NULL, 0U);                 /* a stop cuts the ramp-down */
    check(tdcs_snapshot_that_flags(1900.0f, 47000U, 1U + NP_STIM_XCHECK_CONSECUTIVE) == 1U + NP_STIM_XCHECK_CONSECUTIVE,
          "pause bound: a stop during the ramp-down ends its bound at the cut, as a stop from steady state does");
}

/* @verifies REQ-FWHUB-41 */
static void test_no_bound_from_a_stopped_session_carries_into_the_next(void)
{
    start_tdcs_at_steady(0U);
    (void)tdcs_snapshot_that_flags(2000.0f, 31000U, 1U);
    np_mod_stim_tick(32000U);
    np_mod_stim_control(NP_HUB_SLOT_TDCS, NULL, 0U);   /* the runner's shutdown: it takes no snapshot in its wait */
    np_stim_xcheck_reset();                            /* the next session starts, with its clock at 0 */
    check(tdcs_snapshot_that_flags(1900.0f, 0U, NP_STIM_XCHECK_CONSECUTIVE) == NP_STIM_XCHECK_CONSECUTIVE,
          "session: delivery still on when the next session starts is flagged from its first snapshot; no bound carries over");
}

int main(void)
{
    test_detect_is_per_slot();
    test_control_routes_by_slot();
    test_stop_uses_the_right_channel();
    test_channels_hold_independent_state();
    test_param_length_is_exact();
    test_unowned_slot_is_refused();
    test_tdcs_sites_reach_the_hal_anode_first();
    test_bes_sites_reach_the_hal_as_carried();
    test_one_site_twice_is_refused_and_starts_nothing();
    test_tdcs_ramp_downs_keep_the_commands_poles();
    test_driver_feeds_the_cross_check();
    test_bes_above_the_limit_is_refused_and_starts_nothing();
    test_a_refused_bes_command_leaves_a_running_one_as_it_was();
    test_bes_frequency_outside_its_range_is_refused_and_starts_nothing();
    test_tdcs_outside_its_limits_is_refused_and_starts_nothing();
    test_a_refused_tdcs_command_leaves_a_running_one_as_it_was();
    test_tdcs_pause_ramps_down_with_the_enable_held();
    test_tdcs_pause_part_way_up_ramps_down_from_where_it_got_to();
    test_tdcs_resume_during_the_ramp_down_reverses_it();
    test_tdcs_resume_after_the_ramp_down_ended_is_a_full_ramp_up();
    test_tdcs_stop_during_the_ramp_down_still_cuts_at_once();
    test_after_a_tdcs_stop_the_bound_is_zero_once_the_line_is_cut();
    test_a_stop_during_a_pause_ends_the_ramp_bound_at_the_cut();
    test_no_bound_from_a_stopped_session_carries_into_the_next();

    if (g_failures == 0) {
        printf("\nALL TESTS PASSED\n");
        return 0;
    }
    printf("\n%d TEST(S) FAILED\n", g_failures);
    return 1;
}
