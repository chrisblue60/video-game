#include "simulation/MaterialCrafting.hpp"

#include <algorithm>

namespace sim {
namespace {

float Clamp01(float value) { return std::clamp(value, 0.0F, 1.0F); }

float MaterialFraction(const MaterialComposition& composition, MaterialId material) {
    float fraction = 0.0F;
    for (const MaterialLayer& layer : composition.layers) {
        if (layer.id == material) {
            fraction += std::max(0.0F, layer.fraction);
        }
    }
    return fraction;
}

float AverageDurability(const MaterialComposition& composition) {
    if (composition.layers.empty()) return composition.durability;
    float total = 0.0F;
    for (const MaterialLayer& layer : composition.layers) {
        total += layer.properties.durability;
    }
    return total / static_cast<float>(composition.layers.size());
}

bool RecipeMaterialsMatch(const MaterialComposition& inputs, const CraftingRecipe& recipe) {
    for (std::size_t i = 0; i < recipe.ingredientCount; ++i) {
        const CraftingIngredient& ingredient = recipe.ingredients[i];
        if (MaterialFraction(inputs, ingredient.material) < ingredient.minFraction) {
            return false;
        }
    }
    return true;
}

bool RecipeContextMatches(const CraftingContext& context, const CraftingRecipe& recipe) {
    return context.process == recipe.process && context.heatC >= recipe.minHeatC && context.water >= recipe.minWater &&
           context.pressure >= recipe.minPressure && context.skill >= recipe.minSkill;
}

float RecipeSpecificity(const CraftingRecipe& recipe) {
    float specificity = static_cast<float>(recipe.ingredientCount) * 100.0F;
    for (std::size_t i = 0; i < recipe.ingredientCount; ++i) {
        specificity += recipe.ingredients[i].minFraction;
    }
    specificity += recipe.minHeatC * 0.001F;
    specificity += recipe.minWater;
    specificity += recipe.minPressure;
    specificity += recipe.minSkill;
    return specificity;
}

constexpr CraftingIngredient kClayWater[] = {{MaterialId::Clay, 0.2F}, {MaterialId::Water, 0.05F}};
constexpr CraftingIngredient kWetClay[] = {{MaterialId::WetClay, 0.2F}};
constexpr CraftingIngredient kDriedClay[] = {{MaterialId::DriedClay, 0.2F}};
constexpr CraftingIngredient kGlassBatch[] = {
    {MaterialId::Sand, 0.2F}, {MaterialId::SodaAsh, 0.05F}, {MaterialId::Limestone, 0.05F}};
constexpr CraftingIngredient kLimestone[] = {{MaterialId::Limestone, 0.2F}};
constexpr CraftingIngredient kOakWood[] = {{MaterialId::OakWood, 0.2F}};
constexpr CraftingIngredient kIronSmelt[] = {{MaterialId::IronOre, 0.2F}, {MaterialId::Charcoal, 0.05F}};
constexpr CraftingIngredient kBloomSteel[] = {{MaterialId::BloomIron, 0.2F}, {MaterialId::Charcoal, 0.05F}};
constexpr CraftingIngredient kCopperOre[] = {{MaterialId::CopperOre, 0.2F}};
constexpr CraftingIngredient kTinOre[] = {{MaterialId::TinOre, 0.2F}};
constexpr CraftingIngredient kBronze[] = {{MaterialId::CopperIngot, 0.2F}, {MaterialId::TinIngot, 0.05F}};
constexpr CraftingIngredient kCottonFiber[] = {{MaterialId::CottonFiber, 0.2F}};
constexpr CraftingIngredient kCottonThread[] = {{MaterialId::CottonThread, 0.2F}};
constexpr CraftingIngredient kFlaxFiber[] = {{MaterialId::FlaxFiber, 0.2F}};
constexpr CraftingIngredient kLinenThread[] = {{MaterialId::LinenThread, 0.2F}};
constexpr CraftingIngredient kWoolFiber[] = {{MaterialId::WoolFiber, 0.2F}};
constexpr CraftingIngredient kWoolThread[] = {{MaterialId::WoolThread, 0.2F}};
constexpr CraftingIngredient kPlantFiber[] = {{MaterialId::PlantFiber, 0.2F}};
constexpr CraftingIngredient kLeather[] = {{MaterialId::RawHide, 0.2F}, {MaterialId::Ash, 0.05F}, {MaterialId::Water, 0.05F}};
constexpr CraftingIngredient kHideGlue[] = {{MaterialId::RawHide, 0.2F}, {MaterialId::Water, 0.05F}};
constexpr CraftingIngredient kPitch[] = {{MaterialId::Resin, 0.2F}, {MaterialId::Charcoal, 0.05F}};
constexpr CraftingIngredient kGrain[] = {{MaterialId::Grain, 0.2F}};
constexpr CraftingIngredient kDough[] = {{MaterialId::Flour, 0.2F}, {MaterialId::Water, 0.05F}};
constexpr CraftingIngredient kBread[] = {{MaterialId::Dough, 0.2F}};
constexpr CraftingIngredient kMedicine[] = {{MaterialId::HerbBundle, 0.2F}, {MaterialId::Water, 0.05F}};
constexpr CraftingIngredient kCompost[] = {{MaterialId::VegetableMatter, 0.2F}, {MaterialId::Soil, 0.2F}};
constexpr CraftingIngredient kFertileSoil[] = {{MaterialId::Compost, 0.2F}, {MaterialId::Soil, 0.2F}};
constexpr CraftingIngredient kSand[] = {{MaterialId::Sand, 0.2F}};
constexpr CraftingIngredient kSiliconSmelt[] = {{MaterialId::Silica, 0.2F}, {MaterialId::Charcoal, 0.05F}};
constexpr CraftingIngredient kSilicon[] = {{MaterialId::Silicon, 0.2F}};
constexpr CraftingIngredient kCopperWire[] = {{MaterialId::CopperIngot, 0.2F}};
constexpr CraftingIngredient kGraphite[] = {{MaterialId::Coal, 0.2F}};
constexpr CraftingIngredient kPlasticPellet[] = {{MaterialId::Resin, 0.2F}, {MaterialId::Charcoal, 0.05F}};
constexpr CraftingIngredient kPlasticSheet[] = {{MaterialId::PlasticPellet, 0.2F}};
constexpr CraftingIngredient kTemperedGlass[] = {{MaterialId::Glass, 0.2F}};
constexpr CraftingIngredient kCircuitBoard[] = {
    {MaterialId::PlasticSheet, 0.2F}, {MaterialId::CopperWire, 0.1F}, {MaterialId::Resin, 0.05F}};
constexpr CraftingIngredient kMicrochip[] = {
    {MaterialId::SiliconWafer, 0.2F}, {MaterialId::CopperWire, 0.05F}, {MaterialId::Graphite, 0.05F}};
constexpr CraftingIngredient kLithium[] = {{MaterialId::LithiumOre, 0.2F}, {MaterialId::Charcoal, 0.05F}};
constexpr CraftingIngredient kBatteryCell[] = {
    {MaterialId::Lithium, 0.15F}, {MaterialId::Graphite, 0.05F}, {MaterialId::CopperWire, 0.05F},
    {MaterialId::PlasticSheet, 0.05F}};
constexpr CraftingIngredient kScreenPanel[] = {
    {MaterialId::TemperedGlass, 0.15F}, {MaterialId::SiliconWafer, 0.05F}, {MaterialId::CopperWire, 0.05F}};

constexpr ObjectAssemblyIngredient kCellPhoneParts[] = {
    {MaterialId::ScreenPanel, 0.15F, "display", 0.24F},
    {MaterialId::CircuitBoard, 0.15F, "logic_board", 0.20F},
    {MaterialId::Microchip, 0.05F, "processor", 0.08F},
    {MaterialId::BatteryCell, 0.10F, "battery", 0.20F},
    {MaterialId::PlasticSheet, 0.10F, "shell", 0.22F},
    {MaterialId::CopperWire, 0.05F, "antenna_and_bus", 0.06F},
};

constexpr FunctionTag kCellPhoneTags[] = {FunctionTag::Tool,       FunctionTag::Electronic,
                                          FunctionTag::Powered,    FunctionTag::Communication,
                                          FunctionTag::Computing,  FunctionTag::Fragile};

constexpr ShapeHints kCellPhoneShape{false, false, false, false, false, false, true, false, false, 0.0002F, 0.0F, 0.0F};

constexpr CraftingRecipe kRecipes[] = {
    {"clay_slip", CraftingProcess::Mix, kClayWater, 2, MaterialId::ClaySlip, 20.0F, 0.65F, 0.0F, 0.0F, -0.10F, 0.80F,
     "clay and extra water mixed into slip"},
    {"wet_clay", CraftingProcess::Mix, kClayWater, 2, MaterialId::WetClay, 20.0F, 0.15F, 0.0F, 0.0F, -0.04F, 0.48F,
     "clay tempered with water"},
    {"dried_clay", CraftingProcess::Dry, kWetClay, 1, MaterialId::DriedClay, 80.0F, 0.0F, 0.0F, 0.0F, 0.10F, -0.70F,
     "wet clay dried to a leather-hard body"},
    {"fired_ceramic", CraftingProcess::Fire, kDriedClay, 1, MaterialId::FiredCeramic, 850.0F, 0.0F, 0.0F, 0.0F, 0.20F,
     -1.0F, "dried clay fired into ceramic"},
    {"glass", CraftingProcess::Heat, kGlassBatch, 3, MaterialId::Glass, 1200.0F, 0.0F, 0.25F, 0.0F, 0.18F, -0.1F,
     "sand, soda ash, and limestone fused into glass"},
    {"quicklime", CraftingProcess::Heat, kLimestone, 1, MaterialId::Quicklime, 825.0F, 0.0F, 0.0F, 0.0F, -0.12F, -0.1F,
     "limestone burned into quicklime"},
    {"charcoal", CraftingProcess::Heat, kOakWood, 1, MaterialId::Charcoal, 360.0F, 0.0F, 0.0F, 0.0F, -0.38F, -0.1F,
     "wood reduced into charcoal"},
    {"oak_plank", CraftingProcess::Cut, kOakWood, 1, MaterialId::OakPlank, 20.0F, 0.0F, 0.35F, 0.0F, -0.04F, 0.0F,
     "oak cut into planks"},
    {"wood_shaving", CraftingProcess::Carve, kOakWood, 1, MaterialId::WoodShaving, 20.0F, 0.0F, 0.15F, 0.0F, -0.45F,
     0.0F, "oak carved into shavings"},
    {"bloom_iron", CraftingProcess::Smelt, kIronSmelt, 2, MaterialId::BloomIron, 1150.0F, 0.0F, 0.0F, 0.15F, 0.08F,
     -0.1F, "iron ore smelted with charcoal into bloom iron"},
    {"steel", CraftingProcess::Forge, kBloomSteel, 2, MaterialId::Steel, 900.0F, 0.0F, 0.45F, 0.25F, 0.16F, -0.1F,
     "bloom iron carburized and forged into steel"},
    {"copper_ingot", CraftingProcess::Smelt, kCopperOre, 1, MaterialId::CopperIngot, 1085.0F, 0.0F, 0.0F, 0.10F, 0.08F,
     -0.1F, "copper ore smelted into an ingot"},
    {"tin_ingot", CraftingProcess::Smelt, kTinOre, 1, MaterialId::TinIngot, 300.0F, 0.0F, 0.0F, 0.05F, 0.08F, -0.1F,
     "tin ore smelted into an ingot"},
    {"bronze_ingot", CraftingProcess::Smelt, kBronze, 2, MaterialId::BronzeIngot, 950.0F, 0.0F, 0.0F, 0.20F, 0.12F,
     -0.1F, "copper and tin alloyed into bronze"},
    {"cotton_thread", CraftingProcess::Spin, kCottonFiber, 1, MaterialId::CottonThread, 20.0F, 0.0F, 0.15F, 0.05F,
     0.08F, -0.05F, "cotton fibers spun into thread"},
    {"woven_cotton", CraftingProcess::Weave, kCottonThread, 1, MaterialId::WovenFabric, 20.0F, 0.0F, 0.25F, 0.10F,
     0.12F, -0.05F, "cotton thread woven into fabric"},
    {"linen_thread", CraftingProcess::Spin, kFlaxFiber, 1, MaterialId::LinenThread, 20.0F, 0.0F, 0.15F, 0.05F, 0.10F,
     -0.05F, "flax fibers spun into linen thread"},
    {"linen_fabric", CraftingProcess::Weave, kLinenThread, 1, MaterialId::LinenFabric, 20.0F, 0.0F, 0.25F, 0.10F,
     0.14F, -0.05F, "linen thread woven into fabric"},
    {"wool_thread", CraftingProcess::Spin, kWoolFiber, 1, MaterialId::WoolThread, 20.0F, 0.0F, 0.12F, 0.05F, 0.08F,
     -0.05F, "wool fibers spun into yarn"},
    {"wool_fabric", CraftingProcess::Weave, kWoolThread, 1, MaterialId::WoolFabric, 20.0F, 0.0F, 0.20F, 0.08F, 0.12F,
     -0.05F, "wool yarn woven into cloth"},
    {"rope", CraftingProcess::Twist, kPlantFiber, 1, MaterialId::Rope, 20.0F, 0.0F, 0.25F, 0.05F, 0.18F, -0.05F,
     "plant fibers twisted into rope"},
    {"leather", CraftingProcess::Tan, kLeather, 3, MaterialId::Leather, 20.0F, 0.20F, 0.10F, 0.10F, 0.24F, -0.20F,
     "raw hide tanned into leather"},
    {"hide_glue", CraftingProcess::Heat, kHideGlue, 2, MaterialId::HideGlue, 80.0F, 0.25F, 0.0F, 0.05F, 0.04F, 0.20F,
     "raw hide cooked down into glue"},
    {"pitch", CraftingProcess::Heat, kPitch, 2, MaterialId::Pitch, 120.0F, 0.0F, 0.0F, 0.05F, 0.08F, -0.05F,
     "resin and charcoal cooked into pitch"},
    {"flour", CraftingProcess::Grind, kGrain, 1, MaterialId::Flour, 20.0F, 0.0F, 0.40F, 0.0F, -0.08F, -0.05F,
     "grain ground into flour"},
    {"dough", CraftingProcess::Mix, kDough, 2, MaterialId::Dough, 20.0F, 0.20F, 0.10F, 0.0F, 0.04F, 0.32F,
     "flour and water mixed into dough"},
    {"bread", CraftingProcess::Heat, kBread, 1, MaterialId::Bread, 180.0F, 0.0F, 0.0F, 0.05F, 0.10F, -0.28F,
     "dough baked into bread"},
    {"medicinal_paste", CraftingProcess::Grind, kMedicine, 2, MaterialId::MedicinalPaste, 20.0F, 0.10F, 0.20F, 0.10F,
     0.06F, 0.20F, "herbs ground with water into medicinal paste"},
    {"compost", CraftingProcess::Mix, kCompost, 2, MaterialId::Compost, 20.0F, 0.10F, 0.05F, 0.0F, 0.04F, 0.16F,
     "vegetable matter mixed into compost"},
    {"fertile_soil", CraftingProcess::Mix, kFertileSoil, 2, MaterialId::FertileSoil, 20.0F, 0.05F, 0.05F, 0.0F, 0.10F,
     0.08F, "compost folded into soil"},
    {"silica", CraftingProcess::Refine, kSand, 1, MaterialId::Silica, 20.0F, 0.0F, 0.10F, 0.05F, 0.18F, -0.02F,
     "sand refined into silica"},
    {"silicon", CraftingProcess::Smelt, kSiliconSmelt, 2, MaterialId::Silicon, 1410.0F, 0.0F, 0.0F, 0.20F, 0.10F,
     -0.05F, "silica reduced with charcoal into silicon"},
    {"silicon_wafer", CraftingProcess::Cut, kSilicon, 1, MaterialId::SiliconWafer, 20.0F, 0.0F, 0.45F, 0.35F,
     -0.08F, 0.0F, "silicon cut and polished into a wafer"},
    {"copper_wire", CraftingProcess::Extrude, kCopperWire, 1, MaterialId::CopperWire, 20.0F, 0.0F, 0.55F, 0.15F,
     -0.04F, 0.0F, "copper ingot drawn into wire"},
    {"graphite", CraftingProcess::Refine, kGraphite, 1, MaterialId::Graphite, 500.0F, 0.0F, 0.25F, 0.15F, 0.08F,
     -0.05F, "coal refined into graphite"},
    {"plastic_pellet", CraftingProcess::Heat, kPlasticPellet, 2, MaterialId::PlasticPellet, 180.0F, 0.0F, 0.20F, 0.20F,
     0.04F, -0.05F, "resin polymerized with carbon filler into plastic pellets"},
    {"plastic_sheet", CraftingProcess::Extrude, kPlasticSheet, 1, MaterialId::PlasticSheet, 90.0F, 0.0F, 0.40F, 0.15F,
     0.10F, 0.0F, "plastic pellets pressed into sheet stock"},
    {"tempered_glass", CraftingProcess::Heat, kTemperedGlass, 1, MaterialId::TemperedGlass, 620.0F, 0.0F, 0.20F, 0.15F,
     0.16F, 0.0F, "glass heat-treated into tempered glass"},
    {"circuit_board", CraftingProcess::Laminate, kCircuitBoard, 3, MaterialId::CircuitBoard, 120.0F, 0.0F, 0.30F,
     0.30F, 0.12F, 0.0F, "plastic sheet, copper wire, and resin laminated into a circuit board"},
    {"microchip", CraftingProcess::Etch, kMicrochip, 3, MaterialId::Microchip, 20.0F, 0.0F, 0.20F, 0.50F, 0.08F,
     -0.02F, "silicon wafer etched and wired into a microchip"},
    {"lithium", CraftingProcess::Smelt, kLithium, 2, MaterialId::Lithium, 180.0F, 0.0F, 0.0F, 0.20F, 0.06F, -0.05F,
     "lithium ore refined into lithium"},
    {"battery_cell", CraftingProcess::Assemble, kBatteryCell, 4, MaterialId::BatteryCell, 20.0F, 0.0F, 0.25F, 0.35F,
     0.10F, 0.0F, "lithium, graphite, copper wire, and casing assembled into a battery cell"},
    {"screen_panel", CraftingProcess::Assemble, kScreenPanel, 3, MaterialId::ScreenPanel, 20.0F, 0.0F, 0.20F, 0.35F,
     0.08F, 0.0F, "tempered glass, silicon wafer, and copper wire assembled into a screen panel"},
};

constexpr ObjectAssemblyRule kAssemblyRules[] = {
    {"cell_phone",
     CraftedObjectType::CellPhone,
     "cell phone",
     kCellPhoneParts,
     6,
     0.20F,
     0.45F,
     true,
     kCellPhoneTags,
     6,
     kCellPhoneShape,
     120.0F,
     "screen, processor, board, battery, shell, and antenna assembled into a working cell phone"},
};

bool AssemblyMaterialsMatch(const MaterialComposition& inputs, const ObjectAssemblyRule& rule) {
    for (std::size_t i = 0; i < rule.ingredientCount; ++i) {
        const ObjectAssemblyIngredient& ingredient = rule.ingredients[i];
        if (MaterialFraction(inputs, ingredient.material) < ingredient.minFraction) {
            return false;
        }
    }
    return true;
}

bool AssemblyContextMatches(const CraftingContext& context, const ObjectAssemblyRule& rule) {
    return context.process == CraftingProcess::Assemble && context.pressure >= rule.minPressure &&
           context.skill >= rule.minSkill && (!rule.requiresStation || context.stationActive);
}

float AssemblySpecificity(const ObjectAssemblyRule& rule) {
    float specificity = static_cast<float>(rule.ingredientCount) * 100.0F;
    for (std::size_t i = 0; i < rule.ingredientCount; ++i) {
        specificity += rule.ingredients[i].minFraction;
    }
    specificity += rule.minPressure + rule.minSkill;
    if (rule.requiresStation) specificity += 1.0F;
    return specificity;
}

MaterialComposition MakeAssemblyComposition(const ObjectAssemblyRule& rule, float durability) {
    MaterialComposition composition{};
    for (std::size_t i = 0; i < rule.ingredientCount; ++i) {
        const ObjectAssemblyIngredient& ingredient = rule.ingredients[i];
        MaterialLayer layer{ingredient.material, ingredient.part, DefaultMaterialProperties(ingredient.material),
                            Clamp01(ingredient.outputFraction)};
        layer.properties.durability = Clamp01(layer.properties.durability * durability);
        composition.layers.push_back(layer);
    }
    composition.durability = durability;
    return composition;
}

}  // namespace

const char* ToString(CraftingProcess process) {
    switch (process) {
        case CraftingProcess::Mix:
            return "mix";
        case CraftingProcess::Spin:
            return "spin";
        case CraftingProcess::Weave:
            return "weave";
        case CraftingProcess::Twist:
            return "twist";
        case CraftingProcess::Dry:
            return "dry";
        case CraftingProcess::Fire:
            return "fire";
        case CraftingProcess::Heat:
            return "heat";
        case CraftingProcess::Smelt:
            return "smelt";
        case CraftingProcess::Forge:
            return "forge";
        case CraftingProcess::Grind:
            return "grind";
        case CraftingProcess::Tan:
            return "tan";
        case CraftingProcess::Cut:
            return "cut";
        case CraftingProcess::Carve:
            return "carve";
        case CraftingProcess::Refine:
            return "refine";
        case CraftingProcess::Extrude:
            return "extrude";
        case CraftingProcess::Laminate:
            return "laminate";
        case CraftingProcess::Etch:
            return "etch";
        case CraftingProcess::Assemble:
            return "assemble";
        case CraftingProcess::Charge:
            return "charge";
        default:
            return "unknown";
    }
}

const char* ToString(CraftedObjectType type) {
    switch (type) {
        case CraftedObjectType::CellPhone:
            return "cell_phone";
        case CraftedObjectType::Unknown:
        default:
            return "unknown";
    }
}

MaterialComposition CombineCompositions(const std::vector<MaterialComposition>& inputs) {
    MaterialComposition combined{};
    for (const MaterialComposition& input : inputs) {
        for (const MaterialLayer& layer : input.layers) {
            combined.layers.push_back(layer);
        }
    }
    combined.durability = AverageDurability(combined);
    return combined;
}

bool CompositionHasMaterial(const MaterialComposition& composition, MaterialId material) {
    return MaterialFraction(composition, material) > 0.0F;
}

const CraftingRecipe* DefaultCraftingRecipes() { return kRecipes; }

std::size_t DefaultCraftingRecipeCount() { return sizeof(kRecipes) / sizeof(kRecipes[0]); }

const CraftingRecipe* FindCraftingRecipe(const MaterialComposition& inputs, const CraftingContext& context) {
    const CraftingRecipe* best = nullptr;
    float bestSpecificity = -1.0F;
    for (const CraftingRecipe& recipe : kRecipes) {
        if (RecipeMaterialsMatch(inputs, recipe) && RecipeContextMatches(context, recipe)) {
            const float specificity = RecipeSpecificity(recipe);
            if (best == nullptr || specificity > bestSpecificity) {
                best = &recipe;
                bestSpecificity = specificity;
            }
        }
    }
    return best;
}

CraftingResult CraftMaterials(const MaterialComposition& inputs, const CraftingContext& context) {
    CraftingResult result{};
    result.composition = inputs;
    if (inputs.layers.empty()) {
        result.message = "No materials supplied.";
        return result;
    }

    const CraftingRecipe* blockedByContext = nullptr;
    float blockedSpecificity = -1.0F;
    for (const CraftingRecipe& recipe : kRecipes) {
        if (RecipeMaterialsMatch(inputs, recipe) && context.process == recipe.process) {
            const float specificity = RecipeSpecificity(recipe);
            if (blockedByContext == nullptr || specificity > blockedSpecificity) {
                blockedByContext = &recipe;
                blockedSpecificity = specificity;
            }
        }
    }

    const CraftingRecipe* recipe = FindCraftingRecipe(inputs, context);
    if (recipe == nullptr) {
        result.message = blockedByContext != nullptr ? "Materials match a recipe, but the crafting context is insufficient."
                                                     : "No crafting recipe matches these materials and process.";
        return result;
    }

    result.composition = MakeComposition(recipe->result, "crafted", 1.0F);
    const float craftedDurability = Clamp01(AverageDurability(inputs) + recipe->durabilityBonus);
    result.composition.durability = craftedDurability;
    if (!result.composition.layers.empty()) {
        result.composition.layers.front().properties.durability = craftedDurability;
        result.composition.layers.front().properties.wetness =
            Clamp01(result.composition.layers.front().properties.wetness + recipe->wetnessDelta);
    }
    result.crafted = true;
    result.recipe = recipe;
    result.message = recipe->history != nullptr && recipe->history[0] != '\0' ? recipe->history : "Materials crafted.";
    return result;
}

CraftingResult CraftMaterials(const std::vector<MaterialComposition>& inputs, const CraftingContext& context) {
    return CraftMaterials(CombineCompositions(inputs), context);
}

const ObjectAssemblyRule* DefaultObjectAssemblyRules() { return kAssemblyRules; }

std::size_t DefaultObjectAssemblyRuleCount() { return sizeof(kAssemblyRules) / sizeof(kAssemblyRules[0]); }

const ObjectAssemblyRule* FindObjectAssemblyRule(const MaterialComposition& inputs, const CraftingContext& context) {
    const ObjectAssemblyRule* best = nullptr;
    float bestSpecificity = -1.0F;
    for (const ObjectAssemblyRule& rule : kAssemblyRules) {
        if (AssemblyMaterialsMatch(inputs, rule) && AssemblyContextMatches(context, rule)) {
            const float specificity = AssemblySpecificity(rule);
            if (best == nullptr || specificity > bestSpecificity) {
                best = &rule;
                bestSpecificity = specificity;
            }
        }
    }
    return best;
}

AssemblyResult AssembleObject(const MaterialComposition& inputs, const CraftingContext& context) {
    AssemblyResult result{};
    if (inputs.layers.empty()) {
        result.message = "No materials supplied.";
        return result;
    }

    const ObjectAssemblyRule* blockedByContext = nullptr;
    float blockedSpecificity = -1.0F;
    for (const ObjectAssemblyRule& rule : kAssemblyRules) {
        if (AssemblyMaterialsMatch(inputs, rule)) {
            const float specificity = AssemblySpecificity(rule);
            if (blockedByContext == nullptr || specificity > blockedSpecificity) {
                blockedByContext = &rule;
                blockedSpecificity = specificity;
            }
        }
    }

    const ObjectAssemblyRule* rule = FindObjectAssemblyRule(inputs, context);
    if (rule == nullptr) {
        result.message = blockedByContext != nullptr ? "Materials match an object assembly rule, but the crafting context is insufficient."
                                                     : "No object assembly rule matches these materials.";
        return result;
    }

    const float durability = Clamp01(AverageDurability(inputs));
    result.object.type = rule->result;
    result.object.displayName = rule->displayName;
    result.object.composition = MakeAssemblyComposition(*rule, durability);
    result.object.functionTags.assign(rule->functionTags, rule->functionTags + rule->functionTagCount);
    result.object.shape = rule->shape;
    result.object.durability = durability;
    result.object.value = rule->value * (0.5F + durability * 0.5F);
    result.object.historySummary = rule->history;
    result.assembled = true;
    result.rule = rule;
    result.message = rule->history != nullptr && rule->history[0] != '\0' ? rule->history : "Object assembled.";
    return result;
}

AssemblyResult AssembleObject(const std::vector<MaterialComposition>& inputs, const CraftingContext& context) {
    return AssembleObject(CombineCompositions(inputs), context);
}

}  // namespace sim
