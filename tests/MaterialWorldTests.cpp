#include "simulation/LegacyMaterialBridge.hpp"
#include "simulation/MaterialCrafting.hpp"
#include "simulation/MaterialWorld.hpp"

#include <cmath>
#include <iostream>
#include <string>

namespace {
int Fail(const char* message) {
    std::cerr << "[FAIL] " << message << "\n";
    return 1;
}

bool NearlyEqual(float a, float b, float eps = 1e-4F) { return std::fabs(a - b) < eps; }

bool HasAllowed(const std::vector<sim::AffordanceResult>& results, sim::VerbType verb) {
    for (const sim::AffordanceResult& result : results) {
        if (result.verb == verb && result.allowed) return true;
    }
    return false;
}

bool HasLayerPart(const sim::MaterialComposition& composition, sim::MaterialId material, const std::string& part) {
    for (const sim::MaterialLayer& layer : composition.layers) {
        if (layer.id == material && layer.part == part) return true;
    }
    return false;
}

sim::MaterialId CraftedId(const sim::CraftingResult& result) {
    if (!result.crafted || result.composition.layers.empty()) return sim::MaterialId::Unknown;
    return result.composition.layers.front().id;
}
}  // namespace

int main() {
    {
        const sim::MaterialComposition glass = sim::CompositionFromLegacyMaterial(MaterialType::Glass);
        const sim::MaterialComposition wood = sim::CompositionFromLegacyMaterial(MaterialType::Wood);
        const sim::MaterialComposition metal = sim::CompositionFromLegacyMaterial(MaterialType::Metal);
        const sim::MaterialComposition water = sim::CompositionFromLegacyMaterial(MaterialType::Water);
        const sim::MaterialComposition energy = sim::CompositionFromLegacyMaterial(MaterialType::EnergyField);
        if (glass.layers.empty() || glass.layers[0].id != sim::MaterialId::Glass) return Fail("legacy glass maps");
        if (wood.layers.empty() || wood.layers[0].id != sim::MaterialId::OakWood) return Fail("legacy wood maps");
        if (metal.layers.empty() || metal.layers[0].id != sim::MaterialId::Iron) return Fail("legacy metal maps");
        if (water.layers.empty() || water.layers[0].properties.wetness < 0.95F) return Fail("legacy water wetness");
        if (energy.layers.empty() || energy.layers[0].id != sim::MaterialId::EnergyField) return Fail("legacy energy maps");
        if (!(wood.layers[0].properties.flammability > metal.layers[0].properties.flammability))
            return Fail("material defaults distinguish flammability");
        if (!(metal.layers[0].properties.densityKgPerM3 > glass.layers[0].properties.densityKgPerM3))
            return Fail("material defaults distinguish density");
    }

    {
        sim::ToolProfile knife{"knife", {sim::VerbType::Inspect, sim::VerbType::Grab, sim::VerbType::Cut}, 0.35F,
                               0.74F, 20.0F, 0.0F, 0.55F};
        sim::AffordanceQuery query{};
        query.composition = sim::MakeComposition(sim::MaterialId::OakWood);
        query.heldTool = knife;
        query.distanceMeters = 1.1F;
        query.focused = true;
        if (!HasAllowed(sim::ScanAffordances(query), sim::VerbType::Cut)) return Fail("knife cuts wood affordance");

        sim::ToolProfile sponge{"wet_sponge", {sim::VerbType::Wet}, 0.1F, 0.0F, 20.0F, 1.0F, 0.2F};
        query = {};
        query.composition = sim::MakeComposition(sim::MaterialId::WovenFabric);
        query.heldTool = sponge;
        query.distanceMeters = 0.5F;
        if (!HasAllowed(sim::ScanAffordances(query), sim::VerbType::Wet)) return Fail("sponge wets fabric affordance");

        sim::ToolProfile hammer{"hammer", {sim::VerbType::Strike, sim::VerbType::Break}, 0.95F, 0.0F, 20.0F, 0.0F,
                                0.1F};
        query = {};
        query.composition = sim::MakeComposition(sim::MaterialId::Glass);
        query.heldTool = hammer;
        query.distanceMeters = 1.0F;
        const auto glassAffordances = sim::ScanAffordances(query);
        if (!HasAllowed(glassAffordances, sim::VerbType::Strike)) return Fail("hammer strikes glass affordance");
        if (!HasAllowed(glassAffordances, sim::VerbType::Break)) return Fail("hammer breaks brittle glass affordance");

        sim::ToolProfile kiln{"kiln", {sim::VerbType::Dry, sim::VerbType::Heat}, 0.0F, 0.0F, 930.0F, 0.0F, 0.0F};
        query = {};
        query.composition = sim::MakeComposition(sim::MaterialId::WetClay);
        query.heldTool = kiln;
        query.stationActive = true;
        if (!HasAllowed(sim::ScanAffordances(query), sim::VerbType::Dry)) return Fail("kiln dries wet clay affordance");
        if (!HasAllowed(sim::ScanAffordances(query), sim::VerbType::Heat)) return Fail("kiln heats wet clay affordance");
    }

    {
        const sim::ToolProfile kiln{"kiln", {sim::VerbType::Dry, sim::VerbType::Heat}, 0.0F, 0.0F, 930.0F, 0.0F,
                                    0.0F};
        const sim::ToolProfile warmOven{"warm_oven", {sim::VerbType::Heat}, 0.0F, 0.0F, 120.0F, 0.0F, 0.0F};
        const sim::TransformationRule fireClay{sim::VerbType::Heat, sim::MaterialId::WetClay,
                                               sim::MaterialId::FiredCeramic, 0.0F, 0.0F, 850.0F, 0.0F, 0.18F,
                                               -1.0F, "wet clay fired into ceramic"};
        const sim::TransformationResult failed = sim::ApplyTransformation(sim::MakeComposition(sim::MaterialId::WetClay),
                                                                          warmOven, fireClay);
        if (failed.changed) return Fail("warm oven cannot fire clay");

        const sim::TransformationResult fired =
            sim::ApplyTransformation(sim::MakeComposition(sim::MaterialId::WetClay), kiln, fireClay);
        if (!fired.changed || fired.composition.layers[0].id != sim::MaterialId::FiredCeramic)
            return Fail("kiln fires wet clay");
        if (fired.composition.layers[0].properties.wetness > 0.001F) return Fail("fired ceramic dries");

        const sim::ToolProfile hammer{"hammer", {sim::VerbType::Strike}, 0.8F, 0.0F, 20.0F, 0.0F, 0.1F};
        const sim::TransformationRule chipGlass{sim::VerbType::Strike, sim::MaterialId::Glass, sim::MaterialId::Unknown,
                                                0.4F, 0.0F, 20.0F, 0.0F, -0.45F, 0.0F,
                                                "glass durability reduced by impact"};
        const sim::TransformationResult chipped =
            sim::ApplyTransformation(sim::MakeComposition(sim::MaterialId::Glass), hammer, chipGlass);
        if (!chipped.changed || !(chipped.composition.durability < 0.4F)) return Fail("strike reduces durability");

        const sim::ToolProfile dullKnife{"dull_knife", {sim::VerbType::Cut}, 0.2F, 0.15F, 20.0F, 0.0F, 0.1F};
        const sim::TransformationRule cutIron{sim::VerbType::Cut, sim::MaterialId::Iron, sim::MaterialId::Unknown,
                                              0.0F, 0.9F, 20.0F, 0.0F, -0.1F, 0.0F, "iron cut"};
        if (sim::ApplyTransformation(sim::MakeComposition(sim::MaterialId::Iron), dullKnife, cutIron).changed)
            return Fail("unsupported transformation rejected");
    }

    {
        sim::ShapeHints mugShape{};
        mugShape.openTop = true;
        mugShape.enclosedVolume = true;
        mugShape.stableBase = true;
        mugShape.volumeLiters = 0.31F;
        const std::vector<sim::FunctionTag> tags =
            sim::ClassifyFunctions(sim::MakeComposition(sim::MaterialId::FiredCeramic), mugShape);
        if (!sim::HasFunctionTag(tags, sim::FunctionTag::Container)) return Fail("container recognized");
        if (!sim::HasFunctionTag(tags, sim::FunctionTag::Vessel)) return Fail("vessel recognized");

        sim::ShapeHints bladeShape{};
        bladeShape.handle = true;
        bladeShape.thinEdge = true;
        bladeShape.edgeThicknessMeters = 0.004F;
        const std::vector<sim::FunctionTag> bladeTags =
            sim::ClassifyFunctions(sim::MakeComposition(sim::MaterialId::Iron), bladeShape);
        if (!sim::HasFunctionTag(bladeTags, sim::FunctionTag::SharpEdge)) return Fail("sharp edge recognized");
        if (!sim::HasFunctionTag(bladeTags, sim::FunctionTag::Tool)) return Fail("tool recognized");
    }

    {
        sim::ExpandedSimulationState microState{};
        microState.depth = sim::SimulationDepth::Micro;
        microState.composition = sim::MakeComposition(sim::MaterialId::WovenFabric);
        microState.composition.durability = 0.62F;
        microState.shape.flexibleCoverage = true;
        microState.shape.seamOpenings = true;
        microState.functionTags = sim::ClassifyFunctions(microState.composition, microState.shape);
        const sim::SimulationSnapshot snapshot = sim::CollapseToSnapshot(microState, "woven and worn", "fabric_panel_grid");
        if (snapshot.depth != sim::SimulationDepth::Material) return Fail("snapshot collapses micro detail");
        if (snapshot.retainsMicroDetail) return Fail("snapshot does not retain micro detail");
        if (!NearlyEqual(snapshot.durability, 0.62F)) return Fail("snapshot preserves durability");
        if (snapshot.historySummary != "woven and worn") return Fail("snapshot preserves history");
        const sim::ExpandedSimulationState expanded = sim::ExpandSnapshot(snapshot, sim::SimulationDepth::Micro);
        if (expanded.depth != sim::SimulationDepth::Material) return Fail("expand refuses absent micro detail");
        if (expanded.composition.layers.empty() || expanded.composition.layers[0].id != sim::MaterialId::WovenFabric)
            return Fail("expanded snapshot preserves composition");

        sim::AttentionRequest attention{};
        if (sim::ResolveAttentionDepth(attention) != sim::SimulationDepth::Abstract) return Fail("far attention abstract");
        attention.lookedAt = true;
        if (sim::ResolveAttentionDepth(attention) != sim::SimulationDepth::Object) return Fail("looked attention object");
        attention.detailedCraftingMode = true;
        attention.microRequested = true;
        if (sim::ResolveAttentionDepth(attention) != sim::SimulationDepth::Micro) return Fail("crafting attention micro");
    }

    {
        if (sim::DefaultCraftingRecipeCount() < 24) return Fail("broad material crafting recipe catalog");
        if (std::string(sim::ToString(sim::MaterialId::Steel)) != "steel") return Fail("steel material string");
        if (std::string(sim::ToString(sim::MaterialId::FertileSoil)) != "fertile_soil")
            return Fail("fertile soil material string");
        if (!(sim::DefaultMaterialProperties(sim::MaterialId::Steel).hardness >
              sim::DefaultMaterialProperties(sim::MaterialId::Iron).hardness))
            return Fail("steel harder than iron");
        if (!(sim::DefaultMaterialProperties(sim::MaterialId::BronzeIngot).value >
              sim::DefaultMaterialProperties(sim::MaterialId::CopperIngot).value))
            return Fail("bronze value from alloy");
    }

    {
        const sim::MaterialComposition clayAndWater = sim::CombineCompositions(
            {sim::MakeComposition(sim::MaterialId::Clay), sim::MakeComposition(sim::MaterialId::Water)});
        sim::CraftingContext mixWetClay{};
        mixWetClay.process = sim::CraftingProcess::Mix;
        mixWetClay.water = 0.25F;
        if (CraftedId(sim::CraftMaterials(clayAndWater, mixWetClay)) != sim::MaterialId::WetClay)
            return Fail("clay plus water crafts wet clay");

        sim::CraftingContext mixSlip = mixWetClay;
        mixSlip.water = 0.75F;
        if (CraftedId(sim::CraftMaterials(clayAndWater, mixSlip)) != sim::MaterialId::ClaySlip)
            return Fail("extra water crafts clay slip");

        sim::CraftingContext dryClay{};
        dryClay.process = sim::CraftingProcess::Dry;
        dryClay.heatC = 90.0F;
        const sim::CraftingResult dried = sim::CraftMaterials(sim::MakeComposition(sim::MaterialId::WetClay), dryClay);
        if (CraftedId(dried) != sim::MaterialId::DriedClay) return Fail("wet clay dries");

        sim::CraftingContext fireClay{};
        fireClay.process = sim::CraftingProcess::Fire;
        fireClay.heatC = 900.0F;
        if (CraftedId(sim::CraftMaterials(dried.composition, fireClay)) != sim::MaterialId::FiredCeramic)
            return Fail("dried clay fires to ceramic");
    }

    {
        sim::CraftingContext glassHeat{};
        glassHeat.process = sim::CraftingProcess::Heat;
        glassHeat.heatC = 1240.0F;
        glassHeat.pressure = 0.35F;
        const sim::CraftingResult glass = sim::CraftMaterials(
            {sim::MakeComposition(sim::MaterialId::Sand), sim::MakeComposition(sim::MaterialId::SodaAsh),
             sim::MakeComposition(sim::MaterialId::Limestone)},
            glassHeat);
        if (CraftedId(glass) != sim::MaterialId::Glass) return Fail("glass batch crafts glass");

        glassHeat.heatC = 700.0F;
        if (sim::CraftMaterials({sim::MakeComposition(sim::MaterialId::Sand),
                                 sim::MakeComposition(sim::MaterialId::SodaAsh),
                                 sim::MakeComposition(sim::MaterialId::Limestone)},
                                glassHeat)
                .crafted)
            return Fail("glass fails without heat");
    }

    {
        sim::CraftingContext smelt{};
        smelt.process = sim::CraftingProcess::Smelt;
        smelt.heatC = 1180.0F;
        smelt.skill = 0.2F;
        const sim::CraftingResult bloom = sim::CraftMaterials(
            {sim::MakeComposition(sim::MaterialId::IronOre), sim::MakeComposition(sim::MaterialId::Charcoal)}, smelt);
        if (CraftedId(bloom) != sim::MaterialId::BloomIron) return Fail("iron ore smelts to bloom iron");

        sim::CraftingContext forge{};
        forge.process = sim::CraftingProcess::Forge;
        forge.heatC = 950.0F;
        forge.pressure = 0.55F;
        forge.skill = 0.3F;
        if (CraftedId(sim::CraftMaterials({bloom.composition, sim::MakeComposition(sim::MaterialId::Charcoal)}, forge)) !=
            sim::MaterialId::Steel)
            return Fail("bloom iron plus charcoal forges steel");

        smelt.heatC = 980.0F;
        smelt.skill = 0.25F;
        const sim::CraftingResult bronze = sim::CraftMaterials(
            {sim::MakeComposition(sim::MaterialId::CopperIngot), sim::MakeComposition(sim::MaterialId::TinIngot)}, smelt);
        if (CraftedId(bronze) != sim::MaterialId::BronzeIngot) return Fail("copper and tin alloy bronze");
    }

    {
        sim::CraftingContext spin{};
        spin.process = sim::CraftingProcess::Spin;
        spin.pressure = 0.2F;
        spin.skill = 0.1F;
        const sim::CraftingResult linenThread = sim::CraftMaterials(sim::MakeComposition(sim::MaterialId::FlaxFiber), spin);
        if (CraftedId(linenThread) != sim::MaterialId::LinenThread) return Fail("flax spins linen thread");

        sim::CraftingContext weave{};
        weave.process = sim::CraftingProcess::Weave;
        weave.pressure = 0.35F;
        weave.skill = 0.2F;
        if (CraftedId(sim::CraftMaterials(linenThread.composition, weave)) != sim::MaterialId::LinenFabric)
            return Fail("linen thread weaves fabric");

        sim::CraftingContext twist{};
        twist.process = sim::CraftingProcess::Twist;
        twist.pressure = 0.3F;
        twist.skill = 0.1F;
        if (CraftedId(sim::CraftMaterials(sim::MakeComposition(sim::MaterialId::PlantFiber), twist)) != sim::MaterialId::Rope)
            return Fail("plant fiber twists rope");
    }

    {
        sim::CraftingContext tan{};
        tan.process = sim::CraftingProcess::Tan;
        tan.water = 0.25F;
        tan.pressure = 0.2F;
        tan.skill = 0.2F;
        if (CraftedId(sim::CraftMaterials({sim::MakeComposition(sim::MaterialId::RawHide),
                                           sim::MakeComposition(sim::MaterialId::Ash),
                                           sim::MakeComposition(sim::MaterialId::Water)},
                                          tan)) != sim::MaterialId::Leather)
            return Fail("hide ash and water tan leather");

        sim::CraftingContext grind{};
        grind.process = sim::CraftingProcess::Grind;
        grind.water = 0.15F;
        grind.pressure = 0.25F;
        grind.skill = 0.15F;
        if (CraftedId(sim::CraftMaterials({sim::MakeComposition(sim::MaterialId::HerbBundle),
                                           sim::MakeComposition(sim::MaterialId::Water)},
                                          grind)) != sim::MaterialId::MedicinalPaste)
            return Fail("herbs grind into medicine");

        sim::CraftingContext mix{};
        mix.process = sim::CraftingProcess::Mix;
        mix.water = 0.15F;
        mix.pressure = 0.1F;
        const sim::CraftingResult compost =
            sim::CraftMaterials({sim::MakeComposition(sim::MaterialId::VegetableMatter),
                                 sim::MakeComposition(sim::MaterialId::Soil)},
                                mix);
        if (CraftedId(compost) != sim::MaterialId::Compost) return Fail("vegetable matter composts");
        if (CraftedId(sim::CraftMaterials({compost.composition, sim::MakeComposition(sim::MaterialId::Soil)}, mix)) !=
            sim::MaterialId::FertileSoil)
            return Fail("compost enriches soil");
    }

    {
        if (std::string(sim::ToString(sim::MaterialId::Microchip)) != "microchip") return Fail("microchip string");
        if (std::string(sim::ToString(sim::CraftedObjectType::CellPhone)) != "cell_phone")
            return Fail("cell phone object string");
        if (std::string(sim::ToString(sim::FunctionTag::Communication)) != "communication")
            return Fail("communication function string");

        sim::CraftingContext refine{};
        refine.process = sim::CraftingProcess::Refine;
        refine.pressure = 0.30F;
        refine.skill = 0.20F;
        const sim::CraftingResult silica = sim::CraftMaterials(sim::MakeComposition(sim::MaterialId::Sand), refine);
        if (CraftedId(silica) != sim::MaterialId::Silica) return Fail("sand refines to silica");

        refine.heatC = 520.0F;
        const sim::CraftingResult graphite = sim::CraftMaterials(sim::MakeComposition(sim::MaterialId::Coal), refine);
        if (CraftedId(graphite) != sim::MaterialId::Graphite) return Fail("coal refines to graphite");

        sim::CraftingContext smelt{};
        smelt.process = sim::CraftingProcess::Smelt;
        smelt.heatC = 1450.0F;
        smelt.skill = 0.25F;
        const sim::CraftingResult silicon =
            sim::CraftMaterials({silica.composition, sim::MakeComposition(sim::MaterialId::Charcoal)}, smelt);
        if (CraftedId(silicon) != sim::MaterialId::Silicon) return Fail("silica smelts to silicon");

        smelt.heatC = 220.0F;
        const sim::CraftingResult lithium =
            sim::CraftMaterials({sim::MakeComposition(sim::MaterialId::LithiumOre),
                                 sim::MakeComposition(sim::MaterialId::Charcoal)},
                                smelt);
        if (CraftedId(lithium) != sim::MaterialId::Lithium) return Fail("lithium ore refines to lithium");

        sim::CraftingContext cut{};
        cut.process = sim::CraftingProcess::Cut;
        cut.pressure = 0.50F;
        cut.skill = 0.40F;
        const sim::CraftingResult wafer = sim::CraftMaterials(silicon.composition, cut);
        if (CraftedId(wafer) != sim::MaterialId::SiliconWafer) return Fail("silicon cuts to wafer");

        sim::CraftingContext extrude{};
        extrude.process = sim::CraftingProcess::Extrude;
        extrude.heatC = 100.0F;
        extrude.pressure = 0.60F;
        extrude.skill = 0.25F;
        const sim::CraftingResult copperWire =
            sim::CraftMaterials(sim::MakeComposition(sim::MaterialId::CopperIngot), extrude);
        if (CraftedId(copperWire) != sim::MaterialId::CopperWire) return Fail("copper ingot extrudes to wire");

        sim::CraftingContext polymerize{};
        polymerize.process = sim::CraftingProcess::Heat;
        polymerize.heatC = 190.0F;
        polymerize.pressure = 0.25F;
        polymerize.skill = 0.25F;
        const sim::CraftingResult plasticPellet =
            sim::CraftMaterials({sim::MakeComposition(sim::MaterialId::Resin),
                                 sim::MakeComposition(sim::MaterialId::Charcoal)},
                                polymerize);
        if (CraftedId(plasticPellet) != sim::MaterialId::PlasticPellet) return Fail("resin polymerizes to plastic");
        const sim::CraftingResult plasticSheet = sim::CraftMaterials(plasticPellet.composition, extrude);
        if (CraftedId(plasticSheet) != sim::MaterialId::PlasticSheet) return Fail("plastic extrudes to sheet");

        polymerize.heatC = 640.0F;
        polymerize.skill = 0.20F;
        const sim::CraftingResult temperedGlass =
            sim::CraftMaterials(sim::MakeComposition(sim::MaterialId::Glass), polymerize);
        if (CraftedId(temperedGlass) != sim::MaterialId::TemperedGlass) return Fail("glass tempers");

        sim::CraftingContext laminate{};
        laminate.process = sim::CraftingProcess::Laminate;
        laminate.heatC = 130.0F;
        laminate.pressure = 0.35F;
        laminate.skill = 0.35F;
        const sim::CraftingResult circuitBoard =
            sim::CraftMaterials({plasticSheet.composition, copperWire.composition, sim::MakeComposition(sim::MaterialId::Resin)},
                                laminate);
        if (CraftedId(circuitBoard) != sim::MaterialId::CircuitBoard) return Fail("board laminates");

        sim::CraftingContext etch{};
        etch.process = sim::CraftingProcess::Etch;
        etch.pressure = 0.25F;
        etch.skill = 0.55F;
        const sim::CraftingResult microchip =
            sim::CraftMaterials({wafer.composition, copperWire.composition, graphite.composition}, etch);
        if (CraftedId(microchip) != sim::MaterialId::Microchip) return Fail("wafer etches to microchip");

        sim::CraftingContext assembleComponent{};
        assembleComponent.process = sim::CraftingProcess::Assemble;
        assembleComponent.pressure = 0.30F;
        assembleComponent.skill = 0.40F;
        const sim::CraftingResult battery =
            sim::CraftMaterials({lithium.composition, graphite.composition, copperWire.composition, plasticSheet.composition},
                                assembleComponent);
        if (CraftedId(battery) != sim::MaterialId::BatteryCell) return Fail("battery cell assembles");
        const sim::CraftingResult screen =
            sim::CraftMaterials({temperedGlass.composition, wafer.composition, copperWire.composition}, assembleComponent);
        if (CraftedId(screen) != sim::MaterialId::ScreenPanel) return Fail("screen panel assembles");

        sim::CraftingContext phoneBench = assembleComponent;
        phoneBench.skill = 0.50F;
        if (sim::AssembleObject({screen.composition, circuitBoard.composition, microchip.composition, battery.composition,
                                 plasticSheet.composition, copperWire.composition},
                                phoneBench)
                .assembled)
            return Fail("cell phone requires active station");

        phoneBench.stationActive = true;
        const sim::AssemblyResult phone =
            sim::AssembleObject({screen.composition, circuitBoard.composition, microchip.composition, battery.composition,
                                 plasticSheet.composition, copperWire.composition},
                                phoneBench);
        if (!phone.assembled || phone.object.type != sim::CraftedObjectType::CellPhone) return Fail("cell phone assembles");
        if (!sim::HasFunctionTag(phone.object.functionTags, sim::FunctionTag::Electronic))
            return Fail("cell phone electronic tag");
        if (!sim::HasFunctionTag(phone.object.functionTags, sim::FunctionTag::Powered)) return Fail("cell phone powered tag");
        if (!sim::HasFunctionTag(phone.object.functionTags, sim::FunctionTag::Communication))
            return Fail("cell phone communication tag");
        if (!HasLayerPart(phone.object.composition, sim::MaterialId::Microchip, "processor"))
            return Fail("cell phone preserves processor part");
        if (!(phone.object.value > sim::DefaultMaterialProperties(sim::MaterialId::Microchip).value))
            return Fail("assembled phone value exceeds component");
    }

    std::cout << "[PASS] MaterialWorld tests\n";
    return 0;
}
