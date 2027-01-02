package life.neurone.shared

import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Canvas
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.Paint
import androidx.compose.ui.geometry.Rect
import androidx.compose.ui.test.ComposeUiTest
import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.awaitCancellation
import life.neurone.core.protocol.NPQrCode
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/** The scanner the desktop apps and the browser share, over a camera that is not there (`REQ-NPPS-44` (h), (j)). */
@OptIn(ExperimentalTestApi::class)
class PictureQrScannerTest {

    private val key = "3c".repeat(32)

    /** A picture of [text]'s code, [scale] pixels a module, dark on white with its quiet zone. */
    private fun pictureOf(text: String, scale: Int = 6): ImageBitmap {
        val code = assertNotNull(NPQrCode.encode(text))
        val side = (code.size + 8) * scale
        val picture = ImageBitmap(side, side)
        val canvas = Canvas(picture)
        canvas.drawRect(Rect(Offset.Zero, Size(side.toFloat(), side.toFloat())), Paint().apply { color = Color.White })
        val dark = Paint().apply { color = Color.Black; isAntiAlias = false }
        for (y in 0 until code.size) for (x in 0 until code.size) if (code.isDark(x, y)) {
            canvas.drawRect(Rect(Offset((x + 4f) * scale, (y + 4f) * scale), Size(scale.toFloat(), scale.toFloat())), dark)
        }
        return picture
    }

    private class FakeCamera(
        private val onOpen: suspend () -> QrScanProblem? = { null },
        private val onNext: (call: Int) -> ImageBitmap?,
    ) : PictureCamera {
        var calls = 0
        var closed = 0
        override suspend fun open(): QrScanProblem? = onOpen()
        override suspend fun next(): ImageBitmap? { check(closed == 0) { "asked after it was closed" }; return onNext(++calls) }
        override suspend fun close() { closed++ }
    }

    private class Seen { val texts = mutableListOf<String>(); val problems = mutableListOf<QrScanProblem>() }

    /** Shows the scanner over [camera] until [until], then takes the view away, as the screen does. */
    private fun ComposeUiTest.scan(camera: FakeCamera, seen: Seen = Seen(), until: Seen.() -> Boolean): Seen {
        var shown by mutableStateOf(true)
        val scanner = PictureQrScanner { camera }
        setContent { if (shown) scanner.Preview({ seen.texts += it }, { seen.problems += it }, Modifier) }
        waitUntil(timeoutMillis = 20_000) { seen.until() }
        shown = false
        waitUntil(timeoutMillis = 20_000) { camera.closed > 0 }
        return seen
    }

    // @verifies REQ-NPPS-44#h
    // @verifies REQ-NPPS-44#j
    @Test
    fun a_code_in_a_picture_is_read_and_the_camera_is_closed_once_the_view_leaves() = runComposeUiTest {
        // Nothing new at first, then a blank picture, then the code.
        val blank = ImageBitmap(40, 40)
        val camera = FakeCamera { call -> when { call < 3 -> null; call == 3 -> blank; else -> pictureOf(key) } }
        val seen = scan(camera) { texts.isNotEmpty() }
        assertEquals(key, seen.texts.first())
        assertTrue(seen.problems.isEmpty())
        assertEquals(1, camera.closed)
    }

    // @verifies REQ-NPPS-44#h
    // @verifies REQ-NPPS-44#j
    @Test
    fun frames_are_read_no_more_than_five_a_second() = runComposeUiTest {
        val times = mutableListOf<Long>()
        val picture = ImageBitmap(40, 40)
        mainClock.autoAdvance = true
        val camera = FakeCamera { times += mainClock.currentTime; picture }
        scan(camera) { times.size >= 5 }
        assertTrue(times.zipWithNext { a, b -> b - a }.all { it >= NPQrCode.MIN_GAP_MS }, "the gaps between reads: $times")
    }

    // @verifies REQ-NPPS-44#j
    @Test
    fun a_refusal_is_reported_as_one_and_no_picture_is_asked_for() = runComposeUiTest {
        val camera = FakeCamera(onOpen = { QrScanProblem.DENIED }) { null }
        val seen = scan(camera) { problems.isNotEmpty() }
        assertEquals(listOf(QrScanProblem.DENIED), seen.problems)
        assertEquals(0, camera.calls)
        assertEquals(1, camera.closed)
    }

    // @verifies REQ-NPPS-44#h
    // @verifies REQ-NPPS-44#j
    @Test
    fun a_camera_that_cannot_be_opened_is_unavailable() = runComposeUiTest {
        // As when the native library is absent for the system.
        val camera = FakeCamera(onOpen = { throw UnsatisfiedLinkError("no camera library") }) { null }
        assertEquals(listOf(QrScanProblem.UNAVAILABLE), scan(camera) { problems.isNotEmpty() }.problems)
        assertEquals(1, camera.closed)
    }

    // @verifies REQ-NPPS-44#h
    // @verifies REQ-NPPS-44#j
    @Test
    fun a_camera_that_keeps_failing_is_unavailable_and_one_bad_frame_is_not() = runComposeUiTest {
        // One good frame after nine bad ones starts the count again.
        val good = ImageBitmap(40, 40)
        val camera = FakeCamera { call -> if (call == PictureQrScanner.MAX_FAILURES) good else error("no frame") }
        assertEquals(listOf(QrScanProblem.UNAVAILABLE), scan(camera) { problems.isNotEmpty() }.problems)
        assertEquals(2 * PictureQrScanner.MAX_FAILURES, camera.calls)
    }

    // @verifies REQ-NPPS-44#h
    // @verifies REQ-NPPS-44#j
    @Test
    fun a_view_that_leaves_while_the_camera_is_being_asked_for_lets_go_of_it() = runComposeUiTest {
        var asked = false
        val camera = FakeCamera(onOpen = { asked = true; awaitCancellation() }) { null }
        val seen = Seen()
        scan(camera, seen) { asked }
        assertEquals(1, camera.closed)
        assertTrue(seen.problems.isEmpty(), "leaving is not a problem to report")
    }

    // @verifies REQ-NPPS-44#h
    // @verifies REQ-NPPS-44#j
    @Test
    fun a_picture_with_no_code_reads_as_nothing() {
        assertNull(PictureQrScanner.read(ImageBitmap(40, 40)))
        // Wider than the core reads, so it is brought down first.
        assertEquals(key, PictureQrScanner.read(pictureOf(key, scale = 20)))
    }
}
