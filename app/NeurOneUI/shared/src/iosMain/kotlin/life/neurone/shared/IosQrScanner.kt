package life.neurone.shared

import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.setValue
import androidx.compose.ui.ExperimentalComposeUiApi
import androidx.compose.ui.Modifier
import androidx.compose.ui.viewinterop.UIKitView
import kotlinx.cinterop.BetaInteropApi
import kotlinx.cinterop.ByteVar
import kotlinx.cinterop.ExperimentalForeignApi
import kotlinx.cinterop.ObjCSignatureOverride
import kotlinx.cinterop.readBytes
import kotlinx.cinterop.reinterpret
import life.neurone.core.protocol.NPQrCode
import platform.AVFoundation.AVAuthorizationStatusAuthorized
import platform.AVFoundation.AVAuthorizationStatusNotDetermined
import platform.AVFoundation.AVCaptureConnection
import platform.AVFoundation.AVCaptureDevice
import platform.AVFoundation.AVCaptureDeviceInput
import platform.AVFoundation.AVCaptureOutput
import platform.AVFoundation.AVCaptureSession
import platform.AVFoundation.AVCaptureVideoDataOutput
import platform.AVFoundation.AVCaptureVideoDataOutputSampleBufferDelegateProtocol
import platform.AVFoundation.AVCaptureVideoPreviewLayer
import platform.AVFoundation.AVLayerVideoGravityResizeAspectFill
import platform.AVFoundation.AVMediaTypeVideo
import platform.AVFoundation.authorizationStatusForMediaType
import platform.AVFoundation.requestAccessForMediaType
import platform.CoreGraphics.CGRectMake
import platform.CoreMedia.CMSampleBufferGetImageBuffer
import platform.CoreMedia.CMSampleBufferRef
import platform.CoreVideo.CVPixelBufferGetBaseAddressOfPlane
import platform.CoreVideo.CVPixelBufferGetBytesPerRowOfPlane
import platform.CoreVideo.CVPixelBufferGetHeightOfPlane
import platform.CoreVideo.CVPixelBufferGetWidthOfPlane
import platform.CoreVideo.CVPixelBufferIsPlanar
import platform.CoreVideo.CVPixelBufferLockBaseAddress
import platform.CoreVideo.CVPixelBufferUnlockBaseAddress
import platform.CoreVideo.kCVPixelBufferLock_ReadOnly
import platform.Foundation.NSDate
import platform.Foundation.timeIntervalSinceReferenceDate
import platform.UIKit.UIView
import platform.darwin.NSObject
import platform.darwin.dispatch_async
import platform.darwin.dispatch_get_main_queue
import platform.darwin.dispatch_queue_create

/**
 * Reads the QR code of a colleague's creator key with the phone's camera (`REQ-NPPS-44` (i)). The camera is AVFoundation's; the reading is the
 * Rust core's, through [NPQrCode.decode], so this file holds no reader of its own (`CLAUDE.md` §22).
 *
 * - The camera permission is asked for when the view appears, never at launch. A refusal, or a camera the person has switched off in
 *   Settings, is reported as [QrScanProblem.DENIED] with nothing opened.
 * - Only the brightness plane of a frame is copied, and only about five times a second. A frame is read and dropped: nothing is kept,
 *   saved or sent, and nothing but the text of a code leaves this class.
 * - The camera is stopped when the view leaves the screen, and not only when the app ends.
 */
@OptIn(ExperimentalForeignApi::class, ExperimentalComposeUiApi::class)
class IosQrScanner : QrScanner {

    @Composable
    override fun Preview(onText: (String) -> Unit, onProblem: (QrScanProblem) -> Unit, modifier: Modifier) {
        val currentOnText by rememberUpdatedState(onText)
        val currentOnProblem by rememberUpdatedState(onProblem)
        var granted by remember { mutableStateOf(false) }

        LaunchedEffect(Unit) {
            when (AVCaptureDevice.authorizationStatusForMediaType(AVMediaTypeVideo)) {
                AVAuthorizationStatusAuthorized -> granted = true
                AVAuthorizationStatusNotDetermined -> AVCaptureDevice.requestAccessForMediaType(AVMediaTypeVideo) { ok ->
                    // The system answers on a queue of its own.
                    dispatch_async(dispatch_get_main_queue()) {
                        if (ok) granted = true else currentOnProblem(QrScanProblem.DENIED)
                    }
                }
                else -> currentOnProblem(QrScanProblem.DENIED)
            }
        }
        if (!granted) return

        val rig = remember { CameraRig { text -> dispatch_async(dispatch_get_main_queue()) { currentOnText(text) } } }
        LaunchedEffect(rig) { if (!rig.ready) currentOnProblem(QrScanProblem.UNAVAILABLE) }
        DisposableEffect(rig) {
            rig.start()
            onDispose { rig.stop() }
        }
        if (!rig.ready) return
        val layer = remember(rig) { AVCaptureVideoPreviewLayer.layerWithSession(rig.session).also { it.videoGravity = AVLayerVideoGravityResizeAspectFill } }
        UIKitView(factory = { PreviewHost(layer) }, modifier = modifier)
    }
}

/** A view that keeps the camera's preview layer the size of itself, which `UIKitView` resizes as the screen lays it out. */
@OptIn(ExperimentalForeignApi::class)
private class PreviewHost(private val preview: AVCaptureVideoPreviewLayer) : UIView(frame = CGRectMake(0.0, 0.0, 0.0, 0.0)) {
    init {
        layer.addSublayer(preview)
    }

    override fun layoutSubviews() {
        super.layoutSubviews()
        preview.setFrame(bounds)
    }
}

/** The capture session and the reader of its frames. [ready] is false when the phone has no camera or it cannot be used. */
@OptIn(ExperimentalForeignApi::class)
private class CameraRig(onText: (String) -> Unit) {
    val session = AVCaptureSession()
    private val queue = dispatch_queue_create("life.neurone.qrscan", null)
    private val reader = FrameReader(onText)
    private val output = AVCaptureVideoDataOutput()
    val ready: Boolean

    init {
        val device = AVCaptureDevice.defaultDeviceWithMediaType(AVMediaTypeVideo)
        val input = device?.let { AVCaptureDeviceInput.deviceInputWithDevice(it, null) }
        ready = input != null && session.canAddInput(input) && session.canAddOutput(output)
        if (ready) {
            session.addInput(input!!)
            output.alwaysDiscardsLateVideoFrames = true
            output.setSampleBufferDelegate(reader, queue)
            session.addOutput(output)
        }
    }

    /** Running a session blocks until the camera is up, so it is started off the main thread. */
    fun start() {
        if (ready) dispatch_async(queue) { session.startRunning() }
    }

    fun stop() {
        if (!ready) return
        output.setSampleBufferDelegate(null, null)
        dispatch_async(queue) { session.stopRunning() }
    }
}

/** Reads one frame in about five: the brightness plane is copied, brought down, handed to the core and dropped. */
@OptIn(ExperimentalForeignApi::class, BetaInteropApi::class)
private class FrameReader(private val onText: (String) -> Unit) : NSObject(), AVCaptureVideoDataOutputSampleBufferDelegateProtocol {
    private var lastReadAt = 0.0

    @ObjCSignatureOverride
    override fun captureOutput(output: AVCaptureOutput, didOutputSampleBuffer: CMSampleBufferRef?, fromConnection: AVCaptureConnection) {
        val now = NSDate.timeIntervalSinceReferenceDate
        if (now - lastReadAt < MIN_GAP_S) return
        lastReadAt = now
        val buffer = didOutputSampleBuffer?.let { CMSampleBufferGetImageBuffer(it) } ?: return
        // Only a biplanar format (luma, then colour) is read; plane 0 is then the brightness.
        if (!CVPixelBufferIsPlanar(buffer)) return
        CVPixelBufferLockBaseAddress(buffer, kCVPixelBufferLock_ReadOnly)
        try {
            val width = CVPixelBufferGetWidthOfPlane(buffer, 0u).toInt()
            val height = CVPixelBufferGetHeightOfPlane(buffer, 0u).toInt()
            val stride = CVPixelBufferGetBytesPerRowOfPlane(buffer, 0u).toInt()
            val base = CVPixelBufferGetBaseAddressOfPlane(buffer, 0u)?.reinterpret<ByteVar>() ?: return
            val bytes = base.readBytes(stride * height)
            val frame = NPQrCode.frameLuma(bytes, width, height, stride, 1) ?: return
            NPQrCode.decode(frame.width, frame.height, frame.luma)?.let(onText)
        } finally {
            CVPixelBufferUnlockBaseAddress(buffer, kCVPixelBufferLock_ReadOnly)
        }
    }
}

/** Five reads a second, as on Android and the desktop (`UC-262`). Top level: a companion of an Objective-C subclass may hold no fields. */
private const val MIN_GAP_S = 0.2
