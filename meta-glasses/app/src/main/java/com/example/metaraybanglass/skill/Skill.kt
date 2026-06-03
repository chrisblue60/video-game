package com.example.metaraybanglass.skill

import com.example.metaraybanglass.perception.SceneContext

/**
 * A discrete capability that can examine a [SceneContext] and drive the [GlassesDisplay].
 *
 * Contract enforced by [SkillRouter]:
 *   - Only one skill is active at any moment.
 *   - [onActivate] is called the first frame a skill wins the route; [onUpdate] on
 *     subsequent frames while it remains active; [onDeactivate] when it loses the route.
 *   - Skills must NOT suspend for more than ~200 ms inside these callbacks or they will
 *     miss the next frame window.  Long work should be launched as a side-job.
 *
 * @property priority Higher value wins when multiple skills match the same scene.
 */
interface Skill {
    val id: String
    val displayName: String
    val priority: Int

    /** Return true if this skill wants to handle the given scene. */
    fun canActivate(scene: SceneContext): Boolean

    suspend fun onActivate(scene: SceneContext, display: GlassesDisplay)
    suspend fun onUpdate(scene: SceneContext, display: GlassesDisplay)
    fun onDeactivate()
}
