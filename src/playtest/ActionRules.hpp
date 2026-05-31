#pragma once

#include "playtest/PlaytestState.hpp"

// High-level player/world action taxonomy. These actions map to current controls
// and future capabilities (e.g., grabbing, crafting, operating vehicles/devices).
enum class ActionType {
    None,
    Move,
    Jump,
    Shoot,
    Reload,
    Interact,
    PlaceStructure,
    Grab,
    Drop,
    Throw,
    UseTool,
};

enum class BodyPart : unsigned int {
    None = 0,
    Legs = 1U << 0U,
    Arms = 1U << 1U,
    Hands = 1U << 2U,
    Eyes = 1U << 3U,
    Core = 1U << 4U,
};

// Unified action request payload for rule dispatch.
struct ActionRequest {
    ActionType action = ActionType::None;
    bool pressed = false;   // Edge/trigger action.
    bool held = false;      // Continuous action.
    float range = 0.0F;     // Optional action range hint.
};

// Generic action outcome model for downstream systems (UI, analytics, replay).
struct ActionResult {
    bool accepted = false;
    const char* message = "";
};

class ActionRules {
public:
    // Resolve high-level action eligibility based on current world and player state.
    // This function is intentionally conservative in the prototype and can later
    // route to specialized handlers (combat/building/inventory/vehicles/etc.).
    static ActionResult Validate(const PlaytestState& state, const ActionRequest& request);
    static unsigned int BodyMask(ActionType action);
    static bool CanRunTogether(ActionType first, ActionType second);
};
