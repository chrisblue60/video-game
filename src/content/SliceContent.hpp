#pragma once

#include "playtest/PlaytestState.hpp"

class SliceContent {
public:
    static void SeedTargets(PlaytestState& state);
    static void SeedWorld(PlaytestState& state);
    static void AddPlayerStructure(PlaytestState& state);
};
