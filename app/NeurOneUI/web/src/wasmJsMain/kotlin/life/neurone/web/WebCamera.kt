package life.neurone.web

import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.toComposeImageBitmap
import kotlin.coroutines.resume
import kotlinx.coroutines.suspendCancellableCoroutine
import life.neurone.core.protocol.NPQrCode
import life.neurone.shared.PictureCamera
import life.neurone.shared.QrScanProblem
import org.jetbrains.skia.ColorAlphaType
import org.jetbrains.skia.ColorType
import org.jetbrains.skia.Image
import org.jetbrains.skia.ImageInfo

/**
 * The browser's camera (`getUserMedia`), for reading a colleague's creator key code (`REQ-NPPS-44` (j)). The reading, its pace and the
 * view are [life.neurone.shared.PictureQrScanner]'s, the same as the desktop's.
 *
 * The browser asks the person itself when the camera is opened, and says when they refuse. It has a camera only on a secure origin (https or
 * localhost); elsewhere, and where there is none, the answer is [QrScanProblem.UNAVAILABLE].
 */
class WebCamera : PictureCamera {
    private val camera = newCamera()

    override suspend fun open(): QrScanProblem? = suspendCancellableCoroutine { cont ->
        openCamera(camera, NPQrCode.MAX_SCAN_WIDTH) { answer ->
            if (cont.isActive) {
                cont.resume(when (answer) { "ok" -> null; "denied" -> QrScanProblem.DENIED; else -> QrScanProblem.UNAVAILABLE })
            }
        }
    }

    override suspend fun next(): ImageBitmap? {
        when (takePicture(camera, NPQrCode.MAX_SCAN_WIDTH)) {
            "none" -> return null
            "failed" -> throw IllegalStateException("the camera gave no picture")
        }
        val width = pictureWidth(camera)
        val height = pictureHeight(camera)
        // Red, green, blue and alpha, in that order in the page's memory, so little-endian in each number.
        val rgba = ByteArray(width * height * BYTES_PER_PIXEL)
        for (i in 0 until width * height) {
            val pixel = pixelAt(camera, i)
            for (b in 0 until BYTES_PER_PIXEL) rgba[i * BYTES_PER_PIXEL + b] = (pixel shr (8 * b)).toByte()
        }
        dropPicture(camera)
        return Image.makeRaster(ImageInfo(width, height, ColorType.RGBA_8888, ColorAlphaType.OPAQUE), rgba, width * BYTES_PER_PIXEL)
            .toComposeImageBitmap()
    }

    override suspend fun close() = closeCamera(camera)

    private companion object {
        const val BYTES_PER_PIXEL = 4
    }
}

/** What the page's script keeps for one [WebCamera]: the camera's stream, the element that plays it and the canvas a picture is taken on. */
private external interface CameraHandle : JsAny

@JsFun("() => ({ stream: null, video: null, canvas: null, pixels: null, width: 0, height: 0, shownAt: -1, closed: false })")
private external fun newCamera(): CameraHandle

// Answers "ok", "denied" or "unavailable". The person can close the view while the browser is still asking them; a camera that comes after
// that is stopped at once.
@JsFun(
    """(camera, width, cb) => {
        const devices = globalThis.navigator && navigator.mediaDevices;
        if (!devices || !devices.getUserMedia) { cb('unavailable'); return; }
        devices.getUserMedia({ audio: false, video: { facingMode: 'environment', width: { ideal: width } } }).then(
            (stream) => {
                if (camera.closed) { stream.getTracks().forEach((t) => t.stop()); return; }
                camera.stream = stream;
                const video = document.createElement('video');
                video.muted = true;
                video.playsInline = true;
                video.srcObject = stream;
                camera.video = video;
                video.play().then(() => cb('ok'), () => cb('unavailable'));
            },
            (e) => cb(e && e.name === 'NotAllowedError' ? 'denied' : 'unavailable'));
    }""",
)
private external fun openCamera(camera: CameraHandle, width: Int, cb: (String) -> Unit)

// Answers "new" when there is a new picture, which is then held until dropPicture, "none" when there is none yet, and "failed" when the camera
// was unplugged, or taken back by the person. The picture is brought down to `width` wide as it is drawn. Nothing is thrown from here: the
// shared scanner counts failures as Exceptions, and what a script throws does not reach Kotlin as one.
@JsFun(
    """(camera, width) => {
        try {
            const video = camera.video;
            if (camera.stream.getVideoTracks().every((t) => t.readyState === 'ended')) return 'failed';
            if (video.readyState < 2 || !video.videoWidth || video.currentTime === camera.shownAt) return 'none';
            camera.shownAt = video.currentTime;
            camera.width = Math.min(width, video.videoWidth);
            camera.height = Math.max(1, Math.round(video.videoHeight * camera.width / video.videoWidth));
            const canvas = camera.canvas = camera.canvas || document.createElement('canvas');
            if (canvas.width !== camera.width) canvas.width = camera.width;
            if (canvas.height !== camera.height) canvas.height = camera.height;
            const context = canvas.getContext('2d', { willReadFrequently: true });
            context.drawImage(video, 0, 0, camera.width, camera.height);
            camera.pixels = new Int32Array(context.getImageData(0, 0, camera.width, camera.height).data.buffer);
            return 'new';
        } catch (e) {
            return 'failed';
        }
    }""",
)
private external fun takePicture(camera: CameraHandle, width: Int): String

@JsFun("(camera) => camera.width")
private external fun pictureWidth(camera: CameraHandle): Int

@JsFun("(camera) => camera.height")
private external fun pictureHeight(camera: CameraHandle): Int

@JsFun("(camera, i) => camera.pixels[i]")
private external fun pixelAt(camera: CameraHandle, i: Int): Int

@JsFun("(camera) => { camera.pixels = null; }")
private external fun dropPicture(camera: CameraHandle)

@JsFun(
    """(camera) => {
        camera.closed = true;
        if (camera.stream) camera.stream.getTracks().forEach((t) => t.stop());
        if (camera.video) { camera.video.pause(); camera.video.srcObject = null; }
        camera.stream = camera.video = camera.canvas = camera.pixels = null;
    }""",
)
private external fun closeCamera(camera: CameraHandle)
