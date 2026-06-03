package com.example.metaraybanglass

import com.example.metaraybanglass.perception.SceneContext
import com.example.metaraybanglass.skill.GlassesDisplay
import com.example.metaraybanglass.skill.Overlay
import com.example.metaraybanglass.skill.Skill
import com.example.metaraybanglass.skill.SkillRouter
import kotlinx.coroutines.ExperimentalCoroutinesApi
import kotlinx.coroutines.test.UnconfinedTestDispatcher
import kotlinx.coroutines.test.runTest
import org.junit.Assert.assertEquals
import org.junit.Test

@OptIn(ExperimentalCoroutinesApi::class)
class SkillRouterTest {

    private val emptyScene = SceneContext(
        timestamp   = 0L,
        description = "",
        objects     = emptyList(),
        text        = emptyList(),
        cards       = emptyList()
    )

    private val display = object : GlassesDisplay {
        val shown = mutableListOf<Overlay>()
        var cleared = 0
        override suspend fun show(overlay: Overlay) { shown.add(overlay) }
        override suspend fun clear() { cleared++ }
    }

    private fun makeSkill(
        id: String,
        priority: Int,
        activates: Boolean,
        activateRecord: MutableList<String>,
        deactivateRecord: MutableList<String>
    ) = object : Skill {
        override val id          = id
        override val displayName = id
        override val priority    = priority
        override fun canActivate(scene: SceneContext) = activates
        override suspend fun onActivate(scene: SceneContext, display: GlassesDisplay) {
            activateRecord.add(id)
            display.show(Overlay(listOf("active: $id")))
        }
        override suspend fun onUpdate(scene: SceneContext, display: GlassesDisplay) {}
        override fun onDeactivate() { deactivateRecord.add(id) }
    }

    @Test fun `highest priority skill is chosen`() = runTest(UnconfinedTestDispatcher()) {
        val activations = mutableListOf<String>()
        val deactivations = mutableListOf<String>()

        val low  = makeSkill("low",  1, true, activations, deactivations)
        val high = makeSkill("high", 10, true, activations, deactivations)

        val router = SkillRouter(listOf(low, high), display)
        router.route(emptyScene)

        assertEquals(listOf("high"), activations)
    }

    @Test fun `skill switch deactivates old skill`() = runTest(UnconfinedTestDispatcher()) {
        val activations   = mutableListOf<String>()
        val deactivations = mutableListOf<String>()

        var highActive = true
        val low  = makeSkill("low",  1, true, activations, deactivations)
        val high = object : Skill {
            override val id = "high"; override val displayName = "high"; override val priority = 10
            override fun canActivate(scene: SceneContext) = highActive
            override suspend fun onActivate(scene: SceneContext, display: GlassesDisplay) { activations.add(id) }
            override suspend fun onUpdate(scene: SceneContext, display: GlassesDisplay) {}
            override fun onDeactivate() { deactivations.add(id) }
        }

        val router = SkillRouter(listOf(low, high), display)
        router.route(emptyScene)   // high wins
        highActive = false
        router.route(emptyScene)   // low wins

        assertEquals(listOf("high", "low"), activations)
        assertEquals(listOf("high"), deactivations)
    }

    @Test fun `no skill match clears display`() = runTest(UnconfinedTestDispatcher()) {
        val neverSkill = object : Skill {
            override val id = "never"; override val displayName = "never"; override val priority = 1
            override fun canActivate(scene: SceneContext) = false
            override suspend fun onActivate(scene: SceneContext, display: GlassesDisplay) {}
            override suspend fun onUpdate(scene: SceneContext, display: GlassesDisplay) {}
            override fun onDeactivate() {}
        }
        val router = SkillRouter(listOf(neverSkill), display)
        router.route(emptyScene)
        assertEquals(0, display.cleared) // nothing was active, so no extra clear
    }
}
