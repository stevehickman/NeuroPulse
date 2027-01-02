package life.neurone.desktop

import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.toComposeImageBitmap
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import life.neurone.core.protocol.NPQrCode
import life.neurone.shared.PictureCamera
import life.neurone.shared.QrScanProblem
import org.openpnp.capture.CaptureFormat
import org.openpnp.capture.CaptureStream
import org.openpnp.capture.OpenPnpCapture

/**
 * The computer's camera, for reading a colleague's creator key code (`REQ-NPPS-44` (h)). The camera is openpnp-capture's; the reading, its
 * pace and the view are [life.neurone.shared.PictureQrScanner]'s, the same as the browser's.
 *
 * The operating system asks the person for permission itself on the first open (macOS shows its own prompt, naming the reason in
 * `NSCameraUsageDescription`). The library cannot tell a refusal by the person from a missing camera, so [QrScanProblem.DENIED] is not
 * reported on this host. Every call here can block, so each runs off the main thread.
 */
class DesktopCamera : PictureCamera {
    private var capture: OpenPnpCapture? = null
    private var stream: CaptureStream? = null

    override suspend fun open(): QrScanProblem? = withContext(Dispatchers.IO) {
        val cameras = OpenPnpCapture().also { capture = it }
        val device = cameras.devices.firstOrNull() ?: return@withContext QrScanProblem.UNAVAILABLE
        val format = chooseFormat(device.formats) ?: return@withContext QrScanProblem.UNAVAILABLE
        stream = device.openStream(format)
        if (stream == null) QrScanProblem.UNAVAILABLE else null
    }

    override suspend fun next(): ImageBitmap? = withContext(Dispatchers.IO) {
        val open = checkNotNull(stream)
        if (open.hasNewFrame()) checkNotNull(open.capture()).toComposeImageBitmap() else null
    }

    override suspend fun close() {
        withContext(Dispatchers.IO) {
            runCatching { stream?.close() }
            runCatching { capture?.close() }
        }
    }

    internal companion object {
        /**
         * The camera format to open: the smallest picture at least [NPQrCode.MAX_SCAN_WIDTH] wide, which is what the core reads, or the
         * widest there is when none reaches it. Null when the camera lists none.
         */
        fun chooseFormat(formats: List<CaptureFormat>): CaptureFormat? {
            val sorted = formats.sortedBy { it.formatInfo.width }
            return sorted.firstOrNull { it.formatInfo.width >= NPQrCode.MAX_SCAN_WIDTH } ?: sorted.lastOrNull()
        }
    }
}
