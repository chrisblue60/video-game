#pragma once

#include "playtest/PlaytestSimulation.hpp"

class PropInteractionRules {
public:
    static bool Step(PlaytestState& state, const PlaytestInput& input, bool interactPressed, bool throwPressed, float dt);
};
