#include "content/AssetManifest.hpp"

#include <cstring>

#include "content/AssetCatalog.hpp"

namespace {
constexpr const char* kAnimatedEnemyPath = "assets/characters/animated_character.glb";

constexpr AnimationClipRef kEnemyAnimations[] = {
    {"idle", kAnimatedEnemyPath},
    {"run", kAnimatedEnemyPath},
    {"hit", kAnimatedEnemyPath},
    {"death", kAnimatedEnemyPath},
    {"attack", kAnimatedEnemyPath},
};

constexpr AssetBounds Bounds(float halfWidth,
                             float height,
                             float depth,
                             float collisionRadius,
                             float interactionRadius,
                             float centerY = 0.0F) {
    return AssetBounds{0.0F, centerY, 0.0F, halfWidth, height, depth, collisionRadius, interactionRadius};
}

constexpr RenderAssetManifestEntry kEntries[] = {
    {"enemy_basic",
     MeshAsset{"enemy_basic_mesh", kAnimatedEnemyPath},
     MaterialAsset{"enemy_basic_material", 0.72F, 0.16F, 0.18F, 0.05F, 0.72F, false},
     Bounds(0.32F, 1.74F, 0.42F, 0.55F, 0.0F, 0.87F),
     AssetPhysicsDefaults{},
     kEnemyAnimations,
     sizeof(kEnemyAnimations) / sizeof(kEnemyAnimations[0]),
     EntityKind::Enemy},
    {"parcel_pad",
     MeshAsset{"parcel_pad_mesh", "assets/city/parcel_pad.glb"},
     MaterialAsset{"parcel_claim_material", 0.86F, 0.50F, 0.14F, 0.0F, 0.88F, false},
     Bounds(2.1F, 0.12F, 3.4F, 1.2F, 4.0F, 0.06F),
     AssetPhysicsDefaults{},
     nullptr,
     0,
     EntityKind::Parcel},
    {"library_terminal",
     MeshAsset{"library_terminal_mesh", "assets/city/library_terminal.glb"},
     MaterialAsset{"terminal_blue_material", 0.10F, 0.44F, 0.95F, 0.15F, 0.42F, true},
     Bounds(0.52F, 1.55F, 0.55F, 1.0F, 2.2F, 0.775F),
     AssetPhysicsDefaults{},
     nullptr,
     0,
     EntityKind::Terminal},
    {"player_outpost",
     MeshAsset{"player_outpost_mesh", "assets/city/player_outpost.glb"},
     MaterialAsset{"player_owned_material", 0.12F, 0.66F, 0.38F, 0.10F, 0.62F, false},
     Bounds(1.05F, 2.25F, 1.35F, 1.0F, 2.0F, 1.125F),
     AssetPhysicsDefaults{},
     nullptr,
     0,
     EntityKind::PlayerStructure},
    {"city_block_proxy",
     MeshAsset{"city_block_proxy_mesh", "assets/city/city_block_proxy.glb"},
     MaterialAsset{"concrete_material", 0.42F, 0.46F, 0.48F, 0.0F, 0.92F, false},
     Bounds(2.0F, 4.0F, 2.4F, 2.0F, 0.0F, 2.0F),
     AssetPhysicsDefaults{},
     nullptr,
     0,
     EntityKind::StaticProp},
    {"dining_table",
     MeshAsset{"dining_table_mesh", "assets/city/dining_table.glb"},
     MaterialAsset{"dining_table_wood", 0.42F, 0.24F, 0.12F, 0.0F, 0.72F, false},
     Bounds(1.6F, 0.74F, 1.1F, 1.6F, 2.8F, 0.37F),
     AssetPhysicsDefaults{},
     nullptr,
     0,
     EntityKind::DiningTable},
    {"tabletop_glass",
     MeshAsset{"tabletop_glass_mesh", "assets/props/tabletop_glass.glb"},
     MaterialAsset{"glass_clear_material", 0.58F, 0.88F, 0.96F, 0.0F, 0.22F, false},
     Bounds(0.16F, 0.34F, 0.16F, 0.18F, 2.6F, 0.17F),
     AssetPhysicsDefaults{0.35F, 0.18F, 0.18F, 0.02F, 1.18F, 14.5F},
     nullptr,
     0,
     EntityKind::PortableProp},
    {"tabletop_metal",
     MeshAsset{"tabletop_metal_mesh", "assets/props/tabletop_metal.glb"},
     MaterialAsset{"brushed_metal_material", 0.62F, 0.66F, 0.70F, 0.75F, 0.34F, false},
     Bounds(0.36F, 0.18F, 0.32F, 0.38F, 2.6F, 0.09F),
     AssetPhysicsDefaults{3.2F, 0.04F, 0.58F, 0.015F, 1.18F, 11.0F},
     nullptr,
     0,
     EntityKind::PortableProp},
    {"tabletop_wood",
     MeshAsset{"tabletop_wood_mesh", "assets/props/tabletop_wood.glb"},
     MaterialAsset{"warm_wood_material", 0.64F, 0.34F, 0.14F, 0.0F, 0.64F, false},
     Bounds(0.30F, 0.24F, 0.30F, 0.32F, 2.6F, 0.12F),
     AssetPhysicsDefaults{0.9F, 0.10F, 0.42F, 0.025F, 1.18F, 13.0F},
     nullptr,
     0,
     EntityKind::PortableProp},
    {"tabletop_water",
     MeshAsset{"tabletop_water_mesh", "assets/props/tabletop_water.glb"},
     MaterialAsset{"water_blue_material", 0.20F, 0.54F, 0.92F, 0.0F, 0.18F, false},
     Bounds(0.24F, 0.46F, 0.24F, 0.27F, 2.6F, 0.23F),
     AssetPhysicsDefaults{1.6F, 0.02F, 0.72F, 0.12F, 1.18F, 10.5F},
     nullptr,
     0,
     EntityKind::PortableProp},
    {"tabletop_energy",
     MeshAsset{"tabletop_energy_mesh", "assets/props/tabletop_energy.glb"},
     MaterialAsset{"energy_field_material", 0.50F, 0.20F, 0.95F, 0.05F, 0.28F, true},
     Bounds(0.24F, 0.28F, 0.24F, 0.25F, 2.6F, 0.14F),
     AssetPhysicsDefaults{0.55F, 0.72F, 0.08F, 0.005F, 1.18F, 16.0F},
     nullptr,
     0,
     EntityKind::PortableProp},
};

bool SameText(const char* a, const char* b) { return a != nullptr && b != nullptr && std::strcmp(a, b) == 0; }
}  // namespace

const RenderAssetManifestEntry* AssetManifest::Find(const char* id) {
    for (const auto& entry : kEntries) {
        if (SameText(entry.id, id)) return &entry;
    }
    return nullptr;
}

AssetBounds AssetManifest::BoundsOrDefault(const char* id, const AssetBounds& fallback) {
    if (const RenderAssetManifestEntry* entry = Find(id); entry != nullptr) {
        return entry->bounds;
    }
    return fallback;
}

AssetPhysicsDefaults AssetManifest::PhysicsOrDefault(const char* id, const AssetPhysicsDefaults& fallback) {
    if (const RenderAssetManifestEntry* entry = Find(id); entry != nullptr) {
        return entry->physics;
    }
    return fallback;
}

bool AssetManifest::IsValidEntry(const RenderAssetManifestEntry& entry) {
    if (!AssetCatalog::IsValidAssetId(entry.id) || !AssetCatalog::IsValidStaticMesh(entry.mesh) ||
        !AssetCatalog::IsValidMaterial(entry.material)) {
        return false;
    }
    if (entry.bounds.halfWidth <= 0.0F || entry.bounds.height <= 0.0F || entry.bounds.depth <= 0.0F ||
        entry.bounds.collisionRadius < 0.0F || entry.bounds.interactionRadius < 0.0F ||
        entry.physics.massKg <= 0.0F || entry.physics.restitution < 0.0F || entry.physics.groundFriction < 0.0F ||
        entry.physics.linearDamping < 0.0F || entry.physics.holdDistance <= 0.0F || entry.physics.throwSpeed <= 0.0F) {
        return false;
    }
    for (std::size_t i = 0; i < entry.animationCount; ++i) {
        if (!AssetCatalog::IsValidAnimationClip(entry.animations[i].id) ||
            !AssetCatalog::IsSupportedMeshPath(entry.animations[i].sourcePath)) {
            return false;
        }
    }
    return true;
}

const RenderAssetManifestEntry* AssetManifest::Entries() { return kEntries; }

std::size_t AssetManifest::Count() { return sizeof(kEntries) / sizeof(kEntries[0]); }
