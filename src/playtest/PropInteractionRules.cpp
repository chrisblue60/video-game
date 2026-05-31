#include "playtest/PropInteractionRules.hpp"

#include "core/PhysicsRules.hpp"
#include "playtest/ActionRules.hpp"
#include "playtest/EnemyRules.hpp"

#include <algorithm>
#include <cmath>

namespace {
constexpr float kGravity = -9.81F;
constexpr float kWorldBounds = 24.0F;
constexpr float kFloorY = 0.0F;
constexpr float kMinThrowHitSpeed = 2.4F;
constexpr float kPropHitFlashSeconds = 0.22F;
constexpr float kPi = 3.14159265358979323846F;

float DegToRad(float deg) { return deg * kPi / 180.0F; }

Vec3 CameraForward(const CameraState& camera) {
    const float yawRad = DegToRad(camera.yawDeg);
    const float pitchRad = DegToRad(camera.pitchDeg + camera.recoilPitchDeg);
    return Vec3{std::sin(yawRad) * std::cos(pitchRad), std::sin(pitchRad), std::cos(yawRad) * std::cos(pitchRad)};
}

float DistanceSq(float ax, float ay, float az, float bx, float by, float bz) {
    const float dx = ax - bx;
    const float dy = ay - by;
    const float dz = az - bz;
    return dx * dx + dy * dy + dz * dz;
}

float SpeedSq(const PortableObjectState& portable) {
    return portable.vx * portable.vx + portable.vy * portable.vy + portable.vz * portable.vz;
}

float Dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

void SyncTransform(WorldObject& object) {
    object.transform.x = object.x;
    object.transform.y = object.y;
    object.transform.z = object.z;
}

int HeldObjectIndex(const PlaytestState& state) {
    for (int i = 0; i < static_cast<int>(state.worldObjects.size()); ++i) {
        const WorldObject& object = state.worldObjects[static_cast<std::size_t>(i)];
        if (object.portable.enabled && object.portable.held) {
            return i;
        }
    }
    return -1;
}

bool RayAabbHit(Vec3 origin, Vec3 direction, Vec3 min, Vec3 max, float maxDistance, float& outDistance) {
    float tMin = 0.0F;
    float tMax = maxDistance;

    auto testAxis = [&](float start, float dir, float axisMin, float axisMax) {
        if (std::abs(dir) < 0.00001F) {
            return start >= axisMin && start <= axisMax;
        }

        float t1 = (axisMin - start) / dir;
        float t2 = (axisMax - start) / dir;
        if (t1 > t2) {
            std::swap(t1, t2);
        }
        tMin = std::max(tMin, t1);
        tMax = std::min(tMax, t2);
        return tMin <= tMax;
    };

    if (!testAxis(origin.x, direction.x, min.x, max.x) || !testAxis(origin.y, direction.y, min.y, max.y) ||
        !testAxis(origin.z, direction.z, min.z, max.z)) {
        return false;
    }

    outDistance = tMin;
    return outDistance >= 0.0F && outDistance <= maxDistance;
}

int NearestGrabbableIndex(const PlaytestState& state) {
    int best = -1;
    float bestDistance = 0.0F;
    const Vec3 forward = CameraForward(state.camera);
    const Vec3 origin{state.camera.x, state.camera.y, state.camera.z};
    for (int i = 0; i < static_cast<int>(state.worldObjects.size()); ++i) {
        const WorldObject& object = state.worldObjects[static_cast<std::size_t>(i)];
        if (!object.portable.enabled || object.portable.held || !object.properties.interaction.grabbable) {
            continue;
        }

        const float useRadius = object.properties.interaction.useRadius > 0.0F ? object.properties.interaction.useRadius
                                                                               : object.interactionRadius;
        const float d2 = DistanceSq(state.camera.x, state.camera.y, state.camera.z, object.x, object.y, object.z);
        if (d2 > useRadius * useRadius) {
            continue;
        }

        const float halfWidth = std::max(0.08F, object.collisionRadius);
        const float halfDepth = std::max(0.08F, object.collisionRadius);
        const float halfHeight = std::max(0.06F, object.properties.collision.height * 0.5F);
        const Vec3 center{object.x, object.y + halfHeight, object.z};
        const Vec3 aimPadding{0.08F, 0.08F, 0.08F};
        float hitDistance = 0.0F;
        if (!RayAabbHit(origin, forward,
                        Vec3{center.x - halfWidth - aimPadding.x, center.y - halfHeight - aimPadding.y,
                             center.z - halfDepth - aimPadding.z},
                        Vec3{center.x + halfWidth + aimPadding.x, center.y + halfHeight + aimPadding.y,
                             center.z + halfDepth + aimPadding.z},
                        useRadius, hitDistance)) {
            continue;
        }

        if (Dot(Vec3{object.x - origin.x, object.y - origin.y, object.z - origin.z}, forward) < 0.0F) {
            continue;
        }

        if (best < 0 || hitDistance < bestDistance) {
            best = i;
            bestDistance = hitDistance;
        }
    }
    return best;
}

float SupportSurfaceY(const PlaytestState& state, const WorldObject& object) {
    float surfaceY = kFloorY;
    for (const WorldObject& support : state.worldObjects) {
        if (&support == &object || support.portable.enabled || !support.properties.interaction.buildableSurface) {
            continue;
        }

        const float supportRadius = support.properties.collision.radius > 0.0F ? support.properties.collision.radius
                                                                               : support.collisionRadius;
        const float supportHeight = std::max(0.05F, support.properties.collision.height);
        const float topY = support.y + supportHeight;
        if (object.y + 0.18F < topY) {
            continue;
        }

        const float dx = object.x - support.x;
        const float dz = object.z - support.z;
        const float usableRadius = std::max(0.15F, supportRadius - object.collisionRadius * 0.35F);
        if (dx * dx + dz * dz <= usableRadius * usableRadius) {
            surfaceY = std::max(surfaceY, topY);
        }
    }
    return surfaceY;
}

void SetHeldPose(PlaytestState& state, WorldObject& object) {
    const Vec3 forward = CameraForward(state.camera);
    const float holdDistance = std::max(0.6F, object.portable.holdDistance);
    const float height = std::max(0.1F, object.properties.collision.height);
    object.x = state.camera.x + forward.x * holdDistance;
    object.y = std::max(kFloorY + 0.1F, state.camera.y + forward.y * holdDistance - height * 0.35F);
    object.z = state.camera.z + forward.z * holdDistance;
    object.y = std::max(object.y, SupportSurfaceY(state, object) + 0.05F);
    object.portable.vx = state.player.vx;
    object.portable.vy = state.player.vy;
    object.portable.vz = state.player.vz;
    object.portable.grounded = false;
    object.hitFlashSeconds = kPropHitFlashSeconds;
    SyncTransform(object);
}

void DropHeldObject(PlaytestState& state, WorldObject& object) {
    object.portable.held = false;
    object.portable.vx = state.player.vx;
    object.portable.vy = std::max(0.0F, state.player.vy);
    object.portable.vz = state.player.vz;
    object.portable.grounded = false;
    object.hitFlashSeconds = kPropHitFlashSeconds;
    state.worldRules.heldObjectIndex = -1;
    state.worldRules.lastInteraction = "Dropped tabletop test object.";
}

void ThrowHeldObject(PlaytestState& state, WorldObject& object) {
    const Vec3 forward = CameraForward(state.camera);
    Vec3 velocity{state.player.vx, state.player.vy, state.player.vz};
    const float massKg = std::max(0.05F, object.portable.massKg);
    const float throwSpeed = std::max(1.0F, object.portable.throwSpeed);
    const Vec3 impulse{forward.x * massKg * throwSpeed, (forward.y * throwSpeed + 1.8F) * massKg,
                       forward.z * massKg * throwSpeed};
    velocity = PhysicsRules::ApplyImpulse(velocity, impulse, massKg);

    object.portable.held = false;
    object.portable.vx = velocity.x;
    object.portable.vy = velocity.y;
    object.portable.vz = velocity.z;
    object.portable.grounded = false;
    object.hitFlashSeconds = kPropHitFlashSeconds;
    state.worldRules.heldObjectIndex = -1;
    state.worldRules.thrownObjects += 1;
    state.worldRules.lastInteraction = "Thrown tabletop test object.";
}

void PickUpObject(PlaytestState& state, int index) {
    if (index < 0 || index >= static_cast<int>(state.worldObjects.size())) {
        return;
    }

    WorldObject& object = state.worldObjects[static_cast<std::size_t>(index)];
    object.portable.held = true;
    object.portable.grounded = false;
    state.worldRules.heldObjectIndex = index;
    state.worldRules.lastInteraction = "Picked up tabletop test object.";
    SetHeldPose(state, object);
}

void ClampPropToWorld(WorldObject& object) {
    auto clampAxis = [](float& position, float& velocity) {
        if (position < -kWorldBounds) {
            position = -kWorldBounds;
            velocity = std::abs(velocity) * 0.35F;
        } else if (position > kWorldBounds) {
            position = kWorldBounds;
            velocity = -std::abs(velocity) * 0.35F;
        }
    };

    clampAxis(object.x, object.portable.vx);
    clampAxis(object.z, object.portable.vz);
}

void ResolveThrownTargetHits(PlaytestState& state, WorldObject& object) {
    const float speedSq = SpeedSq(object.portable);
    if (speedSq < kMinThrowHitSpeed * kMinThrowHitSpeed) {
        return;
    }

    for (TargetState& target : state.targets) {
        if (!target.alive) {
            continue;
        }

        const float hitRadius = object.collisionRadius + EnemyRules::CollisionRadius(target);
        const float d2 = DistanceSq(object.x, object.y, object.z, target.x, target.y + 0.8F, target.z);
        if (d2 > hitRadius * hitRadius) {
            continue;
        }

        const float speed = std::sqrt(speedSq);
        const float damage = std::max(12.0F, object.portable.massKg * speed * 3.0F);
        target.health = std::max(0.0F, target.health - damage);
        target.alive = target.health > 0.0F;
        target.hitFlashSeconds = 0.18F;
        object.hitFlashSeconds = kPropHitFlashSeconds;
        object.portable.vx *= -0.2F;
        object.portable.vy = std::abs(object.portable.vy) * 0.25F;
        object.portable.vz *= -0.2F;
        if (!target.alive) {
            state.combat.targetsHit += 1;
            state.worldRules.buildCredits += target.rewardCredits;
            state.worldRules.lifetimeCreditsEarned += target.rewardCredits;
            state.worldRules.lastInteraction = "Thrown prop cleared a threat.";
        }
        return;
    }
}

void StepPortablePhysics(PlaytestState& state, WorldObject& object, float dt) {
    if (!object.portable.enabled) {
        return;
    }

    if (object.portable.held) {
        SetHeldPose(state, object);
        return;
    }

    const float surfaceY = SupportSurfaceY(state, object);
    PhysicsBody body{};
    body.massKg = object.portable.massKg;
    body.position = Vec3{object.x, object.y, object.z};
    body.velocity = Vec3{object.portable.vx, object.portable.vy, object.portable.vz};

    PhysicsForces forces{};
    forces.accumulated = Vec3{state.worldRules.windX * body.massKg * 0.08F, 0.0F, state.worldRules.windZ * body.massKg * 0.08F};

    PhysicsStepSettings settings{};
    settings.constantAcceleration = Vec3{0.0F, kGravity, 0.0F};
    settings.linearDamping = object.portable.linearDamping;
    settings.maxSubstepSeconds = 1.0F / 90.0F;
    settings.maxSubsteps = 12;

    const PhysicsSurface surface{surfaceY, object.portable.restitution, object.portable.groundFriction};
    const PhysicsStepResult step = PhysicsRules::StepBody(body, forces, surface, settings, dt);

    object.x = step.body.position.x;
    object.y = step.body.position.y;
    object.z = step.body.position.z;
    object.portable.vx = step.body.velocity.x;
    object.portable.vy = step.body.velocity.y;
    object.portable.vz = step.body.velocity.z;
    object.portable.grounded = step.grounded || object.y <= surfaceY + 0.001F;

    ClampPropToWorld(object);
    ResolveThrownTargetHits(state, object);
    SyncTransform(object);
}
}  // namespace

bool PropInteractionRules::Step(PlaytestState& state,
                                const PlaytestInput& input,
                                bool interactPressed,
                                bool throwPressed,
                                float dt) {
    bool consumedInteraction = false;

    int heldIndex = HeldObjectIndex(state);
    state.worldRules.heldObjectIndex = heldIndex;

    if (throwPressed && heldIndex >= 0 &&
        ActionRules::Validate(state, ActionRequest{ActionType::Throw, true, false, 0.0F}).accepted) {
        ThrowHeldObject(state, state.worldObjects[static_cast<std::size_t>(heldIndex)]);
        consumedInteraction = true;
        heldIndex = -1;
    } else if (interactPressed) {
        if (heldIndex >= 0 &&
            ActionRules::Validate(state, ActionRequest{ActionType::Drop, true, false, 0.0F}).accepted) {
            DropHeldObject(state, state.worldObjects[static_cast<std::size_t>(heldIndex)]);
            consumedInteraction = true;
            heldIndex = -1;
        } else {
            const int pickupIndex = NearestGrabbableIndex(state);
            if (pickupIndex >= 0 &&
                ActionRules::Validate(state, ActionRequest{ActionType::Grab, true, false, 0.0F}).accepted) {
                PickUpObject(state, pickupIndex);
                consumedInteraction = true;
            }
        }
    }

    for (WorldObject& object : state.worldObjects) {
        StepPortablePhysics(state, object, dt);
    }

    state.worldRules.heldObjectIndex = HeldObjectIndex(state);
    (void)input;
    return consumedInteraction;
}
