package com.example.metaraybanglass.skill

/**
 * Immutable value type describing a single display update to the glasses.
 *
 * [lines] maps to display rows; the Ray-Ban display typically fits 2-3 short lines.
 * [durationMs] == 0 means "persist until explicitly cleared".
 */
data class Overlay(
    val lines: List<String>,
    val durationMs: Long = 0L,
    val style: OverlayStyle = OverlayStyle.DEFAULT
) {
    init {
        require(lines.isNotEmpty()) { "Overlay must have at least one line" }
    }
}

enum class OverlayStyle {
    DEFAULT,
    INFO,
    SUCCESS,
    ALERT
}
