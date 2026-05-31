#include "playtest/ActionRules.hpp"

namespace {
constexpr unsigned int Mask(BodyPart part) { return static_cast<unsigned int>(part); }
}  // namespace

ActionResult ActionRules::Validate(const PlaytestState& state, const ActionRequest& request) {
    switch (request.action) {
        case ActionType::Move:
            return {true, "Move accepted."};
        case ActionType::Jump:
            return {true, "Jump accepted."};
        case ActionType::Shoot:
            if (state.weapon.ammoInMag <= 0) return {false, "Cannot shoot: empty magazine."};
            if (request.range <= 0.0F) return {false, "Cannot shoot: invalid weapon range."};
            return {true, "Shoot accepted."};
        case ActionType::Reload:
            if (state.weapon.ammoInMag >= 30) return {false, "Reload ignored: magazine full."};
            if (state.weapon.reserveAmmo <= 0) return {false, "Reload ignored: no reserve ammo."};
            return {true, "Reload accepted."};
        case ActionType::PlaceStructure:
            if (!state.worldRules.inBuildParcel) return {false, "Build denied: outside parcel."};
            if (state.worldRules.buildCredits <= 0) return {false, "Build denied: no credits."};
            return {true, "Build placement accepted."};
        case ActionType::Interact:
            return {true, "Interact accepted."};
        default:
            return {true, "Action accepted."};
    }
}

unsigned int ActionRules::BodyMask(ActionType action) {
    switch (action) {
        case ActionType::Move:
        case ActionType::Jump:
            return Mask(BodyPart::Legs) | Mask(BodyPart::Core);
        case ActionType::Shoot:
            return Mask(BodyPart::Arms) | Mask(BodyPart::Hands) | Mask(BodyPart::Eyes);
        case ActionType::Reload:
        case ActionType::Interact:
        case ActionType::PlaceStructure:
        case ActionType::Grab:
        case ActionType::Drop:
        case ActionType::Throw:
        case ActionType::UseTool:
            return Mask(BodyPart::Arms) | Mask(BodyPart::Hands) | Mask(BodyPart::Eyes);
        case ActionType::None:
        default:
            return Mask(BodyPart::None);
    }
}

bool ActionRules::CanRunTogether(ActionType first, ActionType second) {
    const unsigned int firstMask = BodyMask(first);
    const unsigned int secondMask = BodyMask(second);
    return firstMask == 0U || secondMask == 0U || (firstMask & secondMask) == 0U;
}
