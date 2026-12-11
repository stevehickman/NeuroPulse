package life.neurone.core.dose

// One of the person's UHDR session files, taken apart into its records (`REQ-SW03-80`, `OI-NVRAM-29`; `NP-FW-NVRAM-001` §8.5, D-41).
//
// WHAT A SESSION FILE IS. The hub's session logger (`np_session_log.c`, `NP-FW-HUB-001` §6.1) writes one file per session, and each
// record in it is a one-byte tag and the record's fields, little-endian as the Cortex-M7 stores them, with no length field. So a reader can
// step from one record to the next only if it knows each record's length from its tag. Most records have a fixed length, set by the field
// types the logger writes; three carry their own length (a command's parameter count, a fitting frame's socket count, an EEG block's
// sample count). The lengths below are the logger's, and `common/testdata/session-file-golden.json`, which the hub's own logger writes in
// `np_log_backend_tests` and this reader walks in its tests, holds the two sides to one layout (NP-CONV-001 §8: a mechanical diff, not a
// reading).
//
// THE ONE RECORD IT CANNOT STEP OVER. The adaptation event (0x18) is written as the whole C struct, `sizeof(np_adaptation_event_t)`
// bytes: two enumerations and padding, so its length is the compiler's enumeration size and alignment, not a length the file or the
// firmware declares. The reader stops there, as it does at any tag it does not know, at a record whose own length field is outside what
// the logger writes, or at a record cut short by the end of the bytes. It never guesses where the next record starts: a misaligned guess
// would read a float or an EEG sample as a tag, and could read it as a dose. What it read before the stop is kept, and the stop is
// reported, so the totals can say that this session's dose is the part before it (`Map2DoseGap.FILE_NOT_READ_TO_END`).
//
// MAP 2. The records are the person's treatment (UHDR) and the result feeds their Map 2 dose totals, so this file carries the Map 2 name
// (D-26) and `scripts/check-map2-shdr-boundary.ts` holds it apart from any fleet upload. Nothing here stores, sends or writes anything.

/** Why the walk of a session file stopped before the end of its bytes. */
enum class Map2FileStopReason {
    /** A tag the hub's session logger does not write into a session file (an SHDR tag included). */
    UNKNOWN_TAG,

    /** The adaptation event (0x18): written as a whole C struct, so the file does not say how long it is. */
    UNDECLARED_LENGTH,

    /** A record cut short by the end of the bytes: a write a power loss interrupted, or a file still being written. */
    TRUNCATED,

    /**
     * A record the logger does not write: a session-start record anywhere but first, a file that does not begin with one, bytes after the
     * session-end record, or a length field outside what the logger writes (a command's parameter count above its maximum or a target kind
     * that is not one of the two, a fitting frame that is not format 2 or names no socket or more than 128, an EEG block of no samples).
     */
    MALFORMED,
}

/** Where a walk stopped: the byte offset of the record it could not step over, and why. */
class Map2FileStop internal constructor(val offset: Int, val reason: Map2FileStopReason) {
    override fun toString(): String = "Map2FileStop($offset, $reason)"
}

/**
 * One session file, as far as the walk could read it.
 *
 * @property started the file begins with its session-start record (0x10), as every file the logger opens does.
 * @property ended the walk reached the session-end record (0x11), the last thing the logger writes into a file. A file without one is a
 *   session that ended uncleanly (a power loss, a fault, a watchdog reset), or one not yet finished when the file was copied
 *   (`NP-FW-HUB-001` §6.1, the dirty-session marker): its last records say what was delivered up to then, and nothing says what came after.
 * @property socketRecords the file's lattice socket records (0x1A), each [PbmSocketRecord.LENGTH] bytes from its tag, in file order, up to
 *   [stop] when there is one.
 * @property stop where the walk stopped short of the end of the bytes, or null when it read every byte.
 */
class Map2SessionFile internal constructor(
    val started: Boolean,
    val ended: Boolean,
    val socketRecords: List<ByteArray>,
    val stop: Map2FileStop?,
) {
    /** True when every byte of the file was read as a record the logger writes. */
    val readToEnd: Boolean get() = stop == null

    /** The file is the person's treatment (UHDR): its text names it and nothing in it (`SWR-MG-28` (f)). */
    override fun toString(): String = "Map2SessionFile(<redacted>)"

    companion object {
        /** The logger's tags for a session file (`np_session_log.h`). */
        const val TAG_SESSION_START: Int = 0x10
        const val TAG_SESSION_END: Int = 0x11
        const val TAG_EEG_BAND: Int = 0x12
        const val TAG_PBM_DOSE: Int = 0x13
        const val TAG_VNS_HRV: Int = 0x14
        const val TAG_STIM: Int = 0x15
        const val TAG_VISUAL: Int = 0x16
        const val TAG_EEG_IMPEDANCE: Int = 0x17
        const val TAG_ADAPT_EVENT: Int = 0x18
        const val TAG_COMMAND: Int = 0x19
        const val TAG_PBM_SOCKET: Int = PbmSocketRecord.TAG
        const val TAG_HRV_SESSION: Int = 0x1B
        const val TAG_FITTING: Int = 0x1C
        const val TAG_PAUSE: Int = 0x1D

        /** The raw EEG sample block's tag, written by `np_log_eeg_sample_block()` outside the record buffer. */
        const val TAG_EEG_SAMPLES: Int = 0xEE

        // The firmware constants the lengths are built from (`np_hub_config.h`, `np_shared_constants.h`, `np_app_wire_constants.h`,
        // `np_session_fitting.h`). Each length below is the sum of the fields `np_session_log.c` writes for that tag, with the tag.

        /** `NP_HUB_PROTO_UUID_LEN`. */
        private const val UUID_LEN = 16

        /** `NP_HUB_ZONE_SLOT_COUNT`: the zone-slot PBM record carries one dose per slot. */
        private const val ZONE_SLOTS = 5

        /** `NP_EEG_CHANNELS` (T1) and `NP_EEG_SAMPLE_BYTES` (24-bit ADS1299 output). */
        private const val EEG_CHANNELS = 8
        private const val EEG_SAMPLE_BYTES = 3

        /** `NP_HUB_PROTO_PARAMS_MAX`: `np_log_command()` writes nothing for a command with more parameter bytes. */
        private const val PARAMS_MAX = 64

        /** `NP_HUB_SOCKET_MASK_BYTES`, written after a socket-addressed command's parameters. */
        private const val SOCKET_MASK_BYTES = 16

        /** `np_proto_target_kind_t`: the parser refuses any other target kind. */
        private const val TARGET_SLOT = 0x00
        private const val TARGET_SOCKET_MASK = 0x01

        /** `np_session_fitting.h`: format, hardware version, the 39-byte rules stamp, then the socket count n and n module bytes. */
        private const val FITTING_FORMAT = 2
        private const val FITTING_HDR_LEN = 42
        private const val FITTING_IDX_COUNT = 41
        private const val FITTING_MAX_SOCKETS = 128

        /** tag, session uuid, start time (4), active modality mask (4). */
        const val START_LENGTH: Int = 1 + UUID_LEN + 4 + 4

        /** tag, session uuid, duration (4), abort reason (1), active modality mask (4). */
        const val END_LENGTH: Int = 1 + UUID_LEN + 4 + 1 + 4

        /** Fixed-length records: tag to length with the tag. */
        private val FIXED: Map<Int, Int> = mapOf(
            TAG_SESSION_START to START_LENGTH,
            TAG_SESSION_END to END_LENGTH,
            TAG_EEG_BAND to 1 + 4 + 1 + 5 * 4,                  // session_ms, dominant band, five band powers
            TAG_PBM_DOSE to 1 + 4 + 1 + ZONE_SLOTS * 4 + 4,      // session_ms, slot, a dose per zone slot, irradiance
            TAG_VNS_HRV to 1 + 4 + 4 + 4 + 4 + 4,               // session_ms, RMSSD, coherence, heart rate, impedance
            TAG_STIM to 1 + 4 + 1 + 4 + 4 + 4,                  // session_ms, slot, current, charge, impedance
            TAG_VISUAL to 1 + 4 + 1 + 1,                        // session_ms, eye open, photoparoxysmal halt
            TAG_EEG_IMPEDANCE to 1 + 4 + EEG_CHANNELS * 4,      // session_ms, an impedance per channel
            TAG_PBM_SOCKET to PbmSocketRecord.LENGTH,
            TAG_HRV_SESSION to 35,                              // `NP-FW-HRV-001` §8.1.1, serialized field by field (OI-UINT16-01)
            TAG_PAUSE to 1 + 4 + 1 + 2,                         // session_ms, paused or resumed, sockets not restored
        )

        /** Walk [bytes], one session file as the hub wrote it, from its first byte. */
        fun read(bytes: ByteArray): Map2SessionFile {
            val sockets = ArrayList<ByteArray>()
            var started = false
            var ended = false
            var at = 0
            while (at < bytes.size) {
                if (ended) return Map2SessionFile(started, true, sockets, Map2FileStop(at, Map2FileStopReason.MALFORMED))
                val tag = bytes[at].toInt() and 0xFF
                if ((at == 0) != (tag == TAG_SESSION_START)) {
                    return Map2SessionFile(started, false, sockets, Map2FileStop(at, Map2FileStopReason.MALFORMED))
                }
                val length = when (val l = lengthAt(bytes, at, tag)) {
                    is Length.Of -> l.bytes
                    is Length.Stop -> return Map2SessionFile(started, false, sockets, Map2FileStop(at, l.reason))
                }
                if (bytes.size - at < length) {
                    return Map2SessionFile(started, false, sockets, Map2FileStop(at, Map2FileStopReason.TRUNCATED))
                }
                when (tag) {
                    TAG_SESSION_START -> started = true
                    TAG_SESSION_END -> ended = true
                    TAG_PBM_SOCKET -> sockets += bytes.copyOfRange(at, at + length)
                }
                at += length
            }
            return Map2SessionFile(started, ended, sockets, null)
        }

        private sealed interface Length {
            class Of(val bytes: Int) : Length
            class Stop(val reason: Map2FileStopReason) : Length
        }

        private val truncated = Length.Stop(Map2FileStopReason.TRUNCATED)
        private val malformed = Length.Stop(Map2FileStopReason.MALFORMED)

        /** The length of the record at [at], whose tag is [tag], or why it cannot be known. */
        private fun lengthAt(b: ByteArray, at: Int, tag: Int): Length {
            FIXED[tag]?.let { return Length.Of(it) }
            return when (tag) {
                TAG_COMMAND -> {
                    // tag, session_ms (4), modality, target kind, slot, accepted (1 each), parameter count (2), the parameters, and a
                    // socket mask after them for a socket-addressed command (`np_log_command()`).
                    val head = 1 + 4 + 4 + 2
                    if (b.size - at < head) return truncated
                    val kind = b[at + 6].toInt() and 0xFF
                    val params = u16le(b, at + 9)
                    if (params > PARAMS_MAX || (kind != TARGET_SLOT && kind != TARGET_SOCKET_MASK)) return malformed
                    Length.Of(head + params + if (kind == TARGET_SOCKET_MASK) SOCKET_MASK_BYTES else 0)
                }
                TAG_FITTING -> {
                    // tag, then the fitting frame (`np_log_session_fitting()`): the frame's own header says how many sockets follow.
                    if (b.size - at < 1 + FITTING_HDR_LEN) return truncated
                    val format = b[at + 1].toInt() and 0xFF
                    val n = b[at + 1 + FITTING_IDX_COUNT].toInt() and 0xFF
                    if (format != FITTING_FORMAT || n == 0 || n > FITTING_MAX_SOCKETS) return malformed
                    Length.Of(1 + FITTING_HDR_LEN + n)
                }
                TAG_EEG_SAMPLES -> {
                    // tag, session_ms (4), sample count (2), both big-endian, then the samples (`np_log_eeg_sample_block()`).
                    if (b.size - at < 7) return truncated
                    val n = ((b[at + 5].toInt() and 0xFF) shl 8) or (b[at + 6].toInt() and 0xFF)
                    if (n == 0) return malformed
                    Length.Of(7 + n * EEG_CHANNELS * EEG_SAMPLE_BYTES)
                }
                TAG_ADAPT_EVENT -> Length.Stop(Map2FileStopReason.UNDECLARED_LENGTH)
                else -> Length.Stop(Map2FileStopReason.UNKNOWN_TAG)
            }
        }

        private fun u16le(b: ByteArray, at: Int): Int = (b[at].toInt() and 0xFF) or ((b[at + 1].toInt() and 0xFF) shl 8)
    }
}
