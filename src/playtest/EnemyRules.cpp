#include "playtest/EnemyRules.hpp"

#include <algorithm>

#include "content/AssetManifest.hpp"

namespace {
constexpr AssetBounds kFallbackEnemyBounds{0.0F, 0.87F, 0.0F, 0.32F, 1.74F, 0.42F, 0.55F, 0.0F};

AssetBounds EnemyBounds() {
    return AssetManifest::BoundsOrDefault(EnemyRules::kEnemyAssetId, kFallbackEnemyBounds);
}

RenderableAssetRef EnemyRenderable() {
    if (const RenderAssetManifestEntry* entry = AssetManifest::Find(EnemyRules::kEnemyAssetId); entry != nullptr) {
        return RenderableAssetRef{entry->id, entry->material.id, entry->mesh.sourcePath};
    }
    return RenderableAssetRef{EnemyRules::kEnemyAssetId, EnemyRules::kEnemyMaterialId};
}

bool HasRenderable(const RenderableAssetRef& renderable) {
    return renderable.mesh != nullptr && renderable.mesh[0] != '\0' && renderable.material != nullptr &&
           renderable.material[0] != '\0' && renderable.sourcePath != nullptr && renderable.sourcePath[0] != '\0';
}

const char* ClipForTarget(const TargetState& target) {
    if (!target.alive) return "death";
    if (target.hitFlashSeconds > 0.0F) return "hit";
    return "idle";
}
}  // namespace

TargetState EnemyRules::Spawn(float x, float y, float z, int rewardCredits, GameEntityId entityId) {
    const AssetBounds bounds = EnemyBounds();
    TargetState target{};
    target.x = x;
    target.y = y;
    target.z = z;
    target.alive = true;
    target.hitFlashSeconds = 0.0F;
    target.health = 100.0F;
    target.rewardCredits = rewardCredits;
    target.entityId = entityId;
    target.kind = EntityKind::Enemy;
    target.renderable = EnemyRenderable();
    target.collisionRadius = bounds.collisionRadius;
    target.halfWidth = bounds.halfWidth;
    target.height = bounds.height;
    target.depth = bounds.depth;
    return target;
}

float EnemyRules::CollisionRadius(const TargetState& target) {
    if (target.collisionRadius > 0.0F) return target.collisionRadius;
    return EnemyBounds().collisionRadius;
}

SceneRenderItem EnemyRules::BuildRenderItem(const TargetState& target, float animationTimeSeconds) {
    const AssetBounds bounds = EnemyBounds();
    const float height = target.height > 0.0F ? target.height : bounds.height;
    const float halfWidth = target.halfWidth > 0.0F ? target.halfWidth : bounds.halfWidth;
    const float depth = target.depth > 0.0F ? target.depth : bounds.depth;
    const float originY = std::max(0.02F, target.y - bounds.centerY);

    SceneRenderItem item{};
    item.transform = Transform3D{target.x, originY, target.z};
    item.asset = HasRenderable(target.renderable) ? target.renderable : EnemyRenderable();
    item.kind = EntityKind::Enemy;
    item.halfWidth = halfWidth;
    item.height = height;
    item.depth = depth;
    item.animation = AnimationState{ClipForTarget(target), animationTimeSeconds, target.alive};
    item.highlighted = target.hitFlashSeconds > 0.0F;
    return item;
}
