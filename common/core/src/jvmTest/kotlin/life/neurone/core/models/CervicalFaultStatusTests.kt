package life.neurone.core.models

import life.neurone.core.protocol.GattUuidStrings
import life.neurone.core.ble.GattParser
import life.neurone.core.protocol.ProfileTagState
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue
import java.util.UUID

// Parity with the GATTParserTests of the retired SwiftUI app (CVNS_FAULT_STATUS + ledger) — NP-SW-FAULTMSG-001 P3/P4
// and the per-user cardiac scope. Version 3 names each session by its random UHDR ID (REQ-FWHUB-122, REQ-SW03-84).
class CervicalFaultStatusTests {

    /** A session ID as the hub draws it (REQ-FWHUB-121): [n] in the first byte, and never one repeated byte. */
    private fun sid(n: Int): String = (0 until 16).joinToString("") { (((n + 11 * it) and 0xFF) + 0x100).toString(16).substring(1) }

    private fun bytesOf(hex: String) = ByteArray(hex.length / 2) { hex.substring(2 * it, 2 * it + 2).toInt(16).toByte() }

    /** Header [version, state, n, flags] + n × [16-byte session ID, kind, side mask, 0, 0]. */
    private fun frame(state: Int, records: List<Triple<String, Int, Int>>, flags: Int = 0x80, version: Int = 0x03): ByteArray {
        var b = byteArrayOf(version.toByte(), state.toByte(), records.size.toByte(), flags.toByte())
        for ((id, k, m) in records) b += bytesOf(id) + byteArrayOf(k.toByte(), m.toByte(), 0, 0)
        return b
    }

    private fun status(vararg records: Triple<String, Int, Int>) = assertNotNull(CervicalFaultStatus.fromWire(frame(0, records.toList())))

    /** The bytes np_cvns_fault_summary_tests.c (test_golden_frame_matches_app_parser) builds from the hub's own code. */
    private val golden = bytesOf(
        "03020382" +
            "9f1c4e07d28831b56ae0137c5502fb4d" + "02000000" +
            "0123456789abcdeffedcba9876543210" + "01000000" +
            "c35a00ff11223344807f01fe10ef9966" + "04020000",
    )

    // @verifies REQ-SW03-03 REQ-SW03-84#a
    @Test
    fun parsesTheHubsGoldenFrame() {
        val s = assertNotNull(GattParser.parseCervicalFaultStatus(golden))
        assertEquals(CervicalFaultStatus.ReenableState.AWAIT_CONFIRM, s.reenableState)
        assertEquals(
            listOf("9f1c4e07d28831b56ae0137c5502fb4d", "0123456789abcdeffedcba9876543210", "c35a00ff11223344807f01fe10ef9966"),
            s.records.map { it.sessionId },
            "every byte of each ID, in order, as lowercase hex",
        )
        assertEquals(
            listOf(CervicalFaultRecord.Kind.SIGNAL_LOST, CervicalFaultRecord.Kind.HEART_RATE_CHANGE,
                CervicalFaultRecord.Kind.PAD_CONTACT),
            s.records.map { it.kind })
        assertEquals(CervicalFaultRecord.Message.HR_CHANGE, s.records[1].message)
        assertEquals(CervicalFaultRecord.Message.PAD_RIGHT, s.records[2].message)
        assertTrue(s.outstanding && s.reportValid)
    }

    // @verifies REQ-SW03-03 REQ-SW03-84#b
    @Test
    fun rejectsMalformed() {
        assertNull(CervicalFaultStatus.fromWire(byteArrayOf(0x01, 0, 0, 0)), "version 1 (never deployed) is refused")
        assertNull(CervicalFaultStatus.fromWire(byteArrayOf(0x02, 0, 0, 0)), "version 2, which carried the device session count")
        assertNull(CervicalFaultStatus.fromWire(byteArrayOf(0x02, 0, 1, 0x80.toByte(), 41, 0, 0, 0, 1, 0, 0, 0)),
            "a version 2 frame with its 8-byte record")
        assertNull(CervicalFaultStatus.fromWire(byteArrayOf(0x04, 0, 0, 0)), "version")
        assertNull(CervicalFaultStatus.fromWire(byteArrayOf(0x03, 9, 0, 0)), "state")
        assertNull(CervicalFaultStatus.fromWire(frame(0, listOf(Triple(sid(1), 9, 0)))), "kind")
        assertNull(CervicalFaultStatus.fromWire(frame(0, listOf(Triple(sid(1), 1, 0x01)))), "side on non-pad")
        assertNull(CervicalFaultStatus.fromWire(frame(0, listOf(Triple(sid(1), 4, 0x04)))), "reserved side bit")
        val reserved = frame(0, listOf(Triple(sid(1), 1, 0)))
        reserved[reserved.size - 1] = 1
        assertNull(CervicalFaultStatus.fromWire(reserved), "reserved byte")
        val short = frame(0, listOf(Triple(sid(1), 1, 0)))
        assertNull(CervicalFaultStatus.fromWire(short.copyOf(short.size - 1)), "length")
        assertNull(CervicalFaultStatus.fromWire(frame(0, (1..5).map { Triple(sid(it), 1, 0) })), "n > 4")
        assertNull(CervicalFaultStatus.fromWire(frame(0, listOf(Triple("00".repeat(16), 1, 0)))), "an all-zero ID, what an absent ID reads as")
        assertNull(CervicalFaultStatus.fromWire(frame(0, listOf(Triple("ff".repeat(16), 1, 0)))), "an all-0xFF ID")
        assertNull(CervicalFaultStatus.fromWire(frame(0, listOf(Triple(sid(1), 1, 0), Triple("5a".repeat(16), 2, 0)))),
            "one bad ID refuses the whole frame, never half of it")
        assertNotNull(CervicalFaultStatus.fromWire(frame(0, listOf(Triple(sid(1), 1, 0)))), "the same frame with a drawn ID reads")
    }

    // @verifies REQ-SW03-03
    @Test
    fun flagsCarryPerUserBlockAndBlanketWarning() {
        fun flags(f: Int) = CervicalFaultStatus.fromWire(frame(0, emptyList(), f))
        assertEquals(false, flags(0x80)?.outstanding)
        assertEquals(true, flags(0x83)?.userBlocked)
        assertEquals(false, flags(0x83)?.outstandingForAnotherUser, "it is this user's own block")
        assertEquals(true, flags(0x82)?.outstandingForAnotherUser, "someone else's cutoff")
        assertNull(flags(0x04), "reserved flag bit")
        assertNull(flags(0x40), "reserved flag bit")
    }

    // @verifies REQ-FAULTMSG-01#d
    @Test
    fun nothingOutstandingIsKnownOnlyFromAValidReport() {
        fun flags(f: Int) = CervicalFaultStatus.fromWire(frame(0, emptyList(), f))
        assertEquals(true, flags(0x80)?.knownNothingOutstanding, "a valid report of nothing outstanding")
        assertEquals(false, flags(0x00)?.knownNothingOutstanding, "no valid report: unknown, not nothing")
        assertEquals(false, flags(0x00)?.reportValid)
        assertEquals(false, flags(0x82)?.knownNothingOutstanding, "someone is held")
        assertNull(flags(0x02), "a flag without the valid bit is not the hub's answer")
        assertNull(flags(0x01), "a flag without the valid bit is not the hub's answer")
    }

    private val serial = "NP-0001".encodeToByteArray()
    private val legacyId = "04030201-0000-4000-8000-000000000000"
    private val fresh = ProfileTagState(secret = "11".repeat(32), legacy = false)
    private val old = fresh.copy(legacy = true)
    private fun status(flags: Int) = assertNotNull(CervicalFaultStatus.fromWire(frame(0, emptyList(), flags)))

    // @verifies REQ-FAULTMSG-01#a
    @Test
    fun theTagIsThePerHelmetHmacFromTheSharedCore() {
        assertEquals(0x25DD_4FD5L, ActiveUserTag.derived(fresh, serial), "the core's reference vector")
        assertTrue(ActiveUserTag.derived(fresh, "NP-0002".encodeToByteArray()) != 0x25DD_4FD5L, "another helmet, another tag")
        assertNull(ActiveUserTag.derived(fresh, ByteArray(0)), "no helmet, no tag")
        assertNull(ActiveUserTag.derived(fresh.copy(secret = "zz"), serial), "a malformed secret names nobody")
        assertEquals(listOf<Byte>(0x01, 0x02, 0x03, 0x04), ActiveUserTag.toWire(0x0403_0201L).toList())
    }

    // @verifies REQ-FAULTMSG-01#c
    @Test
    fun aLegacyProfileKeepsItsOldTagUntilAValidReportSaysNobodyIsHeld() {
        val legacyTag = 0x0102_0304L
        assertEquals(legacyTag, ActiveUserTag.legacy(legacyId))
        assertEquals(ActiveUserTag.Choice(legacyTag), ActiveUserTag.choose(legacyId, old, serial, null), "no status yet")
        assertEquals(ActiveUserTag.Choice(legacyTag), ActiveUserTag.choose(legacyId, old, serial, status(0x00)), "no valid report")
        assertEquals(ActiveUserTag.Choice(legacyTag), ActiveUserTag.choose(legacyId, old, serial, status(0x82)), "someone is held")
        assertEquals(ActiveUserTag.Choice(legacyTag), ActiveUserTag.choose(legacyId, old, serial, status(0x83)), "this person is held")
        assertEquals(ActiveUserTag.Choice(0x25DD_4FD5L, moveTo = 0x25DD_4FD5L), ActiveUserTag.choose(legacyId, old, serial, status(0x80)),
            "a valid report of nothing outstanding: move, recording it first")
        val moved = old.copy(migrated = listOf(0x25DD_4FD5L))
        assertEquals(ActiveUserTag.Choice(0x25DD_4FD5L), ActiveUserTag.choose(legacyId, moved, serial, status(0x83)),
            "once moved, the old tag is never named to that helmet again, held or not")
        assertEquals(ActiveUserTag.Choice(legacyTag), ActiveUserTag.choose(legacyId, moved, "NP-0002".encodeToByteArray(), null),
            "a move is per helmet")
    }

    // @verifies REQ-FAULTMSG-01#c
    @Test
    fun aProfileMadeSinceTheChangeIsNeverNamedByAnOldTag() {
        assertEquals(ActiveUserTag.Choice(0x25DD_4FD5L), ActiveUserTag.choose(legacyId, fresh, serial, null))
        assertEquals(ActiveUserTag.Choice(0x25DD_4FD5L), ActiveUserTag.choose(legacyId, fresh, serial, status(0x82)))
    }

    // @verifies REQ-SW03-03 REQ-SW03-83#a
    @Test
    fun aSessionIsNumberedWhenItFirstReachesTheAppAndKeepsItsNumber() {
        val first = status(Triple(sid(10), 2, 0), Triple(sid(11), 1, 0))
        var ledger = CervicalFaultLedger().numbering(first.records)
        assertEquals(listOf(1L, 2L), first.records.map { ledger.numberOf(it) }, "in the order the helmet sends them, oldest first")
        assertEquals(ledger, ledger.numbering(first.records), "a session already numbered keeps its number")

        val newer = status(Triple(sid(11), 1, 0), Triple(sid(12), 2, 0))
        ledger = ledger.numbering(newer.records)
        assertEquals(listOf(2L, 3L), newer.records.map { ledger.numberOf(it) }, "a new session gets the next number")
        assertEquals(4L, ledger.next)

        assertEquals(2, ledger.unacknowledged(first.records).size, "numbering is not reading")
        assertTrue(ledger.blocksCervicalRestart(first.records))
        ledger = ledger.acknowledge(first.records)
        assertTrue(ledger.unacknowledged(first.records).isEmpty())
        assertFalse(ledger.blocksCervicalRestart(first.records))
        assertEquals(listOf(sid(12)), ledger.unacknowledged(newer.records).map { it.sessionId })
    }

    // The defect a high-water mark would have: numbers follow arrival, so reading up to a number on one helmet would hide an
    // older, unread fault from another.
    // @verifies REQ-SW03-03 REQ-SW03-83#b
    @Test
    fun aFaultIsReadSessionBySessionSoReadingOnOneHelmetHidesNothingFromAnother() {
        val helmetA = status(Triple(sid(1), 1, 0))
        val helmetB = status(Triple(sid(2), 1, 0))
        var ledger = CervicalFaultLedger().numbering(helmetA.records).numbering(helmetB.records)
        ledger = ledger.acknowledge(helmetB.records)

        assertEquals(1L, ledger.numberOf(helmetA.records.single()))
        assertEquals(helmetA.records, ledger.unacknowledged(helmetA.records), "A's cutoff, numbered lower, is still unread")
        assertTrue(ledger.blocksCervicalRestart(helmetA.records))
        assertFalse(ledger.blocksCervicalRestart(helmetB.records))

        val unseen = status(Triple(sid(3), 1, 0))
        assertEquals(unseen.records, ledger.unacknowledged(unseen.records), "a session the ledger does not hold reads as unread")
        ledger = ledger.acknowledge(unseen.records)
        assertEquals(3L, ledger.numberOf(unseen.records.single()), "reading a new session numbers it first")
    }

    // @verifies REQ-SW03-83#d
    @Test
    fun theLedgerHoldsItsBoundAndAForgottenSessionShowsAgainUnderANewNumber() {
        val all = (0 until CervicalFaultLedger.REMEMBERED + 1).map { CervicalFaultRecord(sid(it), CervicalFaultRecord.Kind.HEART_RATE_CHANGE) }
        var ledger = CervicalFaultLedger().acknowledge(all.take(1))
        all.drop(1).chunked(4).forEach { ledger = ledger.numbering(it) }

        assertEquals(CervicalFaultLedger.REMEMBERED, ledger.sessions.size)
        assertNull(ledger.numberOf(all.first()), "the lowest-numbered session went first")
        assertEquals(listOf(all.first()), ledger.unacknowledged(all.take(1)), "a forgotten session reads as unread, never as read")
        ledger = ledger.numbering(all.take(1))
        assertEquals(CervicalFaultLedger.REMEMBERED + 2L, ledger.numberOf(all.first()), "and is numbered again; no number is reused")
        assertEquals(64, CervicalFaultLedger.REMEMBERED, "UC-305")
    }

    // @verifies REQ-SW03-03
    @Test
    fun faultCharacteristicsAreNotRequired() {
        assertFalse(GattUuidStrings.REQUIRED_IDS.map(UUID::fromString).contains(UUID.fromString(GattUuidStrings.CVNS_FAULT_STATUS_ID)))
        assertFalse(GattUuidStrings.REQUIRED_IDS.map(UUID::fromString).contains(UUID.fromString(GattUuidStrings.CVNS_REENABLE_CONFIRM_ID)))
        assertFalse(GattUuidStrings.REQUIRED_IDS.map(UUID::fromString).contains(UUID.fromString(GattUuidStrings.ACTIVE_USER_ID)))
    }
}
