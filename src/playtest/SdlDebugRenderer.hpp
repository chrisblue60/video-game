#pragma once

#include "playtest/SdlPlatform.hpp"

#if HAVE_SDL
#include "playtest/PlaytestState.hpp"

// Render one frame of the slice using the SDL pseudo-3D fallback path. Used
// when an OpenGL context is unavailable; clears, draws the world, the HUD
// overlay, and presents.
void RenderSceneSdl(SDL_Renderer* renderer, const PlaytestState& state);
#endif
