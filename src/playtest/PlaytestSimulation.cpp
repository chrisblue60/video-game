#include "playtest/PlaytestSimulation.hpp"
#include "content/SliceContent.hpp"
#include "core/PhysicsRules.hpp"
#include "playtest/ActionRules.hpp"
#include "playtest/BulletRules.hpp"
#include "playtest/EnemyRules.hpp"
#include "playtest/PropInteractionRules.hpp"

#include <algorithm>
#include <cmath>

namespace {
constexpr float kWalkSpeed = 5.0F;
constexpr float kSprintSpeed = 8.5F;
constexpr float kMouseSensitivity = 0.12F;
constexpr float kGravity = -9.81F;
constexpr float kJumpVelocity = 7.5F;
constexpr float kGroundY = 0.9F;
constexpr float kWorldHoursPerSecond = 0.35F;
constexpr float kFireIntervalSeconds = 0.10F;
constexpr int kMagSize = 30;
constexpr float kHitFlashSeconds = 0.15F;
constexpr float kWeaponDamage = 100.0F;
constexpr float kRecoilKickDeg = 1.3F;
constexpr float kRecoilRecoverDegPerSec = 7.0F;
constexpr float kMuzzleFlashSeconds = 0.08F;
constexpr float kObjectHitFlashSeconds = 0.18F;
constexpr float kPlayerCollisionRadius = 0.45F;
constexpr float kWorldBounds = 24.0F;

constexpr double PI = 3.14159265358979323846;

float DegToRad(float deg) { return deg * static_cast<float>(PI / 180.0); }

void EnsureTargetsSeeded(PlaytestState& state) {
    if (state.targets.empty()) SliceContent::SeedTargets(state);
}

void EnsureWorldSeeded(PlaytestState& state) {
    SliceContent::SeedWorld(state);
}

int CountAliveTargets(const PlaytestState& state) {
    int alive = 0;
    for (const auto& t : state.targets) alive += t.alive ? 1 : 0;
    return alive;
}

void ResetRound(PlaytestState& state) {
    SliceContent::SeedTargets(state);
    state.weapon.ammoInMag = kMagSize;
    state.weapon.reserveAmmo = 90;
    state.weapon.fireCooldownSeconds = 0.0F;
    state.weapon.muzzleFlashSeconds = 0.0F;
    state.combat.targetsHit = 0;
    state.weapon.shotsFired = 0;
    state.weapon.shotsHit = 0;
    state.combat.roundTimeSeconds = 0.0F;
    state.worldRules.enemiesCleared = false;
    state.worldRules.threatLevel = std::max(1, state.worldRules.threatLevel);
}

const char* WeaponName(WeaponPower power) {
    switch (power) {
        case WeaponPower::Sidearm:
            return "Sidearm";
        case WeaponPower::Marksman:
            return "Marksman";
        case WeaponPower::Rifle:
        default:
            return "Rifle";
    }
}

float DistanceSq(float ax, float ay, float az, float bx, float by, float bz) {
    const float dx = ax - bx;
    const float dy = ay - by;
    const float dz = az - bz;
    return dx * dx + dy * dy + dz * dz;
}

void UpdateWorldRules(PlaytestState& state, const PlaytestInput& input, bool interactPressed) {
    state.worldRules.enemiesCleared = CountAliveTargets(state) == 0;
    state.worldRules.inBuildParcel = false;
    state.worldRules.canPlaceNow = false;
    for (auto& object : state.worldObjects) {
        if (object.interaction != InteractionType::BuildParcel) continue;
        object.parcel.ownership = state.worldRules.parcelOwnership;
        object.parcel.upgradeLevel = state.worldRules.parcelUpgradeLevel;
        const float d2 = DistanceSq(state.player.x, state.player.y, state.player.z, object.x, object.y, object.z);
        if (d2 <= object.interactionRadius * object.interactionRadius) {
            state.worldRules.inBuildParcel = true;
            break;
        }
    }

    state.worldRules.canPlaceNow = state.worldRules.inBuildParcel && state.worldRules.buildCredits > 0;

    if (interactPressed) {
        for (const auto& object : state.worldObjects) {
            const float d2 = DistanceSq(state.player.x, state.player.y, state.player.z, object.x, object.y, object.z);
            if (d2 > object.interactionRadius * object.interactionRadius) continue;
            if (object.interaction == InteractionType::LibraryTerminal) {
                state.worldRules.lastInteraction = "Library opened: minigame and world-building guides available.";
                return;
            }
            if (object.interaction == InteractionType::BuildParcel) {
                if (state.worldRules.parcelOwnership == OwnershipState::PlayerOwned) {
                    state.worldRules.lastInteraction = "Owned parcel: upgrade with B to strengthen the block.";
                } else if (!state.worldRules.enemiesCleared) {
                    state.worldRules.lastInteraction = "Parcel contested: clear threats before claiming.";
                } else {
                    state.worldRules.lastInteraction = "Parcel ready: press B to claim and reshape the block.";
                }
                return;
            }
        }
    }

    if (input.placeStructure &&
        ActionRules::Validate(state, ActionRequest{ActionType::PlaceStructure, true, false, 2.0F}).accepted) {
        if (state.worldRules.canPlaceNow) {
            state.worldRules.buildCredits -= 1;
            state.worldRules.placedStructures += 1;
            if (state.worldRules.parcelOwnership != OwnershipState::PlayerOwned && state.worldRules.enemiesCleared) {
                state.worldRules.parcelOwnership = OwnershipState::PlayerOwned;
                state.worldRules.parcelUpgradeLevel = 1;
                state.worldRules.threatLevel += 1;
                SliceContent::AddPlayerStructure(state);
                state.worldRules.lastInteraction = "Parcel claimed: player outpost built and threat escalated.";
            } else if (state.worldRules.parcelOwnership == OwnershipState::PlayerOwned &&
                       state.worldRules.parcelUpgradeLevel < 1) {
                state.worldRules.parcelUpgradeLevel += 1;
                state.worldRules.lastInteraction = "Outpost upgraded.";
            } else {
                state.worldRules.lastInteraction = "Structure placed in parcel.";
            }
        }
    } else if (input.placeStructure && !state.worldRules.inBuildParcel) {
        state.worldRules.lastInteraction = "Cannot place: move into a build parcel.";
    } else if (input.placeStructure) {
        state.worldRules.lastInteraction = "Cannot place: no build credits.";
    }
}

bool FireWeapon(PlaytestState& state) {
    if (state.weapon.fireCooldownSeconds > 0.0F || state.weapon.ammoInMag <= 0) return false;
    state.weapon.ammoInMag -= 1;
    state.weapon.shotsFired += 1;
    state.weapon.fireCooldownSeconds = kFireIntervalSeconds;
    state.weapon.muzzleFlashSeconds = kMuzzleFlashSeconds;
    return true;
}

void ResolveHitscan(PlaytestState& state) {
    const float yawRad = DegToRad(state.camera.yawDeg);
    const float pitchRad = DegToRad(state.camera.pitchDeg + state.camera.recoilPitchDeg);
    const float dirX = std::sin(yawRad) * std::cos(pitchRad);
    const float dirY = std::sin(pitchRad);
    const float dirZ = std::cos(yawRad) * std::cos(pitchRad);

    const BulletProfile profile = BulletRules::ProfileForWeapon(state.weapon.power);
    const BulletEnvironment environment{state.worldRules.windX, state.worldRules.windZ};
    const BulletHitResult hit =
        BulletRules::ResolveFirstHit(state, state.camera.x, state.camera.y, state.camera.z, dirX, dirY, dirZ, profile, environment);
    if (hit.kind == BulletHitKind::WorldObject) {
        WorldObject& object = state.worldObjects[static_cast<size_t>(hit.index)];
        object.hitFlashSeconds = kObjectHitFlashSeconds;
        if (object.properties.combat.damageable) {
            object.properties.combat.health = std::max(0.0F, object.properties.combat.health - kWeaponDamage);
            object.combat.health = object.properties.combat.health;
            if (object.properties.combat.health <= 0.0F) {
                object.properties.collision.blocksPlayer = false;
                object.properties.collision.blocksProjectiles = false;
                object.properties.combat.damageable = false;
                object.collisionRadius = std::max(0.1F, object.collisionRadius * 0.65F);
                state.worldRules.lastInteraction = "Object test: damageable prop broke.";
                return;
            }
        }
        state.worldRules.lastInteraction =
            object.shootThrough ? "Impact: penetrable object hit." : "Impact: world object blocks the shot.";
        return;
    }
    if (hit.kind == BulletHitKind::Target) {
        TargetState& target = state.targets[static_cast<size_t>(hit.index)];
        target.health = std::max(0.0F, target.health - kWeaponDamage);
        target.alive = target.health > 0.0F;
        target.hitFlashSeconds = kHitFlashSeconds;
        state.weapon.shotsHit += 1;
        if (!target.alive) {
            state.combat.targetsHit += 1;
            state.worldRules.buildCredits += target.rewardCredits;
            state.worldRules.lifetimeCreditsEarned += target.rewardCredits;
            state.worldRules.lastInteraction = "Threat cleared: build credits earned.";
        }
        return;
    }
}

void ResolvePlayerCollisions(PlaytestState& state) {
    state.player.x = std::clamp(state.player.x, -kWorldBounds, kWorldBounds);
    state.player.z = std::clamp(state.player.z, -kWorldBounds, kWorldBounds);

    auto pushOut = [&](float ox, float oz, float obstacleRadius) {
        const float dx = state.player.x - ox;
        const float dz = state.player.z - oz;
        const float minDist = kPlayerCollisionRadius + obstacleRadius;
        const float distSq = dx * dx + dz * dz;
        if (distSq >= minDist * minDist) return;
        if (distSq < 0.000001F) {
            state.player.x = ox + minDist;
            return;
        }
        const float dist = std::sqrt(distSq);
        const float nx = dx / dist;
        const float nz = dz / dist;
        state.player.x = ox + nx * minDist;
        state.player.z = oz + nz * minDist;
    };

    for (const auto& object : state.worldObjects) {
        if (object.portable.held || !object.properties.collision.blocksPlayer) continue;
        pushOut(object.x, object.z, object.collisionRadius);
    }
    for (const auto& target : state.targets) {
        if (!target.alive) continue;
        pushOut(target.x, target.z, EnemyRules::CollisionRadius(target));
    }
}

void UpdateWeapon(PlaytestState& state, const PlaytestInput& input, float dt) {
    state.weapon.fireCooldownSeconds = std::max(0.0F, state.weapon.fireCooldownSeconds - dt);
    state.weapon.muzzleFlashSeconds = std::max(0.0F, state.weapon.muzzleFlashSeconds - dt);

    if (input.selectSidearm && state.weapon.power != WeaponPower::Sidearm) {
        state.weapon.power = WeaponPower::Sidearm;
        state.worldRules.lastInteraction = "Weapon selected: Sidearm.";
    } else if (input.selectRifle && state.weapon.power != WeaponPower::Rifle) {
        state.weapon.power = WeaponPower::Rifle;
        state.worldRules.lastInteraction = "Weapon selected: Rifle.";
    } else if (input.selectMarksman && state.weapon.power != WeaponPower::Marksman) {
        state.weapon.power = WeaponPower::Marksman;
        state.worldRules.lastInteraction = "Weapon selected: Marksman.";
    }

    const bool shootRequested = input.fire;
    const bool reloadRequested = input.reload;
    const bool reloadCanUseHands = !shootRequested || ActionRules::CanRunTogether(ActionType::Reload, ActionType::Shoot);
    if (reloadRequested && reloadCanUseHands &&
        ActionRules::Validate(state, ActionRequest{ActionType::Reload, true, false, 0.0F}).accepted &&
        state.weapon.ammoInMag < kMagSize && state.weapon.reserveAmmo > 0) {
        const int need = kMagSize - state.weapon.ammoInMag;
        const int load = std::min(need, state.weapon.reserveAmmo);
        state.weapon.ammoInMag += load;
        state.weapon.reserveAmmo -= load;
    }
    const BulletProfile profile = BulletRules::ProfileForWeapon(state.weapon.power);
    if (shootRequested &&
        ActionRules::Validate(state, ActionRequest{ActionType::Shoot, true, false, profile.maxDistance}).accepted &&
        FireWeapon(state)) {
        ResolveHitscan(state);
        state.camera.recoilPitchDeg += kRecoilKickDeg;
        if (state.worldRules.lastInteraction == nullptr || state.worldRules.lastInteraction[0] == '\0') {
            state.worldRules.lastInteraction = WeaponName(state.weapon.power);
        }
    }
}

void UpdateRoundProgress(PlaytestState& state, float dt) {
    state.combat.roundTimeSeconds += dt;
    if (CountAliveTargets(state) == 0) {
        if (!state.worldRules.enemiesCleared) {
            state.combat.roundsCompleted += 1;
        }
        state.worldRules.enemiesCleared = true;
        if (state.combat.bestRoundSeconds <= 0.0F || state.combat.roundTimeSeconds < state.combat.bestRoundSeconds) {
            state.combat.bestRoundSeconds = state.combat.roundTimeSeconds;
        }
    }
}

}  // namespace

void PlaytestSimulation::Step(PlaytestState& state, const PlaytestInput& input, float dt) {
    EnsureTargetsSeeded(state);
    EnsureWorldSeeded(state);
    const bool interactPressed = input.interact && !state.inputLatch.interact;
    const bool throwPressed = input.throwHeld && !state.inputLatch.throwHeld;
    if (input.resetRound) ResetRound(state);
    if (input.captureMode) {
        state.worldRules.captureMode = true;
        state.clock.SetTimeOfDayHours(17.0);
        state.camera.recoilPitchDeg = 0.0F;
        state.worldRules.lastInteraction = "Capture mode: golden hour slice state locked.";
    }

    for (TargetState& target : state.targets) {
        target.hitFlashSeconds = std::max(0.0F, target.hitFlashSeconds - dt);
    }
    for (WorldObject& object : state.worldObjects) {
        object.hitFlashSeconds = std::max(0.0F, object.hitFlashSeconds - dt);
    }

    state.camera.yawDeg += input.mouseDeltaX * kMouseSensitivity;
    state.camera.pitchDeg -= input.mouseDeltaY * kMouseSensitivity;
    state.camera.recoilPitchDeg = std::max(0.0F, state.camera.recoilPitchDeg - (kRecoilRecoverDegPerSec * dt));
    state.camera.pitchDeg = std::clamp(state.camera.pitchDeg, -89.0F, 89.0F);

    float moveForward = 0.0F, moveRight = 0.0F;
    if (input.moveForward) moveForward += 1.0F;
    if (input.moveBackward) moveForward -= 1.0F;
    if (input.moveRight) moveRight += 1.0F;
    if (input.moveLeft) moveRight -= 1.0F;

    const float speed = input.sprint ? kSprintSpeed : kWalkSpeed;
    const float yawRad = DegToRad(state.camera.yawDeg);
    const float forwardX = std::sin(yawRad), forwardZ = std::cos(yawRad);
    const float rightX = std::cos(yawRad), rightZ = -std::sin(yawRad);
    state.player.vx = (forwardX * moveForward + rightX * moveRight) * speed;
    state.player.vz = (forwardZ * moveForward + rightZ * moveRight) * speed;

    const bool onGround = state.player.y <= kGroundY + 0.0001F;
    const bool jumpAccepted =
        input.jump && ActionRules::Validate(state, ActionRequest{ActionType::Jump, true, false, 0.0F}).accepted;
    Vec3 playerVelocity{state.player.vx, state.player.vy, state.player.vz};
    if (jumpAccepted && onGround) {
        playerVelocity = PhysicsRules::ApplyImpulse(playerVelocity, Vec3{0.0F, state.player.massKg * kJumpVelocity, 0.0F},
                                                    state.player.massKg);
    }

    PhysicsBody playerBody{};
    playerBody.massKg = state.player.massKg;
    playerBody.position = Vec3{state.player.x, state.player.y, state.player.z};
    playerBody.velocity = playerVelocity;
    playerBody.groundOffsetY = kGroundY;

    PhysicsStepSettings physicsSettings{};
    physicsSettings.constantAcceleration = Vec3{0.0F, kGravity, 0.0F};
    const PhysicsStepResult playerStep =
        PhysicsRules::StepBody(playerBody, PhysicsForces{}, PhysicsSurface{}, physicsSettings, dt);

    state.player.x = playerStep.body.position.x;
    state.player.y = playerStep.body.position.y;
    state.player.z = playerStep.body.position.z;
    state.player.vx = playerStep.body.velocity.x;
    state.player.vy = playerStep.body.velocity.y;
    state.player.vz = playerStep.body.velocity.z;
    ResolvePlayerCollisions(state);

    state.camera.x = state.player.x;
    state.camera.y = state.player.y + 0.8F;
    state.camera.z = state.player.z;

    const bool propInteractionConsumed = PropInteractionRules::Step(state, input, interactPressed, throwPressed, dt);
    UpdateWeapon(state, input, dt);
    UpdateRoundProgress(state, dt);
    UpdateWorldRules(state, input, interactPressed && !propInteractionConsumed);
    state.clock.Advance(dt, kWorldHoursPerSecond);
    state.inputLatch.interact = input.interact;
    state.inputLatch.throwHeld = input.throwHeld;
}
