#include "simulation/MaterialWorld.hpp"

#include <algorithm>
#include <utility>

namespace sim {
namespace {
float Clamp01(float value) { return std::clamp(value, 0.0F, 1.0F); }

const MaterialLayer* PrimaryLayer(const MaterialComposition& composition) {
    if (composition.layers.empty()) return nullptr;
    return &composition.layers.front();
}

MaterialLayer* FindLayer(MaterialComposition& composition, MaterialId id) {
    for (MaterialLayer& layer : composition.layers) {
        if (layer.id == id) return &layer;
    }
    return nullptr;
}

bool HasMaterial(const MaterialComposition& composition, MaterialId id) {
    for (const MaterialLayer& layer : composition.layers) {
        if (layer.id == id) return true;
    }
    return false;
}

float MaxProperty(const MaterialComposition& composition, float MaterialProperties::*member) {
    float result = 0.0F;
    for (const MaterialLayer& layer : composition.layers) {
        result = std::max(result, layer.properties.*member);
    }
    return result;
}

bool AnyLayer(const MaterialComposition& composition, bool (*predicate)(const MaterialLayer&)) {
    for (const MaterialLayer& layer : composition.layers) {
        if (predicate(layer)) return true;
    }
    return false;
}

void PushAffordance(std::vector<AffordanceResult>& results,
                    VerbType verb,
                    bool allowed,
                    const char* reason,
                    float confidence) {
    results.push_back(AffordanceResult{verb, allowed, reason, allowed ? Clamp01(confidence) : 0.0F});
}

}  // namespace

const char* ToString(MaterialId id) {
    switch (id) {
        case MaterialId::Glass:
            return "glass";
        case MaterialId::OakWood:
            return "oak_wood";
        case MaterialId::OakPlank:
            return "oak_plank";
        case MaterialId::WoodShaving:
            return "wood_shaving";
        case MaterialId::Iron:
            return "iron";
        case MaterialId::IronOre:
            return "iron_ore";
        case MaterialId::BloomIron:
            return "bloom_iron";
        case MaterialId::Steel:
            return "steel";
        case MaterialId::CopperOre:
            return "copper_ore";
        case MaterialId::CopperIngot:
            return "copper_ingot";
        case MaterialId::CopperWire:
            return "copper_wire";
        case MaterialId::TinOre:
            return "tin_ore";
        case MaterialId::TinIngot:
            return "tin_ingot";
        case MaterialId::BronzeIngot:
            return "bronze_ingot";
        case MaterialId::Water:
            return "water";
        case MaterialId::EnergyField:
            return "energy_field";
        case MaterialId::Stone:
            return "stone";
        case MaterialId::Granite:
            return "granite";
        case MaterialId::Flint:
            return "flint";
        case MaterialId::Sand:
            return "sand";
        case MaterialId::Silica:
            return "silica";
        case MaterialId::Silicon:
            return "silicon";
        case MaterialId::SiliconWafer:
            return "silicon_wafer";
        case MaterialId::SodaAsh:
            return "soda_ash";
        case MaterialId::Limestone:
            return "limestone";
        case MaterialId::Quicklime:
            return "quicklime";
        case MaterialId::Ash:
            return "ash";
        case MaterialId::Charcoal:
            return "charcoal";
        case MaterialId::Coal:
            return "coal";
        case MaterialId::Graphite:
            return "graphite";
        case MaterialId::Clay:
            return "clay";
        case MaterialId::WetClay:
            return "wet_clay";
        case MaterialId::DriedClay:
            return "dried_clay";
        case MaterialId::FiredCeramic:
            return "fired_ceramic";
        case MaterialId::ClaySlip:
            return "clay_slip";
        case MaterialId::CottonFiber:
            return "cotton_fiber";
        case MaterialId::CottonThread:
            return "cotton_thread";
        case MaterialId::WovenFabric:
            return "woven_fabric";
        case MaterialId::FlaxFiber:
            return "flax_fiber";
        case MaterialId::LinenThread:
            return "linen_thread";
        case MaterialId::LinenFabric:
            return "linen_fabric";
        case MaterialId::WoolFiber:
            return "wool_fiber";
        case MaterialId::WoolThread:
            return "wool_thread";
        case MaterialId::WoolFabric:
            return "wool_fabric";
        case MaterialId::PlantFiber:
            return "plant_fiber";
        case MaterialId::Rope:
            return "rope";
        case MaterialId::RawHide:
            return "raw_hide";
        case MaterialId::Leather:
            return "leather";
        case MaterialId::Tallow:
            return "tallow";
        case MaterialId::Beeswax:
            return "beeswax";
        case MaterialId::Resin:
            return "resin";
        case MaterialId::HideGlue:
            return "hide_glue";
        case MaterialId::Pitch:
            return "pitch";
        case MaterialId::PlasticPellet:
            return "plastic_pellet";
        case MaterialId::PlasticSheet:
            return "plastic_sheet";
        case MaterialId::Rubber:
            return "rubber";
        case MaterialId::TemperedGlass:
            return "tempered_glass";
        case MaterialId::CircuitBoard:
            return "circuit_board";
        case MaterialId::Microchip:
            return "microchip";
        case MaterialId::LithiumOre:
            return "lithium_ore";
        case MaterialId::Lithium:
            return "lithium";
        case MaterialId::BatteryCell:
            return "battery_cell";
        case MaterialId::ScreenPanel:
            return "screen_panel";
        case MaterialId::Grain:
            return "grain";
        case MaterialId::Flour:
            return "flour";
        case MaterialId::Dough:
            return "dough";
        case MaterialId::Bread:
            return "bread";
        case MaterialId::HerbBundle:
            return "herb_bundle";
        case MaterialId::MedicinalPaste:
            return "medicinal_paste";
        case MaterialId::VegetableMatter:
            return "vegetable_matter";
        case MaterialId::Compost:
            return "compost";
        case MaterialId::Soil:
            return "soil";
        case MaterialId::FertileSoil:
            return "fertile_soil";
        case MaterialId::Unknown:
        default:
            return "unknown";
    }
}

const char* ToString(VerbType verb) {
    switch (verb) {
        case VerbType::Inspect:
            return "inspect";
        case VerbType::Grab:
            return "grab";
        case VerbType::Drop:
            return "drop";
        case VerbType::Cut:
            return "cut";
        case VerbType::Strike:
            return "strike";
        case VerbType::Wet:
            return "wet";
        case VerbType::Dry:
            return "dry";
        case VerbType::Heat:
            return "heat";
        case VerbType::Cool:
            return "cool";
        case VerbType::Attach:
            return "attach";
        case VerbType::Detach:
            return "detach";
        case VerbType::Repair:
            return "repair";
        case VerbType::Break:
            return "break";
        default:
            return "unknown";
    }
}

const char* ToString(FunctionTag tag) {
    switch (tag) {
        case FunctionTag::Container:
            return "container";
        case FunctionTag::Vessel:
            return "vessel";
        case FunctionTag::Fuel:
            return "fuel";
        case FunctionTag::Support:
            return "support";
        case FunctionTag::SharpEdge:
            return "sharp_edge";
        case FunctionTag::Wearable:
            return "wearable";
        case FunctionTag::Tool:
            return "tool";
        case FunctionTag::Fragile:
            return "fragile";
        case FunctionTag::Electronic:
            return "electronic";
        case FunctionTag::Powered:
            return "powered";
        case FunctionTag::Communication:
            return "communication";
        case FunctionTag::Computing:
            return "computing";
        default:
            return "unknown";
    }
}

MaterialProperties DefaultMaterialProperties(MaterialId id) {
    switch (id) {
        case MaterialId::Glass:
            return MaterialProperties{2500.0F, 0.62F, 0.92F, 0.02F, 0.00F, 0.00F, 0.00F, 520.0F, 0.72F, 2.2F};
        case MaterialId::OakWood:
            return MaterialProperties{740.0F, 0.54F, 0.24F, 0.18F, 0.34F, 0.72F, 0.08F, 240.0F, 0.86F, 1.6F};
        case MaterialId::OakPlank:
            return MaterialProperties{690.0F, 0.50F, 0.18F, 0.22F, 0.30F, 0.70F, 0.06F, 240.0F, 0.82F, 2.0F};
        case MaterialId::WoodShaving:
            return MaterialProperties{220.0F, 0.10F, 0.08F, 0.54F, 0.42F, 0.92F, 0.04F, 190.0F, 0.32F, 0.4F};
        case MaterialId::Iron:
            return MaterialProperties{7870.0F, 0.86F, 0.18F, 0.08F, 0.00F, 0.00F, 0.00F, 1500.0F, 0.94F, 3.0F};
        case MaterialId::IronOre:
            return MaterialProperties{5200.0F, 0.68F, 0.38F, 0.04F, 0.02F, 0.00F, 0.02F, 1200.0F, 0.72F, 1.8F};
        case MaterialId::BloomIron:
            return MaterialProperties{6500.0F, 0.72F, 0.28F, 0.10F, 0.00F, 0.00F, 0.00F, 1450.0F, 0.80F, 2.5F};
        case MaterialId::Steel:
            return MaterialProperties{7850.0F, 0.94F, 0.14F, 0.12F, 0.00F, 0.00F, 0.00F, 1510.0F, 0.98F, 5.0F};
        case MaterialId::CopperOre:
            return MaterialProperties{4300.0F, 0.54F, 0.34F, 0.05F, 0.02F, 0.00F, 0.02F, 1080.0F, 0.68F, 1.7F};
        case MaterialId::CopperIngot:
            return MaterialProperties{8960.0F, 0.62F, 0.10F, 0.18F, 0.00F, 0.00F, 0.00F, 1085.0F, 0.86F, 3.3F};
        case MaterialId::CopperWire:
            return MaterialProperties{8900.0F, 0.44F, 0.08F, 0.42F, 0.00F, 0.00F, 0.00F, 1050.0F, 0.76F, 4.0F};
        case MaterialId::TinOre:
            return MaterialProperties{3600.0F, 0.42F, 0.30F, 0.06F, 0.02F, 0.00F, 0.02F, 900.0F, 0.62F, 1.6F};
        case MaterialId::TinIngot:
            return MaterialProperties{7310.0F, 0.32F, 0.08F, 0.22F, 0.00F, 0.00F, 0.00F, 232.0F, 0.72F, 2.7F};
        case MaterialId::BronzeIngot:
            return MaterialProperties{8800.0F, 0.78F, 0.12F, 0.14F, 0.00F, 0.00F, 0.00F, 950.0F, 0.90F, 4.1F};
        case MaterialId::Water:
            return MaterialProperties{1000.0F, 0.00F, 0.00F, 1.00F, 1.00F, 0.00F, 1.00F, 100.0F, 0.25F, 0.4F};
        case MaterialId::EnergyField:
            return MaterialProperties{10.0F, 0.10F, 0.05F, 0.95F, 0.00F, 0.00F, 0.00F, 10000.0F, 0.55F, 4.0F};
        case MaterialId::Stone:
            return MaterialProperties{2600.0F, 0.72F, 0.58F, 0.01F, 0.04F, 0.00F, 0.02F, 900.0F, 0.88F, 1.1F};
        case MaterialId::Granite:
            return MaterialProperties{2750.0F, 0.82F, 0.50F, 0.01F, 0.02F, 0.00F, 0.01F, 1000.0F, 0.94F, 1.8F};
        case MaterialId::Flint:
            return MaterialProperties{2650.0F, 0.88F, 0.78F, 0.01F, 0.01F, 0.00F, 0.00F, 900.0F, 0.80F, 1.6F};
        case MaterialId::Sand:
            return MaterialProperties{1600.0F, 0.38F, 0.12F, 0.70F, 0.10F, 0.00F, 0.02F, 1700.0F, 0.35F, 0.5F};
        case MaterialId::Silica:
            return MaterialProperties{2200.0F, 0.58F, 0.34F, 0.04F, 0.02F, 0.00F, 0.00F, 1700.0F, 0.70F, 1.2F};
        case MaterialId::Silicon:
            return MaterialProperties{2330.0F, 0.74F, 0.44F, 0.04F, 0.00F, 0.00F, 0.00F, 1410.0F, 0.72F, 5.6F};
        case MaterialId::SiliconWafer:
            return MaterialProperties{2325.0F, 0.68F, 0.58F, 0.03F, 0.00F, 0.00F, 0.00F, 1350.0F, 0.62F, 12.0F};
        case MaterialId::SodaAsh:
            return MaterialProperties{2540.0F, 0.18F, 0.12F, 0.40F, 0.18F, 0.00F, 0.03F, 850.0F, 0.42F, 0.9F};
        case MaterialId::Limestone:
            return MaterialProperties{2500.0F, 0.48F, 0.38F, 0.02F, 0.06F, 0.00F, 0.02F, 825.0F, 0.64F, 0.9F};
        case MaterialId::Quicklime:
            return MaterialProperties{3340.0F, 0.36F, 0.28F, 0.05F, 0.82F, 0.00F, 0.00F, 900.0F, 0.52F, 1.3F};
        case MaterialId::Ash:
            return MaterialProperties{700.0F, 0.04F, 0.06F, 0.66F, 0.42F, 0.05F, 0.02F, 600.0F, 0.18F, 0.3F};
        case MaterialId::Charcoal:
            return MaterialProperties{210.0F, 0.18F, 0.36F, 0.08F, 0.18F, 0.98F, 0.01F, 900.0F, 0.44F, 1.1F};
        case MaterialId::Coal:
            return MaterialProperties{1350.0F, 0.42F, 0.46F, 0.02F, 0.04F, 0.86F, 0.01F, 1000.0F, 0.64F, 1.3F};
        case MaterialId::Graphite:
            return MaterialProperties{2260.0F, 0.18F, 0.08F, 0.34F, 0.02F, 0.20F, 0.01F, 3650.0F, 0.70F, 2.8F};
        case MaterialId::Clay:
            return MaterialProperties{1700.0F, 0.32F, 0.48F, 0.28F, 0.62F, 0.00F, 0.18F, 1050.0F, 0.68F, 1.0F};
        case MaterialId::WetClay:
            return MaterialProperties{1600.0F, 0.12F, 0.22F, 0.74F, 0.82F, 0.00F, 0.72F, 1050.0F, 0.52F, 1.1F};
        case MaterialId::DriedClay:
            return MaterialProperties{1800.0F, 0.44F, 0.64F, 0.08F, 0.20F, 0.00F, 0.02F, 900.0F, 0.62F, 1.3F};
        case MaterialId::FiredCeramic:
            return MaterialProperties{2300.0F, 0.66F, 0.86F, 0.03F, 0.03F, 0.00F, 0.00F, 1100.0F, 0.82F, 2.6F};
        case MaterialId::ClaySlip:
            return MaterialProperties{1450.0F, 0.05F, 0.10F, 0.92F, 0.88F, 0.00F, 0.84F, 1050.0F, 0.30F, 0.8F};
        case MaterialId::CottonFiber:
            return MaterialProperties{1540.0F, 0.08F, 0.08F, 0.88F, 0.76F, 0.68F, 0.10F, 210.0F, 0.42F, 0.7F};
        case MaterialId::CottonThread:
            return MaterialProperties{1500.0F, 0.10F, 0.08F, 0.82F, 0.72F, 0.64F, 0.08F, 210.0F, 0.58F, 1.0F};
        case MaterialId::WovenFabric:
            return MaterialProperties{320.0F, 0.09F, 0.10F, 0.86F, 0.70F, 0.66F, 0.06F, 210.0F, 0.64F, 1.4F};
        case MaterialId::FlaxFiber:
            return MaterialProperties{1500.0F, 0.12F, 0.08F, 0.78F, 0.64F, 0.56F, 0.08F, 220.0F, 0.48F, 0.8F};
        case MaterialId::LinenThread:
            return MaterialProperties{1500.0F, 0.16F, 0.08F, 0.74F, 0.58F, 0.52F, 0.06F, 220.0F, 0.66F, 1.2F};
        case MaterialId::LinenFabric:
            return MaterialProperties{300.0F, 0.14F, 0.10F, 0.80F, 0.56F, 0.50F, 0.04F, 220.0F, 0.72F, 1.8F};
        case MaterialId::WoolFiber:
            return MaterialProperties{1310.0F, 0.06F, 0.06F, 0.92F, 0.86F, 0.42F, 0.12F, 190.0F, 0.46F, 0.9F};
        case MaterialId::WoolThread:
            return MaterialProperties{1280.0F, 0.08F, 0.06F, 0.88F, 0.82F, 0.38F, 0.10F, 190.0F, 0.60F, 1.2F};
        case MaterialId::WoolFabric:
            return MaterialProperties{260.0F, 0.08F, 0.08F, 0.90F, 0.80F, 0.36F, 0.08F, 190.0F, 0.68F, 1.9F};
        case MaterialId::PlantFiber:
            return MaterialProperties{900.0F, 0.10F, 0.08F, 0.76F, 0.58F, 0.72F, 0.08F, 210.0F, 0.38F, 0.5F};
        case MaterialId::Rope:
            return MaterialProperties{620.0F, 0.18F, 0.10F, 0.70F, 0.50F, 0.66F, 0.05F, 210.0F, 0.74F, 1.5F};
        case MaterialId::RawHide:
            return MaterialProperties{960.0F, 0.14F, 0.12F, 0.72F, 0.58F, 0.26F, 0.22F, 180.0F, 0.42F, 0.9F};
        case MaterialId::Leather:
            return MaterialProperties{860.0F, 0.34F, 0.12F, 0.62F, 0.28F, 0.28F, 0.04F, 210.0F, 0.82F, 2.4F};
        case MaterialId::Tallow:
            return MaterialProperties{940.0F, 0.02F, 0.02F, 0.74F, 0.02F, 0.82F, 0.00F, 70.0F, 0.22F, 0.8F};
        case MaterialId::Beeswax:
            return MaterialProperties{960.0F, 0.05F, 0.04F, 0.56F, 0.02F, 0.78F, 0.00F, 65.0F, 0.42F, 1.6F};
        case MaterialId::Resin:
            return MaterialProperties{1080.0F, 0.18F, 0.18F, 0.32F, 0.01F, 0.82F, 0.00F, 160.0F, 0.50F, 1.4F};
        case MaterialId::HideGlue:
            return MaterialProperties{1250.0F, 0.08F, 0.06F, 0.68F, 0.40F, 0.18F, 0.12F, 120.0F, 0.54F, 1.5F};
        case MaterialId::Pitch:
            return MaterialProperties{1100.0F, 0.22F, 0.18F, 0.30F, 0.02F, 0.88F, 0.00F, 220.0F, 0.64F, 1.7F};
        case MaterialId::PlasticPellet:
            return MaterialProperties{940.0F, 0.28F, 0.08F, 0.46F, 0.01F, 0.48F, 0.00F, 160.0F, 0.58F, 2.2F};
        case MaterialId::PlasticSheet:
            return MaterialProperties{960.0F, 0.36F, 0.10F, 0.50F, 0.01F, 0.42F, 0.00F, 165.0F, 0.68F, 3.5F};
        case MaterialId::Rubber:
            return MaterialProperties{1100.0F, 0.18F, 0.02F, 0.86F, 0.02F, 0.58F, 0.00F, 180.0F, 0.62F, 2.6F};
        case MaterialId::TemperedGlass:
            return MaterialProperties{2520.0F, 0.72F, 0.70F, 0.03F, 0.00F, 0.00F, 0.00F, 560.0F, 0.84F, 5.2F};
        case MaterialId::CircuitBoard:
            return MaterialProperties{1850.0F, 0.48F, 0.28F, 0.14F, 0.01F, 0.24F, 0.00F, 220.0F, 0.70F, 14.0F};
        case MaterialId::Microchip:
            return MaterialProperties{2400.0F, 0.64F, 0.46F, 0.04F, 0.00F, 0.00F, 0.00F, 260.0F, 0.64F, 28.0F};
        case MaterialId::LithiumOre:
            return MaterialProperties{2500.0F, 0.32F, 0.22F, 0.05F, 0.02F, 0.00F, 0.02F, 900.0F, 0.54F, 2.6F};
        case MaterialId::Lithium:
            return MaterialProperties{535.0F, 0.20F, 0.06F, 0.20F, 0.00F, 0.36F, 0.00F, 180.0F, 0.50F, 8.0F};
        case MaterialId::BatteryCell:
            return MaterialProperties{2100.0F, 0.34F, 0.30F, 0.16F, 0.00F, 0.30F, 0.00F, 90.0F, 0.66F, 18.0F};
        case MaterialId::ScreenPanel:
            return MaterialProperties{2450.0F, 0.62F, 0.62F, 0.05F, 0.00F, 0.00F, 0.00F, 120.0F, 0.68F, 22.0F};
        case MaterialId::Grain:
            return MaterialProperties{780.0F, 0.18F, 0.12F, 0.34F, 0.34F, 0.48F, 0.08F, 170.0F, 0.42F, 0.8F};
        case MaterialId::Flour:
            return MaterialProperties{590.0F, 0.02F, 0.04F, 0.80F, 0.72F, 0.42F, 0.06F, 170.0F, 0.26F, 0.7F};
        case MaterialId::Dough:
            return MaterialProperties{1100.0F, 0.04F, 0.04F, 0.88F, 0.78F, 0.26F, 0.38F, 210.0F, 0.38F, 1.0F};
        case MaterialId::Bread:
            return MaterialProperties{300.0F, 0.08F, 0.16F, 0.48F, 0.36F, 0.34F, 0.08F, 180.0F, 0.48F, 1.4F};
        case MaterialId::HerbBundle:
            return MaterialProperties{240.0F, 0.04F, 0.12F, 0.58F, 0.48F, 0.54F, 0.10F, 120.0F, 0.28F, 1.2F};
        case MaterialId::MedicinalPaste:
            return MaterialProperties{980.0F, 0.02F, 0.02F, 0.82F, 0.72F, 0.08F, 0.46F, 100.0F, 0.36F, 2.2F};
        case MaterialId::VegetableMatter:
            return MaterialProperties{620.0F, 0.04F, 0.08F, 0.70F, 0.72F, 0.58F, 0.30F, 110.0F, 0.26F, 0.4F};
        case MaterialId::Compost:
            return MaterialProperties{700.0F, 0.04F, 0.06F, 0.72F, 0.78F, 0.32F, 0.42F, 90.0F, 0.34F, 0.6F};
        case MaterialId::Soil:
            return MaterialProperties{1300.0F, 0.18F, 0.10F, 0.46F, 0.48F, 0.10F, 0.18F, 600.0F, 0.56F, 0.5F};
        case MaterialId::FertileSoil:
            return MaterialProperties{1150.0F, 0.16F, 0.08F, 0.52F, 0.58F, 0.18F, 0.22F, 600.0F, 0.62F, 1.1F};
        case MaterialId::Unknown:
        default:
            return MaterialProperties{};
    }
}

MaterialComposition MakeComposition(MaterialId id, std::string part, float fraction) {
    MaterialComposition composition{};
    composition.layers.push_back(MaterialLayer{id, std::move(part), DefaultMaterialProperties(id), Clamp01(fraction)});
    composition.durability = composition.layers.front().properties.durability;
    return composition;
}

bool SupportsVerb(const ToolProfile& tool, VerbType verb) {
    return std::find(tool.verbs.begin(), tool.verbs.end(), verb) != tool.verbs.end();
}

bool HasFunctionTag(const std::vector<FunctionTag>& tags, FunctionTag tag) {
    return std::find(tags.begin(), tags.end(), tag) != tags.end();
}

std::vector<AffordanceResult> ScanAffordances(const AffordanceQuery& query) {
    std::vector<AffordanceResult> results{};
    const MaterialLayer* primary = PrimaryLayer(query.composition);
    if (primary == nullptr) {
        PushAffordance(results, VerbType::Inspect, false, "No material composition is attached.", 0.0F);
        return results;
    }

    const MaterialProperties& material = primary->properties;
    PushAffordance(results, VerbType::Inspect, query.focused || query.distanceMeters <= 4.0F,
                   "Object can expose material and function details.", 0.95F);
    PushAffordance(results, VerbType::Grab, SupportsVerb(query.heldTool, VerbType::Grab) && query.distanceMeters <= 2.5F,
                   "Object is close enough for hand interaction.", 0.85F);
    PushAffordance(results, VerbType::Drop, SupportsVerb(query.heldTool, VerbType::Drop) && query.held,
                   "Held object can be released.", 0.9F);

    const bool cutAllowed = SupportsVerb(query.heldTool, VerbType::Cut) &&
                            query.heldTool.sharpness >= std::max(0.2F, material.hardness * 0.95F);
    PushAffordance(results, VerbType::Cut, cutAllowed, "Sharp tools can cut materials softer than their edge.", 0.7F);

    const bool strikeAllowed = SupportsVerb(query.heldTool, VerbType::Strike) && query.heldTool.strength >= 0.2F;
    PushAffordance(results, VerbType::Strike, strikeAllowed, "Impact tools can transfer force into the material.", 0.7F);

    const bool wetAllowed = SupportsVerb(query.heldTool, VerbType::Wet) && query.heldTool.water >= 0.1F &&
                            material.absorbency > 0.05F && material.wetness < 0.98F;
    PushAffordance(results, VerbType::Wet, wetAllowed, "Water can enter absorbent or plastic materials.", 0.75F);

    const bool dryAllowed = SupportsVerb(query.heldTool, VerbType::Dry) && material.wetness > 0.05F &&
                            (query.heldTool.heatC >= 80.0F || query.stationActive);
    PushAffordance(results, VerbType::Dry, dryAllowed, "Heat or a crafting station can remove moisture.", 0.7F);

    const bool heatAllowed = SupportsVerb(query.heldTool, VerbType::Heat) && query.heldTool.heatC > 80.0F &&
                             query.heldTool.heatC <= material.heatToleranceC + 150.0F;
    PushAffordance(results, VerbType::Heat, heatAllowed, "Heat can transform materials within their tolerance band.", 0.65F);

    const bool coolAllowed = SupportsVerb(query.heldTool, VerbType::Cool) && query.heldTool.heatC < 5.0F;
    PushAffordance(results, VerbType::Cool, coolAllowed, "Cold tools or environments can lower material temperature.", 0.55F);

    PushAffordance(results, VerbType::Attach, SupportsVerb(query.heldTool, VerbType::Attach) && query.heldTool.precision > 0.25F,
                   "Precise tools can join compatible parts.", 0.6F);
    PushAffordance(results, VerbType::Detach, SupportsVerb(query.heldTool, VerbType::Detach) && query.heldTool.precision > 0.2F,
                   "Precise tools can separate joined parts.", 0.6F);
    PushAffordance(results, VerbType::Repair, SupportsVerb(query.heldTool, VerbType::Repair) &&
                                         query.composition.durability < 0.95F && query.heldTool.precision > 0.3F,
                   "Repair is available when durability has been lost.", 0.65F);

    const bool breakAllowed = SupportsVerb(query.heldTool, VerbType::Break) &&
                              (material.brittleness > 0.55F || query.composition.durability < 0.35F) &&
                              query.heldTool.strength > query.composition.durability * 0.45F;
    PushAffordance(results, VerbType::Break, breakAllowed, "Brittle or damaged materials can be broken by force.", 0.8F);
    return results;
}

TransformationResult ApplyTransformation(const MaterialComposition& composition,
                                          const ToolProfile& tool,
                                          const TransformationRule& rule) {
    TransformationResult result{};
    result.composition = composition;
    if (!SupportsVerb(tool, rule.verb)) {
        result.message = "Tool does not support requested verb.";
        return result;
    }
    if (!HasMaterial(composition, rule.source)) {
        result.message = "Material rule source does not match composition.";
        return result;
    }
    if (tool.strength < rule.minStrength || tool.sharpness < rule.minSharpness || tool.heatC < rule.minHeatC ||
        tool.water < rule.minWater) {
        result.message = "Tool does not meet transformation conditions.";
        return result;
    }

    MaterialLayer* layer = FindLayer(result.composition, rule.source);
    if (layer == nullptr) {
        result.message = "Material layer disappeared during transformation.";
        return result;
    }

    if (rule.result != MaterialId::Unknown) {
        layer->id = rule.result;
        layer->properties = DefaultMaterialProperties(rule.result);
    }
    layer->properties.durability = Clamp01(layer->properties.durability + rule.durabilityDelta);
    layer->properties.wetness = Clamp01(layer->properties.wetness + rule.wetnessDelta);
    result.composition.durability = Clamp01(result.composition.durability + rule.durabilityDelta);
    result.changed = true;
    result.message = rule.history != nullptr && rule.history[0] != '\0' ? rule.history : "Material transformed.";
    return result;
}

std::vector<FunctionTag> ClassifyFunctions(const MaterialComposition& composition, const ShapeHints& shape) {
    std::vector<FunctionTag> tags{};
    const float hardness = MaxProperty(composition, &MaterialProperties::hardness);
    const float brittleness = MaxProperty(composition, &MaterialProperties::brittleness);
    const float flexibility = MaxProperty(composition, &MaterialProperties::flexibility);
    const float flammability = MaxProperty(composition, &MaterialProperties::flammability);

    if (shape.enclosedVolume && shape.openTop && !shape.leaks && shape.volumeLiters > 0.0F) {
        tags.push_back(FunctionTag::Container);
        if (shape.stableBase && composition.durability > 0.35F) {
            tags.push_back(FunctionTag::Vessel);
        }
    }
    if (flammability >= 0.5F) {
        tags.push_back(FunctionTag::Fuel);
    }
    if (shape.supportSurface && shape.supportAreaM2 > 0.05F && composition.durability > 0.4F) {
        tags.push_back(FunctionTag::Support);
    }
    if (shape.thinEdge && hardness >= 0.35F && shape.edgeThicknessMeters <= 0.01F) {
        tags.push_back(FunctionTag::SharpEdge);
    }
    if (shape.flexibleCoverage && shape.seamOpenings && flexibility >= 0.55F) {
        tags.push_back(FunctionTag::Wearable);
    }
    if (shape.handle && (HasFunctionTag(tags, FunctionTag::SharpEdge) || hardness >= 0.5F)) {
        tags.push_back(FunctionTag::Tool);
    }
    if (HasMaterial(composition, MaterialId::CircuitBoard) || HasMaterial(composition, MaterialId::Microchip) ||
        HasMaterial(composition, MaterialId::ScreenPanel)) {
        tags.push_back(FunctionTag::Electronic);
        tags.push_back(FunctionTag::Computing);
        if (shape.handle && !HasFunctionTag(tags, FunctionTag::Tool)) {
            tags.push_back(FunctionTag::Tool);
        }
    }
    if (HasMaterial(composition, MaterialId::BatteryCell) || HasMaterial(composition, MaterialId::EnergyField)) {
        tags.push_back(FunctionTag::Powered);
    }
    if (brittleness >= 0.7F || composition.durability < 0.3F ||
        AnyLayer(composition, [](const MaterialLayer& layer) { return layer.properties.durability < 0.3F; })) {
        tags.push_back(FunctionTag::Fragile);
    }
    return tags;
}

SimulationDepth ResolveAttentionDepth(const AttentionRequest& request) {
    if (request.detailedCraftingMode && request.microRequested) return SimulationDepth::Micro;
    if (request.detailedCraftingMode) return SimulationDepth::Material;
    if (request.touched || request.gameplayImportant) return SimulationDepth::Component;
    if (request.lookedAt || request.closeEnough) return SimulationDepth::Object;
    return SimulationDepth::Abstract;
}

SimulationSnapshot CollapseToSnapshot(const ExpandedSimulationState& state,
                                      std::string historySummary,
                                      std::string proceduralShapeHint) {
    SimulationSnapshot snapshot{};
    snapshot.depth = state.depth == SimulationDepth::Micro ? SimulationDepth::Material : state.depth;
    snapshot.composition = state.composition;
    snapshot.functionTags = state.functionTags;
    snapshot.shape = state.shape;
    snapshot.durability = state.composition.durability;
    snapshot.historySummary = std::move(historySummary);
    snapshot.proceduralShapeHint = std::move(proceduralShapeHint);
    snapshot.retainsMicroDetail = false;
    return snapshot;
}

ExpandedSimulationState ExpandSnapshot(const SimulationSnapshot& snapshot, SimulationDepth requestedDepth) {
    ExpandedSimulationState state{};
    state.depth = requestedDepth;
    if (requestedDepth == SimulationDepth::Micro && !snapshot.retainsMicroDetail) {
        state.depth = SimulationDepth::Material;
    }
    state.composition = snapshot.composition;
    state.functionTags = snapshot.functionTags;
    state.shape = snapshot.shape;
    return state;
}

}  // namespace sim
