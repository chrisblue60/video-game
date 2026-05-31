#pragma once

#include "playtest/PlaytestState.hpp"
#include "rendering/RenderInterfaces.hpp"

class EnemyRules {
public:
    static constexpr const char* kEnemyAssetId = "enemy_basic";
    static constexpr const char* kEnemyMaterialId = "enemy_basic_material";

    static TargetState Spawn(float x, float y, float z, int rewardCredits, GameEntityId entityId);
    static float CollisionRadius(const TargetState& target);
    static SceneRenderItem BuildRenderItem(const TargetState& target, float animationTimeSeconds);

    // Scale an enemy's health/speed/damage/reward for a given wave number.
    static void ConfigureForWave(TargetState& enemy, int wave);

    // Advance one enemy toward the target point and attack when in range.
    // Returns the damage dealt to the target this step (0 if it only moved).
    static float StepEnemy(TargetState& enemy, float targetX, float targetY, float targetZ, float dt);
};
