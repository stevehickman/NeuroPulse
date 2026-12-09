package life.neurone.core.ble

import life.neurone.core.models.CervicalFaultStatus
import life.neurone.core.models.CervicalPadStatus
import life.neurone.core.models.CardiacSensitivity
import life.neurone.core.models.FirmwareVersion
import life.neurone.core.models.HRVData
import life.neurone.core.models.HoldCause
import life.neurone.core.models.OtaStatusPacket
import life.neurone.core.models.PacerPhase
import life.neurone.core.models.PauseLimit
import life.neurone.core.models.PpxConfig
import life.neurone.core.models.PpxSensitivity
import life.neurone.core.models.SessionProgress
import life.neurone.core.models.SessionStatus
import life.neurone.core.models.UploadCheck
import life.neurone.core.protocol.GattSizes
import life.neurone.core.models.SocketMapFrame
import life.neurone.core.models.ZoneModuleFrame

// Port of GATTParser from the retired SwiftUI app — little-endian, matching hub firmware layout.
// All parsers return null (never throw) on short or malformed input.

object GattParser {

    private fun ByteArray.leUInt16(offset: Int): Int =
        (this[offset].toInt() and 0xFF) or ((this[offset + 1].toInt() and 0xFF) shl 8)

    private fun ByteArray.leUInt32(offset: Int): Long =
        (this[offset].toLong() and 0xFF) or
            ((this[offset + 1].toLong() and 0xFF) shl 8) or
            ((this[offset + 2].toLong() and 0xFF) shl 16) or
            ((this[offset + 3].toLong() and 0xFF) shl 24)

    /** SESSION_STATE: uint32 — Unix epoch milliseconds (truncated). UHDR-class. */
    fun parseSessionState(data: ByteArray): Long? {
        if (data.size < 4) return null
        return data.leUInt32(0)
    }

    /** SESSION_STATUS: uint8 protocolID + uint8 statusFlags */
    fun parseSessionStatus(data: ByteArray): Pair<Int, SessionStatus>? {
        if (data.size < 2) return null
        val pid = data[0].toInt() and 0xFF
        val status = SessionStatus.from(data[1].toInt() and 0xFF) ?: return null
        return pid to status
    }

    /** SESSION_PROGRESS: 22 bytes (SWR-SS-07). Null if malformed. */
    fun parseSessionProgress(data: ByteArray): SessionProgress? = SessionProgress.fromWire(data)

    /**
     * HARDWARE_VERSION: exactly one byte, 1 to 15 (SWR-HV-06). Null for any other length or value, so no out-of-range
     * version is believed: the caller keeps its default (SWR-HV-07).
     */
    fun parseHardwareVersion(data: ByteArray): Int? {
        if (data.size != 1) return null
        val v = data[0].toInt() and 0xFF
        return if (v in 1..15) v else null
    }

    /**
     * DEVICE_TIER: exactly one byte, the safety MCU's verdict as the hub relays it (OI-HWFIT-01, REQ-UPG-01). Null for any
     * other length or a value the wire does not define, so no tier is believed that the hub did not state.
     */
    fun parseDeviceTier(data: ByteArray): HubTier? {
        if (data.size != 1) return null
        return when (data[0].toInt() and 0xFF) {
            GattSizes.DEVICE_TIER_UNKNOWN -> HubTier.UNKNOWN
            GattSizes.DEVICE_TIER_T1 -> HubTier.T1
            GattSizes.DEVICE_TIER_T2 -> HubTier.T2
            else -> null
        }
    }

    /**
     * CHAR_WINDOW (REQ-FWHUB-99): a little-endian uint16 programme id, then CHAR_WINDOW_NOT_ENDED or CHAR_WINDOW_ENDED. Null if
     * malformed: any other length or state byte is not the hub's answer, and a value the app cannot read ends nothing.
     */
    fun parseCharWindow(data: ByteArray): CharWindowReport? {
        if (data.size != GattSizes.CHAR_WINDOW_LEN) return null
        val ended = when (data[2].toInt() and 0xFF) {
            GattSizes.CHAR_WINDOW_NOT_ENDED -> false
            GattSizes.CHAR_WINDOW_ENDED -> true
            else -> return null
        }
        return CharWindowReport(programmeId = data.leUInt16(0), ended = ended)
    }

    /** UPLOAD_CHECK: 34 bytes (SWR-UP-01). Null if malformed. */
    fun parseUploadCheck(data: ByteArray): UploadCheck? = UploadCheck.fromWire(data)

    /** PAUSE_LIMIT: a little-endian uint32 count of seconds; 0 is no limit (SWR-SS-05). Null if malformed. */
    fun parsePauseLimit(data: ByteArray): Long? = PauseLimit.fromWire(data)

    /** CARDIAC_SENSITIVITY: the cervical VNS cutoff's sensitivity level and the highest the helmet offers (REQ-FWHUB-74). Null if malformed. */
    fun parseCardiacSensitivity(data: ByteArray): CardiacSensitivity? = CardiacSensitivity.fromWire(data)

    /** PPX_SENSITIVITY: the detector's sensitivity level and the highest the helmet offers (REQ-FWHUB-68). Null if malformed. */
    fun parsePpxSensitivity(data: ByteArray): PpxSensitivity? = PpxSensitivity.fromWire(data)
    fun parseStealth(data: ByteArray): Boolean? = life.neurone.core.models.StealthFlag.fromWire(data)

    /** SESSION_HOLD: why a session is held paused, one byte (SWR-SS-09). Null if malformed or not known. */
    fun parseHoldCause(data: ByteArray): HoldCause? = HoldCause.fromWire(data)

    /** PPX_CONFIG: the detector's two clinician switches and its evidence level (REQ-FWHUB-71). Null if malformed. */
    fun parsePpxConfig(data: ByteArray): PpxConfig? = PpxConfig.fromWire(data)

    /** HRV_COHERENCE: uint16 coherence×100 + uint16 RMSSD ms */
    fun parseHrvCoherence(data: ByteArray): HRVData? {
        if (data.size < 4) return null
        val cohRaw = data.leUInt16(0)
        val rmssd = data.leUInt16(2)
        return HRVData(coherenceScore = cohRaw / 100.0f, rmssdMilliseconds = rmssd)
    }

    /** PACER_PHASE: uint8 phase + uint8 elapsed% */
    fun parsePacerPhase(data: ByteArray): Pair<PacerPhase, Int>? {
        if (data.size < 2) return null
        val phase = PacerPhase.from(data[0].toInt() and 0xFF) ?: return null
        return phase to (data[1].toInt() and 0xFF)
    }

    /** IMPEDANCE_RESULT: uint16 bitmask (bit n = electrode n passed). UHDR-class. */
    fun parseImpedanceResult(data: ByteArray): Int? {
        if (data.size < 2) return null
        return data.leUInt16(0)
    }

    /** CVNS_PAD_STATUS: uint8 failed mask + uint8 check + 2 × uint8 pad side. UHDR-class. null if malformed. */
    fun parseCervicalPadStatus(data: ByteArray): CervicalPadStatus? = CervicalPadStatus.fromWire(data)

    /** CVNS_FAULT_STATUS: version + re-enable state + n + flags + n × 8-byte record. UHDR-class. null if malformed. */
    fun parseCervicalFaultStatus(data: ByteArray): CervicalFaultStatus? = CervicalFaultStatus.fromWire(data)

    /**
     * CONSUMABLE_STATUS: 4 × uint32 session counts (intranasal, hydrogel, VNS, audio), 16 bytes. They were 4 × uint16
     * (8 bytes) until OI-UINT16-01; a shorter frame is refused, not read as eight 16-bit halves.
     *
     * The app model keeps `Int`. A count is one per session, so 2^31 is not reachable on a device; a frame that
     * claims more is malformed and is refused (null), never clamped to Int.MAX_VALUE.
     */
    fun parseConsumableStatus(data: ByteArray): List<Int>? {
        if (data.size < 16) return null
        val counts = (0 until 4).map { data.leUInt32(it * 4) }
        if (counts.any { it > Int.MAX_VALUE }) return null
        return counts.map { it.toInt() }
    }

    /**
     * ZONE_MODULE_STATUS: v2 header + n × 3-byte socket-keyed status records (np_zone_notify.h).
     * One fragment; feed it to ZoneModuleFrameAssembler. SHDR-class. null if malformed —
     * including the retired 5-byte one-byte-per-slot payload, which decodes as version 0.
     */
    fun parseZoneModuleStatus(data: ByteArray): ZoneModuleFrame? = ZoneModuleFrame.fromWire(data)

    /** SOCKET_MAP: v2 header + n × 8-byte socket geometry records. One fragment. SHDR-class. null if malformed. */
    fun parseSocketMap(data: ByteArray): SocketMapFrame? = SocketMapFrame.fromWire(data)

    /** FIRMWARE_VERSION: uint32 little-endian — bits [23:16]=major [15:8]=minor [7:0]=patch */
    fun parseFirmwareVersion(data: ByteArray): FirmwareVersion? =
        FirmwareVersion.fromGattBytes(data)

    /** OTA_STATUS: uint8 phase + uint8 progressPercent + uint16 errorCode */
    fun parseOtaStatus(data: ByteArray): OtaStatusPacket? {
        if (data.size < 4) return null
        return OtaStatusPacket(
            phaseRaw = data[0].toInt() and 0xFF,
            progressPercent = data[1].toInt() and 0xFF,
            errorCode = data.leUInt16(2),
        )
    }
}

/**
 * The unit's tier as the hub reports it (DEVICE_TIER). [UNKNOWN] is the hub saying the safety MCU has sent no valid tier
 * report yet. The app uses it to say what the helmet can run and decides nothing: the hub and the safety MCU gate a T2
 * protocol whatever the app believes (REQ-UPG-01).
 */
enum class HubTier { UNKNOWN, T1, T2 }

/**
 * What the helmet says of its characterisation window (CHAR_WINDOW, REQ-FWHUB-99; `OI-NVRAM-26`): the hub's current programme and
 * whether this helmet's window in it has ended. SHDR-class and the warranty owner's: it names no user and carries nothing of a
 * session. "Not ended" also covers never enrolled and a hub that cannot tell, so only [ended] is acted on
 * ([CharacterisationWindowWiring]).
 */
data class CharWindowReport(val programmeId: Int, val ended: Boolean)
