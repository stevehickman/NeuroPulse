package life.neurone.core.dose

import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/** The person's dose per wavelength from their own session files (`REQ-SW03-43`, `OI-NVRAM-29`; `NP-FW-NVRAM-001` D-41). */
class Map2DoseTotalsTests {

    private val pd660 = 0x01
    private val pd808 = 0x02
    private val pd1064 = 0x04

    /** A 0x1A record as `np_log_pbm_socket()` writes it, little-endian. */
    private fun record(
        socket: Int,
        dose: FloatArray,
        flags: Int,
        kind: Int = PbmTileKind.SMART.code,
        sessionMs: Long = 1_000,
        tag: Int = PbmSocketRecord.TAG,
    ): ByteArray {
        val b = ByteArray(PbmSocketRecord.LENGTH)
        fun put32(at: Int, v: Int) { for (k in 0 until 4) b[at + k] = (v ushr (8 * k)).toByte() }
        b[0] = tag.toByte()
        put32(1, sessionMs.toInt())
        b[5] = socket.toByte()
        b[6] = kind.toByte()
        b[7] = flags.toByte()
        put32(8, 30.5f.toRawBits())   // NTC now
        put32(12, 31.0f.toRawBits())  // NTC peak
        for (w in 0 until 3) put32(16 + 4 * w, dose[w].toRawBits())
        for (w in 0 until 3) put32(28 + 4 * w, 99f.toRawBits()) // irradiance, read past
        return b
    }

    private fun all(d660: Float, d808: Float, d1064: Float) = floatArrayOf(d660, d808, d1064)

    private fun near(expected: Double, actual: Double?) {
        assertNotNull(actual)
        assertEquals(expected, actual, 1e-6)
    }

    // @verifies REQ-SW03-43#a
    @Test
    fun aRecordIsDecodedFromTheHubLayout() {
        val r = assertNotNull(PbmSocketRecord.decode(record(77, all(1.5f, 2.25f, 0.5f), pd660 or pd1064, sessionMs = 123_456)))
        assertEquals(123_456L, r.sessionMs)
        assertEquals(77, r.socket)
        assertEquals(PbmTileKind.SMART, r.tile)
        assertTrue(r.measured(PbmWavelength.NM_660))
        assertFalse(r.measured(PbmWavelength.NM_808))
        assertTrue(r.measured(PbmWavelength.NM_1064))
        assertEquals(1.5f, r.doseJPerCm2(PbmWavelength.NM_660))
        assertEquals(0.5f, r.doseJPerCm2(PbmWavelength.NM_1064))
        assertEquals("PbmSocketRecord(<redacted>)", r.toString())
    }

    // @verifies REQ-SW03-43#a
    @Test
    fun aRecordThatIsNotOneIsNeverReadAsADose() {
        val good = record(3, all(1f, 1f, 1f), pd660 or pd808 or pd1064)
        assertNull(PbmSocketRecord.decode(good.copyOf(PbmSocketRecord.LENGTH - 1)), "short")
        assertNull(PbmSocketRecord.decode(record(3, all(1f, 1f, 1f), pd660, tag = 0x13)), "another tag")
        assertNull(PbmSocketRecord.decode(record(128, all(1f, 1f, 1f), pd660)), "socket outside the 7-bit domain")
        assertNull(PbmSocketRecord.decode(record(3, all(1f, 1f, 1f), pd660, kind = 0x03)), "the intranasal probe is not a lattice tile")
        assertNull(PbmSocketRecord.decode(record(3, all(Float.NaN, 1f, 1f), pd660)), "a measured dose that is not a number")
        assertNull(PbmSocketRecord.decode(record(3, all(-1f, 1f, 1f), pd660)), "a negative measured dose")
        // An unmeasured wavelength's value is not a measurement, so it does not refuse the record.
        assertNotNull(PbmSocketRecord.decode(record(3, all(1f, Float.NaN, 1f), pd660)))
    }

    // @verifies REQ-SW03-43#a
    @Test
    fun eachSocketContributesOnlyItsLastRecordInTheFile() {
        // Socket 5 is logged three times (cumulative 1, 2, 3 J/cm² at 660); socket 9 twice, interleaved. Summing every record would give
        // 1 + 2 + 3 + 0.5 + 4 = 10.5 at 660; the session's dose is 3 + 4 = 7.
        val session = Map2DoseSession(
            owner = "p-a",
            sessionKey = "s-1",
            socketRecords = listOf(
                record(5, all(1f, 0.1f, 0f), pd660 or pd808 or pd1064, sessionMs = 1_000),
                record(9, all(0.5f, 0.2f, 0f), pd660 or pd808 or pd1064, sessionMs = 1_000),
                record(5, all(2f, 0.2f, 0f), pd660 or pd808 or pd1064, sessionMs = 2_000),
                record(9, all(4f, 0.4f, 0f), pd660 or pd808 or pd1064, sessionMs = 2_000),
                record(5, all(3f, 0.3f, 0f), pd660 or pd808 or pd1064, sessionMs = 2_400),
            ),
        )
        val t = Map2DoseTotals.of("p-a", listOf(session))
        near(7.0, t.total(PbmWavelength.NM_660).measuredJPerCm2)
        near(0.7, t.total(PbmWavelength.NM_808).measuredJPerCm2)
        near(0.0, t.total(PbmWavelength.NM_1064).measuredJPerCm2) // measured, and measured as zero
        assertEquals(2, t.total(PbmWavelength.NM_660).measuredSockets)
        assertEquals(1, t.sessionsCounted)
    }

    // @verifies REQ-SW03-43#b
    @Test
    fun totalsAreSummedOverThePersonsSessionsAndASessionCountsOnce() {
        val s1 = Map2DoseSession("p-a", "s-1", listOf(record(5, all(3f, 1f, 0.25f), pd660 or pd808 or pd1064)))
        val s2 = Map2DoseSession("p-a", "s-2", listOf(record(5, all(2f, 1f, 0.5f), pd660 or pd808 or pd1064), record(6, all(1f, 1f, 0.25f), pd660 or pd808 or pd1064)))
        // s-1 again, from a second download: counted once. And s-2 as an earlier, shorter copy: the longer copy is the session.
        val s1Again = Map2DoseSession("p-a", "s-1", listOf(record(5, all(3f, 1f, 0.25f), pd660 or pd808 or pd1064)))
        val s2Prefix = Map2DoseSession("p-a", "s-2", listOf(record(5, all(2f, 1f, 0.5f), pd660 or pd808 or pd1064)))
        val t = Map2DoseTotals.of("p-a", listOf(s1, s2Prefix, s2, s1Again))
        assertEquals(2, t.sessionsCounted)
        near(6.0, t.total(PbmWavelength.NM_660).measuredJPerCm2)
        near(3.0, t.total(PbmWavelength.NM_808).measuredJPerCm2)
        near(1.0, t.total(PbmWavelength.NM_1064).measuredJPerCm2)
        assertEquals(3, t.total(PbmWavelength.NM_660).measuredSockets)
        assertEquals(setOf(Map2DoseGap.INTRANASAL_NOT_PER_WAVELENGTH), t.gaps)
    }

    // @verifies REQ-SW03-43#c
    @Test
    fun aBaseTilesTenSixtyFourRowIsNotMeasuredNotZero() {
        // Only base tiles: 1064 nm has no total at all, and the totals say why.
        val s = Map2DoseSession("p-a", "s-1", listOf(record(5, all(2f, 1f, 0f), pd660 or pd808, kind = PbmTileKind.BASE.code)))
        val t = Map2DoseTotals.of("p-a", listOf(s))
        val nir = t.total(PbmWavelength.NM_1064)
        assertNull(nir.measuredJPerCm2, "not measured is not 0")
        assertEquals(0, nir.measuredSockets)
        assertEquals(1, nir.notMeasuredSockets)
        assertTrue(nir.incomplete)
        assertTrue(Map2DoseGap.BASE_TILE_1064_NOT_MEASURED in t.gaps)
        assertFalse(Map2DoseGap.NOT_MEASURED in t.gaps, "a base tile's 1064 row is its own gap")
        near(2.0, t.total(PbmWavelength.NM_660).measuredJPerCm2)
        assertFalse(t.total(PbmWavelength.NM_660).incomplete)
    }

    // @verifies REQ-SW03-43#c
    @Test
    fun aWavelengthWithoutItsPdValidBitAddsNothingAndIsLabelled() {
        // Socket 5's last record has 808 unread, with a value in the field: it must not be summed. Socket 6 measured 808.
        val s = Map2DoseSession(
            "p-a", "s-1",
            listOf(
                record(5, all(1f, 0.9f, 0.1f), pd660 or pd808 or pd1064),
                record(6, all(1f, 0.5f, 0.1f), pd660 or pd808 or pd1064),
                record(5, all(2f, 7f, 0.2f), pd660 or pd1064),
            ),
        )
        val t = Map2DoseTotals.of("p-a", listOf(s))
        val nir = t.total(PbmWavelength.NM_808)
        near(0.5, nir.measuredJPerCm2)
        assertEquals(1, nir.measuredSockets)
        assertEquals(1, nir.notMeasuredSockets)
        assertTrue(nir.incomplete)
        assertTrue(Map2DoseGap.NOT_MEASURED in t.gaps)
        assertFalse(Map2DoseGap.BASE_TILE_1064_NOT_MEASURED in t.gaps)
    }

    // @verifies REQ-SW03-43#d
    @Test
    fun theIntranasalProbeIsAlwaysLabelledAndNeverSummed() {
        val none = Map2DoseTotals.of("p-a", emptyList())
        assertEquals(setOf(Map2DoseGap.INTRANASAL_NOT_PER_WAVELENGTH), none.gaps)
        for (w in PbmWavelength.entries) assertNull(none.total(w).measuredJPerCm2)
        // A record naming the probe's module type is not a lattice record: it adds nothing and is reported as unreadable.
        val s = Map2DoseSession("p-a", "s-1", listOf(record(0, all(5f, 5f, 0f), pd660 or pd808, kind = 0x03)))
        val t = Map2DoseTotals.of("p-a", listOf(s))
        for (w in PbmWavelength.entries) assertNull(t.total(w).measuredJPerCm2)
        assertTrue(Map2DoseGap.INTRANASAL_NOT_PER_WAVELENGTH in t.gaps)
        assertTrue(Map2DoseGap.UNREADABLE_RECORDS in t.gaps)
        assertEquals(1, t.sessionsWithUnreadableRecords)
    }

    // @verifies REQ-SW03-43#e
    @Test
    fun aSharedHelmetNeverMixesPeople() {
        // Two people on one clinic helmet, the same sockets, overlapping keys: each total is that person's alone.
        val a1 = Map2DoseSession("p-a", "s-1", listOf(record(5, all(3f, 1f, 0f), pd660 or pd808 or pd1064)))
        val b1 = Map2DoseSession("p-b", "s-1", listOf(record(5, all(10f, 20f, 0f), pd660 or pd808 or pd1064)))
        val b2 = Map2DoseSession("p-b", "s-2", listOf(record(5, all(1f, 2f, 0f), pd660 or pd808, kind = PbmTileKind.BASE.code)))
        val all = listOf(a1, b1, b2)
        val a = Map2DoseTotals.of("p-a", all)
        val b = Map2DoseTotals.of("p-b", all)
        assertEquals("p-a", a.owner)
        assertEquals(1, a.sessionsCounted)
        near(3.0, a.total(PbmWavelength.NM_660).measuredJPerCm2)
        near(1.0, a.total(PbmWavelength.NM_808).measuredJPerCm2)
        assertFalse(Map2DoseGap.BASE_TILE_1064_NOT_MEASURED in a.gaps, "p-b's base tile is not p-a's gap")
        assertEquals(2, b.sessionsCounted, "p-a's s-1 is not p-b's s-1")
        near(11.0, b.total(PbmWavelength.NM_660).measuredJPerCm2)
        near(22.0, b.total(PbmWavelength.NM_808).measuredJPerCm2)
        assertTrue(Map2DoseGap.BASE_TILE_1064_NOT_MEASURED in b.gaps)
        val nobody = Map2DoseTotals.of("p-c", all)
        assertEquals(0, nobody.sessionsCounted)
        assertNull(nobody.total(PbmWavelength.NM_660).measuredJPerCm2)
    }

    // @verifies REQ-SW03-43#a
    @Test
    fun anUnreadableRecordAddsNothingAndIsLabelled() {
        val bad = record(5, all(100f, 100f, 100f), pd660 or pd808 or pd1064).also { it[0] = 0x13 }
        val s = Map2DoseSession("p-a", "s-1", listOf(record(5, all(2f, 1f, 0.5f), pd660 or pd808 or pd1064), bad, ByteArray(12)))
        val t = Map2DoseTotals.of("p-a", listOf(s))
        near(2.0, t.total(PbmWavelength.NM_660).measuredJPerCm2)
        assertTrue(Map2DoseGap.UNREADABLE_RECORDS in t.gaps)
        assertEquals(1, t.sessionsWithUnreadableRecords)
        assertEquals("Map2DoseTotals(<redacted>)", t.toString())
    }
}
