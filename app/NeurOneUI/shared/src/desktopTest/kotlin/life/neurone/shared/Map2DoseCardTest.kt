package life.neurone.shared

import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.assertTextEquals
import androidx.compose.ui.test.onNodeWithTag
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.runBlocking
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.dose.Map2DoseGap
import life.neurone.core.dose.Map2StoredSessionFile
import life.neurone.core.dose.PbmWavelength
import life.neurone.core.models.SessionState
import life.neurone.core.models.SessionStatus
import life.neurone.core.session.SessionHistoryStore
import life.neurone.shared.resources.*
import life.neurone.shared.session.Map2DoseSource
import life.neurone.shared.session.SessionRecorder
import life.neurone.shared.ui.HistoryScreen
import life.neurone.shared.ui.MAP2_DOSE_CARD_TAG
import life.neurone.shared.ui.Map2DoseCard
import life.neurone.shared.ui.map2DoseGapText
import life.neurone.shared.ui.map2DoseRowTag
import life.neurone.shared.ui.map2DoseShown
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource
import kotlin.test.Test
import kotlin.test.assertEquals

/**
 * The History tab's dose card: the person's PBM dose per wavelength from their own session files, with what it leaves out (`REQ-SW03-82`,
 * `OI-NVRAM-29`; `NP-FW-NVRAM-001` §8.5, D-41).
 */
@OptIn(ExperimentalTestApi::class)
class Map2DoseCardTest {

    // ── Session files as the hub's logger writes them (`np_session_log.c`): a start record, socket records, an end record ──────────

    private fun start() = ByteArray(25).also { it[0] = 0x10 }
    private fun end() = ByteArray(26).also { it[0] = 0x11 }

    /** A 0x1A record: [pd] says which of 660, 808 and 1064 nm were measured (bits 0 to 2); [kind] 1 is a base tile, 2 a smart tile. */
    private fun socket(socket: Int, kind: Int, pd: Int, d660: Float, d808: Float, d1064: Float): ByteArray {
        val b = ByteArray(40)
        fun put32(at: Int, v: Int) { for (k in 0 until 4) b[at + k] = (v ushr (8 * k)).toByte() }
        b[0] = 0x1A
        put32(1, 1000)
        b[5] = socket.toByte()
        b[6] = kind.toByte()
        b[7] = pd.toByte()
        put32(16, d660.toRawBits())
        put32(20, d808.toRawBits())
        put32(24, d1064.toRawBits())
        return b
    }

    private fun file(vararg records: ByteArray, ended: Boolean = true): ByteArray =
        records.fold(start()) { acc, r -> acc + r } + if (ended) end() else ByteArray(0)

    private val smart5 = socket(5, 2, 0x7, 1.0f, 2.0f, 0.5f)
    private val base9 = socket(9, 1, 0x3, 0.25f, 0.75f, 0f)

    /** A source that hands back [files] and counts how often it was asked. */
    private class Source(private val files: List<Map2StoredSessionFile>, private val fails: Boolean = false) : Map2DoseSource {
        var asked = 0
        override suspend fun filesOf(owner: String): List<Map2StoredSessionFile> {
            asked++
            if (fails) error("the store would not open")
            return files
        }
    }

    private var texts: Map<String, String> = emptyMap()

    /** The card for [owner], with the strings the test compares against read inside the composition. */
    private fun androidx.compose.ui.test.ComposeUiTest.card(source: Source, owner: String?, strings: @Composable () -> Map<String, String>) {
        setContent {
            texts = strings()
            Map2DoseCard(source, owner)
        }
        waitForIdle()
    }

    @Composable
    private fun s(r: StringResource, vararg args: Any): String = stringResource(r, *args)

    // @verifies REQ-SW03-82#a
    @Test
    fun eachWavelengthShowsItsTotalAFloorAsAtLeastAndNothingMeasuredAsNotMeasured() = runComposeUiTest {
        val source = Source(listOf(Map2StoredSessionFile("p1", "s1", file(smart5, base9))))
        card(source, "p1") {
            mapOf(
                "660" to s(Res.string.map2_dose_row_total, "660", "1.3"),
                "808" to s(Res.string.map2_dose_row_total, "808", "2.8"),
                "1064" to s(Res.string.map2_dose_row_at_least, "1064", "0.5"),
            )
        }
        // 660 nm: 1.0 + 0.25 = 1.25, every socket measured, shown to one decimal. 1064 nm: the base tile measured none, so it is a floor.
        onNodeWithTag(map2DoseRowTag(PbmWavelength.NM_660)).assertTextEquals(texts.getValue("660"))
        onNodeWithTag(map2DoseRowTag(PbmWavelength.NM_808)).assertTextEquals(texts.getValue("808"))
        onNodeWithTag(map2DoseRowTag(PbmWavelength.NM_1064)).assertTextEquals(texts.getValue("1064"))
    }

    // @verifies REQ-SW03-82#a
    @Test
    fun aWavelengthNothingMeasuredIsNotMeasuredNeverZero() = runComposeUiTest {
        val source = Source(listOf(Map2StoredSessionFile("p1", "s1", file(base9))))
        card(source, "p1") { mapOf("1064" to s(Res.string.map2_dose_row_not_measured, "1064")) }
        onNodeWithTag(map2DoseRowTag(PbmWavelength.NM_1064)).assertTextEquals(texts.getValue("1064"))
    }

    // @verifies REQ-SW03-82#a
    @Test
    fun aFloorIsRoundedDownAndATotalToTheNearestTenth() {
        assertEquals("1.3", map2DoseShown(1.25, floor = false))
        assertEquals("1.2", map2DoseShown(1.25, floor = true), "at least 1.3 would be more than the files give")
        assertEquals("2.3", map2DoseShown(2.3, floor = true), "a figure already at a tenth is kept")
        assertEquals("2.4", map2DoseShown(2.44, floor = true))
        assertEquals("2.4", map2DoseShown(2.46, floor = true))
        assertEquals("2.5", map2DoseShown(2.46, floor = false))
        assertEquals("0.0", map2DoseShown(0.06, floor = true))
        assertEquals("12.0", map2DoseShown(11.96, floor = false))
    }

    // @verifies REQ-SW03-82#b
    @Test
    fun everyGapIsSaidInWordsWithTheNumberOfSessions() = runComposeUiTest {
        val source = Source(
            listOf(
                Map2StoredSessionFile("p1", "s1", file(smart5, base9)),
                Map2StoredSessionFile("p1", "s2", file(smart5, ended = false)),
            ),
        )
        card(source, "p1") {
            Map2DoseGap.entries.associate { it.name to s(map2DoseGapText(it)) } +
                mapOf(
                    "sessions" to s(Res.string.map2_dose_sessions_other, 2),
                    // 660 nm: 1.25 + 1.0 = 2.25, a floor because s2 has no end record, so rounded down.
                    "660" to s(Res.string.map2_dose_row_at_least, "660", "2.2"),
                )
        }
        onNodeWithText(texts.getValue("sessions")).assertExists()
        for (shown in listOf(Map2DoseGap.BASE_TILE_1064_NOT_MEASURED, Map2DoseGap.INTRANASAL_NOT_PER_WAVELENGTH, Map2DoseGap.SESSION_NOT_ENDED)) {
            onNodeWithText(texts.getValue(shown.name)).assertExists()
        }
        for (absent in listOf(Map2DoseGap.NOT_MEASURED, Map2DoseGap.UNREADABLE_RECORDS, Map2DoseGap.FILE_NOT_READ_TO_END)) {
            onNodeWithText(texts.getValue(absent.name)).assertDoesNotExist()
        }
        // With a session that ended uncleanly every total is a floor.
        onNodeWithTag(map2DoseRowTag(PbmWavelength.NM_660)).assertTextEquals(texts.getValue("660"))
    }

    // @verifies REQ-SW03-82#b
    @Test
    fun aFileNotReadToItsEndIsSaid() = runComposeUiTest {
        // An adaptation event (0x18) after the first socket: the walk stops there.
        val stopped = start() + smart5 + byteArrayOf(0x18) + ByteArray(27) + base9 + end()
        val source = Source(listOf(Map2StoredSessionFile("p1", "s1", stopped)))
        card(source, "p1") {
            mapOf(
                "gap" to s(map2DoseGapText(Map2DoseGap.FILE_NOT_READ_TO_END)),
                "660" to s(Res.string.map2_dose_row_at_least, "660", "1.0"),
                "sessions" to s(Res.string.map2_dose_sessions_one, 1),
            )
        }
        onNodeWithText(texts.getValue("gap")).assertExists()
        onNodeWithText(texts.getValue("sessions")).assertExists()
        onNodeWithTag(map2DoseRowTag(PbmWavelength.NM_660)).assertTextEquals(texts.getValue("660"))
    }

    // @verifies REQ-SW03-82#c
    @Test
    fun onlyTheActiveProfilesOwnSessionsAreSummed() = runComposeUiTest {
        val source = Source(
            listOf(
                Map2StoredSessionFile("p1", "s1", file(base9)),
                Map2StoredSessionFile("p2", "s9", file(smart5)),
            ),
        )
        card(source, "p1") {
            mapOf(
                "660" to s(Res.string.map2_dose_row_total, "660", "0.3"),
                "sessions" to s(Res.string.map2_dose_sessions_one, 1),
            )
        }
        onNodeWithTag(map2DoseRowTag(PbmWavelength.NM_660)).assertTextEquals(texts.getValue("660"))
        onNodeWithText(texts.getValue("sessions")).assertExists()
    }

    // @verifies REQ-SW03-82#c
    @Test
    fun withNoProfileChosenItAsksForOneAndReadsNothing() = runComposeUiTest {
        val source = Source(listOf(Map2StoredSessionFile("p1", "s1", file(smart5))))
        card(source, null) { mapOf("ask" to s(Res.string.map2_dose_no_profile)) }
        onNodeWithText(texts.getValue("ask")).assertExists()
        onNodeWithTag(map2DoseRowTag(PbmWavelength.NM_660)).assertDoesNotExist()
        assertEquals(0, source.asked, "no profile, no file read")
    }

    // @verifies REQ-SW03-82#d
    @Test
    fun withNoSessionFileItSaysNoneHasReachedTheApp() = runComposeUiTest {
        card(Source(emptyList()), "p1") { mapOf("none" to s(Res.string.map2_dose_no_files)) }
        onNodeWithText(texts.getValue("none")).assertExists()
        onNodeWithTag(map2DoseRowTag(PbmWavelength.NM_660)).assertDoesNotExist()
    }

    // @verifies REQ-SW03-82#d
    @Test
    fun aSourceThatFailsIsSaidNotHidden() = runComposeUiTest {
        card(Source(emptyList(), fails = true), "p1") { mapOf("fail" to s(Res.string.map2_dose_files_unreadable)) }
        onNodeWithText(texts.getValue("fail")).assertExists()
    }

    // @verifies REQ-SW03-82#d
    @Test
    fun theHistoryTabDrawsTheCardOnlyWhenItIsGivenASource() = runComposeUiTest {
        val empty = SessionHistoryStore(InMemoryKeyValueStore())
        val full = SessionHistoryStore(InMemoryKeyValueStore())
        runBlocking {
            val recorder = SessionRecorder(full)
            recorder.observe(SessionState.EMPTY.copy(status = SessionStatus.RUNNING), { "Protocol $it" })
            recorder.observe(SessionState.EMPTY.copy(status = SessionStatus.COMPLETED, epoch = 7), { "Protocol $it" })
        }
        val source = Source(listOf(Map2StoredSessionFile("p1", "s1", file(smart5))))
        var which by mutableStateOf(0)
        setContent {
            when (which) {
                0 -> HistoryScreen(empty)
                1 -> HistoryScreen(empty, map2Dose = source, profileId = "p1")
                2 -> HistoryScreen(full)
                else -> HistoryScreen(full, map2Dose = source, profileId = "p1")
            }
        }
        for ((state, drawn) in listOf(0 to false, 1 to true, 2 to false, 3 to true)) {
            which = state
            waitForIdle()
            if (drawn) onNodeWithTag(MAP2_DOSE_CARD_TAG).assertExists() else onNodeWithTag(MAP2_DOSE_CARD_TAG).assertDoesNotExist()
        }
    }
}
