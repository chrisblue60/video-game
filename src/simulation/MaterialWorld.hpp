#pragma once

#include <string>
#include <vector>

namespace sim {

enum class SimulationDepth {
    Abstract,
    Object,
    Component,
    Material,
    Micro,
};

enum class MaterialId {
    Unknown,
    Glass,
    OakWood,
    OakPlank,
    WoodShaving,
    Iron,
    IronOre,
    BloomIron,
    Steel,
    CopperOre,
    CopperIngot,
    CopperWire,
    TinOre,
    TinIngot,
    BronzeIngot,
    Water,
    EnergyField,
    Stone,
    Granite,
    Flint,
    Sand,
    Silica,
    Silicon,
    SiliconWafer,
    SodaAsh,
    Limestone,
    Quicklime,
    Ash,
    Charcoal,
    Coal,
    Graphite,
    Clay,
    WetClay,
    DriedClay,
    FiredCeramic,
    ClaySlip,
    CottonFiber,
    CottonThread,
    WovenFabric,
    FlaxFiber,
    LinenThread,
    LinenFabric,
    WoolFiber,
    WoolThread,
    WoolFabric,
    PlantFiber,
    Rope,
    RawHide,
    Leather,
    Tallow,
    Beeswax,
    Resin,
    HideGlue,
    Pitch,
    PlasticPellet,
    PlasticSheet,
    Rubber,
    TemperedGlass,
    CircuitBoard,
    Microchip,
    LithiumOre,
    Lithium,
    BatteryCell,
    ScreenPanel,
    Grain,
    Flour,
    Dough,
    Bread,
    HerbBundle,
    MedicinalPaste,
    VegetableMatter,
    Compost,
    Soil,
    FertileSoil,
};

struct MaterialProperties {
    float densityKgPerM3 = 1000.0F;
    float hardness = 0.5F;
    float brittleness = 0.0F;
    float flexibility = 0.0F;
    float absorbency = 0.0F;
    float flammability = 0.0F;
    float wetness = 0.0F;
    float heatToleranceC = 100.0F;
    float durability = 1.0F;
    float value = 1.0F;
};

struct MaterialLayer {
    MaterialId id = MaterialId::Unknown;
    std::string part = "body";
    MaterialProperties properties{};
    float fraction = 1.0F;
};

struct MaterialComposition {
    std::vector<MaterialLayer> layers{};
    float durability = 1.0F;
};

enum class VerbType {
    Inspect,
    Grab,
    Drop,
    Cut,
    Strike,
    Wet,
    Dry,
    Heat,
    Cool,
    Attach,
    Detach,
    Repair,
    Break,
};

struct ToolProfile {
    std::string id;
    std::vector<VerbType> verbs{};
    float strength = 0.0F;
    float sharpness = 0.0F;
    float heatC = 20.0F;
    float water = 0.0F;
    float precision = 0.0F;
};

struct AffordanceQuery {
    MaterialComposition composition{};
    ToolProfile heldTool{};
    SimulationDepth depth = SimulationDepth::Object;
    float distanceMeters = 0.0F;
    float playerSkill = 0.0F;
    bool focused = false;
    bool held = false;
    bool stationActive = false;
};

struct AffordanceResult {
    VerbType verb = VerbType::Inspect;
    bool allowed = false;
    std::string reason;
    float confidence = 0.0F;
};

struct TransformationRule {
    VerbType verb = VerbType::Inspect;
    MaterialId source = MaterialId::Unknown;
    MaterialId result = MaterialId::Unknown;
    float minStrength = 0.0F;
    float minSharpness = 0.0F;
    float minHeatC = 20.0F;
    float minWater = 0.0F;
    float durabilityDelta = 0.0F;
    float wetnessDelta = 0.0F;
    const char* history = "";
};

struct TransformationResult {
    bool changed = false;
    MaterialComposition composition{};
    std::string message;
};

enum class FunctionTag {
    Container,
    Vessel,
    Fuel,
    Support,
    SharpEdge,
    Wearable,
    Tool,
    Fragile,
    Electronic,
    Powered,
    Communication,
    Computing,
};

struct ShapeHints {
    bool openTop = false;
    bool enclosedVolume = false;
    bool stableBase = false;
    bool thinEdge = false;
    bool flexibleCoverage = false;
    bool supportSurface = false;
    bool handle = false;
    bool seamOpenings = false;
    bool leaks = false;
    float volumeLiters = 0.0F;
    float edgeThicknessMeters = 0.0F;
    float supportAreaM2 = 0.0F;
};

struct SimulationSnapshot {
    SimulationDepth depth = SimulationDepth::Abstract;
    MaterialComposition composition{};
    std::vector<FunctionTag> functionTags{};
    ShapeHints shape{};
    float durability = 1.0F;
    std::string historySummary;
    std::string proceduralShapeHint;
    bool retainsMicroDetail = false;
};

struct AttentionRequest {
    bool lookedAt = false;
    bool touched = false;
    bool gameplayImportant = false;
    bool closeEnough = false;
    bool detailedCraftingMode = false;
    bool microRequested = false;
};

struct ExpandedSimulationState {
    SimulationDepth depth = SimulationDepth::Object;
    MaterialComposition composition{};
    std::vector<FunctionTag> functionTags{};
    ShapeHints shape{};
};

const char* ToString(MaterialId id);
const char* ToString(VerbType verb);
const char* ToString(FunctionTag tag);

MaterialProperties DefaultMaterialProperties(MaterialId id);
MaterialComposition MakeComposition(MaterialId id, std::string part = "body", float fraction = 1.0F);

bool SupportsVerb(const ToolProfile& tool, VerbType verb);
bool HasFunctionTag(const std::vector<FunctionTag>& tags, FunctionTag tag);

std::vector<AffordanceResult> ScanAffordances(const AffordanceQuery& query);
TransformationResult ApplyTransformation(const MaterialComposition& composition,
                                          const ToolProfile& tool,
                                          const TransformationRule& rule);
std::vector<FunctionTag> ClassifyFunctions(const MaterialComposition& composition, const ShapeHints& shape);

SimulationDepth ResolveAttentionDepth(const AttentionRequest& request);
SimulationSnapshot CollapseToSnapshot(const ExpandedSimulationState& state,
                                      std::string historySummary,
                                      std::string proceduralShapeHint);
ExpandedSimulationState ExpandSnapshot(const SimulationSnapshot& snapshot, SimulationDepth requestedDepth);

}  // namespace sim
