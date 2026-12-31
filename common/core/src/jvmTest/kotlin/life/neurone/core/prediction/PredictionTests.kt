package life.neurone.core.prediction

import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.data.hexToBytes
import life.neurone.core.npps.NppsCore
import life.neurone.core.prediction.PredictionReminders.OwnerView
import life.neurone.core.protocol.PersistedKeys
import java.util.zip.CRC32
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertIs
import kotlin.test.assertNull
import kotlin.test.assertTrue

private const val HUB = "AA:BB:CC:00:00:01"
private const val OTHER = "AA:BB:CC:00:00:02"

/** The words of three faults, for the tests: the shipped catalogue has none yet (`SWR-PF-03`). */
private val CATALOGUE = listOf(
    CataloguedFault("SUPERCAP", "capacitance_low", PredictionClass.PERFORMANCE_CRITICAL, "P_CAP", "F_CAP", listOf("capacitance")),
    CataloguedFault("SOCKET", "contact_wear", PredictionClass.COMFORT_LONGEVITY, "P_SOCKET", "F_WEAR", listOf("resistance", "travel")),
    CataloguedFault("T1-A-PBM-BASE", "derate", PredictionClass.PERFORMANCE_CRITICAL, "P_TILE", "F_DERATE", listOf("output")),
)
private val MEASURED = HelmetConditions { mapOf("capacitance" to "17.2 F", "resistance" to "21 mΩ", "travel" to "0.4 mm", "output" to "81%")[it] }

private val CAP = PredictedFault(PredictedPart.HELMET, "SUPERCAP", "capacitance_low")
private val SOCKET_12 = PredictedFault(PredictedPart.SOCKET, "SOCKET", "contact_wear", socket = 12)
private val FITTED = PredictedFault(PredictedPart.MODULE, "T1-A-PBM-BASE", "derate", socket = 5, moduleRef = "11".repeat(16))
private val UNFITTED = PredictedFault(PredictedPart.MODULE, "T1-A-PBM-BASE", "derate", unfittedUid = "2801020304050607", moduleRef = "22".repeat(16))
private val LOST = PredictedFault(PredictedPart.MODULE, "T1-A-PBM-BASE", "derate", moduleRef = "33".repeat(16))
private val NO_WORDS = PredictedFault(PredictedPart.HELMET, "EMMC", "wear")

/** What the app does with a helmet's predicted faults (`NP-SW-001` §6.3.11). */
class PredictionTests {
    private val store = InMemoryKeyValueStore()

    private fun reminders(conditions: HelmetConditions = MEASURED, readable: () -> Boolean = { true }) =
        PredictionReminders(store, readable, CATALOGUE, conditions)

    private fun set(vararg faults: PredictedFault) = HelmetPredictionSet(received = true, faults.toList())

    // ── The forms ────────────────────────────────────────────────────────────────────────────────────────────────────

    private fun list(vararg entries: JsonObject): ByteArray = NppsCore.migration(
        buildJsonObject { put("op", "predictionsEncode"); put("entries", JsonArray(entries.toList())) },
    )["list"]!!.jsonPrimitive.content.hexToBytes()

    private fun entry(kind: String, part: String, fault: String, more: Pair<String, Any>? = null) = buildJsonObject {
        put("kind", kind); put("partType", part); put("faultType", fault); put("modelVersion", "p1-0")
        when (val v = more?.second) { is Int -> put(more.first, v); is String -> put(more.first, v) }
    }

    // @verifies SWR-PF-02#b REQ-FWHUB-150#d
    @Test fun theHelmetsSetIsReadWithEachModuleWhereTheHelmetSaysItIs() {
        val l = list(
            entry("SOCKET", "SOCKET", "contact_wear", "socket" to 12), entry("PORT", "VNS_CLIP", "contact_wear", "slot" to 9),
            entry("MODULE", "T1-A-PBM-BASE", "derate", "moduleRef" to "11".repeat(16)),
            entry("MODULE", "T1-A-PBM-BASE", "derate", "moduleRef" to "22".repeat(16)),
            entry("MODULE", "T1-A-PBM-BASE", "derate", "moduleRef" to "33".repeat(16)),
        )
        val resolutions = byteArrayOf(1, 0, 5, 0, 0, 0, 0, 0, 0) + byteArrayOf(2) + "2801020304050607".hexToBytes() + ByteArray(9)
        val served = "NPHF".encodeToByteArray() + byteArrayOf(1, 1, 3) + resolutions + l
        assertEquals(
            set(SOCKET_12, PredictedFault(PredictedPart.PORT, "VNS_CLIP", "contact_wear", slot = 9), FITTED, UNFITTED, LOST),
            HelmetPredictionSet.parse(served),
        )
        assertEquals(HelmetPredictionSet(false, emptyList()), HelmetPredictionSet.parse("NPHF".encodeToByteArray() + byteArrayOf(1, 0)))
        assertNull(HelmetPredictionSet.parse(served.copyOf(served.size - 1)), "part of a set is not a set")
    }

    /** [set] cut into pages as `np_pred_read_page` cuts it. */
    private fun pages(set: ByteArray): List<ByteArray> {
        val crc = CRC32().apply { update(set) }.value
        return set.toList().chunked(76).mapIndexed { i, body ->
            byteArrayOf(crc.toByte(), (crc shr 8).toByte(), (crc shr 16).toByte(), (crc shr 24).toByte(), set.size.toByte(), (set.size shr 8).toByte(), i.toByte(), (i shr 8).toByte()) + body
        }
    }

    // @verifies SWR-PF-02#b
    @Test fun pagesAreJoinedOnlyWhenTheyAreOfOneSet() {
        val a = ByteArray(200) { it.toByte() }
        val b = ByteArray(180) { (it * 3).toByte() }
        val (pa, pb) = pages(a) to pages(b)
        fun read(asked: PredictionPages, from: List<ByteArray>): PredictionPages.Next {
            var next: PredictionPages.Next = PredictionPages.Next.Read(0)
            while (next is PredictionPages.Next.Read) next = asked.accept(from[next.page])
            return next
        }
        assertContentEquals(a, assertIs<PredictionPages.Next.Done>(read(PredictionPages(), pa)).set)
        assertContentEquals(ByteArray(6), assertIs<PredictionPages.Next.Done>(PredictionPages().accept(pages(ByteArray(6)).single())).set)

        // The helmet's set changes after page 0: the read starts again and ends with the new set, never a mixture.
        val p = PredictionPages()
        assertEquals(PredictionPages.Next.Read(1), p.accept(pa[0]))
        assertEquals(PredictionPages.Next.Read(0), p.accept(pb[1]))
        assertContentEquals(b, assertIs<PredictionPages.Next.Done>(read(p, pb)).set)
        // A second change stops it: the next connection reads the set afresh.
        val q = PredictionPages()
        q.accept(pa[0]); q.accept(pb[1]); q.accept(pb[0])
        assertEquals(PredictionPages.Next.Stop, q.accept(pa[1]))

        val bad = pa[2].copyOf().also { it[10] = (it[10] + 1).toByte() }
        val r = PredictionPages()
        r.accept(pa[0]); r.accept(pa[1])
        assertEquals(PredictionPages.Next.Stop, r.accept(bad), "the bytes are not the ones the CRC names")
        assertEquals(PredictionPages.Next.Stop, PredictionPages().accept(pa[0].copyOf(40)), "a short page that is not the last")
        assertEquals(PredictionPages.Next.Stop, PredictionPages().accept(ByteArray(8)))
    }

    // ── Who sees what ────────────────────────────────────────────────────────────────────────────────────────────────

    // @verifies SWR-PF-04#a,b,c
    @Test fun aFittedPartIsShownToTheWearerAnUnfittedModuleToTheOwnerOnlyAndAnUnknownOneToNobody() {
        val r = reminders().also { it.connected(HUB, set(CAP, SOCKET_12, FITTED, UNFITTED, LOST)) }
        assertEquals(listOf(CAP, SOCKET_12, FITTED), r.forWearer().map { it.fault })
        assertEquals(listOf(CAP, SOCKET_12, FITTED, UNFITTED), assertIs<OwnerView.Faults>(r.forOwner()).shown.map { it.fault })
    }

    // @verifies SWR-PF-03#c,d
    @Test fun aReminderCarriesTheHelmetsOwnValuesAndAFaultWithNoWordsIsNotShown() {
        val r = reminders().also { it.connected(HUB, set(SOCKET_12, NO_WORDS)) }
        assertEquals(listOf("21 mΩ", "0.4 mm"), r.forWearer().single().measured)
        // A value the helmet did not give leaves the reminder out; the owner's page is a list and not a reminder.
        val half = reminders(HelmetConditions { if (it == "travel") "0.4 mm" else null }).also { it.connected(HUB, set(SOCKET_12)) }
        assertEquals(emptyList(), half.forWearer())
        assertEquals(1, assertIs<OwnerView.Faults>(half.forOwner()).shown.size)
        assertNull(store.getString(PersistedKeys.PREDICTION_SNOOZE_KEY), "nothing is recorded of what is shown or not shown")
    }

    // @verifies SWR-PF-05#a,b,c
    @Test fun theOwnersPageTellsNoneReceivedFromNonePredictedAndSaysNothingItCannotStandBehind() {
        val r = reminders()
        assertEquals(OwnerView.Unknown, r.forOwner(), "no helmet, or its set was not read")
        r.connected(HUB, HelmetPredictionSet(received = false, emptyList()))
        assertEquals(OwnerView.NoneYet, r.forOwner())
        assertEquals(emptyList(), r.forWearer())
        r.connected(HUB, set())
        assertEquals(OwnerView.None, r.forOwner())
        r.connected(HUB, set(NO_WORDS, LOST))
        assertEquals(OwnerView.Unknown, r.forOwner(), "\"none\" would be false: the helmet has predictions this app cannot name")
        r.connected(null, null)
        assertEquals(OwnerView.Unknown, r.forOwner(), "the set goes with the connection")
        assertEquals(emptyList(), r.forWearer())
    }

    // ── The snooze ───────────────────────────────────────────────────────────────────────────────────────────────────

    // @verifies SWR-PF-03#a
    @Test fun aPerformanceReminderIsPutOffAtMostThreeTimesAndAComfortOneFiveAcrossConnectionsAndRestarts() {
        for ((fault, limit) in listOf(CAP to 3, SOCKET_12 to 5)) {
            repeat(limit) { i ->
                val r = reminders().also { it.connected(HUB, set(CAP, SOCKET_12)) }   // a restart of the app
                val shown = r.forWearer().single { it.fault == fault }
                assertTrue(shown.canSnooze && r.snooze(shown), "snooze ${i + 1} of $limit")
                assertTrue(r.forWearer().none { it.fault == fault }, "put off for this connection")
                r.connected(null, null)
                r.connected(HUB, set(CAP, SOCKET_12))
                assertTrue(r.forWearer().any { it.fault == fault }, "and back at the next")
            }
            val r = reminders().also { it.connected(HUB, set(CAP, SOCKET_12)) }
            val shown = r.forWearer().single { it.fault == fault }
            assertFalse(shown.canSnooze)
            assertFalse(r.snooze(shown))
            assertTrue(r.forWearer().any { it.fault == fault }, "past the limit it stays")
        }
    }

    // @verifies SWR-PF-03#a
    @Test fun snoozesAreCountedPerHelmetAndGoWithThePrediction() {
        val r = reminders().also { it.connected(HUB, set(CAP)) }
        repeat(3) { assertTrue(r.snooze(r.forWearer().singleOrNull() ?: run { r.connected(null, null); r.connected(HUB, set(CAP)); r.forWearer().single() })) }
        r.connected(OTHER, set(CAP))
        assertTrue(r.forWearer().single().canSnooze, "another helmet's reminder was never put off")
        r.connected(HUB, set())     // the fleet withdraws it
        r.connected(HUB, set(CAP))  // and predicts it again later
        assertTrue(r.forWearer().single().canSnooze)
        val kept = store.getString(PersistedKeys.PREDICTION_SNOOZE_KEY).orEmpty()
        assertFalse(HUB in kept || "SUPERCAP" in kept, "neither the helmet nor the prediction is written down")
    }

    // @verifies SWR-PF-03#a
    @Test fun whileTheAppIsLockedNothingIsPutOffAndNoCountIsLost() {
        var open = true
        val r = reminders(readable = { open }).also { it.connected(HUB, set(CAP)) }
        r.snooze(r.forWearer().single())
        val before = store.getString(PersistedKeys.PREDICTION_SNOOZE_KEY)
        open = false
        r.connected(null, null)
        r.connected(HUB, set())
        r.connected(HUB, set(CAP))
        val shown = r.forWearer().single()
        assertFalse(shown.canSnooze || r.snooze(shown))
        assertEquals(before, store.getString(PersistedKeys.PREDICTION_SNOOZE_KEY))
    }

    // @verifies SWR-PF-03#b
    @Test fun noPredictionCanBeOfAClassThatBlocksASession() {
        assertEquals(listOf(3, 5), PredictionClass.entries.map { it.maxSnooze })
        assertTrue(PredictionCatalogue.rows.all { row -> row.conditions.isNotEmpty() && row.conditions.all { it in HelmetConditions.READABLE_CONDITIONS } })
    }

    // ── Handing the list to the helmet ───────────────────────────────────────────────────────────────────────────────

    // @verifies SWR-PF-02#a,d
    @Test fun aListIsOfferedToItsOwnHelmetUntilItIsTaken() {
        var takes = false
        val written = mutableListOf<Pair<String, ByteArray>>()
        val offer = PredictionOffer { hub, list -> written += hub to list; takes }
        offer.connected(HUB)
        assertTrue(written.isEmpty(), "nothing to offer")
        val first = byteArrayOf(1)
        offer.received(HUB, first)
        offer.connected(OTHER)
        assertEquals(listOf(HUB), written.map { it.first }, "never offered to another helmet")
        takes = true
        offer.connected(HUB)
        offer.connected(HUB)
        assertEquals(2, written.size, "offered again at the next connection, and not after it was taken")
        assertContentEquals(first, written.last().second)

        takes = false
        offer.received(HUB, byteArrayOf(2))
        offer.received(HUB, byteArrayOf(3))
        offer.forget(OTHER)
        takes = true
        offer.connected(HUB)
        assertContentEquals(byteArrayOf(3), written.last().second, "the last upload's list replaces one still waiting")
        takes = false
        offer.received(HUB, byteArrayOf(4))
        offer.forget(HUB)
        val before = written.size
        offer.connected(HUB)
        assertEquals(before, written.size, "a list goes with the consent it came of")
    }
}
