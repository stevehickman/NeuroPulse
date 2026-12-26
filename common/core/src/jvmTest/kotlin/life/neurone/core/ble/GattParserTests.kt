package life.neurone.core.ble

import life.neurone.core.protocol.GattUuidStrings
import life.neurone.core.models.CervicalPadStatus
import life.neurone.core.models.OtaPhase
import life.neurone.core.models.HubSessionState
import life.neurone.core.models.PacerPhase
import life.neurone.core.models.PauseLimit
import life.neurone.core.models.RampPhase
import life.neurone.core.models.SessionProgress
import life.neurone.core.models.UploadCheck
import life.neurone.core.models.UploadCheckStatus
import life.neurone.core.models.HelmetRefusalCause
import life.neurone.core.models.UploadVerdict
import life.neurone.core.models.SessionStatus
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertNull
import kotlin.test.assertTrue
import java.util.UUID

class GattParserTests {

    // ── Canonical byte sequences (little-endian, matching hub firmware) ──

    // @verifies REQ-SW03-01
    @Test
    fun parseSessionStateDecodesLittleEndianUInt32() {
        // 0x0001E240 = 123456
        val data = byteArrayOf(0x40, 0xE2.toByte(), 0x01, 0x00)
        assertEquals(123_456L, GattParser.parseSessionState(data))
    }

    // @verifies REQ-SW03-01
    @Test
    fun parseSessionStateHandlesHighBitWithoutSignExtension() {
        val data = byteArrayOf(
            0xFF.toByte(), 0xFF.toByte(), 0xFF.toByte(), 0xFF.toByte(),
        )
        assertEquals(0xFFFFFFFFL, GattParser.parseSessionState(data))
    }

    // @verifies REQ-SW03-01
    @Test
    fun parseSessionStatusDecodesProtocolIdAndStatus() {
        val result = GattParser.parseSessionStatus(byteArrayOf(7, 1))
        assertEquals(7, result?.first)
        assertEquals(SessionStatus.RUNNING, result?.second)
    }

    // @verifies REQ-SW03-01
    @Test
    fun parseSessionStatusReturnsNullOnUnknownStatus() {
        assertNull(GattParser.parseSessionStatus(byteArrayOf(7, 99)))
    }

    // @verifies REQ-SW03-01
    @Test
    fun parseHrvCoherenceScalesByOneHundred() {
        // coherence×100 = 730 (0x02DA), RMSSD = 42
        val data = byteArrayOf(0xDA.toByte(), 0x02, 42, 0x00)
        val hrv = GattParser.parseHrvCoherence(data)
        assertEquals(7.30f, hrv!!.coherenceScore, 0.001f)
        assertEquals(42, hrv.rmssdMilliseconds)
    }

    // @verifies REQ-SW03-01
    @Test
    fun parsePacerPhaseDecodesPhaseAndPercent() {
        val result = GattParser.parsePacerPhase(byteArrayOf(1, 55))
        assertEquals(PacerPhase.EXHALE, result?.first)
        assertEquals(55, result?.second)
    }

    // @verifies REQ-SW03-01
    @Test
    fun parseImpedanceResultDecodesBitmask() {
        // 0x00FF — all 8 electrodes passed
        assertEquals(0xFF, GattParser.parseImpedanceResult(byteArrayOf(0xFF.toByte(), 0x00)))
    }

    // @verifies REQ-SW03-01
    @Test
    fun anUnknownPacerPhaseByteIsRejected() {
        assertNull(GattParser.parsePacerPhase(byteArrayOf(0x09, 0x40)), "0x09 is not a pacer phase")
    }

    // @verifies REQ-SW03-04
    @Test
    fun theConsumableStatusCharacteristicIsNotAnyUhdrCharacteristicSoUhdrCanNeverReachTheCounts() {
        val consumable = UUID.fromString(GattUuidStrings.CONSUMABLE_STATUS_ID)
        listOf(
            GattUuidStrings.SESSION_STATE_ID, GattUuidStrings.SESSION_STATUS_ID, GattUuidStrings.HRV_COHERENCE_ID,
            GattUuidStrings.PACER_PHASE_ID, GattUuidStrings.IMPEDANCE_RESULT_ID,
        ).forEach { assertTrue(consumable != UUID.fromString(it), "consumable status must differ from $it") }
        assertEquals(
            listOf(1, 30, 10, 100),
            GattParser.parseConsumableStatus(byteArrayOf(1, 0, 0, 0, 0x1E, 0, 0, 0, 0x0A, 0, 0, 0, 0x64, 0, 0, 0)),
        )
    }

    // @verifies REQ-SW03-04
    @Test
    fun parseConsumableStatusDecodesFourCounts() {
        val data = byteArrayOf(1, 0, 0, 0, 2, 0, 0, 0, 3, 0, 0, 0, 0x2C, 0x01, 0, 0) // 1, 2, 3, 300
        assertEquals(listOf(1, 2, 3, 300), GattParser.parseConsumableStatus(data))
    }

    // @verifies REQ-SW03-04
    @Test
    fun parseConsumableStatusCarriesACountAbove16BitsAndRefusesTheOldEightByteFrame() {
        // 70000 = 0x00011170: above the 16-bit ceiling the count used to be held at (OI-UINT16-01).
        val wide = byteArrayOf(0x70, 0x11, 0x01, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)
        assertEquals(listOf(70000, 0, 0, 0), GattParser.parseConsumableStatus(wide))
        // The previous 8-byte frame (4 × uint16) is not a valid frame now.
        assertNull(GattParser.parseConsumableStatus(byteArrayOf(1, 0, 2, 0, 3, 0, 4, 0)))
        // A count the app's Int cannot hold is refused, not clamped.
        val huge = byteArrayOf(0, 0, 0, 0x80.toByte(), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)
        assertNull(GattParser.parseConsumableStatus(huge))
    }

    // @verifies REQ-SW03-02
    @Test
    fun parseZoneModuleStatusRejectsRetiredFiveSlotPayload() {
        // The retired one-byte-per-slot payload has no version byte, so its first slot is read as
        // the version and anything but 0x02 is rejected.
        assertNull(GattParser.parseZoneModuleStatus(byteArrayOf(1, 2, 0, 4, 5)))
        assertNull(GattParser.parseZoneModuleStatus(byteArrayOf(0, 0, 0, 0, 0)))
        // A first slot of 2 passes the version check, but 5 bytes cannot hold a 4-byte header
        // plus one 3-byte record: it is rejected, or at most decodes to zero records.
        assertNull(GattParser.parseZoneModuleStatus(byteArrayOf(2, 2, 3, 4, 5)))
        assertEquals(
            emptyList(),
            GattParser.parseZoneModuleStatus(byteArrayOf(2, 2, 0, 0, 5))?.records ?: emptyList(),
        )
    }

    // @verifies REQ-SW03-02
    @Test
    fun parseZoneModuleStatusDecodesSocketKeyedRecords() {
        // v2, delta+last, fragment 0, 1 record: socket 47, EEG, present.
        val frame = GattParser.parseZoneModuleStatus(byteArrayOf(0x02, 0x02, 0x00, 0x01, 47, 0x02, 0x01))!!
        assertEquals(listOf(47), frame.records.map { it.socketId })
        assertTrue(frame.records.single().isPresent)
    }

    // @verifies REQ-SW03-01
    @Test
    fun parseFirmwareVersionDecodesBitfields() {
        // major=1, minor=2, patch=3 → raw = 0x00010203, LE bytes: 03 02 01 00
        val v = GattParser.parseFirmwareVersion(byteArrayOf(0x03, 0x02, 0x01, 0x00))
        assertEquals("1.2.3", v.toString())
    }

    // @verifies REQ-SW03-01
    @Test
    fun parseOtaStatusDecodesPhaseProgressAndError() {
        val pkt = GattParser.parseOtaStatus(byteArrayOf(0x04, 80, 0x00, 0x00))
        assertEquals(OtaPhase.VERIFIED, pkt!!.phase)
        assertEquals(80, pkt.progressPercent)
        assertEquals(false, pkt.isError)
    }

    // @verifies REQ-SW03-01
    @Test
    fun parseOtaStatusDecodesEveryPhaseByte() {
        // Same bytes as GATTParserTests.testParseOTAStatus of the retired SwiftUI app: 0x02 is TRANSFERRING, and a
        // 0x05 packet carrying error 0x0102 is APPLYING.
        val expected = mapOf(
            0x00 to OtaPhase.IDLE, 0x01 to OtaPhase.PREPARING, 0x02 to OtaPhase.TRANSFERRING,
            0x03 to OtaPhase.VERIFYING, 0x04 to OtaPhase.VERIFIED, 0x05 to OtaPhase.APPLYING,
            0x06 to OtaPhase.COMPLETE, 0xFF to OtaPhase.FAILED,
        )
        for ((byte, phase) in expected) {
            val pkt = GattParser.parseOtaStatus(byteArrayOf(byte.toByte(), 0x37, 0x00, 0x00))
            assertEquals(phase, pkt!!.phase, "phase byte 0x%02X".format(byte))
        }
        val err = GattParser.parseOtaStatus(byteArrayOf(0x05, 0x00, 0x02, 0x01))!!
        assertEquals(OtaPhase.APPLYING, err.phase)
        assertEquals(0x0102, err.errorCode)
        assertTrue(err.isError)
        assertNull(GattParser.parseOtaStatus(byteArrayOf(0x07, 0, 0, 0))!!.phase)
    }

    // ── Short input returns null, never throws (per-parser) ─────────────

    // @verifies REQ-SW03-01
    @Test
    fun allParsersReturnNullOnShortInput() {
        val short = byteArrayOf(0x01)
        assertNull(GattParser.parseSessionState(short))
        assertNull(GattParser.parseSessionStatus(byteArrayOf()))
        assertNull(GattParser.parseHrvCoherence(short))
        assertNull(GattParser.parsePacerPhase(byteArrayOf()))
        assertNull(GattParser.parseImpedanceResult(short))
        assertNull(GattParser.parseConsumableStatus(byteArrayOf(1, 2, 3)))
        assertNull(GattParser.parseZoneModuleStatus(byteArrayOf(1, 2)))
        assertNull(GattParser.parseFirmwareVersion(short))
        assertNull(GattParser.parseOtaStatus(byteArrayOf(1, 2)))
    }

    // ── CVNS_PAD_STATUS (mask + check + per-electrode side) — OI-ACC-07 ──
    // Side codes: 0x01 = left of neck, 0x02 = right. Bilateral montage = [left, right].

    private fun pad(vararg b: Int) = ByteArray(b.size) { b[it].toByte() }

    // @verifies REQ-SW03-03
    @Test
    fun parseCervicalPadStatusNamesTheFailingSide() {
        val status = GattParser.parseCervicalPadStatus(pad(0x02, 0x00, 0x01, 0x02))
        assertEquals(
            CervicalPadStatus(listOf(CervicalPadStatus.NeckSide.RIGHT), CervicalPadStatus.Check.PRE_ENABLE),
            status,
        )
        assertEquals(CervicalPadStatus.Message.PRE_RIGHT, status?.message)
        assertEquals(setOf(CervicalPadStatus.NeckSide.RIGHT), status?.failingSides)
    }

    // @verifies REQ-SW03-03
    @Test
    fun parseCervicalPadStatusMessageVariants() {
        fun m(vararg b: Int) = GattParser.parseCervicalPadStatus(pad(*b))?.message
        assertEquals(CervicalPadStatus.Message.PRE_LEFT, m(0x01, 0x00, 0x01, 0x02))
        assertEquals(CervicalPadStatus.Message.PRE_BOTH, m(0x03, 0x00, 0x01, 0x02))
        assertEquals(CervicalPadStatus.Message.MID_LEFT, m(0x01, 0x01, 0x01, 0x02))
        assertEquals(CervicalPadStatus.Message.MID_RIGHT, m(0x02, 0x01, 0x01, 0x02))
        assertEquals(CervicalPadStatus.Message.MID_BOTH, m(0x03, 0x01, 0x01, 0x02))
    }

    /** Unilateral: both pads on one side, which comes from the hub — electrode 1 is on the RIGHT here. */
    // @verifies REQ-SW03-03
    @Test
    fun parseCervicalPadStatusUnilateralTakesSideFromHub() {
        assertEquals(
            CervicalPadStatus.Message.PRE_RIGHT,
            GattParser.parseCervicalPadStatus(pad(0x01, 0x00, 0x02, 0x02))?.message,
        )
        val both = GattParser.parseCervicalPadStatus(pad(0x03, 0x00, 0x02, 0x02))
        assertEquals(CervicalPadStatus.Message.PRE_BOTH, both?.message)
        assertEquals(setOf(CervicalPadStatus.NeckSide.RIGHT), both?.failingSides)
    }

    // @verifies REQ-SW03-03
    @Test
    fun parseCervicalPadStatusAllPassHasNoMessage() {
        val status = GattParser.parseCervicalPadStatus(pad(0x00, 0x00, 0x01, 0x02))
        assertEquals(false, status?.hasFailure)
        assertNull(status?.message)
    }

    // @verifies REQ-SW03-03
    @Test
    fun parseCervicalPadStatusRejectsMalformedFrames() {
        assertNull(GattParser.parseCervicalPadStatus(pad(0x01, 0x00, 0x01)))       // short
        assertNull(GattParser.parseCervicalPadStatus(pad(0x04, 0x00, 0x01, 0x02))) // reserved bit
        assertNull(GattParser.parseCervicalPadStatus(pad(0x80, 0x00, 0x01, 0x02))) // reserved bit
        assertNull(GattParser.parseCervicalPadStatus(pad(0x01, 0x02, 0x01, 0x02))) // unknown check
        assertNull(GattParser.parseCervicalPadStatus(pad(0x01, 0x00, 0x00, 0x02))) // unknown side
        assertNull(GattParser.parseCervicalPadStatus(pad(0x01, 0x00, 0x01, 0x03))) // unknown side
    }

    // @verifies REQ-SW03-03
    @Test
    fun cervicalPadStatusIsNotARequiredCharacteristic() {
        assertEquals(false, GattUuidStrings.REQUIRED_IDS.map(UUID::fromString).contains(UUID.fromString(GattUuidStrings.CVNS_PAD_STATUS_ID)))
    }

    private fun le32(v: Long) = byteArrayOf(v.toByte(), (v shr 8).toByte(), (v shr 16).toByte(), (v shr 24).toByte())

    private fun progressFrame(
        state: Int, part: Int, mask: Int, elapsed: Long, remaining: Long, total: Long,
        ramp: Int, pct: Int, rampLeft: Long,
    ): ByteArray = byteArrayOf(state.toByte(), part.toByte(), mask.toByte(), (mask shr 8).toByte()) +
        le32(elapsed) + le32(remaining) + le32(total) + byteArrayOf(ramp.toByte(), pct.toByte()) + le32(rampLeft)

    // @verifies SWR-SS-07
    @Test
    fun parseSessionProgressDecodesTheHelmetsFigures() {
        val p = GattParser.parseSessionProgress(progressFrame(3, 2, 0x0105, 61_000, 539_000, 600_000, 0, 0, 0))!!
        assertEquals(HubSessionState.RUNNING, p.state)
        assertEquals(2, p.activePart)
        assertEquals(0x0105, p.activeModalityMask)
        assertEquals(61_000L, p.elapsedMs)
        assertEquals(539_000L, p.remainingMs)
        assertEquals(600_000L, p.totalMs)
        assertEquals(RampPhase.NONE, p.rampPhase)
    }

    // @verifies SWR-SS-07
    @Test
    fun noRunningPartAndAnUnknownRampTimeAreNullNotNumbers() {
        val p = GattParser.parseSessionProgress(progressFrame(4, 0xFF, 0, 10_000, 90_000, 100_000, 3, 40, 0xFFFFFFFFL))!!
        assertNull(p.activePart)
        assertNull(p.rampRemainingMs)
        assertEquals(RampPhase.PRECHECK, p.rampPhase)
        assertTrue(p.isPaused)
    }

    // @verifies SWR-SS-07
    @Test
    fun aMalformedProgressFrameIsDroppedWhole() {
        assertNull(GattParser.parseSessionProgress(ByteArray(21)))
        assertNull(GattParser.parseSessionProgress(ByteArray(23)))
        assertNull(GattParser.parseSessionProgress(progressFrame(99, 0, 0, 0, 0, 0, 0, 0, 0)), "an unknown state")
        assertNull(GattParser.parseSessionProgress(progressFrame(3, 0, 0, 0, 0, 0, 9, 0, 0)), "an unknown ramp phase")
    }

    // @verifies SWR-SS-07
    @Test
    fun elapsedIsShownAsAClock() {
        assertEquals("0:00", SessionProgress.formatClock(0))
        assertEquals("1:01", SessionProgress.formatClock(61_000))
        assertEquals("1:00:00", SessionProgress.formatClock(3_600_000))
        assertEquals("8:59:59", SessionProgress.formatClock(32_399_999))
    }

    // @verifies SWR-SS-05
    @Test
    fun aSessionIsInProgressWhileRunningPausedOrStoppingAndNotOtherwise() {
        fun active(state: Int) = GattParser.parseSessionProgress(progressFrame(state, 0, 0, 0, 0, 0, 0, 0, 0))!!.isActive
        assertTrue(active(3))
        assertTrue(active(4))
        assertTrue(active(5))
        assertEquals(false, active(0))
        assertEquals(false, active(6))
        assertEquals(false, active(7))
    }

    // @verifies SWR-HV-06#f
    @Test
    fun parseHardwareVersionReadsOneByteFromOneToFifteen() {
        for (v in 1..15) assertEquals(v, GattParser.parseHardwareVersion(byteArrayOf(v.toByte())))
        assertNull(GattParser.parseHardwareVersion(byteArrayOf(0)), "an upper nibble of 0 is malformed")
        assertNull(GattParser.parseHardwareVersion(byteArrayOf(16)), "at most 16 versions exist, numbered 1 to 15 here")
        assertNull(GattParser.parseHardwareVersion(byteArrayOf(-1)))
        assertNull(GattParser.parseHardwareVersion(byteArrayOf()))
        assertNull(GattParser.parseHardwareVersion(byteArrayOf(1, 1)), "exactly one byte")
    }

    // @verifies REQ-UPG-01
    @Test
    fun parseDeviceTierReadsTheHubsVerdictAndNothingElse() {
        assertEquals(HubTier.UNKNOWN, GattParser.parseDeviceTier(byteArrayOf(0)))
        assertEquals(HubTier.T1, GattParser.parseDeviceTier(byteArrayOf(1)))
        assertEquals(HubTier.T2, GattParser.parseDeviceTier(byteArrayOf(2)))
        assertNull(GattParser.parseDeviceTier(byteArrayOf(3)), "a value the wire does not define is not a tier")
        assertNull(GattParser.parseDeviceTier(byteArrayOf(-1)))
        assertNull(GattParser.parseDeviceTier(byteArrayOf()))
        assertNull(GattParser.parseDeviceTier(byteArrayOf(2, 2)), "exactly one byte")
    }

    private fun uploadFrame(status: Int, reason: Int, hash: ByteArray): ByteArray = byteArrayOf(status.toByte(), reason.toByte()) + hash

    // @verifies SWR-UP-01
    @Test
    fun parseUploadCheckDecodesStatusReasonAndHash() {
        val hash = ByteArray(32) { it.toByte() }
        val c = GattParser.parseUploadCheck(uploadFrame(1, 0, hash))!!
        assertEquals(UploadCheckStatus.ACCEPTED, c.status)
        assertEquals(0, c.reason)
        assertEquals("000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f", c.receivedHash)
    }

    // @verifies SWR-UP-01
    @Test
    fun theHashOfTheSentBytesIsTheSha256InTheFormTheHelmetReports() {
        // FIPS 180-4: SHA-256("abc"), the vector the hub's own test uses.
        assertEquals("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", UploadCheck.hashOf("abc".encodeToByteArray()))
    }

    // @verifies SWR-UP-01
    @Test
    fun aMalformedUploadCheckIsDroppedWhole() {
        assertNull(GattParser.parseUploadCheck(ByteArray(33)))
        assertNull(GattParser.parseUploadCheck(ByteArray(35)))
        assertNull(GattParser.parseUploadCheck(uploadFrame(9, 0, ByteArray(32))), "an unknown status")
    }

    // @verifies SWR-UP-02
    @Test
    fun aTierOrHardwareVersionRefusalIsNamedAndOtherRefusalsAreNot() {
        assertEquals("tier", GattParser.parseUploadCheck(uploadFrame(2, 19, ByteArray(32)))!!.refusalKind)
        assertEquals("tier", GattParser.parseUploadCheck(uploadFrame(2, 20, ByteArray(32)))!!.refusalKind)
        assertEquals("hardware_version", GattParser.parseUploadCheck(uploadFrame(2, 27, ByteArray(32)))!!.refusalKind, "SWR-HV-08 mismatch")
        assertEquals("hardware_version", GattParser.parseUploadCheck(uploadFrame(2, 28, ByteArray(32)))!!.refusalKind, "SWR-HV-08 not yet verified")
        assertNull(GattParser.parseUploadCheck(uploadFrame(1, 27, ByteArray(32)))!!.refusalKind, "only a refusal has a refusal kind")
        assertNull(GattParser.parseUploadCheck(uploadFrame(2, 6, ByteArray(32)))!!.refusalKind, "a bad signature is a failure, not a tier")
        assertNull(GattParser.parseUploadCheck(uploadFrame(1, 19, ByteArray(32)))!!.refusalKind, "only a refusal has a refusal kind")
    }

    // @verifies SWR-UP-03
    @Test
    fun noReportAnEmptyOneOrAPendingOneIsNoAnswer() {
        val none = UploadVerdict(null, null, null)
        assertEquals(none, UploadVerdict.of(null))
        assertEquals(none, UploadVerdict.of(GattParser.parseUploadCheck(uploadFrame(0, 0, ByteArray(32)))))
        assertEquals(none, UploadVerdict.of(GattParser.parseUploadCheck(uploadFrame(3, 0, ByteArray(32)))))
        val accepted = UploadVerdict.of(GattParser.parseUploadCheck(uploadFrame(1, 0, ByteArray(32))))
        assertEquals("accepted", accepted.helmetStatus)
    }

    // @verifies SWR-HV-08
    @Test
    fun aHardwareVersionRefusalKeepsItsReasonSoAScreenCanSayWhetherToTryAgain() {
        val mismatch = UploadVerdict.of(GattParser.parseUploadCheck(uploadFrame(2, 27, ByteArray(32))))
        assertEquals("hardware_version", mismatch.helmetRefusal)
        assertEquals(27, mismatch.helmetReason)
        val notReady = UploadVerdict.of(GattParser.parseUploadCheck(uploadFrame(2, 28, ByteArray(32))))
        assertEquals("hardware_version", notReady.helmetRefusal)
        assertEquals(28, notReady.helmetReason, "NP_HUB_ERR_HW_VERSION_UNVERIFIED")
        // Only a refusal has a reason; an accepted upload and no answer have none.
        assertNull(UploadVerdict.of(GattParser.parseUploadCheck(uploadFrame(1, 0, ByteArray(32)))).helmetReason)
        assertNull(UploadVerdict.of(null).helmetReason)
    }

    // @verifies REQ-UPG-01 SWR-HV-08
    @Test
    fun onlyARefusalBecauseTheHelmetHasNotHeardItsTierOrVersionYetIsOneToTryAgain() {
        fun verdict(status: Int, reason: Int) = UploadVerdict.of(GattParser.parseUploadCheck(uploadFrame(status, reason, ByteArray(32))))
        // The tier refusals keep their reason; 19 (F4) will not change on a second try, 20 (unverified) may.
        assertEquals(19, verdict(2, 19).helmetReason)
        assertEquals(false, verdict(2, 19).helmetNotReady)
        assertEquals(true, verdict(2, 20).helmetNotReady)
        assertEquals(false, verdict(2, 27).helmetNotReady)
        assertEquals(true, verdict(2, 28).helmetNotReady)
        // A bad signature is no one to try again, and neither is an accepted upload or no answer.
        assertEquals(false, verdict(2, 6).helmetNotReady)
        assertEquals(false, verdict(1, 0).helmetNotReady)
        assertEquals(false, UploadVerdict.of(null).helmetNotReady)
    }

    // @verifies SWR-UP-02 REQ-FWHUB-102#n REQ-SW02-24#g REQ-SW02-24#h
    @Test
    fun everyReasonTheHelmetCanRefuseAProtocolForHasACauseAScreenCanSay() {
        fun cause(reason: Int) = UploadVerdict.of(GattParser.parseUploadCheck(uploadFrame(2, reason, ByteArray(32)))).refusalCause
        assertEquals(HelmetRefusalCause.TIER, cause(19))
        assertEquals(HelmetRefusalCause.HARDWARE_VERSION, cause(27))
        assertEquals(HelmetRefusalCause.NOT_READY, cause(20))
        assertEquals(HelmetRefusalCause.NOT_READY, cause(28))
        assertEquals(HelmetRefusalCause.SIGNATURE, cause(6))
        assertEquals(HelmetRefusalCause.WRONG_DEVICE, cause(7))
        assertEquals(HelmetRefusalCause.SERIAL_UNKNOWN, cause(44))   // NP_HUB_ERR_SERIAL_UNKNOWN: this helmet does not know its serial
        assertEquals(HelmetRefusalCause.CHALLENGE, cause(45))        // NP_HUB_ERR_CHALLENGE: not signed for this upload (REQ-FWHUB-97)
        assertEquals(HelmetRefusalCause.TRANSPORT_REFUSED, cause(46))   // the factory reset's refusals (REQ-FWHUB-102)
        assertEquals(HelmetRefusalCause.UNKNOWN_SIGNER, cause(47))
        assertEquals(HelmetRefusalCause.PROFILE_SET, cause(48))
        assertEquals(HelmetRefusalCause.EXPORT_UNCONFIRMED, cause(49))
        assertEquals(HelmetRefusalCause.FORMAT_VERSION, cause(5))
        assertEquals(HelmetRefusalCause.DAMAGED, cause(4))
        for (reason in listOf(2, 9)) assertEquals(HelmetRefusalCause.MALFORMED, cause(reason))
        assertEquals(HelmetRefusalCause.TOO_MANY_COMMANDS, cause(8))   // NP_HUB_ERR_CMD_TOO_MANY: the author can shorten it
        assertEquals(HelmetRefusalCause.PHOTIC_ZONE, cause(30))        // NP_HUB_ERR_PHOTIC_ZONE: the author can change the frequency
        assertEquals(HelmetRefusalCause.IRLT_NOT_CLEARED, cause(50))   // NP_HUB_ERR_IRLT_NOT_CLEARED: the author can remove the IRLT setting
        assertEquals(HelmetRefusalCause.BAD_ADDRESS, cause(31))        // NP_HUB_ERR_BAD_ADDRESS: make it again for this helmet
        assertEquals(HelmetRefusalCause.SESSION_ACTIVE, cause(13))
        assertEquals(HelmetRefusalCause.BOOT_REFUSED, cause(25))
        assertEquals(HelmetRefusalCause.NO_LAYOUT, cause(29))   // NP_HUB_ERR_NO_LAYOUT: its own cause, not a failed upload
        assertEquals(HelmetRefusalCause.HW_PROFILE_MISMATCH, cause(51))   // NP_HUB_ERR_HW_PROFILE_MISMATCH: update the app and the helmet
        assertEquals(HelmetRefusalCause.NO_SESSION_ID, cause(53))   // NP_HUB_ERR_NO_SESSION_ID: no session until the helmet restarts
        assertEquals(HelmetRefusalCause.IMAGE_BELOW_FLOOR, cause(58))   // NP_HUB_ERR_IMAGE_BELOW_FLOOR: no session until it is updated
        assertEquals(HelmetRefusalCause.IMAGE_TRIAL_FAILED, cause(59))   // NP_HUB_ERR_IMAGE_TRIAL_FAILED: the last-resort image
        // A reason the table does not know is still a refusal the person is told about, and 0xFF is the hub's "no reason".
        assertEquals(HelmetRefusalCause.OTHER, cause(0xFF))
        assertEquals(HelmetRefusalCause.OTHER, cause(99))
        // An accepted upload and no answer are not refusals.
        assertNull(UploadVerdict.of(GattParser.parseUploadCheck(uploadFrame(1, 0, ByteArray(32)))).refusalCause)
        assertNull(UploadVerdict.of(null).refusalCause)
    }

    // @verifies SWR-UP-02
    @Test
    fun aFinalAnswerForOtherBytesIsSaidAsSuchWhateverItSaid() {
        fun verdict(status: UploadCheckStatus, reason: Int, hash: String) =
            UploadVerdict.of(UploadCheck(status, reason, hash))
        val sent = "a".repeat(64)
        val other = "b".repeat(64)
        assertEquals(HelmetRefusalCause.UNMATCHED, verdict(UploadCheckStatus.ACCEPTED, 0, other).causeFor(sent))
        assertEquals(HelmetRefusalCause.UNMATCHED, verdict(UploadCheckStatus.REFUSED, 6, other).causeFor(sent))
        // For this upload the reason decides, and an accepted one has nothing to say.
        assertEquals(HelmetRefusalCause.TIER, verdict(UploadCheckStatus.REFUSED, 19, sent).causeFor(sent))
        assertNull(verdict(UploadCheckStatus.ACCEPTED, 0, sent).causeFor(sent))
        // No answer, and a verdict still pending, are the unknown outcome.
        assertNull(UploadVerdict.of(null).causeFor(sent))
        assertNull(verdict(UploadCheckStatus.PENDING, 0, other).causeFor(sent))
    }

    // @verifies SWR-SS-05
    @Test
    fun theOwnersPauseLimitIsALittleEndianUint32OfSecondsAndZeroIsNoLimit() {
        assertEquals(0L, GattParser.parsePauseLimit(byteArrayOf(0, 0, 0, 0)))
        assertEquals(PauseLimit.NO_LIMIT_SECONDS, GattParser.parsePauseLimit(byteArrayOf(0, 0, 0, 0)))
        assertEquals(300L, GattParser.parsePauseLimit(byteArrayOf(0x2C, 0x01, 0, 0)))
        assertEquals(0xFFFF_FFFFL, GattParser.parsePauseLimit(byteArrayOf(-1, -1, -1, -1)), "no sign extension")
        assertNull(GattParser.parsePauseLimit(byteArrayOf(1, 2, 3)))
        assertNull(GattParser.parsePauseLimit(byteArrayOf(1, 2, 3, 4, 5)))
    }

    // @verifies SWR-SS-05
    @Test
    fun aPauseLimitRoundTripsAndOneThatDoesNotFitTheHelmetIsRefused() {
        for (seconds in listOf(0L, 1L, 60L, 3_600L, 0xFFFF_FFFFL)) {
            assertEquals(seconds, GattParser.parsePauseLimit(PauseLimit.toWire(seconds)!!))
        }
        assertNull(PauseLimit.toWire(-1L))
        assertNull(PauseLimit.toWire(0x1_0000_0000L))
        assertEquals(1_800L, PauseLimit.secondsOfMinutes(30))
        assertEquals(0L, PauseLimit.secondsOfMinutes(0), "0 minutes is no limit")
        assertNull(PauseLimit.secondsOfMinutes(-1))
        assertNull(PauseLimit.secondsOfMinutes(Long.MAX_VALUE), "a number of minutes that overflows seconds is refused, not wrapped")
    }
}
