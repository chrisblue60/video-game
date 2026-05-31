#pragma once

#include "playtest/WorldProperties.hpp"
#include "simulation/MaterialWorld.hpp"

namespace sim {

MaterialId MaterialIdFromLegacyMaterial(MaterialType material);
MaterialComposition CompositionFromLegacyMaterial(MaterialType material);
SimulationSnapshot SnapshotFromLegacyMaterial(MaterialType material,
                                             ShapeHints shape = {},
                                             std::string historySummary = "seeded from legacy material",
                                             std::string proceduralShapeHint = "");

}  // namespace sim
