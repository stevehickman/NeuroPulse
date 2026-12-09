package life.neurone.desktop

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
import androidx.compose.ui.graphics.toComposeImageBitmap
import androidx.compose.ui.layout.ContentScale
import java.awt.image.BufferedImage
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.delay
import kotlinx.coroutines.isActive
import kotlinx.coroutines.withContext
import life.neurone.core.protocol.NPQrCode
import life.neurone.shared.QrScanProblem
import life.neurone.shared.QrScanner
import org.openpnp.capture.CaptureFormat
import org.openpnp.capture.OpenPnpCapture

/**
 * Reads the QR code of a colleague's creator key with the computer's camera (`REQ-NPPS-44`). The camera is openpnp-capture's; the
 * reading is the Rust core's, through [NPQrCode.decode], so this file holds no reader of its own (`CLAUDE.md` §22).
 *
 * - The camera is opened when the view enters the screen and closed when it leaves, and never at launch. The operating system asks the
 *   person for permission itself on the first open (macOS shows its own prompt, naming the reason in `NSCameraUsageDescription`).
 * - A frame is read about five times a second, converted to brightness, handed to the core and dropped: nothing is kept, saved or
 *   sent, and nothing but the text of a code leaves this class.
 * - No camera, or one that cannot be opened or gives no picture, is [QrScanProblem.UNAVAILABLE]. The library cannot tell a refusal
 *   by the person from a missing camera, so [QrScanProblem.DENIED] is not reported on this host.
 */
class DesktopQrScanner : QrScanner {

    @Composable
    override fun Preview(onText: (String) -> Unit, onProblem: (QrScanProblem) -> Unit, modifier: Modifier) {
        val currentOnText by rememberUpdatedState(onText)
        val currentOnProblem by rememberUpdatedState(onProblem)
        var picture by remember { mutableStateOf<ImageBitmap?>(null) }

        // The effect's scope ends when the view leaves, and `finally` releases the camera then.
        LaunchedEffect(Unit) {
            val problem = withContext(Dispatchers.IO) {
                var capture: OpenPnpCapture? = null
                try {
                    capture = OpenPnpCapture()
                    val device = capture.devices.firstOrNull() ?: return@withContext QrScanProblem.UNAVAILABLE
                    val format = chooseFormat(device.formats) ?: return@withContext QrScanProblem.UNAVAILABLE
                    val stream = device.openStream(format) ?: return@withContext QrScanProblem.UNAVAILABLE
                    try {
                        var failures = 0
                        while (isActive) {
                            if (!stream.hasNewFrame()) {
                                delay(NO_FRAME_WAIT_MS)
                                continue
                            }
                            val image = try { stream.capture() } catch (e: Exception) { null }
                            if (image == null) {
                                // A camera that keeps failing is not there; a single bad frame is dropped like any other.
                                if (++failures >= MAX_FAILURES) return@withContext QrScanProblem.UNAVAILABLE
                            } else {
                                failures = 0
                                val text = readText(image)
                                picture = image.toComposeImageBitmap()
                                if (text != null) withContext(Dispatchers.Main) { currentOnText(text) }
                            }
                            delay(MIN_GAP_MS)
                        }
                        null
                    } finally {
                        stream.close()
                    }
                } catch (e: Throwable) {
                    // The native library is absent for this system, or the camera could not be opened.
                    if (e is kotlinx.coroutines.CancellationException) throw e
                    QrScanProblem.UNAVAILABLE
                } finally {
                    runCatching { capture?.close() }
                }
            }
            if (problem != null) currentOnProblem(problem)
        }

        picture?.let { Image(it, contentDescription = null, modifier = modifier.fillMaxWidth(), contentScale = ContentScale.Fit) }
    }

    internal companion object {
        /** Five reads a second is enough to catch a code held up to the camera and keeps the processor quiet (`UC-262`, as on Android). */
        const val MIN_GAP_MS = 200L

        /** How long to wait for the camera's next frame before asking again. */
        const val NO_FRAME_WAIT_MS = 30L

        /** Consecutive frames that fail to capture before the camera is reported unavailable. */
        const val MAX_FAILURES = 10

        /**
         * The camera format to open: the smallest picture at least [NPQrCode.MAX_SCAN_WIDTH] wide, which is what the core reads, or the
         * widest there is when none reaches it. Null when the camera lists none.
         */
        fun chooseFormat(formats: List<CaptureFormat>): CaptureFormat? {
            val sorted = formats.sortedBy { it.formatInfo.width }
            return sorted.firstOrNull { it.formatInfo.width >= NPQrCode.MAX_SCAN_WIDTH } ?: sorted.lastOrNull()
        }

        /** The text of the first QR code in [image], or null. */
        fun readText(image: BufferedImage): String? {
            val frame = NPQrCode.frameLuma(brightness(image), image.width, image.height, image.width, 1) ?: return null
            return NPQrCode.decode(frame.width, frame.height, frame.luma)
        }

        /** One brightness byte per pixel, row by row: the weights are the Rec. 601 luma (77, 150, 29 of 256). */
        fun brightness(image: BufferedImage): ByteArray {
            val w = image.width
            val h = image.height
            val out = ByteArray(w * h)
            val row = IntArray(w)
            for (y in 0 until h) {
                image.getRGB(0, y, w, 1, row, 0, w)
                for (x in 0 until w) {
                    val p = row[x]
                    out[y * w + x] = ((77 * ((p shr 16) and 0xFF) + 150 * ((p shr 8) and 0xFF) + 29 * (p and 0xFF)) shr 8).toByte()
                }
            }
            return out
        }
    }
}
