package com.example.metaraybanglass.display

import android.util.Log
import com.example.metaraybanglass.skill.GlassesDisplay
import com.example.metaraybanglass.skill.Overlay
import kotlinx.coroutines.delay

private const val TAG = "MockDisplay"

/**
 * Logcat-only display for development against the Mock Device Kit.
 * No physical glasses required.  Safe to use in instrumented tests.
 */
class MockGlassesDisplay : GlassesDisplay {

    override suspend fun show(overlay: Overlay) {
        val prefix = "[${overlay.style}]"
        overlay.lines.forEachIndexed { i, line ->
            Log.d(TAG, "$prefix [$i] $line")
        }
        if (overlay.durationMs > 0) {
            delay(overlay.durationMs)
            clear()
        }
    }

    override suspend fun clear() {
        Log.d(TAG, "[clear]")
    }
}
