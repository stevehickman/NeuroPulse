/* np_accel_char_window.c — the §H enrolment record's integrity check, and when
 * a helmet's characterisation window has ended
 *
 * Document: NP-FW-EMMC-002 §H.3.4; NP-FW-HUB-001 §2.5, REQ-FWHUB-99.
 * IEC 62304: SW-02 Class B.
 *
 * Split from np_accel_shdr.c so that the hub's GATT producer of the window's
 * end (np_char_window.c, OI-NVRAM-26) can link the decision without the IMU,
 * the SHDR writers and the accelerometer state those need.  Pure: no seam, no
 * buffer, no state.  np_accel_char_window_open(), the collection decision,
 * stays in np_accel_shdr.c beside the evaluator, so that on a build with the
 * programme off the extended path is still folded away in that one unit.
 */

#include "np_accel_shdr.h"

/* ── CRC-32 (IEEE 802.3, reflected) ─────────────────────────────────────────
 * Local and bit-wise: the enrolment record is 16 bytes checked once per gap, so
 * a table would cost more flash than it saves. */
static uint32_t np_shdr_crc32(const uint8_t *data, size_t len)
{
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++) {
            crc = (crc >> 1) ^ (0xEDB88320u & (uint32_t)(-(int32_t)(crc & 1u)));
        }
    }
    return crc ^ 0xFFFFFFFFu;
}

uint32_t np_accel_char_enrolment_crc(const np_accel_char_enrolment_t *enr)
{
    if (enr == NULL) {
        return 0u;
    }
    /* Serialised explicitly rather than CRC'd over the struct: struct padding is
     * indeterminate, so hashing the raw bytes would make the CRC depend on the
     * compiler and a record written by one build could fail validation under
     * another.  Fail-closed makes that failure invisible — the device would
     * simply stop collecting and nothing would say why. */
    uint8_t buf[11];
    buf[0]  = enr->enrolled ? 1u : 0u;
    buf[1]  = (uint8_t)(enr->programme_id & 0xFFu);
    buf[2]  = (uint8_t)(enr->programme_id >> 8);
    buf[3]  = (uint8_t)(enr->consent_epoch & 0xFFu);
    buf[4]  = (uint8_t)((enr->consent_epoch >> 8) & 0xFFu);
    buf[5]  = (uint8_t)((enr->consent_epoch >> 16) & 0xFFu);
    buf[6]  = (uint8_t)((enr->consent_epoch >> 24) & 0xFFu);
    buf[7]  = (uint8_t)(enr->records_emitted & 0xFFu);
    buf[8]  = (uint8_t)((enr->records_emitted >> 8) & 0xFFu);
    buf[9]  = (uint8_t)((enr->records_emitted >> 16) & 0xFFu);
    buf[10] = (uint8_t)((enr->records_emitted >> 24) & 0xFFu);
    return np_shdr_crc32(buf, sizeof buf);
}

/* ── The build gate ─────────────────────────────────────────────────────────
 *
 * Under NPTEST_HOST the one writable copy lives here, so every unit that links
 * the decision shares it (np_accel_shdr.c reads it through the header's extern).
 * On a shipping build each unit folds its own const from the same macro. */
#ifdef NPTEST_HOST
bool NP_ACCEL_CHAR_BUILD_GATE = (NP_ACCEL_CHAR_WINDOW_ENABLED != 0);
#else
static const bool NP_ACCEL_CHAR_BUILD_GATE = (NP_ACCEL_CHAR_WINDOW_ENABLED != 0);
#endif

/* ── When the window has ended (REQ-FWHUB-99 (a)) ────────────────────────────
 *
 * Ended means this helmet was enrolled in the current programme by an intact,
 * granted record, and the window closed on it: its record budget is spent, or
 * the programme is built out.  Anything else is "not ended", and that includes
 * every doubt: no record, a corrupt one, one never enrolled, a withdrawn one,
 * another programme's, epoch zero.
 *
 * Doubt reads as not ended, the opposite polarity to np_accel_char_window_open,
 * and for the same reason: an end the app is told of cannot be taken back (the
 * helmet is never enrolled in that programme again, REQ-SHDR-09 (b),
 * REQ-SHDR-12 (f)), while an end it is not told of costs nothing, because the
 * collection itself is closed by window_open whatever this says. */
bool np_accel_char_window_ended(const np_accel_char_enrolment_t *enr)
{
    if (enr == NULL) {
        return false;
    }
    if (np_accel_char_enrolment_crc(enr) != enr->crc32) {
        return false;                                   /* corrupt ⇒ nothing to report */
    }
    if (!enr->enrolled || enr->programme_id != NP_ACCEL_CHAR_PROGRAMME_ID || enr->consent_epoch < 1u) {
        return false;                                   /* no window was open in this programme */
    }
    if (!NP_ACCEL_CHAR_BUILD_GATE) {
        return true;                                    /* the programme has ended */
    }
    return enr->records_emitted >= NP_ACCEL_CHAR_RECORD_BUDGET;   /* the budget is spent */
}
