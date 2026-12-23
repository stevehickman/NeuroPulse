/*
 * NeurOne Hub Control — Audio Driver Host Tests
 * Document: NP-FW-HUB-001 §8.5, NP-HW-AUDIO-001 REQ-AUDIO-19 / REQ-AUDIO-18 (OI-SIMFW-19)
 *
 * Two behaviours of np_mod_audio.c found by the firmware-in-the-loop simulator
 * (NP-SIM-FW-001 §16):
 *   1. REQ-AUDIO-19: level_half_db is the ABSOLUTE level, dB SPL x 2, with a ceiling of 85 dB SPL
 *      (170).  The driver once passed 200 straight to the planar drivers and the bone transducer.
 *      A command above the ceiling is refused (NP_HUB_ERR_INVALID_ARG) before any state changes or output is
 *      commanded, and a running command is left as it was.
 *   2. REQ-AUDIO-18: EEG-adaptive mode retunes the BINAURAL beat to the dominant EEG frequency (NP-FW-HUB-001 §8.5).
 *      np_mod_audio_set_eeg_dominant_freq() (np_mod_audio_set_eeg_band() until 2026-11-20, a band picking a fixed beat)
 *      re-applied binaural whatever the mode, so an
 *      isochronic or noise session became binaural, and an "off" command started a
 *      binaural tone.  Only a running binaural command is retuned.
 *
 * Audio carries no safety-MCU enable (NP_SAFETY_EN_AUDIO = 0, REQ-AUDIO-09); this is a
 * Class B driver fix and no Class C file is touched.  No FreeRTOS, no hardware.
 */

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "np_hub_types.h"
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

/* ── Driver under test (no per-module header; registry idiom) ────────────────── */

np_hub_status_t np_mod_audio_init(uint8_t slot);
np_hub_status_t np_mod_audio_control(uint8_t slot, const void *params, uint16_t len);
void            np_mod_audio_set_eeg_dominant_freq(uint32_t freq_mhz);

/* ── Doubles: what the driver asked the output stage to do ───────────────────── */

typedef struct {
    int      binaural_calls, iso_calls, noise_calls, stop_calls, bone_set_calls, bone_stop_calls;
    uint16_t carrier_hz;
    uint32_t beat_mhz;
    np_audio_pulse_shape_t shape;
    uint8_t  planar_vol, bone_vol, max_vol_seen;
} audio_log_t;

static audio_log_t g;

static void note_vol(uint8_t v) { if (v > g.max_vol_seen) { g.max_vol_seen = v; } }

np_hub_status_t np_mod_audio_hal_codec_init(void) { return NP_HUB_OK; }
void np_mod_audio_hal_set_binaural(uint16_t carrier_hz, uint32_t beat_mhz, uint8_t level_half_db)
{
    g.binaural_calls++; g.carrier_hz = carrier_hz; g.beat_mhz = beat_mhz; g.planar_vol = level_half_db;
    note_vol(level_half_db);
}
void np_mod_audio_hal_set_isochronic(uint16_t carrier_hz, uint32_t rate_mhz, const np_audio_pulse_shape_t *shape,
                                     uint8_t level_half_db)
{
    g.iso_calls++; g.carrier_hz = carrier_hz; g.beat_mhz = rate_mhz; g.shape = *shape; g.planar_vol = level_half_db;
    note_vol(level_half_db);
}
void np_mod_audio_hal_set_noise(uint8_t type, uint8_t level_half_db)
{
    (void)type; g.noise_calls++; g.planar_vol = level_half_db; note_vol(level_half_db);
}
void np_mod_audio_hal_stop_planar(void) { g.stop_calls++; }
void np_mod_audio_hal_bone_set(uint16_t freq_hz, uint8_t level_half_db)
{
    (void)freq_hz; g.bone_set_calls++; g.bone_vol = level_half_db; note_vol(level_half_db);
}
void  np_mod_audio_hal_bone_stop(void) { g.bone_stop_calls++; }
float np_mod_audio_hal_mesh_impedance(void) { return 0.0f; }

/* ── Helpers ──────────────────────────────────────────────────────────────────── */

static void reset(void)
{
    memset(&g, 0, sizeof(g));
    (void)np_mod_audio_init(NP_HUB_SLOT_AUDIO);
}

/* A pulse shape for the tests that are about something else.  These figures are TEST INPUTS, not product values: no
 * duty, ramp or curve has a source (OI-AUDIOHW-18). */
static void give_shape(np_mod_audio_params_t *p)
{
    p->shape_duty_ppm = 500000U;
    p->shape_curve = NP_AUDIO_SHAPE_CURVE_RAISED_COSINE;
    p->shape_ramp_unit = NP_AUDIO_SHAPE_RAMP_US;
    p->shape_ramp = 2000U;
}

static np_hub_status_t cmd(uint8_t mode, uint8_t level, uint8_t bone, uint8_t adaptive)
{
    np_mod_audio_params_t p;
    memset(&p, 0, sizeof(p));
    p.mode = mode;
    p.carrier_hz = 440U;
    p.beat_mhz = 6000U;
    p.level_half_db = level;
    p.bone_conduct_en = bone;
    p.eeg_adaptive = adaptive;
    if (mode == NP_AUDIO_MODE_ISOCHRONIC) { give_shape(&p); }
    return np_mod_audio_control(NP_HUB_SLOT_AUDIO, &p, (uint16_t)sizeof(p));
}

/* ── REQ-AUDIO-19: the ceiling ────────────────────────────────────────────────────── */

/* @verifies REQ-AUDIO-19#b */
static void test_a_level_above_the_ceiling_reaches_no_transducer(void)
{
    static const uint8_t OVER[] = { 171U, 200U, 255U };
    for (unsigned i = 0; i < sizeof(OVER); i++) {
        for (uint8_t mode = NP_AUDIO_MODE_BINAURAL; mode <= NP_AUDIO_MODE_OFF; mode++) {
            reset();
            np_hub_status_t r = cmd(mode, OVER[i], 1U, 0U);
            check(r == NP_HUB_ERR_INVALID_ARG, "a level above 85 dB SPL is refused with INVALID_ARG");
            check(g.binaural_calls + g.iso_calls + g.noise_calls + g.bone_set_calls == 0 &&
                  g.max_vol_seen == 0U,
                  "a level above 85 dB SPL reaches neither the planar drivers nor the bone transducer");
        }
    }
}

/* @verifies REQ-AUDIO-19#b */
static void test_a_refused_level_leaves_a_running_command_as_it_was(void)
{
    reset();
    check(cmd(NP_AUDIO_MODE_BINAURAL, 40U, 1U, 1U) == NP_HUB_OK, "a valid command starts");
    int stops = g.stop_calls;
    check(cmd(NP_AUDIO_MODE_ISOCHRONIC, 200U, 0U, 0U) == NP_HUB_ERR_INVALID_ARG, "an over-range command is refused");
    check(g.stop_calls == stops && g.bone_stop_calls == 0 && g.iso_calls == 0,
          "the refusal stops nothing and starts nothing");
    np_mod_audio_set_eeg_dominant_freq(10000U);
    check(g.binaural_calls == 2 && g.planar_vol == 40U && g.beat_mhz == 10000U,
          "the earlier binaural command is still the running one, adaptive and at its own volume");
}

/* @verifies REQ-AUDIO-19#b */
static void test_the_range_edges_still_play(void)
{
    reset();
    check(cmd(NP_AUDIO_MODE_BINAURAL, 170U, 1U, 0U) == NP_HUB_OK && g.planar_vol == 170U && g.bone_vol == 170U,
          "exactly 85 dB SPL plays on both paths");
    reset();
    check(cmd(NP_AUDIO_MODE_PINK_NOISE, 0U, 1U, 0U) == NP_HUB_OK && g.noise_calls == 1 && g.planar_vol == 0U,
          "0 is accepted and passed on as 0");
    reset();
    check(cmd(NP_AUDIO_MODE_BROWN_NOISE, 55U, 0U, 0U) == NP_HUB_OK && g.planar_vol == 55U, "a mid-range value is passed unchanged");
}

/* ── REQ-AUDIO-18: the dominant-frequency update ────────────────────────────────────────────── */

/* @verifies REQ-AUDIO-18 */
static void test_a_frequency_update_does_not_turn_another_mode_into_binaural(void)
{
    for (uint8_t mode = NP_AUDIO_MODE_ISOCHRONIC; mode <= NP_AUDIO_MODE_OFF; mode++) {
        reset();
        check(cmd(mode, 30U, 0U, 1U) == NP_HUB_OK, "a non-binaural adaptive command starts");
        int before = g.binaural_calls;
        np_mod_audio_set_eeg_dominant_freq(10000U);
        check(g.binaural_calls == before, "a frequency update starts no binaural tone under a non-binaural mode");
    }
}

/* @verifies REQ-AUDIO-18 */
static void test_a_frequency_update_still_retunes_a_binaural_session(void)
{
    reset();
    check(cmd(NP_AUDIO_MODE_BINAURAL, 30U, 0U, 1U) == NP_HUB_OK && g.binaural_calls == 1, "a binaural adaptive command starts");
    np_mod_audio_set_eeg_dominant_freq(10000U);
    check(g.binaural_calls == 2 && g.beat_mhz == 10000U && g.carrier_hz == 440U && g.planar_vol == 30U,
          "a 10 Hz dominant frequency retunes the beat to 10 Hz at the commanded carrier and volume");
    np_mod_audio_set_eeg_dominant_freq(40000U);
    check(g.beat_mhz == 40000U, "a 40 Hz dominant frequency retunes it to 40 Hz");
    np_mod_audio_set_eeg_dominant_freq(7830U);
    check(g.binaural_calls == 4 && g.beat_mhz == 7830U, "the beat is the frequency itself, not a band's preset: 7.83 Hz stays 7.83 Hz");
    int calls = g.binaural_calls;
    np_mod_audio_set_eeg_dominant_freq(0U);
    check(g.binaural_calls == calls, "0 cannot be a beat and changes nothing");
    np_mod_audio_set_eeg_dominant_freq(600000U);
    check(g.binaural_calls == calls && g.beat_mhz == 7830U,
          "a beat that would put carrier plus beat above 1,000 Hz is refused (REQ-AUDIO-25) and the beat stays as it was");
    reset();
    (void)cmd(NP_AUDIO_MODE_BINAURAL, 30U, 0U, 0U);
    np_mod_audio_set_eeg_dominant_freq(10000U);
    check(g.binaural_calls == 1, "a command without adaptive ignores frequency updates");
}

/* @verifies REQ-AUDIO-18 */
static void test_a_frequency_update_after_a_stop_plays_nothing(void)
{
    reset();
    (void)cmd(NP_AUDIO_MODE_BINAURAL, 30U, 0U, 1U);
    (void)np_mod_audio_control(NP_HUB_SLOT_AUDIO, NULL, 0U);
    int before = g.binaural_calls;
    np_mod_audio_set_eeg_dominant_freq(10000U);
    check(g.binaural_calls == before, "no tone after a stop");
}

/* ── REQ-AUDIO-27: an isochronic rate of 0 ──────────────────────────────────────────────────── */

/* @verifies REQ-AUDIO-27 */
static void test_an_isochronic_rate_of_zero_is_refused_but_a_binaural_beat_of_zero_plays(void)
{
    np_mod_audio_params_t p;
    memset(&p, 0, sizeof(p));
    p.carrier_hz = 440U;
    p.level_half_db = 40U;

    reset();
    p.mode = NP_AUDIO_MODE_ISOCHRONIC;
    p.beat_mhz = 0U;
    give_shape(&p);
    check(np_mod_audio_control(NP_HUB_SLOT_AUDIO, &p, (uint16_t)sizeof(p)) == NP_HUB_ERR_INVALID_ARG,
          "an isochronic command with a rate of 0 is refused");
    check(g.binaural_calls + g.iso_calls + g.noise_calls + g.bone_set_calls == 0, "and reaches no driver");

    reset();
    check(cmd(NP_AUDIO_MODE_BINAURAL, 40U, 0U, 0U) == NP_HUB_OK, "a running command starts");
    p.mode = NP_AUDIO_MODE_ISOCHRONIC;
    give_shape(&p);
    check(np_mod_audio_control(NP_HUB_SLOT_AUDIO, &p, (uint16_t)sizeof(p)) == NP_HUB_ERR_INVALID_ARG && g.iso_calls == 0,
          "a refused isochronic command leaves the running one as it was");

    reset();
    p.beat_mhz = 1U;
    give_shape(&p);
    p.shape_ramp = 0U;   /* at 1 mHz even 2 ms of ramp is not half the on-time of a 1000 s period; 0 is a hard edge */
    check(np_mod_audio_control(NP_HUB_SLOT_AUDIO, &p, (uint16_t)sizeof(p)) == NP_HUB_OK && g.iso_calls == 1,
          "the smallest nonzero rate plays");


    reset();
    p.mode = NP_AUDIO_MODE_BINAURAL;
    p.beat_mhz = 0U;
    p.shape_duty_ppm = 0U; p.shape_curve = 0U; p.shape_ramp_unit = 0U; p.shape_ramp = 0U;   /* a binaural command states no shape */
    check(np_mod_audio_control(NP_HUB_SLOT_AUDIO, &p, (uint16_t)sizeof(p)) == NP_HUB_OK && g.binaural_calls == 1,
          "a binaural beat of 0 plays");
}

/* @verifies REQ-AUDIO-30 */
static void test_the_pulse_shape_reaches_the_output_stage_and_a_bad_one_is_refused(void)
{
    np_mod_audio_params_t p;
    memset(&p, 0, sizeof(p));
    p.mode = NP_AUDIO_MODE_ISOCHRONIC; p.carrier_hz = 440U; p.beat_mhz = 40000U; p.level_half_db = 40U;   /* 40 Hz: a 25 ms period */
    p.shape_duty_ppm = 500000U; p.shape_curve = NP_AUDIO_SHAPE_CURVE_LINEAR; p.shape_ramp_unit = NP_AUDIO_SHAPE_RAMP_US;
    p.shape_ramp = 6250U;    /* exactly half the 12.5 ms on-time */
    reset();
    check(np_mod_audio_control(NP_HUB_SLOT_AUDIO, &p, (uint16_t)sizeof(p)) == NP_HUB_OK && g.iso_calls == 1 &&
          g.shape.duty_ppm == 500000U && g.shape.curve == NP_AUDIO_SHAPE_CURVE_LINEAR &&
          g.shape.ramp_unit == NP_AUDIO_SHAPE_RAMP_US && g.shape.ramp == 6250U,
          "the shape reaches the HAL as stated, a ramp of exactly half the on-time included");

    np_mod_audio_params_t bad;
    reset();
    bad = p; bad.shape_duty_ppm = 0U;
    check(np_mod_audio_control(NP_HUB_SLOT_AUDIO, &bad, (uint16_t)sizeof(bad)) == NP_HUB_ERR_INVALID_ARG, "no duty is refused");
    bad = p; bad.shape_duty_ppm = 1000001U;
    check(np_mod_audio_control(NP_HUB_SLOT_AUDIO, &bad, (uint16_t)sizeof(bad)) == NP_HUB_ERR_INVALID_ARG, "a duty over 100 % is refused");
    bad = p; bad.shape_curve = 0U;
    check(np_mod_audio_control(NP_HUB_SLOT_AUDIO, &bad, (uint16_t)sizeof(bad)) == NP_HUB_ERR_INVALID_ARG, "no curve is refused");
    bad = p; bad.shape_curve = 3U;
    check(np_mod_audio_control(NP_HUB_SLOT_AUDIO, &bad, (uint16_t)sizeof(bad)) == NP_HUB_ERR_INVALID_ARG, "an unknown curve is refused");
    bad = p; bad.shape_ramp_unit = 2U;
    check(np_mod_audio_control(NP_HUB_SLOT_AUDIO, &bad, (uint16_t)sizeof(bad)) == NP_HUB_ERR_INVALID_ARG, "an unknown ramp unit is refused");
    bad = p; bad.shape_ramp = 6251U;
    check(np_mod_audio_control(NP_HUB_SLOT_AUDIO, &bad, (uint16_t)sizeof(bad)) == NP_HUB_ERR_INVALID_ARG, "a ramp over half the on-time is refused, not shortened");
    bad = p; bad.shape_ramp_unit = NP_AUDIO_SHAPE_RAMP_PPM; bad.shape_ramp = 250000U;
    check(np_mod_audio_control(NP_HUB_SLOT_AUDIO, &bad, (uint16_t)sizeof(bad)) == NP_HUB_OK, "a ramp of half the duty, in ppm of the period, plays");
    bad.shape_ramp = 250001U;
    check(np_mod_audio_control(NP_HUB_SLOT_AUDIO, &bad, (uint16_t)sizeof(bad)) == NP_HUB_ERR_INVALID_ARG, "one ppm more is refused");
    check(g.iso_calls == 1, "of the commands since the reset only the one that plays reached the output stage");

    reset();
    memset(&bad, 0, sizeof(bad));
    bad.mode = NP_AUDIO_MODE_BINAURAL; bad.carrier_hz = 440U; bad.beat_mhz = 10000U; bad.level_half_db = 40U; bad.shape_duty_ppm = 500000U;
    check(np_mod_audio_control(NP_HUB_SLOT_AUDIO, &bad, (uint16_t)sizeof(bad)) == NP_HUB_ERR_INVALID_ARG,
          "a pulse shape in a binaural command is refused, because nothing reads it");
}

/* @verifies REQ-AUDIO-28 */
static void test_an_isochronic_command_reaches_the_output_stage_with_its_carrier_and_its_rate(void)
{
    np_mod_audio_params_t p;
    memset(&p, 0, sizeof(p));
    p.mode = NP_AUDIO_MODE_ISOCHRONIC;
    p.carrier_hz = 440U;
    p.beat_mhz = 40000U;
    p.level_half_db = 40U;
    give_shape(&p);
    reset();
    check(np_mod_audio_control(NP_HUB_SLOT_AUDIO, &p, (uint16_t)sizeof(p)) == NP_HUB_OK && g.iso_calls == 1 &&
          g.carrier_hz == 440U && g.beat_mhz == 40000U,
          "an isochronic command reaches the output stage with its carrier and its pulse rate");
}

int main(void)
{
    test_a_level_above_the_ceiling_reaches_no_transducer();
    test_a_refused_level_leaves_a_running_command_as_it_was();
    test_the_range_edges_still_play();
    test_a_frequency_update_does_not_turn_another_mode_into_binaural();
    test_a_frequency_update_still_retunes_a_binaural_session();
    test_a_frequency_update_after_a_stop_plays_nothing();
    test_an_isochronic_rate_of_zero_is_refused_but_a_binaural_beat_of_zero_plays();
    test_an_isochronic_command_reaches_the_output_stage_with_its_carrier_and_its_rate();
    test_the_pulse_shape_reaches_the_output_stage_and_a_bad_one_is_refused();
    printf("%s (%d failures)\n", g_failures == 0 ? "ALL PASS" : "FAILED", g_failures);
    return g_failures == 0 ? 0 : 1;
}
