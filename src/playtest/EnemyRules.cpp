#include "playtest/EnemyRules.hpp"

#include <algorithm>
#include <cmath>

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

void EnemyRules::ConfigureForWave(TargetState& enemy, int wave) {
    const float w = static_cast<float>(std::max(1, wave));
    enemy.health = 100.0F + (w - 1.0F) * 20.0F;
    enemy.alive = enemy.health > 0.0F;
    enemy.moveSpeed = 1.8F + (w - 1.0F) * 0.45F;
    enemy.attackRange = 1.7F;
    enemy.attackDamage = 8.0F + (w - 1.0F) * 2.0F;
    enemy.attackIntervalSeconds = 1.1F;
    enemy.attackTimer = enemy.attackIntervalSeconds;  // grace period before the first hit
    enemy.rewardCredits = 1 + (wave >= 3 ? 1 : 0);
}

float EnemyRules::StepEnemy(TargetState& enemy, float targetX, float targetY, float targetZ, float dt) {
    (void)targetY;
    if (!enemy.alive) return 0.0F;
    enemy.attackTimer = std::max(0.0F, enemy.attackTimer - dt);
    const float dx = targetX - enemy.x;
    const float dz = targetZ - enemy.z;
    const float dist = std::sqrt(dx * dx + dz * dz);
    if (dist > enemy.attackRange) {
        if (enemy.moveSpeed > 0.0F && dist > 0.0001F) {
            const float stepDist = enemy.moveSpeed * dt;
            enemy.x += (dx / dist) * stepDist;
            enemy.z += (dz / dist) * stepDist;
        }
        return 0.0F;
    }
    if (enemy.attackDamage > 0.0F && enemy.attackTimer <= 0.0F) {
        enemy.attackTimer = enemy.attackIntervalSeconds;
        return enemy.attackDamage;
    }
    return 0.0F;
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
