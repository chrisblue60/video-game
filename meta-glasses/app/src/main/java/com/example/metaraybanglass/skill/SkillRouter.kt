package com.example.metaraybanglass.skill

import android.util.Log
import com.example.metaraybanglass.perception.SceneContext
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.launch

private const val TAG = "SkillRouter"

/**
 * Routes each incoming [SceneContext] to exactly one [Skill].
 *
 * Selection algorithm:
 *   1. Filter to skills where [Skill.canActivate] returns true.
 *   2. Pick the highest [Skill.priority].
 *   3. If the winner differs from [activeSkill], deactivate the old one and activate the new.
 *   4. If the winner is already active, call [Skill.onUpdate].
 *   5. If no skill matches, clear the display.
 *
 * [skills] should be provided in descending priority order as a convenience, but the router
 * sorts by priority itself so ordering is not required.
 */
class SkillRouter(
    skills: List<Skill>,
    private val display: GlassesDisplay
) {
    private val sortedSkills = skills.sortedByDescending { it.priority }
    private val scope = CoroutineScope(Dispatchers.Main + SupervisorJob())
    private var activeSkill: Skill? = null

    fun route(scene: SceneContext) {
        val winner = sortedSkills.firstOrNull { it.canActivate(scene) }

        scope.launch {
            when {
                winner == null && activeSkill != null -> {
                    Log.d(TAG, "No skill matched — clearing display")
                    activeSkill!!.onDeactivate()
                    display.clear()
                    activeSkill = null
                }

                winner != null && winner !== activeSkill -> {
                    Log.d(TAG, "Switching skill: ${activeSkill?.id} → ${winner.id}")
                    activeSkill?.onDeactivate()
                    display.clear()
                    activeSkill = winner
                    winner.onActivate(scene, display)
                }

                winner != null -> {
                    winner.onUpdate(scene, display)
                }
            }
        }
    }

    fun shutdown() {
        activeSkill?.onDeactivate()
        activeSkill = null
        scope.cancel()
    }
}
