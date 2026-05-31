#pragma once

struct PlayerInputState {
    bool moveForward = false;
    bool moveBackward = false;
    bool moveLeft = false;
    bool moveRight = false;
    bool sprint = false;
    bool jump = false;
    bool fire = false;
    bool reload = false;
    bool selectSidearm = false;
    bool selectRifle = false;
    bool selectMarksman = false;
    bool resetRound = false;
    bool interact = false;
    bool throwHeld = false;
    bool placeStructure = false;
    bool pause = false;
    bool captureMode = false;
    float mouseDeltaX = 0.0F;
    float mouseDeltaY = 0.0F;
};
