/*
 * NeurOne Hub Control — Audio Driver
 * Document: NP-FW-HUB-001 Rev 1 §8.5
 *
 * Controls:
 *   - Over-ear planar magnetic driver (binaural beats, isochronic tones, noise)
 *   - Mastoid bone conduction piezoelectric (breathing cue, sync audio)
 * Both driven from the hub's I2S audio codec via SAI peripheral.
 *
 * EEG-adaptive mode: when eeg_adaptive=1, the beat frequency of a binaural command is retuned to the
 * dominant EEG FREQUENCY, which the EEG layer posts via np_mod_audio_set_eeg_dominant_freq().  A frequency
 * band (delta, theta, alpha, ...) is a label for a range, used for analysis and display; it never picks the
 * beat (the principal, 2026-11-20).
 *
 * Level.  Every level is an ABSOLUTE sound pressure level in dB SPL at the ear (level_half_db, 0.5 dB
 * steps), never a percentage, so the same command means the same sound on any driver.  The HAL owns the
 * per-component calibration from that level to its drive.  A level above NP_AUDIO_MAX_LEVEL_HALF_DB
 * (85 dB SPL) is refused before anything changes (NP-HW-AUDIO-001 REQ-AUDIO-19).
 *
 * HAL stubs:
 *   OI-AUDIO-01: np_mod_audio_hal_codec_init()
 *   OI-AUDIO-02: np_mod_audio_hal_set_binaural(carrier_hz, beat_mhz, level_half_db)
 *   OI-AUDIO-03: np_mod_audio_hal_set_isochronic(carrier_hz, rate_mhz, shape, level_half_db)
 *   OI-AUDIO-04: np_mod_audio_hal_set_noise(type, level_half_db)  — NP_AUDIO_NOISE_PINK or _BROWN
 *   OI-AUDIO-05: np_mod_audio_hal_stop_planar()
 *   OI-AUDIO-06: np_mod_audio_hal_bone_set(freq_hz, level_half_db) — bone conduction
 *   OI-AUDIO-07: np_mod_audio_hal_bone_stop()
 *   OI-AUDIO-08: np_mod_audio_hal_mesh_impedance() → float ohm (fouling detect)
 */

#include "np_hub_types.h"
#include "np_module_registry.h"
#include "np_cmd_limits.h"
#include <string.h>

#include "np_sw02_platform_hal.h"

/* ── State ───────────────────────────────────────────────────────────────────── */

typedef struct {
    uint8_t  mode;
    uint16_t carrier_hz;
    uint32_t beat_mhz;
    uint8_t  level_half_db;
    bool     bone_on;
    bool     eeg_adaptive;
    bool     active;
} np_mod_audio_state_t;

static np_mod_audio_state_t s_state;

/* ── EEG dominant-frequency update (called from the EEG path) ───────────────── */

void np_mod_audio_set_eeg_dominant_freq(uint32_t freq_mhz)
{
    if (!s_state.active || !s_state.eeg_adaptive) { return; }
    /* NP-FW-HUB-001 §8.5: EEG-adaptive mode retunes the BINAURAL beat.  Only a running binaural command
     * is retuned; an isochronic, noise or off command is left as commanded (OI-SIMFW-19,
     * REQ-AUDIO-18). */
    if (s_state.mode != NP_AUDIO_MODE_BINAURAL) { return; }
    /* A frequency that cannot be a beat (0) or that would put carrier plus beat above the planar tone bound
     * (REQ-AUDIO-25) is refused, and the beat stays what it was; it is never reduced to fit. */
    if (freq_mhz == 0U ||
        ((uint64_t)s_state.carrier_hz * 1000ULL + (uint64_t)freq_mhz) > ((uint64_t)NP_AUDIO_MAX_TONE_HZ * 1000ULL)) {
        return;
    }
    s_state.beat_mhz = freq_mhz;
    np_mod_audio_hal_set_binaural(s_state.carrier_hz, s_state.beat_mhz,
                                   s_state.level_half_db);
}

/* ── Detect ──────────────────────────────────────────────────────────────────── */

np_hub_status_t np_mod_audio_detect(uint8_t slot, np_hub_mod_type_t *type_out)
{
    (void)slot;
    /* Audio codec is fixed silicon — always present. */
    *type_out = NP_MOD_AUDIO;
    return NP_HUB_OK;
}

/* ── Init ────────────────────────────────────────────────────────────────────── */

np_hub_status_t np_mod_audio_init(uint8_t slot)
{
    (void)slot;
    memset(&s_state, 0, sizeof(s_state));
    return np_mod_audio_hal_codec_init();
}

/* ── Control ─────────────────────────────────────────────────────────────────── */

np_hub_status_t np_mod_audio_control(uint8_t slot, const void *params, uint16_t len)
{
    (void)slot;

    /* Stop */
    if (params == NULL || len == 0U) {
        np_mod_audio_hal_stop_planar();
        if (s_state.bone_on) {
            np_mod_audio_hal_bone_stop();
            s_state.bone_on = false;
        }
        s_state.active = false;
        return NP_HUB_OK;
    }

    if (len < sizeof(np_mod_audio_params_t)) {
        return NP_HUB_ERR_INVALID_ARG;
    }

    const np_mod_audio_params_t *p = (const np_mod_audio_params_t *)params;

    /* The level is absolute (dB SPL x 2), and above the 85 dB SPL ceiling it is outside the contract: refuse
     * before any state changes or any output is commanded, so neither the planar drivers nor the bone
     * transducer receive it and a running command is left as it was (REQ-AUDIO-19).  The same check refuses a
     * planar tone above NP_AUDIO_MAX_TONE_HZ (REQ-AUDIO-25).  Refused, not clamped:
     * a clamped command plays something other than what was authored. */
    if (np_cmd_limits_check(NP_MOD_AUDIO, params, len) != NP_HUB_OK) {   /* the predicate the load-time check runs */
        return NP_HUB_ERR_INVALID_ARG;
    }

    /* An isochronic command with a rate of 0 is no pulse at all, so it is refused as the validator and the compiler
     * refuse it (the principal, 2026-11-24, OI-NPPS-AUDIO-01; REQ-AUDIO-27), before any state changes or output.  A
     * binaural beat of 0 is a steady tone and plays. */
    if (p->mode == NP_AUDIO_MODE_ISOCHRONIC && p->beat_mhz == 0U) {
        return NP_HUB_ERR_INVALID_ARG;
    }

    s_state.mode         = p->mode;
    s_state.carrier_hz   = p->carrier_hz;
    s_state.beat_mhz     = p->beat_mhz;
    s_state.level_half_db      = p->level_half_db;
    s_state.eeg_adaptive = (p->eeg_adaptive != 0U);

    switch (p->mode) {
    case NP_AUDIO_MODE_BINAURAL:
        np_mod_audio_hal_set_binaural(p->carrier_hz, p->beat_mhz, p->level_half_db);
        break;
    case NP_AUDIO_MODE_ISOCHRONIC:
    {
        const np_audio_pulse_shape_t shape = { .duty_ppm = p->shape_duty_ppm, .curve = p->shape_curve,
                                               .ramp_unit = p->shape_ramp_unit, .ramp = p->shape_ramp };
        np_mod_audio_hal_set_isochronic(p->carrier_hz, p->beat_mhz, &shape, p->level_half_db);
    }
        break;
    case NP_AUDIO_MODE_PINK_NOISE:
        np_mod_audio_hal_set_noise(NP_AUDIO_NOISE_PINK, p->level_half_db);
        break;
    case NP_AUDIO_MODE_BROWN_NOISE:
        np_mod_audio_hal_set_noise(NP_AUDIO_NOISE_BROWN, p->level_half_db);
        break;
    default:
        np_mod_audio_hal_stop_planar();
        break;
    }

    if (p->bone_conduct_en) {
        /* Bone conduction at carrier frequency for breathing pacer / sync cue */
        np_mod_audio_hal_bone_set(p->carrier_hz, p->level_half_db);
        s_state.bone_on = true;
    } else if (s_state.bone_on) {
        np_mod_audio_hal_bone_stop();
        s_state.bone_on = false;
    }

    s_state.active = true;
    return NP_HUB_OK;
}

/* ── Telemetry ───────────────────────────────────────────────────────────────── */

np_hub_status_t np_mod_audio_telemetry(uint8_t slot, np_telem_record_t *out)
{
    (void)slot;
    if (out == NULL) { return NP_HUB_ERR_INVALID_ARG; }
    /* Audio telemetry: mesh impedance (fouling/RF shielding) written to SHDR
     * by the session log in response to an out-of-range impedance reading.
     * No user-biology content in audio telemetry. */
    float mesh_ohm = np_mod_audio_hal_mesh_impedance();
    (void)mesh_ohm; /* Threshold comparison and SHDR log handled by session_log. */

    /* We return OK with no data — audio has no UHDR per-tick record. */
    out->mod_type = NP_MOD_AUDIO;
    out->slot     = NP_HUB_SLOT_AUDIO;
    return NP_HUB_OK;
}

/* ── Shutdown ────────────────────────────────────────────────────────────────── */

np_hub_status_t np_mod_audio_shutdown(uint8_t slot)
{
    return np_mod_audio_control(slot, NULL, 0U);
}
