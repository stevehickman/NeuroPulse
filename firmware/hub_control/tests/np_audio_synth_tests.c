/*
 * Host tests for np_audio_synth.c (NP-HW-AUDIO-001 REQ-AUDIO-29): a carrier gated at a pulse rate.
 *
 * The figures below are TEST INPUTS, not product values.  The duty cycle, the edge ramp and the sample rate have no
 * stated source (OI-AUDIOHW-14, OI-AUDIOHW-18); each test says what it asserts about them and no more.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "np_audio_synth.h"

static int g_failures;
static void check(int cond, const char *name)
{
    if (cond) { printf("PASS: %s\n", name); } else { printf("FAIL: %s\n", name); g_failures++; }
}

#define SYNTH_TEST_FS 48000U
static np_audio_synth_cfg_t base(void)
{
    np_audio_synth_cfg_t c = { SYNTH_TEST_FS, 440U, 40000U, 500000U, NP_AUDIO_SHAPE_CURVE_RAISED_COSINE, NP_AUDIO_SHAPE_RAMP_US, 2000U, 20000 };
    return c;
}

/* @verifies REQ-AUDIO-29 */
static void test_the_envelope_repeats_at_the_pulse_rate_and_is_silent_between_pulses(void)
{
    np_audio_synth_cfg_t c = base();             /* 40 Hz, 50 % on: 12.5 ms on, 12.5 ms off */
    np_audio_synth_t s;
    check(np_audio_synth_init(&s, &c) == NP_HUB_OK, "a stated configuration is accepted");
    enum { N = SYNTH_TEST_FS };                              /* one second */
    static int16_t buf[N];
    np_audio_synth_render(&s, buf, N);
    /* Count pulses: a pulse starts when a 1 ms window with any signal follows a 1 ms window with none. */
    int pulses = 0, prev = 0;
    long silent_in_off = 0, off_samples = 0;
    const int W = (int)(SYNTH_TEST_FS / 1000U);
    for (uint32_t i = 0; i + W <= N; i += W) {
        int any = 0;
        for (int k = 0; k < W; k++) { if (buf[i + k] != 0) { any = 1; } }
        if (any && !prev) { pulses++; }
        prev = any;
    }
    check(pulses == 40, "one second holds 40 pulses at 40 Hz");
    /* The second half of each period is off (duty 50 %): every sample there is zero. */
    uint32_t period = SYNTH_TEST_FS / 40U;
    for (uint32_t i = 0; i < N; i++) {
        uint32_t pos = i % period;
        if (pos > period / 2U + 2U && pos < period - 2U) { off_samples++; if (buf[i] == 0) { silent_in_off++; } }
    }
    check(off_samples > 0 && silent_in_off == off_samples, "every sample between pulses is zero");
}

/* @verifies REQ-AUDIO-29 */
static void test_the_pulsed_tone_is_the_carrier_and_never_exceeds_the_amplitude(void)
{
    np_audio_synth_cfg_t c = base();
    np_audio_synth_t s;
    (void)np_audio_synth_init(&s, &c);
    enum { N = SYNTH_TEST_FS / 4 };
    static int16_t buf[N];
    np_audio_synth_render(&s, buf, N);
    int peak = 0;
    for (uint32_t i = 0; i < N; i++) { int a = abs(buf[i]); if (a > peak) { peak = a; } }
    check(peak <= 20000 && peak >= 19000, "the peak reaches the stated amplitude and never passes it");
    /* With the gate always open (duty 100 %, a hard edge) one second is the bare carrier: 440 Hz is 880 sign changes. */
    np_audio_synth_cfg_t open_gate = base();
    open_gate.duty_ppm = 1000000U;
    open_gate.ramp = 0U;
    (void)np_audio_synth_init(&s, &open_gate);
    static int16_t one_second[SYNTH_TEST_FS];
    np_audio_synth_render(&s, one_second, SYNTH_TEST_FS);
    int cross = 0;
    for (uint32_t i = 1; i < SYNTH_TEST_FS; i++) { if ((one_second[i - 1] < 0) != (one_second[i] < 0)) { cross++; } }
    check(cross >= 878 && cross <= 882, "with the gate open the tone is the carrier, 440 Hz");
}

/* @verifies REQ-AUDIO-29 */
static void test_a_configuration_that_cannot_be_rendered_is_refused_and_changes_nothing(void)
{
    np_audio_synth_t s;
    memset(&s, 0x5A, sizeof(s));
    np_audio_synth_t before = s;
    np_audio_synth_cfg_t c;
    int ok = 1;
    c = base(); c.sample_rate_hz = 0;       ok &= np_audio_synth_init(&s, &c) == NP_HUB_ERR_INVALID_ARG;
    c = base(); c.carrier_hz = 0;           ok &= np_audio_synth_init(&s, &c) == NP_HUB_ERR_INVALID_ARG;
    c = base(); c.rate_mhz = 0;             ok &= np_audio_synth_init(&s, &c) == NP_HUB_ERR_INVALID_ARG;
    c = base(); c.duty_ppm = 0;        ok &= np_audio_synth_init(&s, &c) == NP_HUB_ERR_INVALID_ARG;
    c = base(); c.duty_ppm = 1000001U;     ok &= np_audio_synth_init(&s, &c) == NP_HUB_ERR_INVALID_ARG;
    c = base(); c.amplitude = 0;            ok &= np_audio_synth_init(&s, &c) == NP_HUB_ERR_INVALID_ARG;
    c = base(); c.carrier_hz = SYNTH_TEST_FS / 2U;     ok &= np_audio_synth_init(&s, &c) == NP_HUB_ERR_INVALID_ARG;   /* Nyquist */
    c = base(); c.rate_mhz = SYNTH_TEST_FS * 500U;     ok &= np_audio_synth_init(&s, &c) == NP_HUB_ERR_INVALID_ARG;
    c = base(); c.ramp = 7000U;          ok &= np_audio_synth_init(&s, &c) == NP_HUB_ERR_INVALID_ARG;   /* > half of 12.5 ms */
    c = base(); c.curve = 0U;               ok &= np_audio_synth_init(&s, &c) == NP_HUB_ERR_INVALID_ARG;   /* no curve is stated */
    c = base(); c.curve = 3U;               ok &= np_audio_synth_init(&s, &c) == NP_HUB_ERR_INVALID_ARG;
    c = base(); c.ramp_unit = 2U;           ok &= np_audio_synth_init(&s, &c) == NP_HUB_ERR_INVALID_ARG;
    c = base(); c.ramp_unit = NP_AUDIO_SHAPE_RAMP_PPM; c.ramp = 250001U; ok &= np_audio_synth_init(&s, &c) == NP_HUB_ERR_INVALID_ARG;   /* > half of 50 % */
    check(ok, "each unrenderable configuration is refused with INVALID_ARG");
    check(memcmp(&s, &before, sizeof(s)) == 0, "a refused configuration leaves the state untouched");
    c = base(); c.ramp = 0;
    check(np_audio_synth_init(&s, &c) == NP_HUB_OK, "a hard edge (ramp 0) is a stated shape and is accepted");
    c = base(); c.duty_ppm = 1000000U; c.ramp = 0;
    check(np_audio_synth_init(&s, &c) == NP_HUB_OK, "a duty of 100 % is a stated shape and is accepted");
}

/* The envelope of a shape at a point of its period: the largest sample over two carrier cycles there, as a share of the
 * amplitude.  The carrier is 1000 Hz at 48 kHz (48 samples a cycle) and the pulse rate 1 Hz, so the envelope moves by less
 * than 0.4 % over the 96-sample window and the carrier's peak inside it is the envelope. */
static float peak_envelope(const np_audio_synth_cfg_t *c, float at_period_fraction, int *refused)
{
    np_audio_synth_t s;
    if (np_audio_synth_init(&s, c) != NP_HUB_OK) { *refused = 1; return 0.0f; }
    enum { N = 48000 };
    static int16_t buf[N];
    np_audio_synth_render(&s, buf, N);                 /* one second: one whole period at 1 Hz */
    const uint32_t centre = (uint32_t)(at_period_fraction * (float)N);
    float peak = 0.0f;
    for (uint32_t i = centre; i < centre + 96U && i < N; i++) {
        float v = fabsf((float)buf[i]) / (float)c->amplitude;
        if (v > peak) { peak = v; }
    }
    return peak;
}

/* @verifies REQ-AUDIO-30 */
static void test_the_shipped_shapes_render_their_waveforms(void)
{
    int refused = 0;
    np_audio_synth_cfg_t sine = { SYNTH_TEST_FS, 1000U, 1000U, 1000000U, NP_AUDIO_SHAPE_CURVE_RAISED_COSINE, NP_AUDIO_SHAPE_RAMP_PPM, 500000U, 20000 };
    np_audio_synth_cfg_t tri  = sine;
    tri.curve = NP_AUDIO_SHAPE_CURVE_LINEAR;
    np_audio_synth_cfg_t sq   = { SYNTH_TEST_FS, 1000U, 1000U, 500000U, NP_AUDIO_SHAPE_CURVE_RAISED_COSINE, NP_AUDIO_SHAPE_RAMP_US, 0U, 20000 };

    /* Sine wave: (1 - cos 2 pi t) / 2.  A quarter of the way it is 0.5; halfway it is 1; three quarters it is 0.5 again. */
    float q = peak_envelope(&sine, 0.25f, &refused), h = peak_envelope(&sine, 0.50f, &refused), t3 = peak_envelope(&sine, 0.75f, &refused);
    check(!refused, "the sine wave shape is accepted");
    check(q > 0.45f && q < 0.55f, "sine wave: half level a quarter of the way through a period");
    check(h > 0.97f && h <= 1.001f, "sine wave: full level halfway");
    check(t3 > 0.45f && t3 < 0.55f, "sine wave: half level three quarters of the way");

    /* Triangle wave: a straight rise to half the period and a straight fall: 0.5 at a quarter, 1 at half. */
    q = peak_envelope(&tri, 0.25f, &refused); h = peak_envelope(&tri, 0.50f, &refused);
    float lo = peak_envelope(&tri, 0.10f, &refused);
    check(q > 0.45f && q < 0.55f && h > 0.97f, "triangle wave: half at a quarter, full at half");
    check(lo > 0.15f && lo < 0.25f, "triangle wave: a straight line, 0.2 a fifth of the way up (a raised cosine would be 0.095)");

    /* Square wave: full on for the first half and off for the second, with no ramp. */
    float on = peak_envelope(&sq, 0.25f, &refused), off = peak_envelope(&sq, 0.75f, &refused);
    check(on > 0.97f && off < 0.001f, "square wave: fully on for half the period and fully off for the other half");
}

/* @verifies REQ-AUDIO-29 */
static void test_rendering_is_continuous_across_calls(void)
{
    np_audio_synth_cfg_t c = base();
    np_audio_synth_t a, b;
    (void)np_audio_synth_init(&a, &c);
    (void)np_audio_synth_init(&b, &c);
    enum { N = 4800 };
    static int16_t whole[N], parts[N];
    np_audio_synth_render(&a, whole, N);
    np_audio_synth_render(&b, parts, 1000);
    np_audio_synth_render(&b, parts + 1000, 3800);
    check(memcmp(whole, parts, sizeof(whole)) == 0, "two renders in a row equal one render of the same length");
}

int main(void)
{
    test_the_envelope_repeats_at_the_pulse_rate_and_is_silent_between_pulses();
    test_the_pulsed_tone_is_the_carrier_and_never_exceeds_the_amplitude();
    test_a_configuration_that_cannot_be_rendered_is_refused_and_changes_nothing();
    test_rendering_is_continuous_across_calls();
    test_the_shipped_shapes_render_their_waveforms();
    printf("%s (%d failures)\n", g_failures == 0 ? "ALL PASS" : "FAILED", g_failures);
    return g_failures == 0 ? 0 : 1;
}
