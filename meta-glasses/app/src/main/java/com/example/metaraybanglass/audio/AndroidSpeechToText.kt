package com.example.metaraybanglass.audio

import android.content.Context
import android.content.Intent
import android.os.Bundle
import android.speech.RecognitionListener
import android.speech.RecognizerIntent
import android.speech.SpeechRecognizer
import android.util.Log
import kotlinx.coroutines.suspendCancellableCoroutine
import java.io.File
import java.io.FileOutputStream
import kotlin.coroutines.resume

private const val TAG = "AndroidSTT"

/**
 * [SpeechToTextProvider] backed by the on-device Android SpeechRecognizer.
 *
 * Usage notes:
 *   - Must run on the main thread (SpeechRecognizer Android constraint).
 *   - [transcribe] writes the PCM chunk to a temp WAV file, then starts recognition on it.
 *
 * TODO(audio): The BT microphone stream from the glasses arrives as raw PCM via
 *   device.microphone (MWDAT audio module).  Wire [AudioPipeline.start] to capture that
 *   stream and call [transcribe] on each N-second window.  Replace [transcribe]'s
 *   file-based path with a streaming approach once the MWDAT audio API is confirmed.
 */
class AndroidSpeechToText(private val context: Context) : SpeechToTextProvider {

    private val recognizer: SpeechRecognizer by lazy {
        SpeechRecognizer.createSpeechRecognizer(context)
    }

    override suspend fun transcribe(pcmChunk: ByteArray): String? {
        val wavFile = writeTempWav(pcmChunk) ?: return null
        return runRecognition(wavFile).also { wavFile.delete() }
    }

    private suspend fun runRecognition(audioFile: File): String? =
        suspendCancellableCoroutine { cont ->
            val intent = Intent(RecognizerIntent.ACTION_RECOGNIZE_SPEECH).apply {
                putExtra(RecognizerIntent.EXTRA_LANGUAGE_MODEL, RecognizerIntent.LANGUAGE_MODEL_FREE_FORM)
                putExtra(RecognizerIntent.EXTRA_AUDIO_SOURCE, audioFile.absolutePath)
            }

            recognizer.setRecognitionListener(object : RecognitionListener {
                override fun onResults(results: Bundle) {
                    val matches = results.getStringArrayList(SpeechRecognizer.RESULTS_RECOGNITION)
                    cont.resume(matches?.firstOrNull())
                }
                override fun onError(error: Int) {
                    Log.w(TAG, "STT error code $error")
                    cont.resume(null)
                }
                override fun onReadyForSpeech(params: Bundle?) {}
                override fun onBeginningOfSpeech() {}
                override fun onRmsChanged(rmsdB: Float) {}
                override fun onBufferReceived(buffer: ByteArray?) {}
                override fun onEndOfSpeech() {}
                override fun onPartialResults(partialResults: Bundle?) {}
                override fun onEvent(eventType: Int, params: Bundle?) {}
            })

            recognizer.startListening(intent)
            cont.invokeOnCancellation { recognizer.cancel() }
        }

    private fun writeTempWav(pcm: ByteArray): File? = try {
        val file = File.createTempFile("stt_chunk", ".wav", context.cacheDir)
        FileOutputStream(file).use { fos ->
            fos.write(buildWavHeader(pcm.size))
            fos.write(pcm)
        }
        file
    } catch (e: Exception) {
        Log.e(TAG, "Failed to write temp WAV", e)
        null
    }

    // Minimal 44-byte PCM WAV header (16 kHz, 16-bit, mono)
    private fun buildWavHeader(dataSize: Int): ByteArray {
        val sampleRate   = 16_000
        val channels     = 1
        val bitsPerSample = 16
        val byteRate     = sampleRate * channels * bitsPerSample / 8
        val totalSize    = dataSize + 36

        return ByteArray(44).also { h ->
            fun Int.le4(pos: Int) { h[pos]=toByte(); h[pos+1]=(shr(8)).toByte(); h[pos+2]=(shr(16)).toByte(); h[pos+3]=(shr(24)).toByte() }
            fun Short.le2(pos: Int) { h[pos]=toByte(); h[pos+1]=(toInt() shr 8).toByte() }
            "RIFF".toByteArray().copyInto(h, 0)
            totalSize.le4(4)
            "WAVE".toByteArray().copyInto(h, 8)
            "fmt ".toByteArray().copyInto(h, 12)
            16.le4(16); 1.toShort().le2(20); channels.toShort().le2(22)
            sampleRate.le4(24); byteRate.le4(28); (channels * bitsPerSample / 8).toShort().le2(32)
            bitsPerSample.toShort().le2(34)
            "data".toByteArray().copyInto(h, 36)
            dataSize.le4(40)
        }
    }
}
