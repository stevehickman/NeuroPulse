/*
 * NeurOne Hub Control Program — Safety MCU SPI Interface
 * Document: NP-FW-HUB-001 Rev 1 §7
 *
 * Two SPI frame types (hub is always SPI master):
 *
 *   Extended heartbeat (42 bytes, every 200ms):
 *     np_safety_spi_heartbeat() → np_safety_hal_spi_transfer(len=42)
 *     Hub sends np_safety_tx_ext_frame_t (magic + enables + channel_count +
 *     checksum + current_ua[14] + ext_checksum); MCU simultaneously sends back
 *     the 8-byte MCU reply frame; hub reads the first 8 bytes and discards the
 *     rest (30 SPI-slave zero bytes).
 *     OI-CHARGE-01 CLOSED — frame carries current_ua[14] enabling charge monitor.
 *
 *   Session signature command (134 bytes, once per session before enables):
 *     np_safety_spi_send_session_sig() → np_safety_hal_spi_transfer(len=134)
 *     Hub sends this BEFORE the heartbeat that first requests a non-zero
 *     enable mask.  It names the signer (the paired app's protocol key the
 *     hub verified the protocol with, OI-FWHUB-49), so the MCU checks the
 *     signature against that key in its own enrolled list.  Safety MCU reply
 *     during the 134-byte transfer is discarded by the hub; definitive result
 *     is NP_SAFETY_STATUS_SIG_PENDING bit in the subsequent heartbeat reply
 *     (cleared = verified, still set = rejected).
 *
 *   Protocol-key command (40 bytes, between sessions, OI-FWHUB-49):
 *     np_safety_spi_send_proto_key() → np_safety_hal_spi_transfer(len=40)
 *     ENROL, REMOVE or CLEAR one key in the MCU's own protocol-key list; the
 *     outcome is the key report in a later heartbeat reply
 *     (np_safety_spi_get_key_report).
 *
 * HAL stub OI-SAF-01: np_safety_hal_spi_transfer(tx, rx, len)
 *   Full-duplex SPI3 transfer; chip-select managed by HAL.
 *   STM32G071 is SPI slave, i.MX RT1062 is SPI master.
 *   len = NP_SAFETY_RX_EXT_FRAME_LEN (66) for heartbeat;
 *   len = NP_SAFETY_CMD_FRAME_LEN (134) for sig command;
 *   len = NP_SAFETY_PROTO_KEY_FRAME_LEN (40) for the protocol-key command.
 *
 * OI-SW01-M07-01 CLOSED.
 * OI-CHARGE-01   CLOSED.
 */

#ifndef NP_SAFETY_SPI_H
#define NP_SAFETY_SPI_H

#include "np_hub_types.h"

/* ── session_status byte construction ────────────────────────────────────────── */

/*
 * np_safety_session_status_bits — map the hub session state plus per-frame
 * flags into the heartbeat session_status BIT FLAGS the safety MCU parses.
 *
 * NEVER write an np_session_state_t enum value into session_status directly:
 * NP_SESSION_RUNNING (=3) would assert ACTIVE|CVNS_REENABLE and
 * NP_SESSION_PAUSED (=4) would assert GEOM_REQUIRED.  (This was a live bug —
 * fixed with OI-CVNS-HUB-01.)  Bit 3 (GEOM_REQ_TDCS, OI-CHARGE-04) makes the
 * enum-as-flags failure worse still, not better: NP_SESSION_COMPLETE and
 * anything else with bit 3 set would now gate tDCS off as well.
 *
 * ACTIVE maps from RUNNING, PAUSED, and STOPPING: the MCU resets per-session
 * state (session signature, charge accumulator, impedance checks) on the
 * ACTIVE 0→1 transition, so PAUSED must remain "active" or a pause/resume
 * cycle would zero the charge accumulator mid-session (charge-limit
 * circumvention).  STOPPING remains active through ramp-down; ACTIVE drops
 * when the runner reaches COMPLETE/FAULT/IDLE.
 *
 * Pure and header-inline so it is host-testable without FreeRTOS.
 */
static inline uint8_t np_safety_session_status_bits(np_session_state_t state,
                                                    bool geom_required,
                                                    bool cvns_reenable,
                                                    bool geom_required_tdcs,
                                                    bool geom_required_bes)
{
    uint8_t bits = 0U;
    if (state == NP_SESSION_RUNNING ||
        state == NP_SESSION_PAUSED  ||
        state == NP_SESSION_STOPPING) {
        bits |= (uint8_t)NP_SESSION_STATUS_ACTIVE;
    }
    if (cvns_reenable) {
        bits |= (uint8_t)NP_SESSION_STATUS_CVNS_REENABLE;
    }
    if (geom_required) {
        bits |= (uint8_t)NP_SESSION_STATUS_GEOM_REQUIRED;
    }
    if (geom_required_tdcs) {
        bits |= (uint8_t)NP_SESSION_STATUS_GEOM_REQ_TDCS;
    }
    if (geom_required_bes) {
        bits |= (uint8_t)NP_SESSION_STATUS_GEOM_REQ_BES;
    }
    return bits;
}

/*
 * np_safety_session_status_with_seq — place the 3-bit heartbeat sequence
 * counter in session_status bits 5–7 (NP-FMEA-001 OI-FMEA-12 (a)).  Only the
 * low three bits of seq are used, and the flag bits 0–4 are kept as given.
 * The safety MCU resets its heartbeat watchdog only when this counter makes a
 * forward run, so np_safety_spi_heartbeat() advances it on every frame.
 */
static inline uint8_t np_safety_session_status_with_seq(uint8_t bits, uint8_t seq)
{
    return (uint8_t)((bits & (uint8_t)~NP_SESSION_STATUS_SEQ_MASK) |
                     ((uint8_t)(seq << NP_SESSION_STATUS_SEQ_SHIFT) &
                      (uint8_t)NP_SESSION_STATUS_SEQ_MASK));
}

/* ── API ─────────────────────────────────────────────────────────────────────── */

/*
 * np_safety_spi_init — configure the SPI peripheral and drive GAIN_SEL[0..4]
 * LOW before the zone detection task starts (OI-PBM-HW-01 sequencing).
 * Returns NP_HUB_OK or NP_HUB_ERR_GENERIC on peripheral init failure.
 */
np_hub_status_t np_safety_spi_init(void);

/*
 * np_safety_spi_heartbeat — send one 42-byte extended heartbeat frame and
 * receive the 8-byte safety MCU reply.  Updates the internal granted-enable
 * bitmask and status flags.
 * Called from the dedicated heartbeat task every NP_SAFETY_HEARTBEAT_MS.
 *
 * session_state:         current session state (NP_SESSION_IDLE / NP_SESSION_RUNNING).
 * requested_enable_mask: bitmask of channels the session runner wants enabled.
 * current_ua:            array of commanded current magnitudes in µA per channel
 *                        (commanded from session descriptor, NOT ADC-measured; UHDR-class
 *                        "protocol parameters used", never written to SHDR).
 *                        Must point to at least channel_count entries; may be NULL
 *                        when channel_count == 0 (e.g. no active session).
 * channel_count:         number of valid entries in current_ua (0–NP_SAFETY_MAX_CHANNELS).
 *
 * Returns NP_HUB_OK if the exchange completed and the MCU replied NP_SAFETY_STATUS_OK.
 * Returns NP_HUB_ERR_SAFETY_FAULT if the MCU reported a fault.
 * Returns NP_HUB_ERR_TIMEOUT on SPI timeout (safety MCU unresponsive).
 */
np_hub_status_t np_safety_spi_heartbeat(np_session_state_t  session_state,
                                          uint16_t            requested_enable_mask,
                                          const uint32_t     *current_ua,
                                          uint8_t             channel_count);

/*
 * np_safety_spi_set_geom_required — declare (or clear) that the running session
 * needs an electrode-geometry override (OI-CHARGE-03 fail-safe gate).
 *
 * While set, every heartbeat carries NP_SESSION_STATUS_GEOM_REQUIRED so the
 * safety MCU keeps CLIN_STIM (HD-tDCS) out of granted_mask until it has applied
 * a valid electrode-area command (np_safety_spi_send_channel_limits()).  This
 * makes a lost/delayed area command fail-CLOSED instead of fail-open.
 *
 * The session runner sets this true (before the first CLIN_STIM enable request)
 * for HD-tDCS ring/bilateral montages, and it is cleared on session end/abort
 * (also cleared by np_safety_spi_disable_all()).
 */
void np_safety_spi_set_geom_required(bool required);

/*
 * np_safety_spi_set_geom_required_tdcs — the OI-CHARGE-04 counterpart for the
 * T1 tDCS channel.  While set, every heartbeat carries
 * NP_SESSION_STATUS_GEOM_REQ_TDCS and the safety MCU keeps TDCS out of
 * granted_mask until it has applied a valid electrode-area command for
 * NP_SAFETY_CH_TDCS.
 *
 * Deliberately a SECOND flag rather than a widening of the CLIN_STIM one: the
 * gates are per-channel, so declaring tDCS geometry must not gate off clinical
 * tACS, which shares the CLIN_STIM enable bit and declares no geometry.
 *
 * The session runner sets this true for EVERY session containing a tDCS
 * command — including one whose descriptor declares no area, which is exactly
 * the case that must not run.  Cleared on session end/abort (also cleared by
 * np_safety_spi_disable_all()).
 */
void np_safety_spi_set_geom_required_tdcs(bool required);

/*
 * np_safety_spi_set_geom_required_bes — the OI-MMSOCK-02 counterpart for the
 * BES/tACS channel (NP-FW-MMSOCK-001 §5.3 C-1).  While set, every heartbeat
 * carries NP_SESSION_STATUS_GEOM_REQ_BES and the safety MCU keeps BES_TACS out
 * of granted_mask until it has applied a valid electrode-area command for
 * NP_SAFETY_CH_BES_TACS.  Without it BES/tACS is checked against the 25 cm²
 * fallback, ~24x permissive for a T1-B lattice electrode.
 *
 * Set for EVERY session containing a BES/tACS command, including one that
 * declares no area.  Cleared on session end/abort and by
 * np_safety_spi_disable_all().
 */
void np_safety_spi_set_geom_required_bes(bool required);

/*
 * np_safety_spi_set_cvns_reenable — assert (or clear) the CVNS re-enable bit
 * carried in every heartbeat (OI-CVNS-HUB-01).
 *
 * The heartbeat task mirrors np_cvns_reenable_bit_active() into this flag once
 * per beat — the np_cvns_reenable state machine is the ONLY legitimate source.
 * Cleared by np_safety_spi_disable_all() on session abort/end (fail-safe).
 */
void np_safety_spi_set_cvns_reenable(bool active);

/*
 * np_safety_spi_request_enable — request enable of stimulation channels.
 * The enable is only effective after the next heartbeat grants it.
 * Updates the requested_enable_mask used in subsequent heartbeat frames.
 */
void np_safety_spi_request_enable(uint16_t channel_mask);

/*
 * np_safety_spi_request_disable — clear bits from the requested_enable_mask.
 * Safety MCU will de-assert the corresponding GPIO lines on next heartbeat.
 */
void np_safety_spi_request_disable(uint16_t channel_mask);

/*
 * np_safety_spi_request_disable_from_isr — the same clear, callable from an
 * ISR at or below configMAX_SYSCALL_INTERRUPT_PRIORITY.  The task variant uses
 * taskENTER_CRITICAL, which is illegal in an interrupt.  First caller: the
 * goggle Hall edge (np_mod_visual.c, NP-FW-HUB-001 §8.6, REQ-FWHUB-21).
 * There is deliberately no ISR-side enable: an interrupt may only take
 * stimulation away.
 */
void np_safety_spi_request_disable_from_isr(uint16_t channel_mask);

/*
 * np_safety_spi_disable_all — atomically set requested_enable_mask to 0.
 * Used on session abort or fault.
 */
void np_safety_spi_disable_all(void);

/*
 * np_safety_spi_get_granted_mask — thread-safe read of the last-granted
 * enable bitmask (returned by the safety MCU in the most recent heartbeat).
 */
uint16_t np_safety_spi_get_granted_mask(void);

/*
 * np_safety_spi_get_requested_mask — read the currently-requested enable
 * bitmask (accumulated via request_enable/request_disable).  The heartbeat
 * task transmits THIS mask every beat — transmitting the granted-mask echo
 * would mean new enable requests never reach the safety MCU.
 */
uint16_t np_safety_spi_get_requested_mask(void);

/*
 * np_safety_spi_take_grant_withdrawn — true if, since the last call, a heartbeat
 * reply took away a grant the hub was still requesting (or a corrupt reply
 * zeroed one), and clears the latch.  The cause is not kept: the session runner
 * folds this into the SHDR session-end record's cause-free stopped_early flag
 * (REQ-FWHUB-89 (c)).
 */
bool np_safety_spi_take_grant_withdrawn(void);

/*
 * np_safety_spi_get_status — return the safety MCU status byte from the
 * most recent heartbeat reply.
 */
uint8_t np_safety_spi_get_status(void);

/*
 * np_safety_spi_get_reply_count — the number of well-formed heartbeat replies received since boot (it wraps; compare
 * differences).  The safety MCU stages each reply for the NEXT heartbeat transfer (np_safety_hal.h,
 * np_hal_spi_send_reply), so a reply reflects the frames the MCU had processed one beat earlier.  The session runner
 * counts replies to know when a status it reads was staged after an event it caused (REQ-FWHUB-18, OI-FWHUB-48).
 */
uint32_t np_safety_spi_get_reply_count(void);

/*
 * np_safety_spi_send_session_sig — deliver the signer's key, the session
 * descriptor hash and the Ed25519 signature to the safety MCU via a 134-byte
 * command frame.
 *
 * MUST be called after np_safety_spi_heartbeat() has been called with
 * session_state = NP_SESSION_RUNNING (so the safety MCU has seen the 0→1
 * session_active transition and set NP_SAFETY_STATUS_SIG_PENDING) and BEFORE
 * calling np_safety_spi_request_enable() with any non-zero channel mask.
 *
 * signer: 32-byte Ed25519 public key of the paired app whose protocol key verified the protocol at the hub
 *         (np_session_desc_t.signer_key, OI-FWHUB-49).  The MCU grants only if this key is in its own enrolled list and
 *         the signature verifies against it: the hub names the key, it does not vouch for it.
 * hash:   32-byte SHA-256 of the serialized session descriptor (signed portion).
 * sig:    64-byte Ed25519 signature from the app-signed protocol blob.  The app signs that digest, not the portion
 *         itself, so this one signature verifies at the hub and here (OI-FWHUB-48).
 *
 * Returns NP_HUB_OK if the SPI transfer completed successfully.
 * Returns NP_HUB_ERR_INVALID_ARG, sending nothing, when any pointer is NULL.
 * Returns NP_HUB_ERR_TIMEOUT on SPI transfer failure.
 *
 * The MCU's SIG_PENDING bit confirms acceptance in the SECOND heartbeat reply after this call: the first was staged
 * before the MCU processed the signature frame (np_hal_spi_send_reply stages for the next transfer).  If SIG_PENDING
 * is still set then, the signature was rejected (hub should abort the session and not request enables).  The session
 * runner does this (np_session_runner.c, session_sig_handshake).
 */
np_hub_status_t np_safety_spi_send_session_sig(const uint8_t *signer,
                                                const uint8_t *hash,
                                                const uint8_t *sig);

/*
 * np_safety_spi_send_proto_key — change the safety MCU's own protocol-key list (np_safety_proto_key_cmd_t, OI-FWHUB-49).
 *
 * op:  NP_SAFETY_PROTO_KEY_OP_ENROL   add `key`; the MCU accepts it only while its enrolment window is open, which a
 *                                     physical action it senses itself opens, never the hub (ruling of 2026-12-09)
 *      NP_SAFETY_PROTO_KEY_OP_REMOVE  drop `key`
 *      NP_SAFETY_PROTO_KEY_OP_CLEAR   drop every key; `key` is NULL (or all zero), and is sent as zero
 * key: the 32-byte Ed25519 public key, non-zero for ENROL and REMOVE.
 *
 * Returns NP_HUB_ERR_INVALID_ARG, sending nothing, for an unknown op, a NULL or all-zero key with ENROL or REMOVE, or a
 * non-zero key with CLEAR.  NP_HUB_ERR_TIMEOUT on SPI transfer failure.  NP_HUB_OK means only that the frame went: what
 * the MCU did with it is the key report's last_result, in a heartbeat reply after it processed the frame.
 *
 * No production caller yet (OI-SIMFW-71): pairing stage 2 is not built.  When it is, np_pairing_add's caller sends ENROL
 * with the new entry's protocol key (and REMOVE with the key a re-pairing replaced), np_pairing_remove's caller sends
 * REMOVE, and np_pairing_clear_all's caller sends CLEAR.
 */
np_hub_status_t np_safety_spi_send_proto_key(uint8_t op, const uint8_t *key);

/*
 * np_safety_spi_get_key_report — the safety MCU's protocol-key report (np_safety_key_report_t, OI-FWHUB-49) from the
 * latest heartbeat reply: `flags_out` NP_SAFETY_KEY_FLAG_* (WINDOW_OPEN, TRUSTED), `count_out` the keys it holds,
 * `result_out` the outcome of its last protocol-key command (NP_SAFETY_KEY_RESULT_*).  Any output may be NULL.
 * Returns false, and every output 0, when the last reply carried no valid report: its magic and its additive checksum
 * over bytes [0..3] must hold, and its count must not exceed NP_PROTO_KEY_CAPACITY, so a stale or corrupt report is never
 * read.  Public keys are counted, never reported; nothing here is about a person, and nothing is SHDR.
 */
bool np_safety_spi_get_key_report(uint8_t *flags_out, uint8_t *count_out, uint8_t *result_out);

/*
 * np_safety_spi_get_cvns_impedance — OI-CVNS-HUB-11.  Return the safety MCU's
 * most recent per-electrode cervical VNS impedance (kΩ) from the extended
 * heartbeat reply, for the hub to cross-validate against its own measurement
 * (np_mod_cvns, OI-CVNS-HUB-09).
 *
 * out_kohm:  array of NP_SAFETY_IMP_CVNS_ELECTRODES floats ([0]=left,[1]=right);
 *            filled only when a valid report was received.  May be NULL.
 * valid_out: set true iff the MCU reported a completed measurement (report
 *            magic + checksum + valid flag all good).  May be NULL.
 *
 * Returns the same boolean as *valid_out.  Raw kΩ is UHDR (patient tissue) and
 * must NEVER be written to SHDR — only a divergence flag may be.
 */
bool np_safety_spi_get_cvns_impedance(float out_kohm[], bool *valid_out);

/*
 * np_safety_spi_get_cardiac_report — per-user cardiac scope (principal,
 * 2026-09-22).  The safety MCU's NP_SAFETY_NV_FLAG_* from the latest valid
 * heartbeat reply: USER_BLOCKED (the active user's cervical VNS is withheld)
 * and OUTSTANDING (someone on this device has an outstanding cutoff — the
 * blanket warning).  Returns false, and *flags_out = 0, when no valid report
 * has been received.  UHDR: for the user's own app only, never SHDR.
 */
bool np_safety_spi_get_cardiac_report(uint8_t *flags_out);

/*
 * np_safety_spi_send_active_user — tell the safety MCU which person is using
 * the device (np_safety_user_cmd_t).  The MCU accepts it only between sessions
 * and persists it.  The two reserved tags are refused here.
 */
np_hub_status_t np_safety_spi_send_active_user(uint32_t user_tag);

/*
 * np_safety_spi_send_hr_report — send the hub's own heart-rate estimate to the
 * safety MCU for its ±5 BPM cross-check (np_safety_hr_report_cmd_t, OI-CVNS-14).
 * valid=false sends "no estimate" (hr_x10 and age_ms are then sent as zero).
 * The value is the wearer's heart rate: UHDR, device-internal, never logged.
 *
 * `sens_level` is the owner's cardiac cutoff sensitivity (np_cardiac_sens.h, REQ-CVNS-14): it rides in the word that was
 * reserved, whether or not the heart rate is valid. 0 is the cutoff as validated; a level above NP_SAFETY_CARDIAC_SENS_MAX is
 * sent as 0 (the validated cutoff), never as a lower threshold than the owner asked for.
 */
np_hub_status_t np_safety_spi_send_hr_report(bool valid, uint16_t hr_x10,
                                             uint16_t age_ms, uint8_t sens_level);

/*
 * np_safety_spi_get_tier — the unit's tier as the safety MCU established it
 * from its signed OTP tier identity (OI-UPG-01, REQ-UPG-01/-02):
 * NP_TIER_T1 / NP_TIER_T2, or NP_TIER_UNKNOWN until the first valid report.
 * Consumers treat anything but NP_TIER_T2 as not-T2.  The hub never decides
 * the tier; it only relays the MCU's verdict.
 *
 * np_safety_spi_get_tier_report — the same, plus the MCU's reason code
 * (NP_TIER_REASON_*) and whether it withheld a T2 enable on the last beat.
 * Returns false while the tier is still unknown.  REFUSED is about what the
 * user tried to run: for the user's own app (the F4 message), never SHDR.
 */
uint8_t np_safety_spi_get_tier(void);
bool    np_safety_spi_get_tier_report(uint8_t *reason_out, bool *refused_out);

/*
 * np_safety_spi_get_withhold_report — why the MCU did not grant lines the hub
 * requested (OI-SIMFW-61): `decl_mask_out` and `geom_mask_out` are the
 * NP_SAFETY_EN_* lines for which its waveform-declaration gate's and its
 * electrode-geometry gate's conditions hold; `decl_decided_out` and
 * `geom_decided_out` are the lines among those that no other check the MCU
 * evaluates holds, so the gate alone decides them (a line held by a gate and by
 * something else is in the condition mask and not in the decided mask).  Any
 * output may be NULL.  Returns false (and every mask 0) when the last frame
 * carried no valid report, so a stale cause is never reported.  About device
 * geometry and declarations, not a person; never SHDR.
 */
bool    np_safety_spi_get_withhold_report(uint16_t *decl_mask_out, uint16_t *geom_mask_out,
                                          uint16_t *decl_decided_out, uint16_t *geom_decided_out);

/*
 * np_safety_spi_get_hardware_version — the helmet hardware version (1..15) the
 * safety MCU read from its verified tier record (SWR-HV-06).  The one
 * main-processor function that returns it.  1 until a valid report arrives and
 * whenever the MCU had no verified record (SWR-HV-07); independent of the tier.
 */
uint8_t np_safety_spi_get_hardware_version(void);

/*
 * np_safety_spi_send_channel_limits — deliver per-channel electrode geometry to
 * the safety MCU via a 34-byte command frame (OI-CHARGE-02).
 *
 * The safety MCU converts each area into per-electrode charge limits using its
 * resident density constants — NP_CHARGE_PHASE_LIMIT_UC_CM2 for the per-phase
 * ceiling and NP_CHARGE_DC_LIMIT_MC_CM2 for the per-session one.  This function
 * transmits electrode AREA only — never a pre-computed limit — so both
 * constants stay on the Class C safety MCU.  WHICH of the two applies to a
 * channel is the companion np_safety_spi_send_channel_waveforms() declaration,
 * not anything in this frame.
 *
 * area_mcm2: array of per-channel electrode areas in milli-cm² (1 unit =
 *            0.001 cm²).  Entry n applies to safety channel n (= NP_SAFETY_EN_*
 *            bit position).  A value of 0 leaves that channel's limit at its
 *            session-reset default (25cm² pad → 1000µC).  Areas should be
 *            floored (truncated) so the derived limit never exceeds 40µC/cm².
 * count:     number of valid entries (1–NP_SAFETY_MAX_CHANNELS).
 *
 * MUST be called during session setup, BEFORE requesting enable of any
 * small-electrode channel (notably NP_SAFETY_EN_CLIN_STIM for HD-tDCS).
 *
 * Returns NP_HUB_OK if the SPI transfer completed; NP_HUB_ERR_TIMEOUT on
 * transfer failure; NP_HUB_ERR_INVALID_ARG on a NULL/zero/oversized count.
 */
np_hub_status_t np_safety_spi_send_channel_limits(const uint16_t *area_mcm2,
                                                   uint8_t         count);

/*
 * np_safety_spi_send_channel_waveforms — declare each electrical channel's
 * WAVEFORM CLASS and phase duration to the safety MCU via a 76-byte command
 * frame (OI-CHARGE-05 (b)).
 *
 * The MCU applies a different ceiling to a DC channel (per-session, mC/cm²)
 * than to a charge-balanced one (per-phase, µC/cm²), and cannot tell them
 * apart from current_ua[] alone.  As with the area frame, only the
 * CLASSIFICATION crosses: both density constants stay resident on the Class C
 * MCU and are never transmitted.
 *
 * wave_class: per-channel NP_CHARGE_WAVE_* bits.  Entry n applies to safety
 *             channel n (= NP_SAFETY_EN_* bit position).  0 means "not declared
 *             here" and leaves any existing declaration alone — it does NOT
 *             clear one.  A channel may carry several bits: NP_SAFETY_CH_CLIN_STIM
 *             is shared by HD-tDCS (DC) and clinical tACS (AC).
 * phase_us:   per-channel phase duration µs — half-period for sinusoidal, pulse
 *             width for rectangular biphasic, 0 for pure DC.
 * count:      number of valid entries (1–NP_SAFETY_MAX_CHANNELS).
 *
 * MUST be called during session setup, BEFORE requesting enable of any
 * electrical channel: an electrical channel with no declaration is held OFF by
 * the MCU's fail-closed declaration gate.
 *
 * Returns NP_HUB_OK if the SPI transfer completed; NP_HUB_ERR_TIMEOUT on
 * transfer failure; NP_HUB_ERR_INVALID_ARG on NULL/zero/oversized arguments.
 */
np_hub_status_t np_safety_spi_send_channel_waveforms(const uint8_t  *wave_class,
                                                      const uint32_t *phase_us,
                                                      uint8_t         count);

/*
 * Per-channel COMMANDED current, µA (OI-CHARGE-01 hub half, OI-CHARGE-05 (c)).
 *
 * np_safety_spi_set_channel_current()    publish what a module just commanded
 * np_safety_spi_clear_channel_currents() zero every channel (session teardown)
 * np_safety_spi_get_channel_currents()   snapshot for the heartbeat frame
 *
 * Modality modules call the setter beside the np_safety_spi_request_enable()
 * they already make, and pass 0 beside request_disable, so the published
 * current and the requested enable bit cannot drift apart.  The heartbeat task
 * snapshots the array each beat and puts it in current_ua[], which is what
 * makes the safety MCU's charge monitor run at all.
 *
 * out_ua must have room for NP_SAFETY_MAX_CHANNELS entries.
 *
 * Classification: UHDR-class ("protocol parameters used",
 * data-architecture-detail.md §5.1; OI-PRIV-41 (NP-PRIV-ANALYSIS-004)).  This
 * is the COMMANDED value from the signed session descriptor — never
 * ADC-measured delivered current, which reveals tissue impedance and is also
 * UHDR-class (NP-FW-EMMC-001 §12).  Device-internal; never written to SHDR.
 */
void np_safety_spi_set_channel_current(uint8_t channel, uint32_t current_ua);
void np_safety_spi_clear_channel_currents(void);
void np_safety_spi_get_channel_currents(uint32_t out_ua[]);

/* ── HAL stub ─────────────────────────────────────────────────────────────────── */

/* OI-SAF-01: full-duplex SPI exchange.
 *   len = NP_SAFETY_RX_EXT_FRAME_LEN (66) → extended heartbeat exchange
 *   len = NP_SAFETY_CMD_FRAME_LEN (134)   → session sig command
 *   len = NP_SAFETY_PROTO_KEY_FRAME_LEN (40) → protocol-key command
 * Hub is SPI master; chip-select managed by HAL.                             */
extern np_hub_status_t np_safety_hal_spi_transfer(const uint8_t *tx,
                                                   uint8_t       *rx,
                                                   uint8_t        len);

#endif /* NP_SAFETY_SPI_H */
