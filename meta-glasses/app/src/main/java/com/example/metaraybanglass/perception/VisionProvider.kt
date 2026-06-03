package com.example.metaraybanglass.perception

/**
 * Single point of contact for turning raw JPEG bytes into a [SceneContext].
 * Swap implementations (cloud, on-device, mock) without touching the pipeline.
 */
fun interface VisionProvider {
    suspend fun analyze(imageBytes: ByteArray): SceneContext
}
