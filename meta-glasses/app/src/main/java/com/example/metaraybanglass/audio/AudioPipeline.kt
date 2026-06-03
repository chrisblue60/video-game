package com.example.metaraybanglass.audio

import android.util.Log
import com.meta.wearable.mwdat.audio.AudioCaptureCallback
import com.meta.wearable.mwdat.audio.AudioChunk
import com.meta.wearable.mwdat.core.WearableDevice
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.launch

private const val TAG = "AudioPipeline"

/**
 * Captures audio from the glasses' Bluetooth microphone, transcribes it via [sttProvider],
 * and emits the transcript to [onTranscript].
 *
 * Architecture:
 *   BT mic → AudioCaptureCallback → 2-second PCM window → [SpeechToTextProvider.transcribe]
 *   → optional wake-word gate → [onTranscript]
 *
 * Running parallel to the vision loop: the two pipelines share no state and race-condition
 * safely because all mutable state here is confined to [scope] (IO dispatcher).
 *
 * TODO(audio): Validate the MWDAT microphone API shape once the SDK ships.
 *   Likely: device.microphone.startCapture(AudioCaptureCallback).
 *   The callback receives AudioChunk with sample rate, channel count, and PCM bytes.
 *   Adjust [WINDOW_BYTES] to match the actual chunk size / desired window length.
 *
 * @param wakeWord  Optional prefix that must appear in a transcript for it to be emitted.
 *                  Pass null to emit every non-empty transcript.
 */
class AudioPipeline(
    private val device: WearableDevice,
    private val sttProvider: SpeechToTextProvider,
    private val onTranscript: (String) -> Unit,
    private val wakeWord: String? = null
) {
    private val scope = CoroutineScope(Dispatchers.IO + SupervisorJob())
    private val pcmBuffer = mutableListOf<Byte>()

    fun start() {
        // TODO(meta-sdk): Replace with real MWDAT mic capture call.
        //   device.microphone.startCapture(object : AudioCaptureCallback { ... })
        device.microphone.startCapture(object : AudioCaptureCallback {
            override fun onAudioChunk(chunk: AudioChunk) {
                pcmBuffer.addAll(chunk.pcmBytes.toList())
                if (pcmBuffer.size >= WINDOW_BYTES) {
                    val window = pcmBuffer.take(WINDOW_BYTES).toByteArray()
                    repeat(WINDOW_BYTES) { pcmBuffer.removeFirstOrNull() }
                    dispatchWindow(window)
                }
            }

            override fun onError(error: Throwable) {
                Log.e(TAG, "Mic capture error", error)
            }
        })
        Log.d(TAG, "Audio pipeline started (wake word: $wakeWord)")
    }

    private fun dispatchWindow(pcm: ByteArray) {
        scope.launch {
            val transcript = sttProvider.transcribe(pcm) ?: return@launch
            if (wakeWord == null || sttProvider.isVoiceCommand(transcript, wakeWord)) {
                kotlinx.coroutines.withContext(Dispatchers.Main) {
                    onTranscript(transcript)
                }
            }
        }
    }

    fun stop() {
        // TODO(meta-sdk): device.microphone.stopCapture()
        device.microphone.stopCapture()
        scope.cancel()
        pcmBuffer.clear()
        Log.d(TAG, "Audio pipeline stopped")
    }

    companion object {
        // 2 seconds of 16 kHz 16-bit mono PCM
        private const val WINDOW_BYTES = 16_000 * 2 * 2
    }
}
