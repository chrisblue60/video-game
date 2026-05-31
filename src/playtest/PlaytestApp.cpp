#include "playtest/PlaytestApp.hpp"

#include <iostream>

#if defined(ENGINE_USE_SDL3)
#include <SDL3/SDL.h>
#define HAVE_SDL 1
#define SDL_VER 3
#elif defined(ENGINE_USE_SDL2)
#include <SDL2/SDL.h>
#define HAVE_SDL 1
#define SDL_VER 2
#elif __has_include(<SDL3/SDL.h>)
#include <SDL3/SDL.h>
#define HAVE_SDL 1
#define SDL_VER 3
#elif __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#define HAVE_SDL 1
#define SDL_VER 2
#else
#define HAVE_SDL 0
#endif

#if HAVE_SDL
#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <sstream>
#include <string>

#include "playtest/PlaytestSimulation.hpp"
#include "playtest/EnemyRules.hpp"
#include "playtest/RenderStyleLibrary.hpp"
#include "playtest/VisualRules.hpp"
#include "rendering/OpenGLRenderBackend.hpp"

namespace {
constexpr int kWidth = 1280;
constexpr int kHeight = 720;
constexpr float kFixedDt = 1.0F / 60.0F;

bool LeftMouseDown() {
#if SDL_VER == 3
    float x = 0.0F;
    float y = 0.0F;
    return (SDL_GetMouseState(&x, &y) & SDL_BUTTON_MASK(SDL_BUTTON_LEFT)) != 0;
#else
    return (SDL_GetMouseState(nullptr, nullptr) & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0;
#endif
}

bool RightMouseDown() {
#if SDL_VER == 3
    float x = 0.0F;
    float y = 0.0F;
    return (SDL_GetMouseState(&x, &y) & SDL_BUTTON_MASK(SDL_BUTTON_RIGHT)) != 0;
#else
    return (SDL_GetMouseState(nullptr, nullptr) & SDL_BUTTON(SDL_BUTTON_RIGHT)) != 0;
#endif
}

PlaytestInput BuildInput(const Uint8* keys, float mouseDx, float mouseDy) {
    PlaytestInput input{};
    input.moveForward = keys[SDL_SCANCODE_W] != 0;
    input.moveBackward = keys[SDL_SCANCODE_S] != 0;
    input.moveLeft = keys[SDL_SCANCODE_A] != 0;
    input.moveRight = keys[SDL_SCANCODE_D] != 0;
    input.sprint = keys[SDL_SCANCODE_LSHIFT] != 0;
    input.jump = keys[SDL_SCANCODE_SPACE] != 0;
    input.fire = LeftMouseDown() || keys[SDL_SCANCODE_LCTRL] != 0 || keys[SDL_SCANCODE_RCTRL] != 0;
    input.reload = keys[SDL_SCANCODE_R] != 0;
    input.selectSidearm = keys[SDL_SCANCODE_1] != 0;
    input.selectRifle = keys[SDL_SCANCODE_2] != 0;
    input.selectMarksman = keys[SDL_SCANCODE_3] != 0;
    input.resetRound = keys[SDL_SCANCODE_T] != 0;
    input.interact = keys[SDL_SCANCODE_E] != 0;
    input.throwHeld = RightMouseDown() || keys[SDL_SCANCODE_F] != 0;
    input.placeStructure = keys[SDL_SCANCODE_B] != 0;
    input.captureMode = keys[SDL_SCANCODE_C] != 0;
    input.mouseDeltaX = mouseDx;
    input.mouseDeltaY = mouseDy;
    return input;
}

int AliveTargets(const PlaytestState& state) {
    int alive = 0;
    for (const auto& target : state.targets) {
        if (target.alive) {
            ++alive;
        }
    }
    return alive;
}


float AccuracyPercent(const PlaytestState& state) {
    if (state.weapon.shotsFired <= 0) return 0.0f;
    return (100.0f * static_cast<float>(state.weapon.shotsHit)) / static_cast<float>(state.weapon.shotsFired);
}

SceneRenderPacket BuildRenderPacket(const PlaytestState& state) {
    SceneRenderPacket packet{};
    packet.camera = Transform3D{state.camera.x, state.camera.y, state.camera.z, state.camera.yawDeg,
                                state.camera.pitchDeg + state.camera.recoilPitchDeg, 0.0F};
    packet.aspectRatio = static_cast<float>(kWidth) / static_cast<float>(kHeight);
    packet.verticalFovDeg = state.worldRules.captureMode ? 58.0F : 67.0F;
    packet.ambientLight = state.worldRules.captureMode ? 0.52F : 0.34F;
    packet.captureMode = state.worldRules.captureMode;
    packet.weaponFlash = std::clamp(state.weapon.muzzleFlashSeconds / 0.08F, 0.0F, 1.0F);

    for (const TargetState& target : state.targets) {
        if (!target.alive && target.hitFlashSeconds <= 0.0F) continue;
        packet.items.push_back(EnemyRules::BuildRenderItem(target, state.combat.roundTimeSeconds));
    }

    for (const WorldObject& object : state.worldObjects) {
        SceneRenderItem item{};
        item.transform = Transform3D{object.x, object.y, object.z};
        item.asset = object.renderable;
        item.kind = object.kind;
        item.highlighted = object.hitFlashSeconds > 0.0F || object.portable.held;

        if (object.kind == EntityKind::Terminal) {
            item.halfWidth = 0.52F;
            item.height = 1.55F;
            item.depth = 0.55F;
        } else if (object.kind == EntityKind::Parcel) {
            item.halfWidth = 2.1F;
            item.height = 0.12F;
            item.depth = 3.4F;
            if (state.worldRules.parcelOwnership == OwnershipState::PlayerOwned) {
                item.highlighted = true;
            }
        } else if (object.kind == EntityKind::PlayerStructure) {
            item.halfWidth = 1.05F;
            item.height = 2.25F;
            item.depth = 1.35F;
        } else if (object.kind == EntityKind::DiningTable) {
            item.halfWidth = std::max(0.8F, object.collisionRadius);
            item.height = std::max(0.2F, object.properties.collision.height);
            item.depth = std::max(1.0F, object.collisionRadius * 1.45F);
        } else if (object.kind == EntityKind::PortableProp) {
            item.halfWidth = std::max(0.08F, object.collisionRadius);
            item.height = std::max(0.12F, object.properties.collision.height);
            item.depth = std::max(0.08F, object.collisionRadius * 1.35F);
        } else {
            item.halfWidth = std::max(0.35F, object.collisionRadius);
            item.height = std::max(0.65F, object.properties.collision.height);
            item.depth = std::max(0.35F, object.collisionRadius * 1.4F);
        }
        packet.items.push_back(item);
    }

    const SceneRenderItem leftBuilding{Transform3D{-10.0F, 0.0F, 18.0F},
                                       RenderableAssetRef{"city_block_proxy", "concrete_material"},
                                       EntityKind::StaticProp,
                                       2.0F,
                                       4.0F,
                                       2.4F};
    const SceneRenderItem rightBuilding{Transform3D{10.5F, 0.0F, 22.0F},
                                        RenderableAssetRef{"city_block_proxy", "concrete_material"},
                                        EntityKind::StaticProp,
                                        2.6F,
                                        5.2F,
                                        2.8F};
    const SceneRenderItem rearBuilding{Transform3D{-15.0F, 0.0F, 29.0F},
                                       RenderableAssetRef{"city_block_proxy", "concrete_material"},
                                       EntityKind::StaticProp,
                                       3.2F,
                                       6.4F,
                                       3.0F};
    packet.items.push_back(leftBuilding);
    packet.items.push_back(rightBuilding);
    packet.items.push_back(rearBuilding);
    return packet;
}

void SetColor(SDL_Renderer* renderer, unsigned char r, unsigned char g, unsigned char b, unsigned char a = 255) {
    SDL_SetRenderDrawColor(renderer, r, g, b, a);
}

bool ProjectedBounds(const PlaytestState& state, float x, float y, float z, float halfW, float h, SDL_Rect& out) {
    const ScreenPoint p1 = VisualRules::ProjectPointClamped(state, kWidth, kHeight, x - halfW, y + h, z, 0.22F);
    const ScreenPoint p2 = VisualRules::ProjectPointClamped(state, kWidth, kHeight, x + halfW, y + h, z, 0.22F);
    const ScreenPoint p3 = VisualRules::ProjectPointClamped(state, kWidth, kHeight, x + halfW, y, z, 0.22F);
    const ScreenPoint p4 = VisualRules::ProjectPointClamped(state, kWidth, kHeight, x - halfW, y, z, 0.22F);
    if (!p1.visible || !p2.visible || !p3.visible || !p4.visible) return false;

    const int minX = std::min(std::min(p1.x, p2.x), std::min(p3.x, p4.x));
    const int maxX = std::max(std::max(p1.x, p2.x), std::max(p3.x, p4.x));
    const int minY = std::min(std::min(p1.y, p2.y), std::min(p3.y, p4.y));
    const int maxY = std::max(std::max(p1.y, p2.y), std::max(p3.y, p4.y));
    out = SDL_Rect{minX, minY, std::max(1, maxX - minX), std::max(1, maxY - minY)};
    return true;
}

void FillProjectedBillboard(SDL_Renderer* renderer, const PlaytestState& state, float x, float y, float z, float halfW, float h,
                            unsigned char r, unsigned char g, unsigned char b, unsigned char a = 255) {
    SDL_Rect bounds{};
    if (!ProjectedBounds(state, x, y, z, halfW, h, bounds)) return;
    SetColor(renderer, r, g, b, a);
    SDL_RenderFillRect(renderer, &bounds);
}

void DrawProjectedQuad(SDL_Renderer* renderer, const PlaytestState& state, float x, float y, float z, float halfW, float h) {
    const ScreenPoint p1 = VisualRules::ProjectPointClamped(state, kWidth, kHeight, x - halfW, y + h, z, 0.22F);
    const ScreenPoint p2 = VisualRules::ProjectPointClamped(state, kWidth, kHeight, x + halfW, y + h, z, 0.22F);
    const ScreenPoint p3 = VisualRules::ProjectPointClamped(state, kWidth, kHeight, x + halfW, y, z, 0.22F);
    const ScreenPoint p4 = VisualRules::ProjectPointClamped(state, kWidth, kHeight, x - halfW, y, z, 0.22F);
    if (!p1.visible || !p2.visible || !p3.visible || !p4.visible) return;

    SDL_RenderDrawLine(renderer, p1.x, p1.y, p2.x, p2.y);
    SDL_RenderDrawLine(renderer, p2.x, p2.y, p3.x, p3.y);
    SDL_RenderDrawLine(renderer, p3.x, p3.y, p4.x, p4.y);
    SDL_RenderDrawLine(renderer, p4.x, p4.y, p1.x, p1.y);
}

void RenderBuilding(SDL_Renderer* renderer, const PlaytestState& state, float x, float z, float halfW, float h, int floors) {
    const EnvironmentRenderProfile env = RenderStyleLibrary::EnvironmentProfile();
    const float depth = VisualRules::CameraDepth(state, x, z);
    if (depth <= 0.2F) return;

    FillProjectedBillboard(renderer, state, x, 0.0F, z, halfW, h, env.buildingR, env.buildingG, env.buildingB);
    FillProjectedBillboard(renderer, state, x - halfW * 0.62F, 0.0F, z + 0.18F, halfW * 0.12F, h,
                           static_cast<unsigned char>(std::max(0, env.buildingR - 32)),
                           static_cast<unsigned char>(std::max(0, env.buildingG - 34)),
                           static_cast<unsigned char>(std::max(0, env.buildingB - 30)));
    FillProjectedBillboard(renderer, state, x, h, z, halfW * 1.05F, 0.25F, env.roofR, env.roofG, env.roofB);

    for (int floor = 0; floor < floors; ++floor) {
        const float wy = 0.65F + static_cast<float>(floor) * 0.72F;
        FillProjectedBillboard(renderer, state, x - halfW * 0.35F, wy, z - 0.02F, halfW * 0.12F, 0.22F, 206, 224, 226, 220);
        FillProjectedBillboard(renderer, state, x + halfW * 0.35F, wy, z - 0.02F, halfW * 0.12F, 0.22F, 206, 224, 226, 220);
    }

    SetColor(renderer, 45, 48, 50, 255);
    DrawProjectedQuad(renderer, state, x, 0.0F, z, halfW, h);
}

void RenderGrassTuft(SDL_Renderer* renderer, const PlaytestState& state, float x, float z, float height, bool flower) {
    const EnvironmentRenderProfile env = RenderStyleLibrary::EnvironmentProfile();
    const ScreenPoint base = VisualRules::ProjectPointClamped(state, kWidth, kHeight, x, 0.03F, z, 0.22F);
    if (!base.visible) return;

    const float depth = VisualRules::CameraDepth(state, x, z);
    const float scale = VisualRules::PerspectiveScale(depth);
    const int blade = std::max(3, static_cast<int>(height * 7.0F * scale));
    SetColor(renderer, env.grassR, env.grassG, env.grassB, 220);
    SDL_RenderDrawLine(renderer, base.x, base.y, base.x - blade / 2, base.y - blade);
    SDL_RenderDrawLine(renderer, base.x, base.y, base.x, base.y - blade - 1);
    SDL_RenderDrawLine(renderer, base.x, base.y, base.x + blade / 2, base.y - blade);
    if (flower && blade > 5) {
        SetColor(renderer, env.flowerR, env.flowerG, env.flowerB, 230);
        SDL_Rect bloom{base.x - 1, base.y - blade - 3, 3, 3};
        SDL_RenderFillRect(renderer, &bloom);
    }
}

void RenderEnvironment(SDL_Renderer* renderer, const PlaytestState& state) {
    RenderBuilding(renderer, state, -10.0F, 18.0F, 2.0F, 4.0F, 4);
    RenderBuilding(renderer, state, 10.5F, 22.0F, 2.6F, 5.2F, 5);
    RenderBuilding(renderer, state, -15.0F, 29.0F, 3.2F, 6.4F, 6);
    RenderBuilding(renderer, state, 15.5F, 34.0F, 3.6F, 7.0F, 7);

    for (int row = 0; row < 8; ++row) {
        const float z = 5.0F + static_cast<float>(row) * 3.4F;
        for (int side = -1; side <= 1; side += 2) {
            const float x = static_cast<float>(side) * (4.8F + static_cast<float>((row * 7) % 5) * 0.62F);
            RenderGrassTuft(renderer, state, x, z, 0.7F + static_cast<float>(row % 3) * 0.15F, row % 4 == 0);
            RenderGrassTuft(renderer, state, x + static_cast<float>(side) * 0.55F, z + 0.8F, 0.5F, false);
        }
    }
}

void RenderGrid(SDL_Renderer* renderer, const PlaytestState& state, int horizon) {
    SDL_SetRenderDrawColor(renderer, 80, 80, 80, 255);

    const float lateral = std::fmod(state.player.x * 35.0f, 80.0f);
    for (int x = -80; x <= kWidth + 80; x += 80) {
        SDL_RenderDrawLine(renderer, static_cast<int>(x + lateral), horizon, kWidth / 2, kHeight);
    }

    for (int i = 1; i <= 16; ++i) {
        const float z = i * 3.0f + std::fmod(state.player.z, 3.0f);
        const int y = horizon + static_cast<int>(4200.0f / (z + 8.0f));
        SDL_RenderDrawLine(renderer, 0, y, kWidth, y);
    }
}

void RenderTargets(SDL_Renderer* renderer, const PlaytestState& state) {
    const CharacterRenderProfile profile = RenderStyleLibrary::DefaultTargetProfile();
    const float walkPhase = state.combat.roundTimeSeconds * 8.0F;
    for (const auto& target : state.targets) {
        const ScreenPoint basePoint = VisualRules::ProjectPointClamped(state, kWidth, kHeight, target.x, target.y, target.z, 0.22F);
        if (!basePoint.visible) {
            continue;
        }
        const float depth = VisualRules::CameraDepth(state, target.x, target.z);
        if (depth <= 0.1f) continue;
        const float scale = VisualRules::PerspectiveScale(depth);
        const int halfW = static_cast<int>(8.0f * scale);
        const int height = static_cast<int>(32.0f * scale);
        const float targetBaseY = std::max(0.02F, target.y - profile.bodyHeightMeters * 0.5F);

        // Drop shadow: farther targets cast lighter/smaller shadows to help depth reading.
        const int shadowAlpha = static_cast<int>(std::clamp(180.0f - depth * 8.0f, 40.0f, 180.0f));
        SDL_SetRenderDrawColor(renderer, 20, 20, 20, shadowAlpha);
        const ScreenPoint shL = VisualRules::ProjectPointClamped(state, kWidth, kHeight, target.x - 0.45f, 0.02f, target.z, 0.22F);
        const ScreenPoint shR = VisualRules::ProjectPointClamped(state, kWidth, kHeight, target.x + 0.45f, 0.02f, target.z, 0.22F);
        if (shL.visible && shR.visible) {
            SDL_RenderDrawLine(renderer, shL.x, shL.y, shR.x, shR.y);
            SDL_RenderDrawLine(renderer, shL.x, shL.y + 1, shR.x, shR.y + 1);
        }

        if (!target.alive) {
            if (target.hitFlashSeconds <= 0.0f) {
                continue;
            }
            FillProjectedBillboard(renderer, state, target.x, targetBaseY, target.z, profile.bodyHalfWidthMeters,
                                   profile.bodyHeightMeters, 255, 220, 90);
            SDL_SetRenderDrawColor(renderer, 255, 245, 170, 255);
        } else {
            FillProjectedBillboard(renderer, state, target.x, targetBaseY, target.z, profile.bodyHalfWidthMeters,
                                   profile.bodyHeightMeters, 142, 42, 46);
            SDL_SetRenderDrawColor(renderer, 240, 70, 70, 255);
        }
        DrawProjectedQuad(renderer, state, target.x, targetBaseY, target.z, profile.bodyHalfWidthMeters, profile.bodyHeightMeters);
        const float sway = std::sin(walkPhase + target.x) * 0.08F;
        FillProjectedBillboard(renderer, state, target.x, targetBaseY + profile.bodyHeightMeters * 0.62F, target.z,
                               profile.shoulderWidthMeters * 0.5F + sway, 0.25F, 94, 36, 42);
        DrawProjectedQuad(renderer, state, target.x, targetBaseY + profile.bodyHeightMeters * 0.62F, target.z,
                          profile.shoulderWidthMeters * 0.5F + sway, 0.25F);
        FillProjectedBillboard(renderer, state, target.x - 0.16F, targetBaseY, target.z, 0.09F, profile.legLengthMeters, 54, 55, 62);
        FillProjectedBillboard(renderer, state, target.x + 0.16F, targetBaseY, target.z, 0.09F, profile.legLengthMeters, 54, 55, 62);
        DrawProjectedQuad(renderer, state, target.x - 0.16F, targetBaseY, target.z, 0.09F, profile.legLengthMeters);
        DrawProjectedQuad(renderer, state, target.x + 0.16F, targetBaseY, target.z, 0.09F, profile.legLengthMeters);

        // Center marker scales with distance.
        SDL_SetRenderDrawColor(renderer, 255, 245, 210, 255);
        SDL_RenderDrawLine(renderer, basePoint.x - halfW, basePoint.y - height / 2, basePoint.x + halfW, basePoint.y - height / 2);
    }
}

void RenderWorldObjects(SDL_Renderer* renderer, const PlaytestState& state) {
    for (const auto& object : state.worldObjects) {
        const ScreenPoint point = VisualRules::ProjectPointClamped(state, kWidth, kHeight, object.x, object.y, object.z, 0.22F);
        if (!point.visible) continue;
        const float depth = VisualRules::CameraDepth(state, object.x, object.z);
        const float scale = VisualRules::PerspectiveScale(depth);
        const int markerHalf = static_cast<int>(std::max(8.0f, object.collisionRadius * 22.0f * scale));
        const float dx = state.player.x - object.x;
        const float dz = state.player.z - object.z;
        const float d2 = dx * dx + dz * dz;
        const bool inRange = d2 <= object.interactionRadius * object.interactionRadius;
        PropRenderProfile profile = RenderStyleLibrary::CoverObjectProfile();
        if (object.interaction == InteractionType::LibraryTerminal) {
            profile = RenderStyleLibrary::LibraryTerminalProfile();
        } else if (object.interaction == InteractionType::BuildParcel) {
            profile = state.worldRules.parcelOwnership == OwnershipState::PlayerOwned
                          ? RenderStyleLibrary::PlayerOwnedParcelProfile()
                          : RenderStyleLibrary::BuildParcelProfile();
        } else if (object.kind == EntityKind::PlayerStructure) {
            profile = RenderStyleLibrary::PlayerStructureProfile();
        } else if (object.kind == EntityKind::DiningTable) {
            profile = RenderStyleLibrary::DiningTableProfile();
            profile.heightMeters = std::max(profile.heightMeters, object.properties.collision.height);
            profile.halfWidthMeters = std::max(profile.halfWidthMeters, object.collisionRadius);
        } else if (object.kind == EntityKind::PortableProp) {
            profile = RenderStyleLibrary::PortableObjectProfile(object.properties.material);
            profile.heightMeters = std::max(0.12F, object.properties.collision.height);
            profile.halfWidthMeters = std::max(0.08F, object.collisionRadius);
        }

        FillProjectedBillboard(renderer, state, object.x, object.y, object.z, profile.halfWidthMeters, profile.heightMeters,
                               profile.primaryR, profile.primaryG, profile.primaryB);
        FillProjectedBillboard(renderer, state, object.x, object.y + profile.heightMeters * 0.58F, object.z - 0.02F,
                               profile.halfWidthMeters * 0.52F, profile.heightMeters * 0.24F,
                               profile.accentR, profile.accentG, profile.accentB);
        if (object.hitFlashSeconds > 0.0f) {
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        } else if (object.portable.held) {
            SDL_SetRenderDrawColor(renderer, 255, 235, 80, 255);
        } else if (inRange && object.properties.interaction.grabbable) {
            SDL_SetRenderDrawColor(renderer, 120, 255, 180, 255);
        } else if (inRange) {
            SDL_SetRenderDrawColor(renderer, 90, 255, 120, 255);
        } else if (object.interaction == InteractionType::LibraryTerminal) {
            SDL_SetRenderDrawColor(renderer, 90, 170, 255, 255);
        } else if (object.interaction == InteractionType::BuildParcel) {
            SDL_SetRenderDrawColor(renderer, 255, 180, 80, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, 220, 220, 220, 255);
        }
        SDL_Rect marker{point.x - markerHalf, point.y - markerHalf * 2, markerHalf * 2, markerHalf * 2};
        SDL_RenderDrawRect(renderer, &marker);
        DrawProjectedQuad(renderer, state, object.x, object.y, object.z, profile.halfWidthMeters, profile.heightMeters);
    }
}


void DrawDigit(SDL_Renderer* renderer, int x, int y, int scale, int digit) {
    static constexpr bool seg[10][7] = {
        {1,1,1,1,1,1,0}, {0,1,1,0,0,0,0}, {1,1,0,1,1,0,1}, {1,1,1,1,0,0,1}, {0,1,1,0,0,1,1},
        {1,0,1,1,0,1,1}, {1,0,1,1,1,1,1}, {1,1,1,0,0,0,0}, {1,1,1,1,1,1,1}, {1,1,1,1,0,1,1}
    };
    auto line=[&](int x1,int y1,int x2,int y2){ SDL_RenderDrawLine(renderer,x1,y1,x2,y2); };
    int w=6*scale,h=10*scale;
    if(seg[digit][0]) line(x,y,x+w,y);
    if(seg[digit][1]) line(x+w,y,x+w,y+h/2);
    if(seg[digit][2]) line(x+w,y+h/2,x+w,y+h);
    if(seg[digit][3]) line(x,y+h,x+w,y+h);
    if(seg[digit][4]) line(x,y+h/2,x,y+h);
    if(seg[digit][5]) line(x,y,x,y+h/2);
    if(seg[digit][6]) line(x,y+h/2,x+w,y+h/2);
}

void DrawNumber(SDL_Renderer* renderer, int x, int y, int scale, int value) {
    if (value < 0) value = 0;
    std::string s = std::to_string(value);
    for (size_t i = 0; i < s.size(); ++i) DrawDigit(renderer, x + static_cast<int>(i) * (8 * scale), y, scale, s[i]-'0');
}

void DrawHudOverlay(SDL_Renderer* renderer, const PlaytestState& state) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 160);
    SDL_Rect panel{16, 16, 420, 170};
    SDL_RenderFillRect(renderer, &panel);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDrawRect(renderer, &panel);

    // Row 1: Hits / Alive
    DrawNumber(renderer, 30, 30, 2, state.combat.targetsHit);
    DrawNumber(renderer, 130, 30, 2, AliveTargets(state));

    // Row 2: Ammo current / reserve
    DrawNumber(renderer, 30, 62, 2, state.weapon.ammoInMag);
    DrawNumber(renderer, 130, 62, 2, state.weapon.reserveAmmo);

    // Row 3: Recoil / Accuracy
    DrawNumber(renderer, 30, 94, 2, static_cast<int>(state.camera.recoilPitchDeg * 10.0f));
    DrawNumber(renderer, 130, 94, 2, static_cast<int>(AccuracyPercent(state)));

    // small bars
    SDL_Rect accBarBg{230, 94, 100, 12};
    SDL_RenderDrawRect(renderer, &accBarBg);
    SDL_SetRenderDrawColor(renderer, 40, 220, 90, 255);
    SDL_Rect accBar{231, 95, static_cast<int>(std::min(98.0f, AccuracyPercent(state) * 0.98f)), 10};
    SDL_RenderFillRect(renderer, &accBar);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

    if (state.worldRules.heldObjectIndex >= 0) {
        SDL_SetRenderDrawColor(renderer, 255, 220, 70, 255);
        SDL_Rect held{350, 126, 44, 12};
        SDL_RenderFillRect(renderer, &held);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    }

    // World-building state: credits / placed / parcel state
    DrawNumber(renderer, 30, 126, 2, state.worldRules.buildCredits);
    DrawNumber(renderer, 130, 126, 2, state.worldRules.placedStructures);
    SDL_SetRenderDrawColor(renderer, state.worldRules.inBuildParcel ? 50 : 220,
                           state.worldRules.inBuildParcel ? 220 : 60, 60, 255);
    SDL_Rect parcelState{230, 126, state.worldRules.inBuildParcel ? 36 : 18, 12};
    SDL_RenderFillRect(renderer, &parcelState);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

    // last interaction indicator bar (non-text fallback)
    SDL_Rect msg{30, 150, std::min(360, static_cast<int>(std::strlen(state.worldRules.lastInteraction) * 3)), 6};
    SDL_RenderFillRect(renderer, &msg);
}

void RenderScene(SDL_Renderer* renderer, const PlaytestState& state) {
    const int horizon = static_cast<int>(kHeight * 0.5f - (state.camera.pitchDeg + state.camera.recoilPitchDeg) * 2.2f);
    const RenderPalette palette = state.clock.IsNight() ? RenderStyleLibrary::NightPalette() : RenderStyleLibrary::DayPalette();
    SDL_SetRenderDrawColor(renderer, palette.skyR, palette.skyG, palette.skyB, 255);
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, palette.groundR, palette.groundG, palette.groundB, 255);
    SDL_Rect ground{0, horizon, kWidth, kHeight - horizon};
    SDL_RenderFillRect(renderer, &ground);

    // Soft horizon haze for better scale and space cues.
    SDL_SetRenderDrawColor(renderer, 180, 200, 220, state.clock.IsNight() ? 30 : 55);
    SDL_Rect haze{0, horizon - 18, kWidth, 46};
    SDL_RenderFillRect(renderer, &haze);

    RenderGrid(renderer, state, horizon);
    RenderEnvironment(renderer, state);
    RenderTargets(renderer, state);
    RenderWorldObjects(renderer, state);

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDrawLine(renderer, kWidth / 2 - 8, kHeight / 2, kWidth / 2 + 8, kHeight / 2);
    SDL_RenderDrawLine(renderer, kWidth / 2, kHeight / 2 - 8, kWidth / 2, kHeight / 2 + 8);

    DrawHudOverlay(renderer, state);
    SDL_RenderPresent(renderer);
}
}  // namespace
#endif

int PlaytestApp::Run() {
#if !HAVE_SDL
    std::cerr << "SDL headers not found. Install SDL2 or SDL3 development package to run playtest mode.\n";
    return 1;
#else
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        return 1;
    }

#if SDL_VER == 3
    SDL_Window* window = SDL_CreateWindow("Playtest", kWidth, kHeight, SDL_WINDOW_OPENGL);
#else
    SDL_Window* window = SDL_CreateWindow("Playtest", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                          kWidth, kHeight, SDL_WINDOW_SHOWN | SDL_WINDOW_OPENGL);
#endif

    if (!window) {
        return 1;
    }

    std::unique_ptr<OpenGLRenderBackend> glRenderer = std::make_unique<OpenGLRenderBackend>();
    if (!glRenderer->InitForWindow(window, kWidth, kHeight)) {
        glRenderer.reset();
        SDL_DestroyWindow(window);
#if SDL_VER == 3
        window = SDL_CreateWindow("Playtest", kWidth, kHeight, 0);
#else
        window = SDL_CreateWindow("Playtest", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                  kWidth, kHeight, SDL_WINDOW_SHOWN);
#endif
        if (!window) {
            SDL_Quit();
            return 1;
        }
    }

    SDL_Renderer* renderer = nullptr;
    if (!glRenderer) {
#if SDL_VER == 3
        renderer = SDL_CreateRenderer(window, nullptr);
#else
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
#endif
        if (!renderer) {
            SDL_DestroyWindow(window);
            SDL_Quit();
            return 1;
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    }

    SDL_SetRelativeMouseMode(SDL_TRUE);

    std::cout << "[Playtest] renderer=" << (glRenderer ? "opengl" : "sdl-fallback") << "\n";

    // Optional frame cap for automated/headless smoke runs; 0 = run until quit.
    int maxFrames = 0;
    if (const char* cap = SDL_getenv("PLAYTEST_MAX_FRAMES")) {
        maxFrames = SDL_atoi(cap);
    }
    int frame = 0;

    PlaytestState state{};
    state.clock.SetTimeOfDayHours(8.0);

    bool running = true;
    while (running) {
        float mouseDx = 0.0f;
        float mouseDy = 0.0f;

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
#if SDL_VER == 3
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            } else if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE) {
                running = false;
            } else if (event.type == SDL_EVENT_MOUSE_MOTION) {
#else
            if (event.type == SDL_QUIT) {
                running = false;
            } else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
                running = false;
            } else if (event.type == SDL_MOUSEMOTION) {
#endif
                mouseDx += static_cast<float>(event.motion.xrel);
                mouseDy += static_cast<float>(event.motion.yrel);
            }
        }

        const Uint8* keys = SDL_GetKeyboardState(nullptr);
        PlaytestInput input = BuildInput(keys, mouseDx, mouseDy);
        PlaytestSimulation::Step(state, input, kFixedDt);

        if (glRenderer) {
            glRenderer->RenderFrame(BuildRenderPacket(state));
        } else {
            RenderScene(renderer, state);
        }
#if SDL_VER == 3
        SDL_DelayNS(16 * 1000 * 1000);
#else
        SDL_Delay(16);
#endif

        ++frame;
        if (maxFrames > 0 && frame >= maxFrames) {
            running = false;
        }
    }

    if (glRenderer) {
        std::cout << "[Playtest] opengl frames rendered=" << glRenderer->FramesRendered() << "\n";
        glRenderer->Shutdown();
    }
    if (renderer) {
        SDL_DestroyRenderer(renderer);
    }
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
#endif
}
