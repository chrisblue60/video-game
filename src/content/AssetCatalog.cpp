#include "content/AssetCatalog.hpp"

#include <cstring>

namespace {
bool HasText(const char* value) { return value != nullptr && value[0] != '\0'; }

bool EndsWith(const char* value, const char* suffix) {
    if (!HasText(value) || !HasText(suffix)) return false;
    const std::size_t valueLen = std::strlen(value);
    const std::size_t suffixLen = std::strlen(suffix);
    if (valueLen < suffixLen) return false;
    return std::strcmp(value + valueLen - suffixLen, suffix) == 0;
}
}  // namespace

bool AssetCatalog::IsValidStaticMesh(const MeshAsset& mesh) {
    return HasText(mesh.id) && IsSupportedMeshPath(mesh.sourcePath);
}

bool AssetCatalog::IsValidMaterial(const MaterialAsset& material) {
    return HasText(material.id) && material.baseColorR >= 0.0F && material.baseColorR <= 1.0F &&
           material.baseColorG >= 0.0F && material.baseColorG <= 1.0F && material.baseColorB >= 0.0F &&
           material.baseColorB <= 1.0F && material.metallic >= 0.0F && material.metallic <= 1.0F &&
           material.roughness >= 0.0F && material.roughness <= 1.0F;
}

bool AssetCatalog::IsValidRenderable(const RenderableAssetRef& renderable) {
    return IsValidAssetId(renderable.mesh) && HasText(renderable.material);
}

bool AssetCatalog::IsSupportedMeshPath(const char* path) { return EndsWith(path, ".gltf") || EndsWith(path, ".glb"); }

bool AssetCatalog::IsValidAssetId(const char* id) { return HasText(id); }

bool AssetCatalog::IsValidAnimationClip(const char* clip) { return HasText(clip); }
