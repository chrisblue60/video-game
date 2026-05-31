#pragma once

#include <vector>

#include "gameplay/GameTypes.hpp"

struct MeshAsset {
    const char* id = "";
    const char* sourcePath = "";
};

struct MaterialAsset {
    const char* id = "";
    float baseColorR = 1.0F;
    float baseColorG = 1.0F;
    float baseColorB = 1.0F;
    float metallic = 0.0F;
    float roughness = 0.8F;
    bool emissive = false;
};

struct AnimationState {
    const char* clip = "";
    float timeSeconds = 0.0F;
    bool looping = true;
};

struct SceneRenderItem {
    Transform3D transform{};
    RenderableAssetRef asset{};
    EntityKind kind = EntityKind::Unknown;
    float halfWidth = 0.5F;
    float height = 1.0F;
    float depth = 0.5F;
    AnimationState animation{};
    bool highlighted = false;
};

struct SceneRenderPacket {
    Transform3D camera{};
    std::vector<SceneRenderItem> items{};
    float verticalFovDeg = 67.0F;
    float aspectRatio = 16.0F / 9.0F;
    float nearPlane = 0.08F;
    float farPlane = 160.0F;
    float ambientLight = 0.34F;
    float directionalLightX = -0.35F;
    float directionalLightY = -0.86F;
    float directionalLightZ = 0.38F;
    float fogStart = 28.0F;
    float fogEnd = 92.0F;
    float weaponFlash = 0.0F;
    bool captureMode = false;
    bool debugDraw = false;

    // HUD overlay state (drawn as a 2D pass over the scene).
    float playerHealth = 100.0F;
    float playerMaxHealth = 100.0F;
    int wave = 0;
    int totalWaves = 0;
    int enemiesAlive = 0;
    int buildCredits = 0;
    int score = 0;
    int sessionPhase = 0;  // 0 = playing, 1 = won, 2 = lost.
    bool buildWindow = false;
    float buildWindowFraction = 0.0F;  // 0..1 of the between-wave build window remaining.
    float hitMarker = 0.0F;            // >0 briefly after a shot lands.
    float damageFlash = 0.0F;          // >0 briefly after the player takes damage.
    bool titleScreen = false;          // true while the pre-run title screen is shown.
};

class DebugDraw {
public:
    virtual ~DebugDraw() = default;
    virtual void Line(float ax, float ay, float az, float bx, float by, float bz) = 0;
    virtual void Box(const Transform3D& transform, float halfWidth, float height, float depth) = 0;
};

class IRenderBackend {
public:
    virtual ~IRenderBackend() = default;
    virtual bool Init() = 0;
    virtual void RenderFrame(const SceneRenderPacket& packet) = 0;
    virtual void Shutdown() = 0;
};
