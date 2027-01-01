package life.neurone.shared

import androidx.compose.foundation.Image
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.layout.ContentScale
import kotlin.coroutines.cancellation.CancellationException
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.NonCancellable
import kotlinx.coroutines.delay
import kotlinx.coroutines.withContext
import life.neurone.core.protocol.NPQrCode

/**
 * One use of a camera that hands over whole pictures: a computer's, or a browser's. It is opened, asked for pictures and closed by
 * [PictureQrScanner], and never used again. Anything thrown by [open] means that there is no camera to use.
 */
interface PictureCamera {
    /** Starts the camera, asking the person for it where the system does. Null once it runs, or why it does not. */
    suspend fun open(): QrScanProblem?

    /** The camera's newest picture, or null when there is none since the last call. A picture that could not be taken throws. */
    suspend fun next(): ImageBitmap?

    /** Lets go of the camera. Called once, however [open] ended, and also when it was cancelled. */
    suspend fun close()
}

/**
 * The [QrScanner] of every host whose camera hands over pictures (`REQ-NPPS-44` (h), (j)): the desktop apps and the browser. A phone has a
 * live view of its own, so Android and iOS show that instead and share only the reading ([NPQrCode.readPlane]).
 *
 * - The camera is opened when the view enters the screen and closed when it leaves, and never at launch.
 * - A frame is read at most once in [NPQrCode.MIN_GAP_MS], shown and dropped: nothing is kept, saved or sent, and nothing but the text of a
 *   code leaves this class.
 */
class PictureQrScanner(private val camera: () -> PictureCamera) : QrScanner {

    @Composable
    override fun Preview(onText: (String) -> Unit, onProblem: (QrScanProblem) -> Unit, modifier: Modifier) {
        val currentOnText by rememberUpdatedState(onText)
        val currentOnProblem by rememberUpdatedState(onProblem)
        var picture by remember { mutableStateOf<ImageBitmap?>(null) }

        // Cancelled when the view leaves; `finally` lets go of the camera then.
        LaunchedEffect(Unit) {
            val opened = camera()
            val problem = try {
                opened.open() ?: scan(opened, { picture = it }, { currentOnText(it) })
            } catch (e: CancellationException) {
                throw e
            } catch (e: Throwable) {
                // The camera could not be opened, or the library that reaches it is absent on this system.
                QrScanProblem.UNAVAILABLE
            } finally {
                withContext(NonCancellable) { opened.close() }
            }
            currentOnProblem(problem)
        }

        picture?.let { Image(it, contentDescription = null, modifier = modifier.fillMaxWidth(), contentScale = ContentScale.Fit) }
    }

    /** Shows and reads pictures until the view leaves, or until the camera has failed [MAX_FAILURES] times in a row. */
    private suspend fun scan(camera: PictureCamera, show: (ImageBitmap) -> Unit, onText: (String) -> Unit): QrScanProblem {
        var failures = 0
        while (failures < MAX_FAILURES) {
            val image = try {
                camera.next()
            } catch (e: CancellationException) {
                throw e
            } catch (e: Exception) {
                // A camera that keeps failing is not there; a single bad frame is dropped like any other.
                failures++
                delay(NPQrCode.MIN_GAP_MS)
                continue
            }
            if (image == null) {
                delay(NO_FRAME_WAIT_MS)
                continue
            }
            failures = 0
            show(image)
            withContext(Dispatchers.Default) { read(image) }?.let(onText)
            delay(NPQrCode.MIN_GAP_MS)
        }
        return QrScanProblem.UNAVAILABLE
    }

    internal companion object {
        /** How long to wait for the camera's next frame before asking again (`UC-268`). */
        const val NO_FRAME_WAIT_MS = 30L

        /** Consecutive frames that fail before the camera is reported unavailable (`UC-268`). */
        const val MAX_FAILURES = 10

        /** The text of the first QR code in [image], or null. */
        fun read(image: ImageBitmap): String? {
            val argb = IntArray(image.width * image.height)
            image.readPixels(argb)
            return NPQrCode.readPlane(NPQrCode.brightness(argb), image.width, image.height)
        }
    }
}
