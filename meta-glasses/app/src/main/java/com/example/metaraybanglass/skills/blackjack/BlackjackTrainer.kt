package com.example.metaraybanglass.skills.blackjack

import com.example.metaraybanglass.perception.SceneContext
import com.example.metaraybanglass.skill.GlassesDisplay
import com.example.metaraybanglass.skill.Overlay
import com.example.metaraybanglass.skill.OverlayStyle
import com.example.metaraybanglass.skill.Skill

/**
 * Home/practice Hi-Lo card-counting trainer.
 *
 * Activates whenever the vision pipeline detects playing cards in the scene.
 * Displays the running count, true count, and a practice hint so the user
 * can check their mental arithmetic against the device.
 *
 * IMPORTANT — legal notice baked into the design:
 *   Counting cards mentally is legal everywhere.
 *   Using an electronic device to count cards at a casino table is a crime
 *   under Nevada Revised Statutes §465.075 and similar laws in other jurisdictions,
 *   and violates casino rules globally.  This skill is intentionally a practice
 *   tool only — it contains no concealment features, no casino-mode, and no
 *   functionality that would assist play at a live table.
 *
 * A "Reset shoe" voice command resets the counter for a new practice session
 * (wire via AudioPipeline.onTranscript if voice support is desired).
 */
class BlackjackTrainer(
    private val counter: CardCounter = CardCounter()
) : Skill {

    override val id          = "blackjack_trainer"
    override val displayName = "Blackjack Practice Trainer"
    override val priority    = 10  // outbids SceneDescriber when cards are visible

    /** Activates only when the vision model detected at least one playing card. */
    override fun canActivate(scene: SceneContext) = scene.cards.isNotEmpty()

    override suspend fun onActivate(scene: SceneContext, display: GlassesDisplay) =
        processThenDisplay(scene, display)

    override suspend fun onUpdate(scene: SceneContext, display: GlassesDisplay) =
        processThenDisplay(scene, display)

    override fun onDeactivate() {}

    /** Reset for a new practice shoe (e.g. called from voice command). */
    fun resetShoe() = counter.resetShoe()

    private suspend fun processThenDisplay(scene: SceneContext, display: GlassesDisplay) {
        scene.cards.forEach { counter.processCard(it) }
        val state = counter.getState()
        display.show(state.toOverlay())
    }
}

private fun BlackjackState.toOverlay(): Overlay {
    val tcFormatted = "%.1f".format(trueCount)
    val lines = listOf(
        "RC ${if (runningCount >= 0) "+$runningCount" else "$runningCount"}  TC $tcFormatted",
        "~${decksRemaining.toInt()} decks left  ${advice.label}",
        "${cardsSeenThisShoe} cards seen this shoe"
    )
    return Overlay(lines = lines, style = advice.toOverlayStyle())
}

private fun CountAdvice.toOverlayStyle(): OverlayStyle = when (this) {
    CountAdvice.NEUTRAL        -> OverlayStyle.DEFAULT
    CountAdvice.FAVORABLE      -> OverlayStyle.INFO
    CountAdvice.VERY_FAVORABLE -> OverlayStyle.SUCCESS
    CountAdvice.UNFAVORABLE    -> OverlayStyle.ALERT
}
