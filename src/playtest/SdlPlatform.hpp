#pragma once

// Centralized SDL include + version detection, shared by the playtest harness,
// input mapping, and the SDL pseudo-3D fallback renderer so the SDL2/SDL3
// selection lives in exactly one place.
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
// Render target dimensions shared by scene assembly (aspect ratio) and the
// SDL fallback renderer (screen-space projection).
inline constexpr int kWidth = 1280;
inline constexpr int kHeight = 720;
#endif
