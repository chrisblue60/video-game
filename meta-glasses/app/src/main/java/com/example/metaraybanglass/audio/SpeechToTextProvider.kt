package com.example.metaraybanglass.audio

/**
 * Converts raw PCM audio into a transcript string.
 *
 * Implementations can use the Android SpeechRecognizer, Whisper, or any other
 * STT backend.  The interface is intentionally minimal so the AudioPipeline stays
 * decoupled from the concrete STT choice.
 */
interface SpeechToTextProvider {
    /**
     * Transcribe a chunk of raw PCM audio (16 kHz, 16-bit, mono recommended).
     * Returns null if the chunk contains no recognisable speech.
     */
    suspend fun transcribe(pcmChunk: ByteArray): String?

    /**
     * Returns true if [transcript] starts with or contains [trigger] (case-insensitive).
     * Used by the pipeline to detect wake-word / voice-command prefix.
     */
    fun isVoiceCommand(transcript: String, trigger: String): Boolean =
        transcript.contains(trigger, ignoreCase = true)
}
