#pragma once

#include "gameplay/GameTypes.hpp"
#include "rendering/RenderInterfaces.hpp"

class AssetCatalog {
public:
    static bool IsValidStaticMesh(const MeshAsset& mesh);
    static bool IsValidMaterial(const MaterialAsset& material);
    static bool IsValidRenderable(const RenderableAssetRef& renderable);
    static bool IsSupportedMeshPath(const char* path);
    static bool IsValidAssetId(const char* id);
    static bool IsValidAnimationClip(const char* clip);
};
