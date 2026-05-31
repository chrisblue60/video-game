#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "simulation/MaterialWorld.hpp"

namespace sim {

enum class CraftingProcess {
    Mix,
    Spin,
    Weave,
    Twist,
    Dry,
    Fire,
    Heat,
    Smelt,
    Forge,
    Grind,
    Tan,
    Cut,
    Carve,
    Refine,
    Extrude,
    Laminate,
    Etch,
    Assemble,
    Charge,
};

struct CraftingIngredient {
    MaterialId material = MaterialId::Unknown;
    float minFraction = 0.0F;
};

struct CraftingContext {
    CraftingProcess process = CraftingProcess::Mix;
    float heatC = 20.0F;
    float water = 0.0F;
    float pressure = 0.0F;
    float skill = 0.0F;
    bool stationActive = false;
};

struct CraftingRecipe {
    const char* id = "";
    CraftingProcess process = CraftingProcess::Mix;
    const CraftingIngredient* ingredients = nullptr;
    std::size_t ingredientCount = 0;
    MaterialId result = MaterialId::Unknown;
    float minHeatC = 20.0F;
    float minWater = 0.0F;
    float minPressure = 0.0F;
    float minSkill = 0.0F;
    float durabilityBonus = 0.0F;
    float wetnessDelta = 0.0F;
    const char* history = "";
};

struct CraftingResult {
    bool crafted = false;
    MaterialComposition composition{};
    const CraftingRecipe* recipe = nullptr;
    std::string message;
};

enum class CraftedObjectType {
    Unknown,
    CellPhone,
};

struct ObjectAssemblyIngredient {
    MaterialId material = MaterialId::Unknown;
    float minFraction = 0.0F;
    const char* part = "body";
    float outputFraction = 1.0F;
};

struct ObjectAssemblyRule {
    const char* id = "";
    CraftedObjectType result = CraftedObjectType::Unknown;
    const char* displayName = "";
    const ObjectAssemblyIngredient* ingredients = nullptr;
    std::size_t ingredientCount = 0;
    float minPressure = 0.0F;
    float minSkill = 0.0F;
    bool requiresStation = false;
    const FunctionTag* functionTags = nullptr;
    std::size_t functionTagCount = 0;
    ShapeHints shape{};
    float value = 0.0F;
    const char* history = "";
};

struct CraftedObject {
    CraftedObjectType type = CraftedObjectType::Unknown;
    std::string displayName;
    MaterialComposition composition{};
    std::vector<FunctionTag> functionTags{};
    ShapeHints shape{};
    float durability = 1.0F;
    float value = 0.0F;
    std::string historySummary;
};

struct AssemblyResult {
    bool assembled = false;
    CraftedObject object{};
    const ObjectAssemblyRule* rule = nullptr;
    std::string message;
};

const char* ToString(CraftingProcess process);
const char* ToString(CraftedObjectType type);

MaterialComposition CombineCompositions(const std::vector<MaterialComposition>& inputs);
bool CompositionHasMaterial(const MaterialComposition& composition, MaterialId material);

const CraftingRecipe* DefaultCraftingRecipes();
std::size_t DefaultCraftingRecipeCount();
const CraftingRecipe* FindCraftingRecipe(const MaterialComposition& inputs, const CraftingContext& context);

CraftingResult CraftMaterials(const MaterialComposition& inputs, const CraftingContext& context);
CraftingResult CraftMaterials(const std::vector<MaterialComposition>& inputs, const CraftingContext& context);

const ObjectAssemblyRule* DefaultObjectAssemblyRules();
std::size_t DefaultObjectAssemblyRuleCount();
const ObjectAssemblyRule* FindObjectAssemblyRule(const MaterialComposition& inputs, const CraftingContext& context);

AssemblyResult AssembleObject(const MaterialComposition& inputs, const CraftingContext& context);
AssemblyResult AssembleObject(const std::vector<MaterialComposition>& inputs, const CraftingContext& context);

}  // namespace sim
