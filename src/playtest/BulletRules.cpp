#include "playtest/BulletRules.hpp"
#include "core/PhysicsRules.hpp"
#include "playtest/EnemyRules.hpp"

#include <algorithm>
#include <cmath>

namespace {
float Dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

Vec3 Sub(Vec3 a, Vec3 b) { return Vec3{a.x - b.x, a.y - b.y, a.z - b.z}; }

Vec3 PointOnTrajectory(Vec3 origin, Vec3 dir, float distance, const BulletProfile& profile, const BulletEnvironment& environment) {
    const float speed = std::max(1.0F, profile.muzzleVelocity);
    const float t = distance / speed;
    const Vec3 initialVelocity{dir.x * speed, dir.y * speed, dir.z * speed};
    const Vec3 acceleration{environment.windX, -profile.gravity, environment.windZ};
    return PhysicsRules::ProjectilePosition(origin, initialVelocity, acceleration, t);
}

bool SegmentSphereHit(Vec3 a, Vec3 b, Vec3 center, float radius, float segmentStartDistance, float segmentLength, float& outDist) {
    const Vec3 ab = Sub(b, a);
    const Vec3 ac = Sub(center, a);
    const float abLenSq = Dot(ab, ab);
    if (abLenSq <= 0.000001F) return false;
    const float u = std::clamp(Dot(ac, ab) / abLenSq, 0.0F, 1.0F);
    const Vec3 closest{a.x + ab.x * u, a.y + ab.y * u, a.z + ab.z * u};
    const Vec3 delta = Sub(closest, center);
    if (Dot(delta, delta) > radius * radius) return false;
    outDist = segmentStartDistance + segmentLength * u;
    return true;
}

bool TrajectorySphereHit(Vec3 origin, Vec3 dir, const BulletProfile& profile, const BulletEnvironment& environment, Vec3 center,
                         float radius, float& outDist) {
    constexpr float kStepMeters = 0.75F;
    Vec3 previous = origin;
    float previousDistance = 0.0F;
    const int steps = static_cast<int>(std::ceil(profile.maxDistance / kStepMeters));
    for (int step = 1; step <= steps; ++step) {
        const float distance = std::min(profile.maxDistance, static_cast<float>(step) * kStepMeters);
        const Vec3 current = PointOnTrajectory(origin, dir, distance, profile, environment);
        if (SegmentSphereHit(previous, current, center, radius, previousDistance, distance - previousDistance, outDist)) return true;
        previous = current;
        previousDistance = distance;
    }
    return false;
}

void ConsiderHit(BulletHitResult& best, BulletHitKind kind, int index, float distance) {
    if (distance < best.distance) best = BulletHitResult{kind, index, distance};
}
}  // namespace

BulletHitResult BulletRules::ResolveFirstHit(const PlaytestState& state, float originX, float originY, float originZ, float dirX, float dirY,
                                             float dirZ, float maxDistance) {
    BulletProfile profile = ProfileForWeapon(WeaponPower::Rifle);
    profile.maxDistance = maxDistance;
    return ResolveFirstHit(state, originX, originY, originZ, dirX, dirY, dirZ, profile, BulletEnvironment{});
}

BulletHitResult BulletRules::ResolveFirstHit(const PlaytestState& state, float originX, float originY, float originZ, float dirX, float dirY,
                                             float dirZ, const BulletProfile& profile, const BulletEnvironment& environment) {
    BulletHitResult best{};
    best.distance = profile.maxDistance + 1.0F;
    const Vec3 origin{originX, originY, originZ};
    const Vec3 dir{dirX, dirY, dirZ};

    for (int i = 0; i < static_cast<int>(state.worldObjects.size()); ++i) {
        const auto& obj = state.worldObjects[static_cast<size_t>(i)];
        if (obj.portable.held || (!obj.properties.collision.blocksProjectiles && !obj.properties.combat.damageable)) {
            continue;
        }
        const float hitRadius = obj.properties.collision.radius > 0.0F ? obj.properties.collision.radius : obj.collisionRadius;
        float t = 0.0F;
        if (!TrajectorySphereHit(origin, dir, profile, environment,
                                 Vec3{obj.x, obj.y + profile.worldObjectHeightOffset, obj.z}, hitRadius, t))
            continue;
        ConsiderHit(best, BulletHitKind::WorldObject, i, t);
    }

    for (int i = 0; i < static_cast<int>(state.targets.size()); ++i) {
        const auto& target = state.targets[static_cast<size_t>(i)];
        if (!target.alive) continue;
        float t = 0.0F;
        if (!TrajectorySphereHit(origin, dir, profile, environment, Vec3{target.x, target.y + 0.8F, target.z},
                                 EnemyRules::CollisionRadius(target), t))
            continue;
        ConsiderHit(best, BulletHitKind::Target, i, t);
    }

    if (best.kind == BulletHitKind::WorldObject) {
        const auto& obj = state.worldObjects[static_cast<size_t>(best.index)];
        if (obj.shootThrough || obj.properties.combat.shootThrough) {
            // Try to find the nearest target that is behind this penetrable object.
            BulletHitResult afterObj{};
            afterObj.distance = profile.maxDistance + 1.0F;
            for (int i = 0; i < static_cast<int>(state.targets.size()); ++i) {
                const auto& target = state.targets[static_cast<size_t>(i)];
                if (!target.alive) continue;
                float t = 0.0F;
                if (!TrajectorySphereHit(origin, dir, profile, environment, Vec3{target.x, target.y + 0.8F, target.z},
                                         EnemyRules::CollisionRadius(target), t))
                    continue;
                if (t > best.distance && t < afterObj.distance) afterObj = BulletHitResult{BulletHitKind::Target, i, t};
            }
            if (afterObj.kind != BulletHitKind::None) return afterObj;
        }
    }

    return best.kind == BulletHitKind::None ? BulletHitResult{} : best;
}

BulletProfile BulletRules::ProfileForWeapon(WeaponPower power) {
    switch (power) {
        case WeaponPower::Sidearm:
            return BulletProfile{18.0F, 70.0F, 10.6F, 0.55F, 0.8F};
        case WeaponPower::Marksman:
            return BulletProfile{58.0F, 185.0F, 8.2F, 0.55F, 0.8F};
        case WeaponPower::Rifle:
        default:
            return BulletProfile{34.0F, 120.0F, 9.8F, 0.55F, 0.8F};
    }
}
