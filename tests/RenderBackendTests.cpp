#include "rendering/NullRenderBackend.hpp"
#include "rendering/OpenGLRenderBackend.hpp"

#include <iostream>

namespace {
int Fail(const char* message) {
    std::cerr << "[FAIL] " << message << "\n";
    return 1;
}
}  // namespace

int main() {
    NullRenderBackend renderer{};
    if (!renderer.Init()) return Fail("init");
    if (!renderer.IsInitialized()) return Fail("initialized state");

    SceneRenderPacket packet{};
    packet.camera = Transform3D{0.0F, 1.7F, 0.0F};
    packet.items.push_back(SceneRenderItem{Transform3D{0.0F, 0.0F, 8.0F}, RenderableAssetRef{"assets/city/block.gltf", "materials/asphalt"},
                                           EntityKind::StaticProp});
    renderer.RenderFrame(packet);
    if (renderer.FramesRendered() != 1) return Fail("render frame count");

    renderer.Shutdown();
    if (renderer.IsInitialized()) return Fail("shutdown state");

#if defined(ENGINE_ENABLE_OPENGL)
    OpenGLRenderBackend gl{};
    if (gl.Init()) return Fail("opengl requires window init");
    if (gl.IsInitialized()) return Fail("opengl headless init state");
#endif

    std::cout << "[PASS] RenderBackend tests\n";
    return 0;
}
