#include "content/SliceContent.hpp"

#include <algorithm>

#include "content/AssetManifest.hpp"
#include "simulation/LegacyMaterialBridge.hpp"

namespace {
constexpr float kDiningTableX = -3.8F;
constexpr float kDiningTableY = 0.0F;
constexpr float kDiningTableZ = 6.2F;

GameEntityId Id(unsigned int value) { return GameEntityId{value}; }

void SyncTransform(WorldObject& object) {
    object.transform.x = object.x;
    object.transform.y = object.y;
    object.transform.z = object.z;
}

void ApplyAssetBounds(WorldObject& object) {
    const AssetBounds bounds = AssetManifest::BoundsOrDefault(object.renderable.mesh);
    object.collisionRadius = bounds.collisionRadius;
    object.interactionRadius = bounds.interactionRadius > 0.0F ? bounds.interactionRadius : object.interactionRadius;
    object.properties.collision.radius = bounds.collisionRadius;
    object.properties.collision.height = bounds.height;
}

void ConfigurePortable(WorldObject& object,
                       MaterialType material,
                       bool blocksProjectiles,
                       bool shootThrough,
                       bool damageable,
                       bool vesselShape = false) {
    const AssetPhysicsDefaults physics = AssetManifest::PhysicsOrDefault(object.renderable.mesh);
    object.kind = EntityKind::PortableProp;
    ApplyAssetBounds(object);
    object.properties.material = material;
    object.properties.collision.blocksPlayer = true;
    object.properties.collision.blocksProjectiles = blocksProjectiles;
    object.properties.interaction = InteractionProperties{true, true, false, object.interactionRadius};
    object.properties.combat = CombatProperties{false, damageable, shootThrough, 45.0F};
    object.shootThrough = shootThrough;
    object.interactable = InteractableComponent{true, object.interactionRadius};
    object.combat = CombatComponent{false, damageable, object.properties.combat.health, object.properties.combat.health, 0};
    object.portable = PortableObjectState{true, false, true, physics.massKg, 0.0F, 0.0F, 0.0F, physics.restitution,
                                          physics.groundFriction, physics.linearDamping, physics.holdDistance, physics.throwSpeed};
    sim::ShapeHints shape{};
    shape.stableBase = true;
    shape.enclosedVolume = vesselShape;
    shape.openTop = vesselShape;
    shape.volumeLiters = vesselShape ? 0.35F : 0.0F;
    shape.leaks = false;
    object.simulation =
        sim::SnapshotFromLegacyMaterial(material, shape, "slice content seeded material composition", object.renderable.mesh);
    SyncTransform(object);
}

void AddDiningRoomTable(PlaytestState& state) {
    WorldObject table{"Dining Room Table", kDiningTableX, kDiningTableY, kDiningTableZ, 2.8F, 1.75F, InteractionType::None};
    table.entityId = Id(20);
    table.kind = EntityKind::DiningTable;
    table.renderable = RenderableAssetRef{"dining_table", "dining_table_wood"};
    ApplyAssetBounds(table);
    table.properties.material = MaterialType::Wood;
    table.properties.collision.blocksPlayer = true;
    table.properties.collision.blocksProjectiles = true;
    table.properties.interaction = InteractionProperties{false, false, true, table.interactionRadius};
    sim::ShapeHints tableShape{};
    tableShape.supportSurface = true;
    tableShape.stableBase = true;
    tableShape.supportAreaM2 = 2.5F;
    table.simulation =
        sim::SnapshotFromLegacyMaterial(MaterialType::Wood, tableShape, "slice content seeded support surface", table.renderable.mesh);
    SyncTransform(table);
    state.worldObjects.push_back(table);

    const float topY = kDiningTableY + table.properties.collision.height;

    WorldObject glass{"Glass Tumbler", kDiningTableX - 0.65F, topY, kDiningTableZ - 0.55F, 2.6F, 0.18F,
                      InteractionType::None};
    glass.entityId = Id(21);
    glass.renderable = RenderableAssetRef{"tabletop_glass", "glass_clear_material"};
    ConfigurePortable(glass, MaterialType::Glass, true, true, true, true);
    state.worldObjects.push_back(glass);

    WorldObject metal{"Metal Pan", kDiningTableX + 0.58F, topY, kDiningTableZ - 0.45F, 2.6F, 0.38F,
                      InteractionType::None};
    metal.entityId = Id(22);
    metal.renderable = RenderableAssetRef{"tabletop_metal", "brushed_metal_material"};
    ConfigurePortable(metal, MaterialType::Metal, true, false, false);
    state.worldObjects.push_back(metal);

    WorldObject bowl{"Wood Bowl", kDiningTableX - 0.15F, topY, kDiningTableZ + 0.18F, 2.6F, 0.32F,
                     InteractionType::None};
    bowl.entityId = Id(23);
    bowl.renderable = RenderableAssetRef{"tabletop_wood", "warm_wood_material"};
    ConfigurePortable(bowl, MaterialType::Wood, true, false, true, true);
    state.worldObjects.push_back(bowl);

    WorldObject pitcher{"Water Pitcher", kDiningTableX + 0.82F, topY, kDiningTableZ + 0.48F, 2.6F, 0.27F,
                        InteractionType::None};
    pitcher.entityId = Id(24);
    pitcher.renderable = RenderableAssetRef{"tabletop_water", "water_blue_material"};
    ConfigurePortable(pitcher, MaterialType::Water, false, true, false, true);
    pitcher.properties.collision.blocksPlayer = false;
    state.worldObjects.push_back(pitcher);

    WorldObject energy{"Energy Cube", kDiningTableX - 0.92F, topY, kDiningTableZ + 0.48F, 2.6F, 0.25F,
                       InteractionType::None};
    energy.entityId = Id(25);
    energy.renderable = RenderableAssetRef{"tabletop_energy", "energy_field_material"};
    ConfigurePortable(energy, MaterialType::EnergyField, true, true, false);
    energy.properties.collision.blocksPlayer = false;
    state.worldObjects.push_back(energy);
}

// Frames the open arena with a loop-built city block: perimeter buildings plus a
// little chest-high cover. Solids block movement but not sightlines, so the wider
// space stays open to fight across. Buildings use the city_block_proxy asset, so
// they upgrade to real art automatically once that .glb lands.
void AddCityBlock(PlaytestState& state) {
    unsigned int nextId = 300;
    const RenderableAssetRef concrete{"city_block_proxy", "concrete_material", "assets/city/city_block_proxy.glb"};

    auto addSolid = [&](const char* name, EntityKind kind, float x, float z, float radius, float height) {
        WorldObject obj{name, x, 0.0F, z, 0.0F, radius, InteractionType::None};
        obj.entityId = Id(nextId++);
        obj.kind = kind;
        obj.renderable = concrete;
        obj.collisionRadius = radius;
        obj.properties.material = MaterialType::DefaultSolid;
        obj.properties.collision.blocksPlayer = true;
        obj.properties.collision.blocksProjectiles = false;
        obj.properties.collision.radius = radius;
        obj.properties.collision.height = height;
        SyncTransform(obj);
        state.worldObjects.push_back(obj);
    };

    // Back row of buildings (far +Z) forms a skyline wall.
    for (int i = -3; i <= 3; ++i) {
        const float h = 7.0F + static_cast<float>((i * i) % 3) * 1.6F;
        addSolid("City Building", EntityKind::StaticProp, static_cast<float>(i) * 9.0F, 48.0F, 3.4F, h);
    }
    // Left and right rows running along Z.
    for (int j = 0; j < 5; ++j) {
        const float z = 2.0F + static_cast<float>(j) * 11.0F;
        addSolid("City Building", EntityKind::StaticProp, -34.0F, z, 3.2F, 6.0F + static_cast<float>(j % 3) * 1.6F);
        addSolid("City Building", EntityKind::StaticProp, 34.0F, z, 3.2F, 6.0F + static_cast<float>((j + 1) % 3) * 1.6F);
    }
    // Two buildings behind the spawn, leaving a central street gap.
    addSolid("City Building", EntityKind::StaticProp, -13.0F, -16.0F, 3.0F, 6.5F);
    addSolid("City Building", EntityKind::StaticProp, 13.0F, -16.0F, 3.0F, 6.5F);

    // Chest-high cover scattered off the central firing lane (|x| >= 7).
    for (int k = 0; k < 4; ++k) {
        const float side = (k % 2 == 0) ? -1.0F : 1.0F;
        addSolid("Street Cover", EntityKind::Cover, side * (7.0F + static_cast<float>(k) * 1.6F),
                 15.0F + static_cast<float>(k) * 7.0F, 0.9F, 1.2F);
    }
}
}  // namespace

void SliceContent::SeedWorld(PlaytestState& state) {
    if (!state.worldObjects.empty()) return;

    WorldObject terminal{"Library Terminal", -6.0F, 0.9F, 12.0F, 2.2F, 1.0F, InteractionType::LibraryTerminal};
    terminal.entityId = Id(1);
    terminal.kind = EntityKind::Terminal;
    terminal.renderable = RenderableAssetRef{"library_terminal", "terminal_blue_material"};
    ApplyAssetBounds(terminal);
    terminal.properties.material = MaterialType::Metal;
    terminal.interactable = InteractableComponent{true, terminal.interactionRadius};
    terminal.simulation =
        sim::SnapshotFromLegacyMaterial(MaterialType::Metal, {}, "slice content seeded terminal material", terminal.renderable.mesh);
    SyncTransform(terminal);
    state.worldObjects.push_back(terminal);

    WorldObject parcel{"Build Parcel A", 6.0F, 0.9F, 10.0F, 4.0F, 1.2F, InteractionType::BuildParcel};
    parcel.entityId = Id(2);
    parcel.kind = EntityKind::Parcel;
    parcel.renderable = RenderableAssetRef{"parcel_pad", "parcel_claim_material"};
    ApplyAssetBounds(parcel);
    parcel.interactable = InteractableComponent{true, parcel.interactionRadius};
    parcel.parcel = ParcelComponent{OwnershipState::Neutral, 0, 1, 1};
    parcel.properties.material = MaterialType::DefaultSolid;
    parcel.properties.collision.blocksPlayer = false;
    parcel.properties.collision.blocksProjectiles = false;
    parcel.properties.interaction = InteractionProperties{true, false, true, parcel.interactionRadius};
    sim::ShapeHints parcelShape{};
    parcelShape.supportSurface = true;
    parcelShape.supportAreaM2 = 3.0F;
    parcel.simulation =
        sim::SnapshotFromLegacyMaterial(MaterialType::DefaultSolid, parcelShape, "slice content seeded parcel surface", parcel.renderable.mesh);
    SyncTransform(parcel);
    state.worldObjects.push_back(parcel);

    AddCityBlock(state);
    AddDiningRoomTable(state);
}

void SliceContent::AddPlayerStructure(PlaytestState& state) {
    WorldObject structure{"Player Structure", 6.0F, 0.9F, 12.4F, 2.0F, 1.0F, InteractionType::None};
    structure.entityId = Id(200 + static_cast<unsigned int>(state.worldRules.placedStructures));
    structure.kind = EntityKind::PlayerStructure;
    structure.renderable = RenderableAssetRef{"player_outpost", "player_owned_material"};
    ApplyAssetBounds(structure);
    structure.properties.material = MaterialType::Wood;
    sim::ShapeHints structureShape{};
    structureShape.supportSurface = true;
    structureShape.supportAreaM2 = 1.2F;
    structure.simulation = sim::SnapshotFromLegacyMaterial(MaterialType::Wood, structureShape,
                                                           "slice content seeded player-built material",
                                                           structure.renderable.mesh);
    SyncTransform(structure);
    state.worldObjects.push_back(structure);
}
