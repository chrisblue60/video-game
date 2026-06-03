package com.example.metaraybanglass.display

import android.util.Log
import com.example.metaraybanglass.skill.GlassesDisplay
import com.example.metaraybanglass.skill.Overlay
import com.example.metaraybanglass.skill.OverlayStyle
import com.meta.wearable.mwdat.core.WearableDevice
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.delay
import kotlinx.coroutines.withContext

private const val TAG = "RayBanDisplayAdapter"

/**
 * Production implementation of [GlassesDisplay] that drives the physical Ray-Ban display
 * via the MWDAT display module.
 *
 * Every spot that calls a real SDK method is labelled TODO(meta-sdk) so they're easy to
 * grep when the display API is finalised.  The surrounding plumbing (coroutine dispatch,
 * style mapping, duration handling) is complete.
 */
class RayBanDisplayAdapter(private val device: WearableDevice) : GlassesDisplay {

    // TODO(meta-sdk): Obtain the display handle.
    //   val displayHandle: WearableDisplay = device.display
    // WearableDisplay likely exposes renderText(), renderLines(), setStyle(), clear().

    override suspend fun show(overlay: Overlay) = withContext(Dispatchers.IO) {
        val style = overlay.style.toSdkStyle()

        // TODO(meta-sdk): Apply the style before rendering.
        //   displayHandle.setStyle(style)

        // TODO(meta-sdk): Render each line.  If the SDK offers renderLines(List<String>)
        //   prefer that; otherwise loop renderText() per line with appropriate Y offsets.
        //   displayHandle.renderLines(overlay.lines)

        Log.d(TAG, "show [${overlay.style}] ${overlay.lines}")

        if (overlay.durationMs > 0) {
            delay(overlay.durationMs)
            clear()
        }
    }

    override suspend fun clear() = withContext(Dispatchers.IO) {
        // TODO(meta-sdk): Clear all content from the display.
        //   displayHandle.clear()
        Log.d(TAG, "clear")
    }

    // Maps our style enum to whatever the MWDAT SDK calls its style constants.
    // TODO(meta-sdk): Replace the String return type with the real SDK type
    //   (e.g. DisplayStyle, TextStyle, or similar).
    private fun OverlayStyle.toSdkStyle(): String = when (this) {
        OverlayStyle.DEFAULT -> "DEFAULT"
        OverlayStyle.INFO    -> "INFO"
        OverlayStyle.SUCCESS -> "SUCCESS"
        OverlayStyle.ALERT   -> "ALERT"
    }
}
