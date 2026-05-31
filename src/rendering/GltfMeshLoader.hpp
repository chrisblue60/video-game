#pragma once

#include <array>
#include <vector>

struct GltfMeshPoint {
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
};

struct GltfMeshVertex {
    GltfMeshPoint position{};
    std::array<unsigned short, 4> joints{};
    std::array<float, 4> weights{};
    bool skinned = false;
};

struct GltfNodePose {
    int parent = -1;
    int mesh = -1;
    int skin = -1;
    std::vector<int> children{};
    std::array<float, 16> matrix{};
    std::array<float, 3> translation{};
    std::array<float, 4> rotation{};
    std::array<float, 3> scale{};
    bool hasMatrix = false;
};

struct GltfSkinData {
    std::vector<int> joints{};
    std::vector<std::array<float, 16>> inverseBindMatrices{};
};

enum class GltfAnimationPath {
    Translation,
    Rotation,
    Scale,
};

struct GltfAnimationChannel {
    int node = -1;
    GltfAnimationPath path = GltfAnimationPath::Translation;
    std::vector<float> times{};
    std::vector<float> values{};
};

struct LoadedGltfMesh {
    std::vector<GltfMeshVertex> vertices{};
    std::vector<unsigned int> indices{};
    std::vector<GltfNodePose> nodes{};
    std::vector<GltfSkinData> skins{};
    std::vector<GltfAnimationChannel> animationChannels{};
    int meshNode = -1;
    int skin = -1;
    float baseColorR = 0.72F;
    float baseColorG = 0.16F;
    float baseColorB = 0.18F;
    GltfMeshPoint min{};
    GltfMeshPoint max{};
    bool hasAnimation = false;

    bool HasTriangles() const { return vertices.size() >= 3 && indices.size() >= 3; }
};

class GltfMeshLoader {
public:
    static bool LoadGlb(const char* path, LoadedGltfMesh& out);
    static bool BuildTrianglePositions(const LoadedGltfMesh& mesh, float timeSeconds, std::vector<GltfMeshPoint>& out);
};
