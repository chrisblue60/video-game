package com.example.metaraybanglass.skills

import com.example.metaraybanglass.perception.SceneContext
import com.example.metaraybanglass.skill.GlassesDisplay
import com.example.metaraybanglass.skill.Overlay
import com.example.metaraybanglass.skill.OverlayStyle
import com.example.metaraybanglass.skill.Skill

/**
 * Lowest-priority fallback skill — always activates when no higher-priority skill claims
 * the scene.  Displays a brief, readable summary of whatever the glasses are looking at:
 * a one-sentence description, top detected objects, and any visible text.
 *
 * The lines are capped at 36 characters each to fit the Ray-Ban display width comfortably.
 */
class SceneDescriber : Skill {

    override val id          = "scene_describer"
    override val displayName = "Scene Describer"
    override val priority    = 1  // lowest; everything else outbids this

    // Always available — this is the default / idle skill
    override fun canActivate(scene: SceneContext) = true

    override suspend fun onActivate(scene: SceneContext, display: GlassesDisplay) =
        showScene(scene, display)

    override suspend fun onUpdate(scene: SceneContext, display: GlassesDisplay) =
        showScene(scene, display)

    override fun onDeactivate() {}

    private suspend fun showScene(scene: SceneContext, display: GlassesDisplay) {
        if (scene.description.isBlank() && scene.objects.isEmpty() && scene.text.isEmpty()) {
            display.clear()
            return
        }

        val lines = buildList {
            if (scene.description.isNotBlank()) {
                add(scene.description.take(MAX_LINE))
            }
            if (scene.objects.isNotEmpty()) {
                val labels = scene.objects.take(3).joinToString(", ") { it.label }
                add("Sees: ${labels.take(MAX_LINE - 6)}")
            }
            if (scene.text.isNotEmpty()) {
                add("\"${scene.text.first().value.take(MAX_LINE - 2)}\"")
            }
        }

        display.show(Overlay(lines = lines, style = OverlayStyle.DEFAULT))
    }

    companion object {
        private const val MAX_LINE = 36
    }
}
