#include "content/AssetCatalog.hpp"

#include <iostream>

namespace {
int Fail(const char* message) {
    std::cerr << "[FAIL] " << message << "\n";
    return 1;
}
}  // namespace

int main() {
    if (!AssetCatalog::IsValidStaticMesh(MeshAsset{"city_block", "assets/city/blockout.gltf"})) return Fail("valid gltf mesh");
    if (!AssetCatalog::IsValidStaticMesh(MeshAsset{"city_block", "assets/city/blockout.glb"})) return Fail("valid glb mesh");
    if (AssetCatalog::IsValidStaticMesh(MeshAsset{"city_block", "assets/city/blockout.obj"})) return Fail("reject non-gltf mesh");
    if (!AssetCatalog::IsValidMaterial(MaterialAsset{"asphalt", 0.12F, 0.13F, 0.14F, 0.9F})) return Fail("valid material");
    if (AssetCatalog::IsValidMaterial(MaterialAsset{"bad", 1.4F, 0.0F, 0.0F, 0.5F})) return Fail("reject invalid color");
    if (!AssetCatalog::IsValidRenderable(RenderableAssetRef{"library_terminal", "materials/terminal_blue"}))
        return Fail("valid renderable ref");
    if (AssetCatalog::IsValidRenderable(RenderableAssetRef{"", "materials/terminal_blue"})) return Fail("reject missing asset id");

    std::cout << "[PASS] AssetCatalog tests\n";
    return 0;
}
