#include "playtest/PlaytestInput.hpp"

#if HAVE_SDL

namespace {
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
}  // namespace

PlaytestInput BuildPlaytestInput(const Uint8* keys, float mouseDeltaX, float mouseDeltaY) {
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
    input.mouseDeltaX = mouseDeltaX;
    input.mouseDeltaY = mouseDeltaY;
    return input;
}
#endif
