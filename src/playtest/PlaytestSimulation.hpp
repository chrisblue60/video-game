#pragma once

#include "platform/InputState.hpp"
#include "playtest/PlaytestState.hpp"

using PlaytestInput = PlayerInputState;

class PlaytestSimulation {
public:
    static void Step(PlaytestState& state, const PlaytestInput& input, float fixedDtSeconds);
};
