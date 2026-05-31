#pragma once

#include <cstdint>

struct GameEntityId {
    std::uint32_t value = 0;
};

enum class EntityKind {
    Unknown,
    Player,
    Enemy,
    StaticProp,
    Cover,
    Parcel,
    Terminal,
    VehiclePlaceholder,
    PlayerStructure,
    DiningTable,
    PortableProp,
};

struct Transform3D {
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
    float yawDeg = 0.0F;
    float pitchDeg = 0.0F;
    float rollDeg = 0.0F;
};

struct RenderableAssetRef {
    const char* mesh = "";
    const char* material = "";
    const char* sourcePath = "";
};

struct InteractableComponent {
    bool enabled = false;
    float useRadius = 2.0F;
};

struct CombatComponent {
    bool targetable = false;
    bool damageable = false;
    float health = 100.0F;
    float maxHealth = 100.0F;
    int rewardCredits = 0;
};

enum class OwnershipState {
    Neutral,
    Contested,
    PlayerOwned,
};

struct ParcelComponent {
    OwnershipState ownership = OwnershipState::Neutral;
    int upgradeLevel = 0;
    int maxUpgradeLevel = 1;
    int claimCostCredits = 1;
};
