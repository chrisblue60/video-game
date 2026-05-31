#include "content/AssetManifest.hpp"

#include <cstring>
#include <iostream>

namespace {
int Fail(const char* message) {
    std::cerr << "[FAIL] " << message << "\n";
    return 1;
}
}  // namespace

int main() {
    if (AssetManifest::Count() < 5) return Fail("manifest has slice assets");
    const RenderAssetManifestEntry* enemy = AssetManifest::Find("enemy_basic");
    if (enemy == nullptr) return Fail("enemy asset id");
    if (std::strcmp(enemy->mesh.sourcePath, "assets/characters/animated_character.glb") != 0)
        return Fail("enemy uses animated character mesh");
    if (enemy->animationCount < 3) return Fail("enemy animation clips registered");
    for (std::size_t clip = 0; clip < enemy->animationCount; ++clip) {
        if (std::strcmp(enemy->animations[clip].sourcePath, "assets/characters/animated_character.glb") != 0) {
            return Fail("enemy animation clip source");
        }
    }
    if (AssetManifest::Find("parcel_pad") == nullptr) return Fail("parcel asset id");
    if (AssetManifest::Find("dining_table") == nullptr) return Fail("dining table asset id");
    if (AssetManifest::Find("tabletop_energy") == nullptr) return Fail("tabletop prop asset id");
    if (AssetManifest::Find("missing") != nullptr) return Fail("missing asset id");
    if (AssetManifest::BoundsOrDefault("dining_table").height >= 0.9F) return Fail("dining table asset bounds stay low");
    if (AssetManifest::BoundsOrDefault("tabletop_glass").collisionRadius <= 0.0F) return Fail("tabletop bounds include hit radius");
    if (AssetManifest::PhysicsOrDefault("tabletop_metal").massKg <= AssetManifest::PhysicsOrDefault("tabletop_glass").massKg)
        return Fail("asset physics defaults distinguish mass");

    for (std::size_t i = 0; i < AssetManifest::Count(); ++i) {
        if (!AssetManifest::IsValidEntry(AssetManifest::Entries()[i])) return Fail("valid manifest entry");
    }

    const RenderAssetManifestEntry invalid{"bad_asset",
                                           MeshAsset{"bad_mesh", "assets/source/raw_character.fbx"},
                                           MaterialAsset{"bad_material", 0.5F, 0.5F, 0.5F, 0.0F, 0.5F, false},
                                           AssetBounds{},
                                           AssetPhysicsDefaults{},
                                           nullptr,
                                           0,
                                           EntityKind::Unknown};
    if (AssetManifest::IsValidEntry(invalid)) return Fail("reject unsupported mesh extension");

    std::cout << "[PASS] AssetManifest tests\n";
    return 0;
}
