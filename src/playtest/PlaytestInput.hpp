#pragma once

#include "playtest/SdlPlatform.hpp"

#if HAVE_SDL
#include "playtest/PlaytestSimulation.hpp"  // PlaytestInput

// Translate the current SDL keyboard/mouse state into one frame of game input.
PlaytestInput BuildPlaytestInput(const Uint8* keys, float mouseDeltaX, float mouseDeltaY);
#endif
