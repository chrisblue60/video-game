#pragma once

#include <cstddef>

#include "gameplay/GameTypes.hpp"
#include "rendering/RenderInterfaces.hpp"

struct AnimationClipRef {
    const char* id = "";
    const char* sourcePath = "";
};

struct AssetBounds {
    float centerX = 0.0F;
    float centerY = 0.5F;
    float centerZ = 0.0F;
    float halfWidth = 0.5F;
    float height = 1.0F;
    float depth = 0.5F;
    float collisionRadius = 0.5F;
    float interactionRadius = 2.0F;
};

struct AssetPhysicsDefaults {
    float massKg = 1.0F;
    float restitution = 0.05F;
    float groundFriction = 0.25F;
    float linearDamping = 0.03F;
    float holdDistance = 1.25F;
    float throwSpeed = 12.0F;
};

struct RenderAssetManifestEntry {
    const char* id = "";
    MeshAsset mesh{};
    MaterialAsset material{};
    AssetBounds bounds{};
    AssetPhysicsDefaults physics{};
    const AnimationClipRef* animations = nullptr;
    std::size_t animationCount = 0;
    EntityKind intendedKind = EntityKind::Unknown;
};

class AssetManifest {
public:
    static const RenderAssetManifestEntry* Find(const char* id);
    static AssetBounds BoundsOrDefault(const char* id, const AssetBounds& fallback = {});
    static AssetPhysicsDefaults PhysicsOrDefault(const char* id, const AssetPhysicsDefaults& fallback = {});
    static bool IsValidEntry(const RenderAssetManifestEntry& entry);
    static const RenderAssetManifestEntry* Entries();
    static std::size_t Count();
};
