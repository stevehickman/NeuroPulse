package life.neurone.core.dose

// The person's delivered PBM dose, one total per wavelength, built from their own UHDR session files (`OI-NVRAM-29`,
// `REQ-SW03-43`; `NP-FW-NVRAM-001` §8.5, D-41).
//
// WHERE THIS COMES FROM. The principal ruled on 2026-11-26 (`docs/human-input/oi-nvram-22-dose-accum-wavelengths.md` §7) that delivered
// dose is one total per wavelength, that it is the person's (UHDR) for their own app only, and that it never reaches the fleet. D-41 put
// the sum here: no helmet record holds it. Each session file carries one 0x1A record per tracked socket at every telemetry interval, and a
// last one at session end (`np_pst_log_telemetry()`), and each record's dose is the socket's cumulative dose for the session so far (F2).
// So the last 0x1A record of a socket in a file is that socket's dose for the session, and the person's total for a wavelength is the sum
// of those over their sessions and sockets.
//
// MAP 2. The totals are kept and shown on the person's side with Map 2 (`NP-FW-NVRAM-001` §8.3, D-19), so this file carries the Map 2
// name (D-26) and `scripts/check-map2-shdr-boundary.ts` refuses any file that names it and a fleet uploader together. Nothing here sends,
// stores or writes anything: it computes from what it is given.
//
// WHAT IT NEVER DOES. It never fills a gap. A wavelength the helmet did not measure adds nothing and is reported as not measured, never as
// zero; a wavelength with no measured contribution has no total at all. The intranasal probe adds nothing, because it reports one
// uncalibrated proxy per side and not a dose per wavelength (`np_mod_intranasal_telemetry()`, `REQ-NASAL-04`), and the totals say so.
//
// THE FILES. `Map2SessionFile` takes a session file apart into its records (`REQ-SW03-80`), and [Map2DoseSession.of] hands its 0x1A
// records here with what the walk could not read: a file not read to its end, or one with no session-end record, makes that session's
// dose the part on file, and the totals say so (`REQ-SW03-81`).
//
// WHAT IT DOES NOT HAVE YET (`OI-NVRAM-29`): the path that brings the person's session files from the helmet to the app (`NP-FW-HUB-001`
// §2, `OI-SIMFW-71`), and the helmet's per-person files that say whose a file is (`NP-FW-EMMC-002` §C.8.3). The caller hands in each
// session with its owner and a key naming the session.

/** The three wavelengths a lattice socket record carries, in the record's order (`np_pst_socket_record_t.dose_J_cm2`). */
enum class PbmWavelength(val nanometres: Int) {
    NM_660(660),
    NM_808(808),
    NM_1064(1064),
}

/** The two lattice tile kinds a 0x1A record can name (`np_hub_mod_type_t`). A base tile has no 1064 nm channel and no 1064 nm reading. */
enum class PbmTileKind(val code: Int) {
    BASE(0x01),
    SMART(0x02),
}

/**
 * One 0x1A record: one lattice socket's telemetry at one moment of a session (`np_log_pbm_socket()`, `np_session_log.h`). Only what the
 * dose total needs is kept; the irradiance and the NTC readings are read past.
 */
class PbmSocketRecord internal constructor(
    /** Milliseconds since the session started. */
    val sessionMs: Long,
    /** The socket address, 0 to 127. */
    val socket: Int,
    val tile: PbmTileKind,
    /** `NP_PST_FLAG_*`: bits 0 to 2 say which wavelengths' photodiodes were read. */
    val flags: Int,
    private val dose: FloatArray,
) {
    /** Whether the photodiodes for [w] were read: without it the record's dose for [w] is not a measurement. */
    fun measured(w: PbmWavelength): Boolean = flags and (1 shl (PD_VALID_SHIFT + w.ordinal)) != 0

    /** The socket's cumulative dose for the session at [w], J/cm², as the record carries it. Meaningful only when [measured]. */
    fun doseJPerCm2(w: PbmWavelength): Float = dose[w.ordinal]

    /** The record is the person's treatment (UHDR): its text names it and nothing in it (`SWR-MG-28` (f)). */
    override fun toString(): String = "PbmSocketRecord(<redacted>)"

    companion object {
        /** `NP_LOG_TAG_UHDR_PBM_SOCKET`. */
        const val TAG: Int = 0x1A

        /**
         * The record's length with its tag (`np_session_log.h`): tag 1, session_ms 4, socket 1, kind 1, flags 1, NTC 4, NTC peak 4,
         * dose 3 × 4, irradiance 3 × 4. Little-endian, as the hub's Cortex-M7 writes it.
         */
        const val LENGTH: Int = 40

        /** `NP_PST_FLAG_PD_VALID_SHIFT`. */
        private const val PD_VALID_SHIFT = 0

        /** `NP_HUB_SOCKET_MASK_BYTES` × 8: the 7-bit socket address domain. */
        private const val SOCKET_DOMAIN = 128

        private const val OFF_SESSION_MS = 1
        private const val OFF_SOCKET = 5
        private const val OFF_KIND = 6
        private const val OFF_FLAGS = 7
        private const val OFF_DOSE = 16

        /**
         * The record at [offset] in [bytes], or null when it is not one: too short, another tag, a socket outside the domain, a kind that
         * is not a lattice tile, or a measured dose that is not a finite number of zero or more. A record that is not one is never read
         * as a dose.
         */
        fun decode(bytes: ByteArray, offset: Int = 0): PbmSocketRecord? {
            if (offset < 0 || bytes.size - offset < LENGTH) return null
            if (bytes[offset].toInt() and 0xFF != TAG) return null
            val socket = bytes[offset + OFF_SOCKET].toInt() and 0xFF
            if (socket >= SOCKET_DOMAIN) return null
            val kindCode = bytes[offset + OFF_KIND].toInt() and 0xFF
            val tile = PbmTileKind.entries.firstOrNull { it.code == kindCode } ?: return null
            val flags = bytes[offset + OFF_FLAGS].toInt() and 0xFF
            val dose = FloatArray(3) { Float.fromBits(u32(bytes, offset + OFF_DOSE + 4 * it).toInt()) }
            val record = PbmSocketRecord(u32(bytes, offset + OFF_SESSION_MS), socket, tile, flags, dose)
            for (w in PbmWavelength.entries) {
                if (record.measured(w)) {
                    val d = record.doseJPerCm2(w)
                    if (!d.isFinite() || d < 0f) return null
                }
            }
            return record
        }

        private fun u32(b: ByteArray, at: Int): Long =
            (b[at].toLong() and 0xFF) or ((b[at + 1].toLong() and 0xFF) shl 8) or
                ((b[at + 2].toLong() and 0xFF) shl 16) or ((b[at + 3].toLong() and 0xFF) shl 24)
    }
}

/**
 * One of a person's session files, as far as dose goes.
 *
 * @property owner the opaque profile identifier of the person the file belongs to (`NP-FW-EMMC-002` §C.8.2). A file is summed only into
 *   its owner's totals.
 * @property sessionKey names the hub session, the same in every download that carries it and different for every other session of that
 *   person, on any helmet. A session counts once however many downloads carry it.
 * @property socketRecords the file's 0x1A records, each [PbmSocketRecord.LENGTH] bytes from its tag, in the order the file holds them.
 * @property readToEnd the file was read to its last byte. When it was not ([Map2SessionFile.stop]), its later records are missing, and
 *   this session's dose is the part before the stop.
 * @property ended the file holds its session-end record. When it does not (and was read to its end), the session ended uncleanly or was
 *   copied before it finished, and nothing says what was delivered after its last record.
 */
class Map2DoseSession(
    val owner: String,
    val sessionKey: String,
    val socketRecords: List<ByteArray>,
    val readToEnd: Boolean = true,
    val ended: Boolean = true,
) {
    override fun toString(): String = "Map2DoseSession(<redacted>)"

    companion object {
        /** The session [file] holds, which belongs to [owner] and is named by [sessionKey]. */
        fun of(owner: String, sessionKey: String, file: Map2SessionFile): Map2DoseSession =
            Map2DoseSession(owner, sessionKey, file.socketRecords, file.readToEnd, file.ended)
    }
}

/**
 * One session file the app holds for a person, as the helmet wrote it (`REQ-SW03-82`).
 *
 * @property owner whose file it is: the profile the helmet served it to (`NP-FW-EMMC-002` §C.8.3).
 * @property sessionKey names the hub session, as [Map2DoseSession.sessionKey].
 * @property bytes the file, unread.
 */
class Map2StoredSessionFile(val owner: String, val sessionKey: String, val bytes: ByteArray) {
    override fun toString(): String = "Map2StoredSessionFile(<redacted>)"
}

/** What a total leaves out. Each is shown with the totals, so a gap is never read as no dose. */
enum class Map2DoseGap {
    /**
     * At least one socket in at least one session had a wavelength whose photodiodes were not read (PD-valid clear in its last record),
     * other than a base tile's 1064 nm. That socket added nothing for that wavelength.
     */
    NOT_MEASURED,

    /** At least one base tile was counted. A base tile has no 1064 nm reading, so its 1064 nm row is not measured, not zero. */
    BASE_TILE_1064_NOT_MEASURED,

    /**
     * The intranasal probe is never in the totals: it reports one uncalibrated proxy per side, not a dose per wavelength
     * (`np_mod_intranasal_telemetry()`, `REQ-NASAL-04`), until it is calibrated per wavelength. Always present.
     */
    INTRANASAL_NOT_PER_WAVELENGTH,

    /** At least one session held a 0x1A record that could not be read. The total is what the readable records give. */
    UNREADABLE_RECORDS,

    /**
     * At least one session file could not be read to its end (`Map2SessionFile.stop`): an adaptation event, whose length the file does not
     * say, a record cut short, or bytes the logger does not write. That session adds only what came before the stop, so every total is a
     * floor.
     */
    FILE_NOT_READ_TO_END,

    /**
     * At least one session file, read to its end, has no session-end record: the session ended uncleanly or was copied before it finished.
     * It adds what was recorded up to its last record, and nothing says what came after, so every total is a floor.
     */
    SESSION_NOT_ENDED,
}

/**
 * One wavelength's total.
 *
 * @property measuredJPerCm2 the sum of the measured contributions, J/cm², or null when nothing was measured at this wavelength: then there
 *   is no total, and the screen says "not measured", never 0.
 * @property measuredSockets socket-sessions that added a measured dose here.
 * @property notMeasuredSockets socket-sessions that added nothing here because the photodiodes were not read (base tiles' 1064 nm included).
 */
class Map2WavelengthTotal internal constructor(
    val wavelength: PbmWavelength,
    val measuredJPerCm2: Double?,
    val measuredSockets: Int,
    val notMeasuredSockets: Int,
) {
    /** True when at least one socket-session is missing from [measuredJPerCm2]: the total, if any, is a floor, labelled as such. */
    val incomplete: Boolean get() = notMeasuredSockets > 0

    override fun toString(): String = "Map2WavelengthTotal(<redacted>)"
}

/** One person's dose totals. */
class Map2DoseTotals internal constructor(
    val owner: String,
    private val perWavelength: Map<PbmWavelength, Map2WavelengthTotal>,
    /** Distinct sessions of this person that were summed. */
    val sessionsCounted: Int,
    /** Of those, sessions holding at least one 0x1A record that could not be read. */
    val sessionsWithUnreadableRecords: Int,
    /** What the totals leave out. Never empty: [Map2DoseGap.INTRANASAL_NOT_PER_WAVELENGTH] is always there. */
    val gaps: Set<Map2DoseGap>,
    /** Of the sessions counted, those whose file could not be read to its end ([Map2DoseGap.FILE_NOT_READ_TO_END]). */
    val sessionsNotReadToEnd: Int = 0,
    /** Of the sessions counted, those whose file was read to its end and has no session-end record ([Map2DoseGap.SESSION_NOT_ENDED]). */
    val sessionsNotEnded: Int = 0,
) {
    fun total(w: PbmWavelength): Map2WavelengthTotal = perWavelength.getValue(w)

    /**
     * True when [w]'s total, if there is one, is a floor and is shown as one: a socket-session added nothing at [w] because it was not
     * measured, or a session's file holds only part of its dose (not read to its end, or no session-end record).
     */
    fun isFloor(w: PbmWavelength): Boolean = total(w).incomplete || sessionsNotReadToEnd > 0 || sessionsNotEnded > 0

    override fun toString(): String = "Map2DoseTotals(<redacted>)"

    companion object {
        /**
         * [owner]'s totals from session files as the app holds them: each of [owner]'s files is walked ([Map2SessionFile.read]) and its
         * session summed as [of] sums sessions. A file of anyone else is not opened.
         */
        fun ofFiles(owner: String, files: Collection<Map2StoredSessionFile>): Map2DoseTotals =
            of(owner, files.filter { it.owner == owner }.map { Map2DoseSession.of(it.owner, it.sessionKey, Map2SessionFile.read(it.bytes)) })

        /**
         * [owner]'s totals from [sessions]. A session of anyone else is not counted, whatever it holds. A session whose key appears more
         * than once is counted once, from the copy with the most records, and of copies with as many, one that ends, then one read to its
         * end: a session file is only ever appended to (`NP-FW-HUB-001` §6.5), so a shorter copy is an earlier part of the same file.
         */
        fun of(owner: String, sessions: Collection<Map2DoseSession>): Map2DoseTotals {
            val fullest = compareBy<Map2DoseSession>({ it.socketRecords.size }, { it.ended }, { it.readToEnd })
            val own = sessions.filter { it.owner == owner }
                .groupBy { it.sessionKey }
                .values
                .map { copies -> copies.maxWith(fullest) }

            val sum = DoubleArray(3)
            val measured = IntArray(3)
            val notMeasured = IntArray(3)
            var anyNotMeasured = false
            var anyBase = false
            var unreadableSessions = 0

            for (session in own) {
                var unreadable = false
                // The last readable record per socket, in file order: each record is the socket's cumulative dose so far (F2).
                val last = LinkedHashMap<Int, PbmSocketRecord>()
                for (raw in session.socketRecords) {
                    val r = if (raw.size == PbmSocketRecord.LENGTH) PbmSocketRecord.decode(raw) else null
                    if (r == null) { unreadable = true; continue }
                    last[r.socket] = r
                }
                if (unreadable) unreadableSessions++
                for (r in last.values) {
                    if (r.tile == PbmTileKind.BASE) anyBase = true
                    for (w in PbmWavelength.entries) {
                        val i = w.ordinal
                        if (r.measured(w)) {
                            sum[i] += r.doseJPerCm2(w).toDouble()
                            measured[i]++
                        } else {
                            notMeasured[i]++
                            if (!(w == PbmWavelength.NM_1064 && r.tile == PbmTileKind.BASE)) anyNotMeasured = true
                        }
                    }
                }
            }

            val totals = PbmWavelength.entries.associateWith { w ->
                val i = w.ordinal
                Map2WavelengthTotal(w, if (measured[i] > 0) sum[i] else null, measured[i], notMeasured[i])
            }
            val notReadToEnd = own.count { !it.readToEnd }
            val notEnded = own.count { it.readToEnd && !it.ended }
            val gaps = buildSet {
                if (anyNotMeasured) add(Map2DoseGap.NOT_MEASURED)
                if (anyBase) add(Map2DoseGap.BASE_TILE_1064_NOT_MEASURED)
                add(Map2DoseGap.INTRANASAL_NOT_PER_WAVELENGTH)
                if (unreadableSessions > 0) add(Map2DoseGap.UNREADABLE_RECORDS)
                if (notReadToEnd > 0) add(Map2DoseGap.FILE_NOT_READ_TO_END)
                if (notEnded > 0) add(Map2DoseGap.SESSION_NOT_ENDED)
            }
            return Map2DoseTotals(owner, totals, own.size, unreadableSessions, gaps, notReadToEnd, notEnded)
        }
    }
}
