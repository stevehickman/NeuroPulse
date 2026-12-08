package life.neurone.app

import android.Manifest
import android.content.Context
import android.content.ContextWrapper
import android.content.pm.PackageManager
import android.os.Handler
import android.os.Looper
import android.os.SystemClock
import android.util.Size
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.camera.core.CameraSelector
import androidx.camera.core.ImageAnalysis
import androidx.camera.core.ImageProxy
import androidx.camera.core.Preview
import androidx.camera.core.resolutionselector.ResolutionSelector
import androidx.camera.core.resolutionselector.ResolutionStrategy
import androidx.camera.lifecycle.ProcessCameraProvider
import androidx.camera.view.PreviewView
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.viewinterop.AndroidView
import androidx.lifecycle.LifecycleOwner
import java.util.concurrent.Executors
import life.neurone.core.protocol.NPQrCode
import life.neurone.shared.QrScanProblem
import life.neurone.shared.QrScanner

/**
 * Reads the QR code of a colleague's creator key with the camera (`REQ-NPPS-44`). The camera is CameraX's; the reading is the Rust core's,
 * through [NPQrCode.decode], so this file holds no reader of its own (`CLAUDE.md` §22).
 *
 * - The camera permission is asked for when the view appears, never at launch, and a refusal is reported as [QrScanProblem.DENIED] with
 *   nothing opened.
 * - Only the brightness plane of a frame is copied, and only about five times a second. A frame is read and dropped: nothing is kept,
 *   saved or sent, and nothing but the text of a code leaves this class.
 * - The camera is released when the view leaves the screen, and not only when the activity ends.
 */
class AndroidQrScanner : QrScanner {

    @Composable
    override fun Preview(onText: (String) -> Unit, onProblem: (QrScanProblem) -> Unit, modifier: Modifier) {
        val context = LocalContext.current
        var granted by remember { mutableStateOf(context.checkSelfPermission(Manifest.permission.CAMERA) == PackageManager.PERMISSION_GRANTED) }
        val currentOnProblem by rememberUpdatedState(onProblem)
        val launcher = rememberLauncherForActivityResult(ActivityResultContracts.RequestPermission()) { ok ->
            granted = ok
            if (!ok) currentOnProblem(QrScanProblem.DENIED)
        }
        LaunchedEffect(Unit) { if (!granted) launcher.launch(Manifest.permission.CAMERA) }
        if (granted) CameraView(onText, onProblem, modifier)
    }
}

@Composable
private fun CameraView(onText: (String) -> Unit, onProblem: (QrScanProblem) -> Unit, modifier: Modifier) {
    val context = LocalContext.current
    val owner = remember(context) { context.lifecycleOwner() }
    val currentOnText by rememberUpdatedState(onText)
    val currentOnProblem by rememberUpdatedState(onProblem)
    val executor = remember { Executors.newSingleThreadExecutor() }
    val main = remember { Handler(Looper.getMainLooper()) }
    var provider by remember { mutableStateOf<ProcessCameraProvider?>(null) }

    // Release the camera when the view leaves, even while the activity lives on.
    DisposableEffect(Unit) {
        onDispose {
            provider?.unbindAll()
            executor.shutdown()
        }
    }

    if (owner == null) {
        LaunchedEffect(Unit) { currentOnProblem(QrScanProblem.UNAVAILABLE) }
        return
    }
    AndroidView(modifier = modifier, factory = { ctx ->
        val view = PreviewView(ctx)
        val future = ProcessCameraProvider.getInstance(ctx)
        future.addListener({
            try {
                val cameras = future.get()
                val preview = Preview.Builder().build().also { it.surfaceProvider = view.surfaceProvider }
                // About 1,280 by 720 is more than a code on a phone's screen needs; the frame is brought down again before it is read.
                val analysis = ImageAnalysis.Builder()
                    .setResolutionSelector(
                        ResolutionSelector.Builder()
                            .setResolutionStrategy(ResolutionStrategy(Size(1280, 720), ResolutionStrategy.FALLBACK_RULE_CLOSEST_HIGHER_THEN_LOWER))
                            .build(),
                    )
                    .setBackpressureStrategy(ImageAnalysis.STRATEGY_KEEP_ONLY_LATEST)
                    .build()
                analysis.setAnalyzer(executor, FrameReader { text -> main.post { currentOnText(text) } })
                cameras.unbindAll()
                cameras.bindToLifecycle(owner, CameraSelector.DEFAULT_BACK_CAMERA, preview, analysis)
                provider = cameras
            } catch (e: Exception) {
                currentOnProblem(QrScanProblem.UNAVAILABLE)
            }
        }, ctx.mainExecutor)
        view
    })
}

/** Reads one frame in about five: the brightness plane is copied, brought down, handed to the core and dropped. */
private class FrameReader(private val onText: (String) -> Unit) : ImageAnalysis.Analyzer {
    private var lastReadMs = 0L

    override fun analyze(image: ImageProxy) {
        try {
            val now = SystemClock.elapsedRealtime()
            if (now - lastReadMs < MIN_GAP_MS) return
            lastReadMs = now
            val plane = image.planes[0]
            val buffer = plane.buffer
            val bytes = ByteArray(buffer.remaining()).also { buffer.get(it) }
            val frame = NPQrCode.frameLuma(bytes, image.width, image.height, plane.rowStride, plane.pixelStride) ?: return
            NPQrCode.decode(frame.width, frame.height, frame.luma)?.let(onText)
        } catch (e: Exception) {
            // A frame that cannot be read is dropped like any other; the next one is tried.
        } finally {
            image.close()
        }
    }

    private companion object {
        /** Five reads a second is enough to catch a code held up to the camera and keeps the processor and the battery quiet (`UC-262`). */
        const val MIN_GAP_MS = 200L
    }
}

private fun Context.lifecycleOwner(): LifecycleOwner? {
    var c: Context? = this
    while (c is ContextWrapper) {
        if (c is LifecycleOwner) return c
        c = c.baseContext
    }
    return null
}
