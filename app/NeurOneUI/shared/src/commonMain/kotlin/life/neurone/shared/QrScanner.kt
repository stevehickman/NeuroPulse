package life.neurone.shared

import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier

/** Why a [QrScanner] could not show a picture (`REQ-NPPS-44` (g)). */
enum class QrScanProblem {
    /** The person did not allow the camera. Nothing was read. */
    DENIED,

    /** The device has no camera this scanner can use, or it could not be started. */
    UNAVAILABLE,
}

/**
 * A camera view that reads the QR code of a colleague's creator key (`REQ-NPPS-44`). Only a host with a camera has one
 * ([PlatformServices.qrScanner]), and the screen offers a scan only where it is not null.
 *
 * The scanner hands over the text of a code and nothing else. It reads through `NPQrCode.readPlane`, so the reading is the core's, and
 * it keeps no picture: a frame is read and dropped. What the text is, and whether it is a key, is the screen's to check.
 */
interface QrScanner {
    /**
     * The camera's view. The camera starts when this enters the composition and stops when it leaves, and the system's permission
     * to use it is asked for here and not at launch. [onText] is called with the text of a code each time one reads, so a screen
     * that takes only the first closes the view. [onProblem] says why no picture came.
     */
    @Composable
    fun Preview(onText: (String) -> Unit, onProblem: (QrScanProblem) -> Unit, modifier: Modifier)
}
