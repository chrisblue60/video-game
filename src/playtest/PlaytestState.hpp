#pragma once

#include <vector>

#include "core/WorldClock.hpp"
#include "gameplay/GameTypes.hpp"
#include "playtest/WorldProperties.hpp"
#include "simulation/MaterialWorld.hpp"

struct CameraState {
    float x = 0.0F;
    float y = 1.7F;
    float z = 0.0F;
    float yawDeg = 0.0F;
    float pitchDeg = 0.0F;
    float recoilPitchDeg = 0.0F;
};

struct PlayerState {
    float massKg = 80.0F;
    float x = 0.0F;
    float y = 0.9F;
    float z = 0.0F;
    float vx = 0.0F;
    float vy = 0.0F;
    float vz = 0.0F;
};

enum class WeaponPower {
    Sidearm,
    Rifle,
    Marksman,
};

struct WeaponState {
    int ammoInMag = 30;
    int reserveAmmo = 90;
    float fireCooldownSeconds = 0.0F;
    float muzzleFlashSeconds = 0.0F;
    int shotsFired = 0;
    int shotsHit = 0;
    WeaponPower power = WeaponPower::Rifle;
};

struct TargetState {
    float x = 0.0F;
    float y = 1.0F;
    float z = 0.0F;
    bool alive = true;
    float hitFlashSeconds = 0.0F;
    float health = 100.0F;
    int rewardCredits = 1;
    GameEntityId entityId{};
    EntityKind kind = EntityKind::Enemy;
    RenderableAssetRef renderable{"enemy_basic", "enemy_basic_material"};
    float collisionRadius = 0.55F;
    float halfWidth = 0.32F;
    float height = 1.74F;
    float depth = 0.42F;
};

struct CombatState {
    int targetsHit = 0;
    int roundsCompleted = 0;
    float roundTimeSeconds = 0.0F;
    float bestRoundSeconds = 0.0F;
};

enum class InteractionType {
    None,
    LibraryTerminal,
    BuildParcel,
};

struct PortableObjectState {
    bool enabled = false;
    bool held = false;
    bool grounded = true;
    float massKg = 1.0F;
    float vx = 0.0F;
    float vy = 0.0F;
    float vz = 0.0F;
    float restitution = 0.05F;
    float groundFriction = 0.25F;
    float linearDamping = 0.03F;
    float holdDistance = 1.35F;
    float throwSpeed = 13.5F;
};

struct WorldObject {
    const char* name = "";
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
    float interactionRadius = 2.0F;
    float collisionRadius = 0.9F;
    InteractionType interaction = InteractionType::None;
    bool shootThrough = false; // Backward-compatible mirror of properties.combat.shootThrough.
    float hitFlashSeconds = 0.0F;
    WorldEntityProperties properties{};
    GameEntityId entityId{};
    EntityKind kind = EntityKind::StaticProp;
    Transform3D transform{};
    RenderableAssetRef renderable{};
    InteractableComponent interactable{};
    CombatComponent combat{};
    ParcelComponent parcel{};
    PortableObjectState portable{};
    sim::SimulationSnapshot simulation{};
};

struct InputLatchState {
    bool interact = false;
    bool throwHeld = false;
};

struct WorldRulesState {
    int buildCredits = 4;
    int lifetimeCreditsEarned = 0;
    int placedStructures = 0;
    bool inBuildParcel = false;
    bool canPlaceNow = false;
    bool enemiesCleared = false;
    OwnershipState parcelOwnership = OwnershipState::Neutral;
    int parcelUpgradeLevel = 0;
    int threatLevel = 1;
    float windX = 0.0F;
    float windZ = 0.0F;
    bool captureMode = false;
    int heldObjectIndex = -1;
    int thrownObjects = 0;
    const char* lastInteraction = "";
};

struct PlaytestState {
    PlayerState player{};
    CameraState camera{};
    WeaponState weapon{};
    CombatState combat{};
    std::vector<TargetState> targets{};
    std::vector<WorldObject> worldObjects{};
    WorldRulesState worldRules{};
    InputLatchState inputLatch{};
    WorldClock clock{};
};
