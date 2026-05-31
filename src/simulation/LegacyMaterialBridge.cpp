#include "simulation/LegacyMaterialBridge.hpp"

#include <utility>

namespace sim {

MaterialId MaterialIdFromLegacyMaterial(MaterialType material) {
    switch (material) {
        case MaterialType::Glass:
            return MaterialId::Glass;
        case MaterialType::Wood:
            return MaterialId::OakWood;
        case MaterialType::Metal:
            return MaterialId::Iron;
        case MaterialType::Water:
            return MaterialId::Water;
        case MaterialType::EnergyField:
            return MaterialId::EnergyField;
        case MaterialType::DefaultSolid:
        default:
            return MaterialId::Unknown;
    }
}

MaterialComposition CompositionFromLegacyMaterial(MaterialType material) {
    return MakeComposition(MaterialIdFromLegacyMaterial(material));
}

SimulationSnapshot SnapshotFromLegacyMaterial(MaterialType material,
                                             ShapeHints shape,
                                             std::string historySummary,
                                             std::string proceduralShapeHint) {
    ExpandedSimulationState state{};
    state.depth = SimulationDepth::Object;
    state.composition = CompositionFromLegacyMaterial(material);
    state.shape = shape;
    state.functionTags = ClassifyFunctions(state.composition, state.shape);
    return CollapseToSnapshot(state, std::move(historySummary), std::move(proceduralShapeHint));
}

}  // namespace sim
