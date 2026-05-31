#include "playtest/PlaytestApp.hpp"

#include <iostream>

#include "playtest/SdlPlatform.hpp"

#if HAVE_SDL
#include <algorithm>
#include <memory>

#include "audio/SdlAudioBackend.hpp"
#include "playtest/PlaytestSimulation.hpp"
#include "playtest/PlaytestInput.hpp"
#include "playtest/SdlDebugRenderer.hpp"
#include "playtest/EnemyRules.hpp"
#include "rendering/OpenGLRenderBackend.hpp"

namespace {
constexpr float kFixedDt = 1.0F / 60.0F;

SceneRenderPacket BuildRenderPacket(const PlaytestState& state) {
    SceneRenderPacket packet{};
    packet.camera = Transform3D{state.camera.x, state.camera.y, state.camera.z, state.camera.yawDeg,
                                state.camera.pitchDeg + state.camera.recoilPitchDeg, 0.0F};
    packet.aspectRatio = static_cast<float>(kWidth) / static_cast<float>(kHeight);
    packet.verticalFovDeg = state.worldRules.captureMode ? 58.0F : 67.0F;
    packet.ambientLight = state.worldRules.captureMode ? 0.52F : 0.34F;
    packet.captureMode = state.worldRules.captureMode;
    packet.weaponFlash = std::clamp(state.weapon.muzzleFlashSeconds / 0.08F, 0.0F, 1.0F);

    packet.playerHealth = state.player.health;
    packet.playerMaxHealth = state.player.maxHealth;
    packet.wave = state.session.wave;
    packet.totalWaves = state.session.totalWaves;
    packet.buildCredits = state.worldRules.buildCredits;
    packet.score = state.session.enemiesKilled;
    packet.buildWindow = state.session.buildWindowSeconds > 0.0F;
    packet.buildWindowFraction = std::clamp(state.session.buildWindowSeconds / 7.0F, 0.0F, 1.0F);  // 7.0F = kBuildWindowSeconds
    packet.sessionPhase = state.session.phase == SessionPhase::Won
                              ? 1
                              : (state.session.phase == SessionPhase::Lost ? 2 : 0);
    int aliveEnemies = 0;
    for (const TargetState& target : state.targets) {
        if (target.alive) ++aliveEnemies;
    }
    packet.enemiesAlive = aliveEnemies;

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
    bool started = (maxFrames > 0);  // Headless smoke auto-starts; interactive shows the title first.

    PlaytestState state{};
    state.clock.SetTimeOfDayHours(8.0);

    int prevShotsHit = 0;
    int prevShotsFired = 0;
    int prevKills = 0;
    int prevWave = 0;
    int prevPlaced = 0;
    bool prevOwned = false;
    int prevPhase = 0;
    float prevHealth = state.player.maxHealth;
    float hitMarker = 0.0F;
    float damageFlash = 0.0F;

    // Minimal settings via environment (kept simple; no settings UI yet).
    float sensitivity = 1.0F;
    if (const char* s = SDL_getenv("PLAYTEST_SENSITIVITY")) {
        const float parsed = static_cast<float>(SDL_atof(s));
        if (parsed > 0.0F) sensitivity = parsed;
    }
    const bool muted = SDL_getenv("PLAYTEST_MUTE") != nullptr;

    SdlAudioBackend audio;
    if (!muted) audio.Init();  // non-fatal; Play() no-ops if uninitialized or no device.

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
        PlaytestInput input = BuildPlaytestInput(keys, mouseDx * sensitivity, mouseDy * sensitivity);

        if (!started && (input.fire || input.jump)) {
            started = true;
        }

        if (started) {
            PlaytestSimulation::Step(state, input, kFixedDt);

            // Combat/session feedback + audio cues derived from per-frame state deltas.
            const bool owned = state.worldRules.parcelOwnership == OwnershipState::PlayerOwned;
            const int phase = state.session.phase == SessionPhase::Won ? 1
                              : (state.session.phase == SessionPhase::Lost ? 2 : 0);
            if (state.weapon.shotsHit > prevShotsHit) hitMarker = 1.0F;
            if (state.player.health < prevHealth - 0.01F) damageFlash = 1.0F;
            if (state.weapon.shotsFired > prevShotsFired) audio.Play(SoundId::Fire);
            if (state.weapon.shotsHit > prevShotsHit) audio.Play(SoundId::Hit);
            if (state.session.enemiesKilled > prevKills) audio.Play(SoundId::Kill);
            if (state.player.health < prevHealth - 0.01F) audio.Play(SoundId::Hurt);
            if (state.session.wave != prevWave && state.session.wave > 0) audio.Play(SoundId::WaveStart);
            if (state.worldRules.placedStructures > prevPlaced) audio.Play(SoundId::Build);
            if (owned && !prevOwned) audio.Play(SoundId::Claim);
            if (phase == 1 && prevPhase != 1) audio.Play(SoundId::Win);
            if (phase == 2 && prevPhase != 2) audio.Play(SoundId::Lose);
            prevShotsHit = state.weapon.shotsHit;
            prevShotsFired = state.weapon.shotsFired;
            prevKills = state.session.enemiesKilled;
            prevHealth = state.player.health;
            prevWave = state.session.wave;
            prevPlaced = state.worldRules.placedStructures;
            prevOwned = owned;
            prevPhase = phase;
            hitMarker = std::max(0.0F, hitMarker - kFixedDt * 4.0F);
            damageFlash = std::max(0.0F, damageFlash - kFixedDt * 1.6F);
        }

        if (glRenderer) {
            SceneRenderPacket packet = BuildRenderPacket(state);
            packet.titleScreen = !started;
            packet.hitMarker = hitMarker;
            packet.damageFlash = damageFlash;
            glRenderer->RenderFrame(packet);
        } else {
            RenderSceneSdl(renderer, state);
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

    audio.Shutdown();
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
