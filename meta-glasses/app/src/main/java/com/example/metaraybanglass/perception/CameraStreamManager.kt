package com.example.metaraybanglass.perception

import android.util.Log
import com.meta.wearable.mwdat.camera.CameraFrame
import com.meta.wearable.mwdat.camera.CameraFrameCallback
import com.meta.wearable.mwdat.core.WearableDevice
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.launch

private const val TAG = "CameraStreamManager"

/**
 * Subscribes to the glasses camera feed, throttles to one analysis per [intervalMs], and
 * forwards each resulting [SceneContext] to [onSceneUpdate] on the main thread.
 *
 * Throttling is done by tracking the wall-clock time of the last dispatched analysis;
 * frames that arrive before [intervalMs] has elapsed are silently dropped.
 */
class CameraStreamManager(
    private val device: WearableDevice,
    private val visionProvider: VisionProvider,
    private val onSceneUpdate: (SceneContext) -> Unit,
    private val intervalMs: Long = 2_000L
) {
    private val scope = CoroutineScope(Dispatchers.IO + SupervisorJob())
    private var lastAnalysisAt: Long = 0L
    private var analysisJob: Job? = null

    fun start() {
        // TODO(meta-sdk): device.camera.startPreview() — replace the callback lambda below
        // with the real CameraFrameCallback type once the MWDAT camera module is available.
        device.camera.startPreview(object : CameraFrameCallback {
            override fun onFrame(frame: CameraFrame) {
                val now = System.currentTimeMillis()
                if (now - lastAnalysisAt < intervalMs) return
                lastAnalysisAt = now

                // Drop the previous job if it hasn't finished (slow network / backpressure)
                analysisJob?.cancel()
                analysisJob = scope.launch {
                    val jpeg = frame.toJpegBytes()
                    val scene = visionProvider.analyze(jpeg)
                    kotlinx.coroutines.withContext(Dispatchers.Main) {
                        onSceneUpdate(scene)
                    }
                }
            }
        })
        Log.d(TAG, "Camera preview started (interval ${intervalMs}ms)")
    }

    fun stop() {
        // TODO(meta-sdk): device.camera.stopPreview()
        device.camera.stopPreview()
        scope.cancel()
        Log.d(TAG, "Camera preview stopped")
    }
}
