#include "rendering/GltfMeshLoader.hpp"

#include <iostream>
#include <vector>

namespace {
int Fail(const char* message) {
    std::cerr << "[FAIL] " << message << "\n";
    return 1;
}
}  // namespace

int main() {
    LoadedGltfMesh mesh{};
    if (!GltfMeshLoader::LoadGlb("assets/characters/animated_character.glb", mesh)) return Fail("load animated enemy glb");
    if (mesh.vertices.size() < 100) return Fail("enemy mesh vertices loaded");
    if (mesh.indices.size() < 300) return Fail("enemy mesh indices loaded");
    if (mesh.baseColorG <= mesh.baseColorR) return Fail("enemy material base color loaded");
    if (!mesh.hasAnimation || mesh.animationChannels.empty()) return Fail("enemy animation channels loaded");
    if (mesh.max.y <= mesh.min.y || mesh.max.x <= mesh.min.x || mesh.max.z <= mesh.min.z) return Fail("enemy mesh bounds loaded");

    std::vector<GltfMeshPoint> frame0;
    std::vector<GltfMeshPoint> frame1;
    if (!GltfMeshLoader::BuildTrianglePositions(mesh, 0.0F, frame0)) return Fail("enemy frame 0 triangles");
    if (!GltfMeshLoader::BuildTrianglePositions(mesh, 0.75F, frame1)) return Fail("enemy animated triangles");
    if (frame0.size() != mesh.indices.size() || frame1.size() != mesh.indices.size()) return Fail("enemy triangle count");

    bool animated = false;
    for (std::size_t i = 0; i < frame0.size() && i < frame1.size(); ++i) {
        const float dx = frame0[i].x - frame1[i].x;
        const float dy = frame0[i].y - frame1[i].y;
        const float dz = frame0[i].z - frame1[i].z;
        if (dx * dx + dy * dy + dz * dz > 0.00001F) {
            animated = true;
            break;
        }
    }
    if (!animated) return Fail("enemy mesh animation affects vertices");

    std::cout << "[PASS] GltfMeshLoader tests\n";
    return 0;
}
