#pragma once

#include "playtest/PlaytestState.hpp"

enum class BulletHitKind {
    None,
    Target,
    WorldObject,
};

struct BulletHitResult {
    BulletHitKind kind = BulletHitKind::None;
    int index = -1;
    float distance = 0.0F;
};

struct BulletProfile {
    float maxDistance = 30.0F;
    float muzzleVelocity = 120.0F;
    float gravity = 9.8F;
    float targetRadius = 0.55F;
    float worldObjectHeightOffset = 0.8F;
};

struct BulletEnvironment {
    float windX = 0.0F;
    float windZ = 0.0F;
};

class BulletRules {
public:
    static BulletHitResult ResolveFirstHit(const PlaytestState& state, float originX, float originY, float originZ, float dirX,
                                           float dirY, float dirZ, float maxDistance);
    static BulletHitResult ResolveFirstHit(const PlaytestState& state, float originX, float originY, float originZ, float dirX,
                                           float dirY, float dirZ, const BulletProfile& profile,
                                           const BulletEnvironment& environment);
    static BulletProfile ProfileForWeapon(WeaponPower power);
};
