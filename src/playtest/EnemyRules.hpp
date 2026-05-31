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
};
