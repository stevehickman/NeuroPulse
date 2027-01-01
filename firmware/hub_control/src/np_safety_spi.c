/*
 * NeurOne Hub Control Program — Safety MCU SPI Heartbeat Implementation
 * Document: NP-FW-HUB-001 Rev 1 §7
 */

#include "np_safety_spi.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>

/* ── Internal state ───────────────────────────────────────────────────────────── */

static volatile uint16_t s_requested_mask = 0U;
static volatile uint16_t s_granted_mask   = 0U;
static volatile uint8_t  s_mcu_status     = NP_SAFETY_STATUS_OK;
/* Set when the safety MCU takes away a grant the hub still requests: a channel
 * that was enabled stops without the hub having asked.  Whatever the cause
 * (cardiac, contact, charge ceiling, tier, a bad reply), the latch is the same
 * one bit, so it says that a channel stopped and never why (REQ-FWHUB-89 (c);
 * the principal's ruling on OI-PRIV-22 (NP-PRIV-ANALYSIS-004), 2026-11-23).
 * Read and cleared by np_safety_spi_take_grant_withdrawn().                  */
static volatile bool     s_grant_withdrawn = false;
/* OI-CHARGE-03: set true by the session runner while a small-electrode modality
 * (HD-tDCS ring/bilateral) is in the session.  Every heartbeat then carries
 * NP_SESSION_STATUS_GEOM_REQUIRED so the safety MCU keeps CLIN_STIM blocked
 * until it has applied the electrode-area command (fail-safe).              */
static volatile bool     s_geom_required  = false;
/* OI-CHARGE-04: independent of s_geom_required — see np_safety_spi.h. */
static volatile bool     s_geom_required_tdcs = false;
/* OI-MMSOCK-02: independent of both — see np_safety_spi.h. */
static volatile bool     s_geom_required_bes = false;
/* OI-CVNS-HUB-01: mirrored from np_cvns_reenable_bit_active() by the heartbeat
 * task each beat.  True only while the re-enable state machine is ASSERTING
 * (all three gates passed).  Every heartbeat then carries
 * NP_SESSION_STATUS_CVNS_REENABLE so the safety MCU clears its cardiac latch. */
static volatile bool     s_cvns_reenable  = false;

/* OI-CVNS-HUB-11: latest per-electrode CVNS impedance reported by the safety MCU
 * in the spare bytes of the heartbeat reply window.  Consumed by the CVNS module
 * (via np_safety_spi_get_cvns_impedance → the heartbeat task's publish) to
 * cross-validate against the hub's own per-electrode measurement.  Raw kΩ is
 * UHDR and is NEVER written to SHDR — only a divergence flag is.               */
static volatile float    s_cvns_imp_kohm[NP_SAFETY_IMP_CVNS_ELECTRODES];
static volatile bool     s_cvns_imp_valid = false;

/* Cardiac-status report (np_safety_nv_report_t, per-user cardiac scope).
 * UHDR — for the user's own app only, never forwarded to SHDR. */
static volatile uint8_t  s_nv_flags = 0U;
static volatile bool     s_nv_valid = false;

/* Tier-identity report (np_safety_tier_report_t, OI-UPG-01).  The tier is set
 * once at manufacture and cannot change within a power cycle, so the last
 * VALID value is kept across a corrupt frame; it starts, and stays until the
 * first valid report, at NP_TIER_UNKNOWN.  The REFUSED flag is per-beat and
 * is dropped on any frame that does not carry a valid report.  REFUSED is
 * about what someone tried to run — never forwarded to SHDR. */
static volatile uint8_t  s_tier         = NP_TIER_UNKNOWN;
static volatile uint8_t  s_tier_reason  = NP_TIER_REASON_OK;
static volatile bool     s_tier_refused = false;
static volatile uint8_t  s_hw_version   = NP_HW_VERSION_DEFAULT; /* SWR-HV-07 */

/* Withhold report (np_safety_withhold_report_t, OI-SIMFW-61): which requested
 * lines the MCU's declaration gate and geometry gate cleared on the last beat.
 * Per beat: a frame that does not carry a valid report drops it to invalid, so
 * a stale cause is never shown.  About device geometry and declarations, not a
 * person; never written to SHDR. */
static volatile uint16_t s_withhold_decl  = 0U;
static volatile uint16_t s_withhold_geom  = 0U;
static volatile uint16_t s_withhold_decl_decided = 0U;
static volatile uint16_t s_withhold_geom_decided = 0U;
static volatile bool     s_withhold_valid = false;

/* Protocol-key report (np_safety_key_report_t, OI-FWHUB-49): the MCU's key list,
 * per beat like the withhold report: a frame that does not carry a valid report
 * drops it to invalid.  Public keys are counted, never reported; never SHDR. */
static volatile uint8_t  s_key_flags  = 0U;
static volatile uint8_t  s_key_count  = 0U;
static volatile uint8_t  s_key_result = 0U;
static volatile bool     s_key_valid  = false;

/* ── Per-channel commanded current (OI-CHARGE-01 hub half, OI-CHARGE-05 (c)) ──
 *
 * Published by the modality modules as they apply each command, consumed by the
 * heartbeat task one beat later.  This indirection is what closes OI-CHARGE-01:
 * until 2026-09-15 np_hub_control_main.c passed current_ua = NULL because the
 * heartbeat task had no way to learn what the session runner had commanded —
 * they are separate FreeRTOS tasks — so the safety MCU's accumulate loop never
 * ran and the charge interlock enforced nothing.
 *
 * The shape deliberately mirrors s_requested_mask: modules already call
 * np_safety_spi_request_enable() beside every command they apply, and the
 * current publish sits in the same place, so the two cannot drift apart.
 *
 * COMMANDED, not delivered — what the signed descriptor asked for, never an ADC
 * measurement.  Both are UHDR-class: the commanded value is "protocol
 * parameters used" (data-architecture-detail.md §5.1).  It goes to the safety
 * MCU only and is never written to SHDR (OI-PRIV-41 (NP-PRIV-ANALYSIS-004)).
 */
static volatile uint32_t s_channel_ua[NP_SAFETY_MAX_CHANNELS];   /* 32 bits: no commanded current is cut off (OI-UINT16-01) */

/* Heartbeat sequence counter (NP-FMEA-001 OI-FMEA-12 (a), FMEA-M02-03),
 * carried in session_status bits 5–7.  Advanced on every heartbeat built,
 * whether or not its transfer succeeds, so a retry is never a repeat. */
static uint8_t s_beat_seq = 0U;
/* Well-formed heartbeat replies received since boot, so a caller can tell a reply staged after an event from one staged
 * before it (np_safety_spi_get_reply_count; REQ-FWHUB-18, OI-FWHUB-48).  Wraps; callers compare differences. */
static volatile uint32_t s_reply_count = 0U;

/* s_requested_mask is protected by the FreeRTOS task-level critical section
 * (taskENTER_CRITICAL / taskEXIT_CRITICAL).  These functions are called from
 * task context only — never from an ISR — so the task variants are correct.
 * The one exception is np_safety_spi_request_disable_from_isr(), which takes
 * the _FROM_ISR critical section.  The task section masks the same kernel-aware
 * interrupts, so a task read-modify-write cannot interleave with the ISR's. */

/* ── Checksum ─────────────────────────────────────────────────────────────────── */

static uint16_t compute_checksum(const uint8_t *buf, size_t len)
{
    uint16_t sum = 0U;
    for (size_t i = 0U; i < len; i++) {
        sum += buf[i];
    }
    return sum;
}

/* ── Public API ───────────────────────────────────────────────────────────────── */

np_hub_status_t np_safety_spi_init(void)
{
    /* OI-SAF-01: platform SPI peripheral initialization placeholder.
     * The real implementation configures the STM32N657 SPI (LPSPI3 on the RT1062):
     *   - CPOL=0, CPHA=0, 8-bit, MSB first
     *   - Clock ≤ 10 MHz
     *   - GPIO_B0_04..08 driven LOW (GAIN_SEL[0..4], OI-PBM-HW-01)
     */
    s_requested_mask = 0U;
    s_granted_mask   = 0U;
    s_mcu_status     = NP_SAFETY_STATUS_OK;
    s_grant_withdrawn = false;
    s_geom_required  = false;
    s_geom_required_tdcs = false;
    s_geom_required_bes  = false;
    s_cvns_reenable  = false;
    s_cvns_imp_valid = false;
    s_tier           = NP_TIER_UNKNOWN;
    s_tier_reason    = NP_TIER_REASON_OK;
    s_tier_refused   = false;
    s_hw_version     = NP_HW_VERSION_DEFAULT;   /* SWR-HV-07: no report yet reads as 1 */
    s_key_valid      = false;
    s_key_flags      = 0U;
    s_key_count      = 0U;
    s_key_result     = 0U;
    for (uint8_t e = 0U; e < NP_SAFETY_IMP_CVNS_ELECTRODES; e++) {
        s_cvns_imp_kohm[e] = 0.0f;
    }
    return NP_HUB_OK;
}

/*
 * parse_cvns_impedance_report — OI-CVNS-HUB-11.  Extract the safety MCU's
 * per-electrode CVNS impedance from the spare bytes of the 42-byte heartbeat
 * receive buffer.  Validates the report magic, checksum, and valid flag; on a
 * good report stores per-electrode kΩ and sets s_cvns_imp_valid, otherwise
 * clears s_cvns_imp_valid (so a corrupt/absent report never cross-validates).
 */
static void parse_cvns_impedance_report(const uint8_t *rx_raw)
{
    np_safety_imp_report_t rep;
    uint16_t sum = 0U;
    const uint8_t *b = (const uint8_t *)&rep;
    uint8_t i;

    memcpy(&rep, rx_raw + NP_SAFETY_IMP_REPORT_OFFSET, sizeof(rep));

    if (rep.magic != NP_SAFETY_IMP_REPORT_MAGIC ||
        (rep.flags & NP_SAFETY_IMP_FLAG_CVNS_VALID) == 0U) {
        s_cvns_imp_valid = false;
        return;
    }
    for (i = 0U; i < (NP_SAFETY_IMP_REPORT_LEN - 2U); i++) {
        sum += b[i];
    }
    if (sum != rep.checksum) {
        s_cvns_imp_valid = false;
        return;
    }
    for (i = 0U; i < NP_SAFETY_IMP_CVNS_ELECTRODES; i++) {
        s_cvns_imp_kohm[i] = (float)rep.cvns_kohm_x100[i] / 100.0f;
    }
    s_cvns_imp_valid = true;
}

/*
 * parse_nv_report — the safety MCU's cardiac-status flags (np_safety_nv_report_t)
 * from window bytes [20..23].  Magic + checksum validated; a bad report leaves
 * s_nv_valid false, so the app shows nothing rather than a guess.
 */
static void parse_nv_report(const uint8_t *rx_raw)
{
    np_safety_nv_report_t rep;
    memcpy(&rep, rx_raw + NP_SAFETY_NV_REPORT_OFFSET, sizeof(rep));
    if ((rep.magic != NP_SAFETY_NV_REPORT_MAGIC) ||
        (rep.checksum != (uint16_t)((uint16_t)rep.magic + (uint16_t)rep.flags))) {
        s_nv_valid = false;
        return;
    }
    s_nv_flags = rep.flags;
    s_nv_valid = true;
}

/*
 * parse_tier_report — the safety MCU's tier-identity report
 * (np_safety_tier_report_t) from window bytes [24..30].  Magic, checksum and
 * tier code validated; a bad report leaves the last valid tier in place and
 * clears REFUSED.
 */
static void parse_tier_report(const uint8_t *rx_raw)
{
    np_safety_tier_report_t rep;
    memcpy(&rep, rx_raw + NP_SAFETY_TIER_REPORT_OFFSET, sizeof(rep));
    if ((rep.magic != NP_SAFETY_TIER_REPORT_MAGIC) ||
        (rep.checksum != (uint16_t)((uint16_t)rep.magic + (uint16_t)rep.tier +
                                    (uint16_t)rep.flags + (uint16_t)rep.reason +
                                    (uint16_t)rep.hw_version)) ||
        ((rep.tier != NP_TIER_T1) && (rep.tier != NP_TIER_T2)) ||
        (rep.hw_version == 0U) || (rep.hw_version > 15U)) {
        s_tier_refused = false;
        return;
    }
    s_tier         = rep.tier;
    s_tier_reason  = rep.reason;
    s_hw_version   = rep.hw_version;
    s_tier_refused = (rep.flags & NP_SAFETY_TIER_FLAG_REFUSED) != 0U;
}

/*
 * parse_withhold_report — the safety MCU's withhold report
 * (np_safety_withhold_report_t) from window bytes [27..37].  Magic and the
 * additive checksum of bytes [0..8] are validated; a bad report marks the
 * withhold report invalid for this beat and leaves nothing stale behind.
 */
static void parse_withhold_report(const uint8_t *rx_raw)
{
    np_safety_withhold_report_t rep;
    memcpy(&rep, rx_raw + NP_SAFETY_WITHHOLD_REPORT_OFFSET, sizeof(rep));
    const uint16_t sum = (uint16_t)((uint16_t)rep.magic +
                                    (uint16_t)(rep.decl_mask & 0xFFU)    + (uint16_t)(rep.decl_mask >> 8) +
                                    (uint16_t)(rep.geom_mask & 0xFFU)    + (uint16_t)(rep.geom_mask >> 8) +
                                    (uint16_t)(rep.decl_decided & 0xFFU) + (uint16_t)(rep.decl_decided >> 8) +
                                    (uint16_t)(rep.geom_decided & 0xFFU) + (uint16_t)(rep.geom_decided >> 8));
    /* A decided line is by definition a condition line: a report that names a
     * decided line its condition mask does not hold is inconsistent, so invalid. */
    const bool consistent = ((rep.decl_decided & (uint16_t)~rep.decl_mask) == 0U) &&
                            ((rep.geom_decided & (uint16_t)~rep.geom_mask) == 0U);
    if ((rep.magic != NP_SAFETY_WITHHOLD_REPORT_MAGIC) || (rep.checksum != sum) || !consistent) {
        s_withhold_valid = false;
        s_withhold_decl  = 0U;
        s_withhold_geom  = 0U;
        s_withhold_decl_decided = 0U;
        s_withhold_geom_decided = 0U;
        return;
    }
    s_withhold_decl  = rep.decl_mask;
    s_withhold_geom  = rep.geom_mask;
    s_withhold_decl_decided = rep.decl_decided;
    s_withhold_geom_decided = rep.geom_decided;
    s_withhold_valid = true;
}

static void key_report_invalid(void)
{
    s_key_valid  = false;
    s_key_flags  = 0U;
    s_key_count  = 0U;
    s_key_result = 0U;
}

/*
 * parse_key_report — the safety MCU's protocol-key report (np_safety_key_report_t,
 * OI-FWHUB-49) from window bytes [42..47].  Magic and the additive checksum of
 * bytes [0..3] are validated, and a count above the list's capacity is
 * inconsistent; a bad report marks it invalid for this beat.
 */
static void parse_key_report(const uint8_t *rx_raw)
{
    np_safety_key_report_t rep;
    memcpy(&rep, rx_raw + NP_SAFETY_KEY_REPORT_OFFSET, sizeof(rep));
    const uint16_t sum = compute_checksum((const uint8_t *)&rep, NP_SAFETY_KEY_REPORT_LEN - 2U);
    if ((rep.magic != NP_SAFETY_KEY_REPORT_MAGIC) || (rep.checksum != sum) ||
        (rep.count > NP_PROTO_KEY_CAPACITY)) {
        key_report_invalid();
        return;
    }
    s_key_flags  = rep.flags;
    s_key_count  = rep.count;
    s_key_result = rep.last_result;
    s_key_valid  = true;
}

np_hub_status_t np_safety_spi_heartbeat(np_session_state_t  session_state,
                                          uint16_t            requested_enable_mask,
                                          const uint32_t     *current_ua,
                                          uint8_t             channel_count)
{
    /* Extended 66-byte frame (hub→MCU).  MCU simultaneously sends back 8 bytes
     * of reply; hub receives NP_SAFETY_RX_EXT_FRAME_LEN bytes total, of which
     * the first sizeof(np_safety_rx_frame_t) (8) are meaningful MCU reply.    */
    np_safety_tx_ext_frame_t tx;
    uint8_t                  rx_raw[NP_SAFETY_RX_EXT_FRAME_LEN];
    np_safety_rx_frame_t     mcu_reply;
    np_hub_status_t          rc;
    uint8_t                  ch;

    memset(&tx,      0, sizeof(tx));
    memset(rx_raw,   0, sizeof(rx_raw));

    /* ── Build base fields (bytes 0–5) ──────────────────────────────────── */
    tx.magic[0]      = NP_SAFETY_BEAT_MAGIC_0;
    tx.magic[1]      = NP_SAFETY_BEAT_MAGIC_1;
    /* session_status is a BIT FLAGS byte, built by the pure helper — never the
     * raw np_session_state_t enum (RUNNING=3 would spuriously assert
     * CVNS_REENABLE; PAUSED=4 would assert GEOM_REQUIRED).  OI-CHARGE-03 and
     * OI-CVNS-HUB-01 flags are advertised EVERY frame so a single lost
     * heartbeat can neither disarm the geometry gate nor drop the re-enable.
     * Set BEFORE the base checksum (which covers bytes [0..5]).             */
    tx.session_status = np_safety_session_status_bits(session_state,
                                                      s_geom_required,
                                                      s_cvns_reenable,
                                                      s_geom_required_tdcs,
                                                      s_geom_required_bes);
    tx.session_status = np_safety_session_status_with_seq(tx.session_status,
                                                           s_beat_seq);
    s_beat_seq = (uint8_t)((s_beat_seq + 1U) & (NP_HEARTBEAT_SEQ_MODULUS - 1U));
    tx.enable_lo     = (uint8_t)(requested_enable_mask & 0xFFU);
    tx.enable_hi     = (uint8_t)((requested_enable_mask >> 8) & 0xFFU);

    /* channel_count caps at NP_SAFETY_MAX_CHANNELS (14) */
    tx.channel_count = (channel_count <= NP_SAFETY_MAX_CHANNELS)
                         ? channel_count
                         : (uint8_t)NP_SAFETY_MAX_CHANNELS;

    /* Base checksum: bytes [0..5] */
    tx.checksum = compute_checksum((const uint8_t *)&tx, 6U);

    /* ── Build current_ua array (bytes 8–63) ────────────────────────────── */
    /* current_ua[] carries COMMANDED current from the session descriptor.
     * UHDR-class ("protocol parameters used", data-architecture-detail.md
     * §5.1), device-internal, never written to SHDR.  NOT ADC-measured actual
     * current (also UHDR — tissue impedance; NP-FW-EMMC-001 §12).          */
    if (current_ua != NULL) {
        for (ch = 0U; ch < tx.channel_count; ch++) {
            tx.current_ua[ch] = current_ua[ch];
        }
    }

    /* Ext checksum: bytes [8..63] (current_ua[14] only) */
    tx.ext_checksum = compute_checksum(
        (const uint8_t *)&tx + 8U,
        (size_t)NP_SAFETY_MAX_CHANNELS * sizeof(uint32_t));

    /* ── Transfer ────────────────────────────────────────────────────────── */
    rc = np_safety_hal_spi_transfer((const uint8_t *)&tx,
                                    rx_raw,
                                    NP_SAFETY_RX_EXT_FRAME_LEN);
    if (rc != NP_HUB_OK) {
        return NP_HUB_ERR_TIMEOUT;
    }

    /* Extract the first 8 bytes (meaningful MCU reply) */
    memcpy(&mcu_reply, rx_raw, sizeof(mcu_reply));

    /* Verify reply checksum — if bad, treat as safety fault.
     * Zero s_granted_mask so callers do not act on a stale grant.          */
    uint16_t expected = compute_checksum((const uint8_t *)&mcu_reply, 6U);
    if (mcu_reply.checksum != expected) {
        if ((s_granted_mask & s_requested_mask) != 0U) {
            s_grant_withdrawn = true;   /* a granted, still-requested channel loses its grant */
        }
        s_granted_mask   = 0U;
        s_mcu_status     = NP_SAFETY_STATUS_FAULT;
        s_cvns_imp_valid = false;   /* OI-CVNS-HUB-11: distrust a corrupt frame's tail */
        s_nv_valid       = false;
        s_tier_refused   = false;   /* tier itself is kept: it cannot change */
        key_report_invalid();       /* OI-FWHUB-49: nothing read from a corrupt frame */
        return NP_HUB_ERR_SAFETY_FAULT;
    }

    /* OI-CVNS-HUB-11: the base reply is good — parse the per-electrode CVNS
     * impedance report the MCU clocks out in the spare window bytes [8..19]
     * (independently magic + checksum validated inside). */
    parse_cvns_impedance_report(rx_raw);
    parse_nv_report(rx_raw);
    parse_tier_report(rx_raw);
    parse_withhold_report(rx_raw);
    parse_key_report(rx_raw);

    const uint16_t new_granted = (uint16_t)((uint16_t)mcu_reply.granted_lo |
                                            ((uint16_t)mcu_reply.granted_hi << 8));
    if ((s_granted_mask & s_requested_mask & (uint16_t)~new_granted) != 0U) {
        s_grant_withdrawn = true;       /* the MCU withdrew a grant the hub still requests */
    }
    s_granted_mask = new_granted;
    s_mcu_status   = mcu_reply.status;
    s_reply_count++;

    if (mcu_reply.status & (NP_SAFETY_STATUS_FAULT | NP_SAFETY_STATUS_CUTOFF)) {
        return NP_HUB_ERR_SAFETY_FAULT;
    }

    return NP_HUB_OK;
}

uint32_t np_safety_spi_get_reply_count(void)
{
    return s_reply_count;
}

np_hub_status_t np_safety_spi_send_session_sig(const uint8_t *signer,
                                                const uint8_t *hash,
                                                const uint8_t *sig)
{
    np_safety_sig_cmd_t cmd;
    /* rx_dummy: discard the MCU's concurrent transmission during the cmd frame.
     * The definitive result is the SIG_PENDING bit in the next heartbeat reply. */
    uint8_t rx_dummy[NP_SAFETY_CMD_FRAME_LEN];

    if ((signer == NULL) || (hash == NULL) || (sig == NULL)) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    memset(&cmd, 0, sizeof(cmd));
    cmd.cmd_magic[0] = NP_SAFETY_CMD_MAGIC_0;
    cmd.cmd_magic[1] = NP_SAFETY_CMD_MAGIC_1;
    cmd.cmd_type     = NP_SAFETY_CMD_SESSION_SIG;
    cmd.reserved     = 0U;
    memcpy(cmd.signer_key,   signer, NP_ED25519_PUBKEY_SIZE);   /* OI-FWHUB-49: which enrolled key signed */
    memcpy(cmd.session_hash, hash, NP_SESSION_HASH_LEN);
    memcpy(cmd.session_sig,  sig,  NP_ED25519_SIG_SIZE);
    cmd.checksum = compute_checksum((const uint8_t *)&cmd,
                                    NP_SAFETY_CMD_FRAME_LEN - 2U);

    np_hub_status_t rc = np_safety_hal_spi_transfer((const uint8_t *)&cmd,
                                                    rx_dummy,
                                                    NP_SAFETY_CMD_FRAME_LEN);
    if (rc != NP_HUB_OK) {
        return NP_HUB_ERR_TIMEOUT;
    }

    return NP_HUB_OK;
}

np_hub_status_t np_safety_spi_send_channel_limits(const uint16_t *area_mcm2,
                                                   uint8_t         count)
{
    np_safety_chan_limit_cmd_t cmd;
    /* rx_dummy: discard the MCU's concurrent transmission during the cmd frame. */
    uint8_t rx_dummy[NP_SAFETY_CHAN_LIMIT_FRAME_LEN];
    uint8_t ch;

    if (area_mcm2 == NULL || count == 0U || count > NP_SAFETY_MAX_CHANNELS) {
        return NP_HUB_ERR_INVALID_ARG;
    }

    memset(&cmd, 0, sizeof(cmd));
    cmd.cmd_magic[0] = NP_SAFETY_CMD_MAGIC_0;
    cmd.cmd_magic[1] = NP_SAFETY_CMD_MAGIC_1;
    cmd.cmd_type     = NP_SAFETY_CMD_CHAN_LIMIT;
    cmd.reserved     = 0U;
    for (ch = 0U; ch < count; ch++) {
        cmd.area_mcm2[ch] = area_mcm2[ch];
    }
    /* Remaining entries stay 0 (memset) → "keep default" on the MCU. */
    cmd.checksum = compute_checksum((const uint8_t *)&cmd,
                                    NP_SAFETY_CHAN_LIMIT_FRAME_LEN - 2U);

    np_hub_status_t rc = np_safety_hal_spi_transfer((const uint8_t *)&cmd,
                                                    rx_dummy,
                                                    NP_SAFETY_CHAN_LIMIT_FRAME_LEN);
    if (rc != NP_HUB_OK) {
        return NP_HUB_ERR_TIMEOUT;
    }

    return NP_HUB_OK;
}

np_hub_status_t np_safety_spi_send_channel_waveforms(const uint8_t  *wave_class,
                                                      const uint32_t *phase_us,
                                                      uint8_t         count)
{
    np_safety_chan_wave_cmd_t cmd;
    /* rx_dummy: discard the MCU's concurrent transmission during the cmd frame. */
    uint8_t rx_dummy[NP_SAFETY_CHAN_WAVE_FRAME_LEN];
    uint8_t ch;

    if (wave_class == NULL || phase_us == NULL ||
        count == 0U || count > NP_SAFETY_MAX_CHANNELS) {
        return NP_HUB_ERR_INVALID_ARG;
    }

    memset(&cmd, 0, sizeof(cmd));
    cmd.cmd_magic[0] = NP_SAFETY_CMD_MAGIC_0;
    cmd.cmd_magic[1] = NP_SAFETY_CMD_MAGIC_1;
    cmd.cmd_type     = NP_SAFETY_CMD_CHAN_WAVE;
    cmd.reserved     = 0U;
    for (ch = 0U; ch < count; ch++) {
        cmd.wave_class[ch] = wave_class[ch];
        cmd.phase_us[ch]   = phase_us[ch];
    }
    /* Remaining entries stay 0 (memset) → "not declared in this frame" on the
     * MCU, which leaves any existing declaration alone rather than clearing it. */
    cmd.checksum = compute_checksum((const uint8_t *)&cmd,
                                    NP_SAFETY_CHAN_WAVE_FRAME_LEN - 2U);

    np_hub_status_t rc = np_safety_hal_spi_transfer((const uint8_t *)&cmd,
                                                    rx_dummy,
                                                    NP_SAFETY_CHAN_WAVE_FRAME_LEN);
    if (rc != NP_HUB_OK) {
        return NP_HUB_ERR_TIMEOUT;
    }

    return NP_HUB_OK;
}

void np_safety_spi_set_channel_current(uint8_t channel, uint32_t current_ua)
{
    if (channel >= NP_SAFETY_MAX_CHANNELS) {
        return;
    }
    taskENTER_CRITICAL();
    s_channel_ua[channel] = current_ua;
    taskEXIT_CRITICAL();
}

void np_safety_spi_clear_channel_currents(void)
{
    uint8_t ch;
    taskENTER_CRITICAL();
    for (ch = 0U; ch < NP_SAFETY_MAX_CHANNELS; ch++) {
        s_channel_ua[ch] = 0U;
    }
    taskEXIT_CRITICAL();
}

void np_safety_spi_get_channel_currents(uint32_t out_ua[])
{
    uint8_t ch;
    if (out_ua == NULL) {
        return;
    }
    taskENTER_CRITICAL();
    for (ch = 0U; ch < NP_SAFETY_MAX_CHANNELS; ch++) {
        out_ua[ch] = s_channel_ua[ch];
    }
    taskEXIT_CRITICAL();
}

void np_safety_spi_set_geom_required(bool required)
{
    taskENTER_CRITICAL();
    s_geom_required = required;
    taskEXIT_CRITICAL();
}

void np_safety_spi_set_geom_required_tdcs(bool required)
{
    taskENTER_CRITICAL();
    s_geom_required_tdcs = required;
    taskEXIT_CRITICAL();
}

void np_safety_spi_set_geom_required_bes(bool required)
{
    taskENTER_CRITICAL();
    s_geom_required_bes = required;
    taskEXIT_CRITICAL();
}

void np_safety_spi_set_cvns_reenable(bool active)
{
    taskENTER_CRITICAL();
    s_cvns_reenable = active;
    taskEXIT_CRITICAL();
}

void np_safety_spi_request_enable(uint16_t channel_mask)
{
    taskENTER_CRITICAL();
    s_requested_mask |= channel_mask;
    taskEXIT_CRITICAL();
}

void np_safety_spi_request_disable(uint16_t channel_mask)
{
    taskENTER_CRITICAL();
    s_requested_mask &= ~channel_mask;
    taskEXIT_CRITICAL();
}

void np_safety_spi_request_disable_from_isr(uint16_t channel_mask)
{
    UBaseType_t saved = taskENTER_CRITICAL_FROM_ISR();
    s_requested_mask &= ~channel_mask;
    taskEXIT_CRITICAL_FROM_ISR(saved);
}

void np_safety_spi_disable_all(void)
{
    taskENTER_CRITICAL();
    s_requested_mask = 0U;
    s_geom_required  = false;   /* OI-CHARGE-03:   clear the geometry flag on abort/end */
    s_geom_required_tdcs = false; /* OI-CHARGE-04: same, for the tDCS channel        */
    s_geom_required_bes  = false; /* OI-MMSOCK-02: same, for the BES/tACS channel    */
    s_cvns_reenable  = false;   /* OI-CVNS-HUB-01: never let a re-enable outlive a session */
    taskEXIT_CRITICAL();
}

uint16_t np_safety_spi_get_granted_mask(void)
{
    return s_granted_mask;
}

uint16_t np_safety_spi_get_requested_mask(void)
{
    return s_requested_mask;
}

bool np_safety_spi_take_grant_withdrawn(void)
{
    taskENTER_CRITICAL();
    const bool was = s_grant_withdrawn;
    s_grant_withdrawn = false;
    taskEXIT_CRITICAL();
    return was;
}

uint8_t np_safety_spi_get_status(void)
{
    return s_mcu_status;
}

bool np_safety_spi_get_cardiac_report(uint8_t *flags_out)
{
    bool valid = s_nv_valid;
    if (flags_out != NULL) {
        *flags_out = valid ? s_nv_flags : 0U;
    }
    return valid;
}

uint8_t np_safety_spi_get_tier(void)
{
    return s_tier;
}

uint8_t np_safety_spi_get_hardware_version(void)
{
    return s_hw_version;
}

bool np_safety_spi_get_tier_report(uint8_t *reason_out, bool *refused_out)
{
    const uint8_t tier = s_tier;
    if (reason_out != NULL) {
        *reason_out = s_tier_reason;
    }
    if (refused_out != NULL) {
        *refused_out = s_tier_refused;
    }
    return tier != NP_TIER_UNKNOWN;
}

bool np_safety_spi_get_withhold_report(uint16_t *decl_mask_out, uint16_t *geom_mask_out,
                                       uint16_t *decl_decided_out, uint16_t *geom_decided_out)
{
    const bool valid = s_withhold_valid;
    if (decl_mask_out != NULL) {
        *decl_mask_out = valid ? s_withhold_decl : 0U;
    }
    if (geom_mask_out != NULL) {
        *geom_mask_out = valid ? s_withhold_geom : 0U;
    }
    if (decl_decided_out != NULL) {
        *decl_decided_out = valid ? s_withhold_decl_decided : 0U;
    }
    if (geom_decided_out != NULL) {
        *geom_decided_out = valid ? s_withhold_geom_decided : 0U;
    }
    return valid;
}

static bool key_is_zero(const uint8_t *key)
{
    uint8_t acc = 0U;
    for (size_t i = 0U; i < NP_ED25519_PUBKEY_SIZE; i++) {
        acc |= key[i];
    }
    return acc == 0U;
}

np_hub_status_t np_safety_spi_send_proto_key(uint8_t op, const uint8_t *key)
{
    np_safety_proto_key_cmd_t cmd;
    uint8_t rx_dummy[NP_SAFETY_PROTO_KEY_FRAME_LEN];   /* the outcome is the key report, not this transfer's reply */

    memset(&cmd, 0, sizeof(cmd));
    if ((op == NP_SAFETY_PROTO_KEY_OP_ENROL) || (op == NP_SAFETY_PROTO_KEY_OP_REMOVE)) {
        if ((key == NULL) || key_is_zero(key)) {
            return NP_HUB_ERR_INVALID_ARG;
        }
        memcpy(cmd.key, key, NP_ED25519_PUBKEY_SIZE);
    } else if (op == NP_SAFETY_PROTO_KEY_OP_CLEAR) {
        if ((key != NULL) && !key_is_zero(key)) {
            return NP_HUB_ERR_INVALID_ARG;   /* CLEAR names no key; the MCU would refuse it as INVALID */
        }
    } else {
        return NP_HUB_ERR_INVALID_ARG;
    }
    cmd.cmd_magic[0] = NP_SAFETY_CMD_MAGIC_0;
    cmd.cmd_magic[1] = NP_SAFETY_CMD_MAGIC_1;
    cmd.cmd_type     = NP_SAFETY_CMD_PROTO_KEY;
    cmd.op           = op;
    cmd.checksum     = compute_checksum((const uint8_t *)&cmd, NP_SAFETY_PROTO_KEY_FRAME_LEN - 2U);

    if (np_safety_hal_spi_transfer((const uint8_t *)&cmd, rx_dummy,
                                   NP_SAFETY_PROTO_KEY_FRAME_LEN) != NP_HUB_OK) {
        return NP_HUB_ERR_TIMEOUT;
    }
    return NP_HUB_OK;
}

bool np_safety_spi_get_key_report(uint8_t *flags_out, uint8_t *count_out, uint8_t *result_out)
{
    const bool valid = s_key_valid;
    if (flags_out != NULL) {
        *flags_out = valid ? s_key_flags : 0U;
    }
    if (count_out != NULL) {
        *count_out = valid ? s_key_count : 0U;
    }
    if (result_out != NULL) {
        *result_out = valid ? s_key_result : 0U;
    }
    return valid;
}

np_hub_status_t np_safety_spi_send_active_user(uint32_t user_tag)
{
    np_safety_user_cmd_t cmd;
    uint8_t rx_dummy[NP_SAFETY_USER_FRAME_LEN];

    if ((user_tag == NP_SAFETY_USER_UNSPECIFIED) || (user_tag == NP_SAFETY_USER_ANY)) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    memset(&cmd, 0, sizeof(cmd));
    cmd.cmd_magic[0] = NP_SAFETY_CMD_MAGIC_0;
    cmd.cmd_magic[1] = NP_SAFETY_CMD_MAGIC_1;
    cmd.cmd_type     = NP_SAFETY_CMD_ACTIVE_USER;
    cmd.reserved     = 0U;
    cmd.user_tag     = user_tag;
    cmd.checksum     = compute_checksum((const uint8_t *)&cmd, NP_SAFETY_USER_FRAME_LEN - 2U);

    if (np_safety_hal_spi_transfer((const uint8_t *)&cmd, rx_dummy,
                                   NP_SAFETY_USER_FRAME_LEN) != NP_HUB_OK) {
        return NP_HUB_ERR_TIMEOUT;
    }
    return NP_HUB_OK;
}

np_hub_status_t np_safety_spi_send_hr_report(bool valid, uint16_t hr_x10,
                                             uint16_t age_ms, uint8_t sens_level)
{
    np_safety_hr_report_cmd_t cmd;
    uint8_t rx_dummy[NP_SAFETY_HR_REPORT_FRAME_LEN];

    memset(&cmd, 0, sizeof(cmd));
    cmd.cmd_magic[0] = NP_SAFETY_CMD_MAGIC_0;
    cmd.cmd_magic[1] = NP_SAFETY_CMD_MAGIC_1;
    cmd.cmd_type     = NP_SAFETY_CMD_HR_REPORT;
    cmd.cardiac_sens = (sens_level <= NP_SAFETY_CARDIAC_SENS_MAX) ? sens_level : 0U;   /* REQ-CVNS-14 */
    if (valid) {
        cmd.flags  = NP_SAFETY_HR_FLAG_VALID;
        cmd.hr_x10 = hr_x10;
        cmd.age_ms = age_ms;
    }
    cmd.checksum = compute_checksum((const uint8_t *)&cmd,
                                    NP_SAFETY_HR_REPORT_FRAME_LEN - 2U);

    if (np_safety_hal_spi_transfer((const uint8_t *)&cmd, rx_dummy,
                                   NP_SAFETY_HR_REPORT_FRAME_LEN) != NP_HUB_OK) {
        return NP_HUB_ERR_TIMEOUT;
    }
    return NP_HUB_OK;
}

bool np_safety_spi_get_cvns_impedance(float out_kohm[], bool *valid_out)
{
    bool valid = s_cvns_imp_valid;
    if (out_kohm != NULL) {
        for (uint8_t e = 0U; e < NP_SAFETY_IMP_CVNS_ELECTRODES; e++) {
            out_kohm[e] = s_cvns_imp_kohm[e];
        }
    }
    if (valid_out != NULL) {
        *valid_out = valid;
    }
    return valid;
}
