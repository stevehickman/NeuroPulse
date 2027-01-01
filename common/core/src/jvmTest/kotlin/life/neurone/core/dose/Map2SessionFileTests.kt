package life.neurone.core.dose

import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonNull
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.boolean
import kotlinx.serialization.json.double
import kotlinx.serialization.json.int
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * A UHDR session file taken apart by the layout the hub's logger writes (`REQ-SW03-80`), and the dose totals of files that hold only
 * part of a session (`REQ-SW03-81`); `OI-NVRAM-29`, `NP-FW-NVRAM-001` D-41. The files are `common/testdata/session-file-golden.json`,
 * written by the hub's own logger in `np_log_backend_tests`.
 */
class Map2SessionFileTests {

    private val golden: JsonObject =
        Json.parseToJsonElement(javaClass.getResourceAsStream("/session-file-golden.json")!!.bufferedReader().readText()).jsonObject

    private fun case(name: String): JsonObject =
        golden.getValue("cases").jsonArray.map { it.jsonObject }.first { it.getValue("name").jsonPrimitive.content == name }

    private fun bytes(name: String): ByteArray {
        val hex = case(name).getValue("hex").jsonPrimitive.content
        return ByteArray(hex.length / 2) { hex.substring(2 * it, 2 * it + 2).toInt(16).toByte() }
    }

    /** The offsets of the records of a file the reader walks to its end, by walking prefixes: a prefix that ends on a boundary reads to its end. */
    private fun boundaries(b: ByteArray): List<Int> = (0..b.size).filter { Map2SessionFile.read(b.copyOf(it)).readToEnd }

    // @verifies REQ-SW03-80#a
    @Test
    fun everyGoldenFileIsWalkedAsTheHubsLoggerWroteIt() {
        for (c in golden.getValue("cases").jsonArray.map { it.jsonObject }) {
            val name = c.getValue("name").jsonPrimitive.content
            val expect = c.getValue("expect").jsonObject
            val file = Map2SessionFile.read(bytes(name))
            assertEquals(expect.getValue("started").jsonPrimitive.boolean, file.started, "$name: started")
            assertEquals(expect.getValue("ended").jsonPrimitive.boolean, file.ended, "$name: ended")
            val stop = expect.getValue("stop")
            if (stop is JsonNull) {
                assertNull(file.stop, "$name: read to its end")
                assertTrue(file.readToEnd)
            } else {
                val s = assertNotNull(file.stop, "$name: stops")
                assertEquals(stop.jsonObject.getValue("offset").jsonPrimitive.int, s.offset, "$name: stop offset")
                assertEquals(stop.jsonObject.getValue("reason").jsonPrimitive.content, s.reason.name, "$name: stop reason")
            }
            assertEquals(expect.getValue("socket_records").jsonPrimitive.int, file.socketRecords.size, "$name: socket records")

            val last = LinkedHashMap<Int, PbmSocketRecord>()
            for (raw in file.socketRecords) {
                val r = assertNotNull(PbmSocketRecord.decode(raw), "$name: every socket record the walk returns decodes")
                last[r.socket] = r
            }
            for (want in expect.getValue("last").jsonArray.map { it.jsonObject }) {
                val r = assertNotNull(last[want.getValue("socket").jsonPrimitive.int], "$name: socket ${want["socket"]}")
                assertEquals(want.getValue("tile").jsonPrimitive.content, r.tile.name)
                val measured = want.getValue("measured").jsonArray.map { it.jsonPrimitive.boolean }
                val dose = want.getValue("dose").jsonArray.map { it.jsonPrimitive.double }
                for (w in PbmWavelength.entries) {
                    assertEquals(measured[w.ordinal], r.measured(w), "$name: socket ${r.socket} measured at ${w.nanometres}")
                    if (measured[w.ordinal]) assertEquals(dose[w.ordinal], r.doseJPerCm2(w).toDouble(), 1e-6)
                }
            }
        }
    }

    // @verifies REQ-SW03-80#a
    @Test
    fun aRecordWhoseLengthDriftsFromTheLoggersIsNotReadPast() {
        // NP-CONV-001 §8: the comparison is falsified before it is trusted. Each record of the full file is made one byte longer, and
        // then one byte shorter, as a logger that added or dropped a field would write it. The walk never reads the changed file to its
        // end as a whole session with all four socket records.
        val full = bytes("every_record")
        val starts = boundaries(full).dropLast(1)
        assertEquals(19, starts.size, "the golden file holds 19 records")
        for (at in starts.drop(1)) {
            val longer = full.copyOfRange(0, at + 2) + byteArrayOf(0) + full.copyOfRange(at + 2, full.size)
            val shorter = full.copyOfRange(0, at + 1) + full.copyOfRange(at + 2, full.size)
            for ((what, changed) in listOf("longer" to longer, "shorter" to shorter)) {
                val f = Map2SessionFile.read(changed)
                assertFalse(f.readToEnd && f.ended && f.socketRecords.size == 4, "the record at $at made $what is noticed")
            }
        }
    }

    // @verifies REQ-SW03-80#b
    @Test
    fun theWalkStopsAtTheAdaptationEventAndNeverResumesPastIt() {
        val f = Map2SessionFile.read(bytes("adaptation_event"))
        val stop = assertNotNull(f.stop)
        assertEquals(Map2FileStopReason.UNDECLARED_LENGTH, stop.reason)
        assertEquals(Map2SessionFile.TAG_ADAPT_EVENT, bytes("adaptation_event")[stop.offset].toInt() and 0xFF)
        assertFalse(f.ended, "the session-end record after the event is not read")
        assertEquals(2, f.socketRecords.size, "only the round before the event")
    }

    // @verifies REQ-SW03-80#b
    @Test
    fun aRecordCutShortStopsTheWalkAtItsStart() {
        val full = bytes("every_record")
        val starts = boundaries(full)
        for (cut in 1 until full.size) {
            val f = Map2SessionFile.read(full.copyOf(cut))
            if (cut in starts) {
                assertTrue(f.readToEnd, "a cut at a record boundary ($cut) reads what is there")
                assertFalse(f.ended)
            } else {
                val stop = assertNotNull(f.stop, "a cut inside a record ($cut)")
                assertEquals(Map2FileStopReason.TRUNCATED, stop.reason)
                assertEquals(starts.last { it < cut }, stop.offset, "the stop is the start of the record cut short")
            }
            assertTrue(f.socketRecords.size <= 4)
        }
    }

    // @verifies REQ-SW03-80#b
    @Test
    fun aTagTheLoggerDoesNotWriteStopsTheWalk() {
        val full = bytes("every_record")
        val at = boundaries(full)[3]
        for (tag in listOf(0x00, 0x0F, 0x1E, 0x80, 0x87, 0xEF, 0xFF)) {
            val f = Map2SessionFile.read(full.copyOf(at) + byteArrayOf(tag.toByte()) + full.copyOfRange(at, full.size))
            val stop = assertNotNull(f.stop, "tag 0x${tag.toString(16)}")
            assertEquals(Map2FileStopReason.UNKNOWN_TAG, stop.reason)
            assertEquals(at, stop.offset)
        }
    }

    // @verifies REQ-SW03-80#b
    @Test
    fun recordsTheLoggerDoesNotWriteStopTheWalk() {
        val full = bytes("every_record")
        val starts = boundaries(full)
        fun malformedAt(b: ByteArray, offset: Int, what: String) {
            val stop = assertNotNull(Map2SessionFile.read(b).stop, what)
            assertEquals(Map2FileStopReason.MALFORMED, stop.reason, what)
            assertEquals(offset, stop.offset, what)
        }
        // A file that does not begin with its start record, and a start record anywhere but first.
        malformedAt(full.copyOfRange(Map2SessionFile.START_LENGTH, full.size), 0, "no start record")
        malformedAt(full.copyOf(starts[3]) + full.copyOf(Map2SessionFile.START_LENGTH) + full.copyOfRange(starts[3], full.size), starts[3], "a second start")
        // Bytes after the session-end record.
        malformedAt(full + full.copyOfRange(starts[2], starts[3]), full.size, "after the end")

        // The second record is the fitting frame, the third the socket command, the fourth the slot command.
        assertEquals(Map2SessionFile.TAG_FITTING, full[starts[1]].toInt() and 0xFF)
        assertEquals(Map2SessionFile.TAG_COMMAND, full[starts[2]].toInt() and 0xFF)
        fun with(offset: Int, value: Int) = full.copyOf().also { it[offset] = value.toByte() }
        malformedAt(with(starts[1] + 1, 1), starts[1], "a fitting frame of another format")
        malformedAt(with(starts[1] + 1 + 41, 0), starts[1], "a fitting frame naming no socket")
        malformedAt(with(starts[1] + 1 + 41, 129), starts[1], "a fitting frame naming more than 128 sockets")
        malformedAt(with(starts[2] + 6, 2), starts[2], "a command with a target kind that is neither")
        malformedAt(with(starts[2] + 9, 65), starts[2], "a command with more parameter bytes than the logger writes")
        // An EEG sample block of no samples.
        val eeg = starts.first { (full[it].toInt() and 0xFF) == Map2SessionFile.TAG_EEG_SAMPLES }
        malformedAt(with(eeg + 5, 0).also { it[eeg + 6] = 0 }, eeg, "an EEG block of no samples")
    }

    // @verifies REQ-SW03-80#c
    @Test
    fun theSocketRecordsComeBackInFileOrderWithTheFilesFlags() {
        val file = Map2SessionFile.read(bytes("every_record"))
        assertTrue(file.started && file.ended && file.readToEnd)
        assertEquals(listOf(5, 9, 5, 9), file.socketRecords.map { assertNotNull(PbmSocketRecord.decode(it)).socket })
        assertEquals(listOf(1000L, 1000L, 2000L, 2000L), file.socketRecords.map { assertNotNull(PbmSocketRecord.decode(it)).sessionMs })
        assertTrue(file.socketRecords.all { it.size == PbmSocketRecord.LENGTH && (it[0].toInt() and 0xFF) == PbmSocketRecord.TAG })
        assertEquals("Map2SessionFile(<redacted>)", file.toString())

        val empty = Map2SessionFile.read(ByteArray(0))
        assertFalse(empty.started)
        assertFalse(empty.ended)
        assertTrue(empty.socketRecords.isEmpty() && empty.readToEnd)
    }

    // ── REQ-SW03-81: a session whose file holds only part of its dose ──────────────────────────────────────────────────────────────

    private fun stored(name: String, key: String = name, owner: String = "p1") = Map2StoredSessionFile(owner, key, bytes(name))

    private fun near(expected: Double, actual: Double?) = assertEquals(expected, assertNotNull(actual), 1e-6)

    // @verifies REQ-SW03-81#a
    @Test
    fun aFileNotReadToItsEndAddsOnlyWhatCameBeforeTheStop() {
        val t = Map2DoseTotals.ofFiles("p1", listOf(stored("adaptation_event")))
        near(1.0 + 0.25, t.total(PbmWavelength.NM_660).measuredJPerCm2)
        near(2.0 + 0.75, t.total(PbmWavelength.NM_808).measuredJPerCm2)
        near(0.5, t.total(PbmWavelength.NM_1064).measuredJPerCm2)
        assertTrue(Map2DoseGap.FILE_NOT_READ_TO_END in t.gaps)
        assertFalse(Map2DoseGap.SESSION_NOT_ENDED in t.gaps, "a file not read to its end is not said to have no end")
        assertEquals(1, t.sessionsNotReadToEnd)
        assertEquals(0, t.sessionsNotEnded)
    }

    // @verifies REQ-SW03-81#b
    @Test
    fun aFileWithNoEndRecordAddsWhatIsOnFileAndSaysSo() {
        val t = Map2DoseTotals.ofFiles("p1", listOf(stored("unclean_end")))
        near(1.25, t.total(PbmWavelength.NM_660).measuredJPerCm2)
        assertTrue(Map2DoseGap.SESSION_NOT_ENDED in t.gaps)
        assertFalse(Map2DoseGap.FILE_NOT_READ_TO_END in t.gaps)
        assertEquals(1, t.sessionsNotEnded)
    }

    // @verifies REQ-SW03-81#c
    @Test
    fun aTotalIsAFloorWhenAnySessionHoldsOnlyPartOfItsDose() {
        val whole = Map2DoseTotals.ofFiles("p1", listOf(stored("every_record")))
        near(2.0 + 0.5, whole.total(PbmWavelength.NM_660).measuredJPerCm2)
        near(4.0 + 1.5, whole.total(PbmWavelength.NM_808).measuredJPerCm2)
        near(1.0, whole.total(PbmWavelength.NM_1064).measuredJPerCm2)
        assertFalse(whole.isFloor(PbmWavelength.NM_660), "every socket measured 660 and the file is whole")
        assertFalse(whole.isFloor(PbmWavelength.NM_808))
        assertTrue(whole.isFloor(PbmWavelength.NM_1064), "the base tile did not measure 1064 nm (REQ-SW03-43 (c))")

        for (part in listOf("adaptation_event", "unclean_end")) {
            val t = Map2DoseTotals.ofFiles("p1", listOf(stored("every_record", "s1"), stored(part, "s2")))
            for (w in PbmWavelength.entries) assertTrue(t.isFloor(w), "$part: ${w.nanometres} nm is a floor")
            assertEquals(2, t.sessionsCounted)
        }
    }

    // @verifies REQ-SW03-81#d
    @Test
    fun ofCopiesOfOneSessionTheFullestCounts() {
        val full = bytes("every_record")
        val starts = boundaries(full)
        // The same session copied before its HRV and end records were written: as many socket records, read to its end, not ended.
        val unfinished = full.copyOf(starts[starts.size - 3])
        assertEquals(4, Map2SessionFile.read(unfinished).socketRecords.size)
        for (order in listOf(listOf(unfinished, full), listOf(full, unfinished))) {
            val t = Map2DoseTotals.ofFiles("p1", order.map { Map2StoredSessionFile("p1", "s1", it) })
            assertEquals(1, t.sessionsCounted)
            assertFalse(Map2DoseGap.SESSION_NOT_ENDED in t.gaps, "the copy with its end record counts")
            near(2.5, t.total(PbmWavelength.NM_660).measuredJPerCm2)
        }
        // A copy cut off after the first round has fewer socket records: the full copy counts, once.
        val t = Map2DoseTotals.ofFiles("p1", listOf(stored("unclean_end", "s1"), Map2StoredSessionFile("p1", "s1", full)))
        assertEquals(1, t.sessionsCounted)
        near(2.5, t.total(PbmWavelength.NM_660).measuredJPerCm2)
    }

    // @verifies REQ-SW03-43#e
    @Test
    fun anotherPersonsFileIsNotOpened() {
        val t = Map2DoseTotals.ofFiles("p1", listOf(stored("every_record", owner = "p2"), stored("unclean_end", owner = "p1")))
        assertEquals(1, t.sessionsCounted)
        near(1.25, t.total(PbmWavelength.NM_660).measuredJPerCm2)
        assertEquals("Map2StoredSessionFile(<redacted>)", stored("every_record").toString())
    }
}
