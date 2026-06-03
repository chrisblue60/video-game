package com.example.metaraybanglass.skill

/**
 * Abstraction over the physical display pipeline.
 *
 * All suspend functions are safe to call from any coroutine context; implementations
 * are responsible for marshalling to whatever thread the hardware API requires.
 *
 * Concrete implementations:
 *   - [com.example.metaraybanglass.display.RayBanDisplayAdapter] — production (Phase 4)
 *   - [com.example.metaraybanglass.display.MockGlassesDisplay]   — logcat stub for dev
 */
interface GlassesDisplay {
    suspend fun show(overlay: Overlay)
    suspend fun clear()

    /** Convenience: show a single-line message, then auto-clear after [durationMs]. */
    suspend fun showText(text: String, durationMs: Long = 3_000L) {
        show(Overlay(lines = listOf(text), durationMs = durationMs))
    }
}
