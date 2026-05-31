#include "playtest/PlaytestSimulation.hpp"
#include "playtest/ActionRules.hpp"
#include "playtest/BulletRules.hpp"
#include "playtest/EnemyRules.hpp"
#include "playtest/VisualRules.hpp"

#include <cmath>
#include <cstring>
#include <iostream>
#include <string>

namespace {
bool NearlyEqual(float a, float b, float eps = 1e-4F) { return std::fabs(a - b) < eps; }
int Fail(const char* message) {
    std::cerr << "[FAIL] " << message << "\n";
    return 1;
}

int FindObjectByName(const PlaytestState& state, const char* name) {
    for (int i = 0; i < static_cast<int>(state.worldObjects.size()); ++i) {
        if (std::strcmp(state.worldObjects[static_cast<std::size_t>(i)].name, name) == 0) return i;
    }
    return -1;
}

int CountPortableProps(const PlaytestState& state) {
    int count = 0;
    for (const WorldObject& object : state.worldObjects) {
        if (object.kind == EntityKind::PortableProp && object.portable.enabled) ++count;
    }
    return count;
}
}  // namespace

int main() {
    { PlaytestState s{}; PlaytestInput i{}; i.moveForward=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.player.z<=0) return Fail("forward"); }
    { PlaytestState s{}; s.player.y=0.9F; PlaytestInput i{}; i.jump=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.player.vy<=0) return Fail("jump"); }
    { if(!ActionRules::CanRunTogether(ActionType::Jump,ActionType::Shoot)) return Fail("jump and shoot body-part concurrency"); if(ActionRules::CanRunTogether(ActionType::Reload,ActionType::Shoot)) return Fail("reload and shoot body conflict"); }
    { PlaytestState s{}; s.player.y=10.0F; PlaytestInput i{}; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.player.vy>=0) return Fail("gravity"); }
    { PlaytestState s{}; double st=s.clock.TimeOfDayHours(); PlaytestInput i{}; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(!(s.clock.TimeOfDayHours()>st)) return Fail("clock"); }
    { PlaytestState s{}; PlaytestInput i{}; i.mouseDeltaY=99999.0F; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(!NearlyEqual(s.camera.pitchDeg,-89.0F,1e-3F)) return Fail("pitch"); }
    { PlaytestState s{}; PlaytestInput i{}; i.fire=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.weapon.ammoInMag!=29||s.weapon.shotsFired!=1) return Fail("fire"); if(s.weapon.shotsHit!=1) return Fail("shotsHit"); if(s.weapon.muzzleFlashSeconds<=0.0F) return Fail("muzzle flash"); }
    { PlaytestState s{}; PlaytestInput i{}; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.targets.size()!=5) return Fail("enemy wave seeded"); const TargetState& t=s.targets[0]; if(std::strcmp(t.renderable.mesh,EnemyRules::kEnemyAssetId)!=0) return Fail("enemy target renderable asset"); if(std::strcmp(t.renderable.sourcePath,"assets/characters/animated_character.glb")!=0) return Fail("enemy target source asset"); if(EnemyRules::CollisionRadius(t)<=0.0F) return Fail("enemy collision radius from asset"); SceneRenderItem item=EnemyRules::BuildRenderItem(t,1.0F); if(std::strcmp(item.asset.mesh,EnemyRules::kEnemyAssetId)!=0) return Fail("enemy render item asset"); if(std::strcmp(item.asset.sourcePath,"assets/characters/animated_character.glb")!=0) return Fail("enemy render item source asset"); if(std::strcmp(item.animation.clip,"idle")!=0) return Fail("enemy idle animation state"); TargetState legacy{}; SceneRenderItem legacyItem=EnemyRules::BuildRenderItem(legacy,1.0F); if(std::strcmp(legacyItem.asset.sourcePath,"assets/characters/animated_character.glb")!=0) return Fail("enemy default render item source asset"); TargetState hit=t; hit.hitFlashSeconds=0.1F; if(std::strcmp(EnemyRules::BuildRenderItem(hit,1.0F).animation.clip,"hit")!=0) return Fail("enemy hit animation state"); TargetState dead=t; dead.alive=false; if(std::strcmp(EnemyRules::BuildRenderItem(dead,1.0F).animation.clip,"death")!=0) return Fail("enemy death animation state"); }
    { PlaytestState s{}; s.player.y=0.9F; PlaytestInput i{}; i.jump=true; i.fire=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.player.vy<=0) return Fail("simultaneous jump velocity"); if(s.weapon.shotsFired!=1||s.weapon.ammoInMag!=29) return Fail("simultaneous jump shoot"); if(s.weapon.shotsHit!=1) return Fail("simultaneous jump shoot hit"); }
    { PlaytestState s{}; s.player.y=3.0F; s.targets={TargetState{0.0F,1.0F,10.0F,true}}; s.camera.pitchDeg=-11.3F; PlaytestInput i{}; i.fire=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.weapon.shotsHit!=1) return Fail("airborne downward aim should hit"); }
    { PlaytestState s{}; s.weapon.ammoInMag=5; s.weapon.reserveAmmo=10; PlaytestInput i{}; i.reload=true; i.fire=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.weapon.shotsFired!=1||s.weapon.ammoInMag!=4||s.weapon.reserveAmmo!=10) return Fail("shoot blocks simultaneous reload hands"); }
    { PlaytestState s{}; PlaytestInput i{}; i.fire=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.worldRules.buildCredits!=5||s.worldRules.lifetimeCreditsEarned!=1) return Fail("enemy reward credits"); }
    { PlaytestState s{}; s.camera.yawDeg=5.0F; PlaytestInput i{}; i.fire=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.weapon.shotsHit!=0) return Fail("precise miss outside projected hitbox"); }
    { PlaytestState s{}; s.player.z=7.0F; s.camera.z=7.0F; PlaytestInput i{}; i.fire=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.weapon.shotsHit!=1) return Fail("close-range hit should register"); }
    { PlaytestState s{}; s.weapon.ammoInMag=5; s.weapon.reserveAmmo=10; PlaytestInput i{}; i.reload=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.weapon.ammoInMag!=15||s.weapon.reserveAmmo!=0) return Fail("reload"); }
    { PlaytestState s{}; s.weapon.ammoInMag=0; ActionResult r=ActionRules::Validate(s, ActionRequest{ActionType::Shoot,true,false,0.0F}); if(r.accepted) return Fail("action rules shoot validation"); }
    { PlaytestState s{}; PlaytestInput i{}; i.selectSidearm=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.weapon.power!=WeaponPower::Sidearm) return Fail("select sidearm"); i={}; i.selectMarksman=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.weapon.power!=WeaponPower::Marksman) return Fail("select marksman"); }
    { PlaytestState s{}; PlaytestInput i{}; i.fire=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.combat.targetsHit<1) return Fail("hitscan"); }
    { PlaytestState s{}; s.targets={TargetState{0.0F,1.0F,8.0F,true},TargetState{0.0F,1.0F,12.0F,true}}; PlaytestInput i{}; i.fire=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.combat.targetsHit!=1) return Fail("single-hit only"); if(s.targets[1].alive!=true) return Fail("cannot hit two targets"); }
    { PlaytestState s{}; s.targets={TargetState{0.0F,1.0F,12.0F,true}}; s.worldObjects={WorldObject{"Blocker",0.0F,0.9F,8.0F,2.0F,1.0F,InteractionType::None,false,0.0F}}; PlaytestInput i{}; i.fire=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.targets[0].alive!=true) return Fail("object should block target hit"); }
    { PlaytestState s{}; s.targets={TargetState{0.0F,1.0F,24.0F,true}}; BulletHitResult h=BulletRules::ResolveFirstHit(s,0.0F,1.7F,0.0F,0.0F,0.0F,1.0F,BulletRules::ProfileForWeapon(WeaponPower::Sidearm),BulletEnvironment{}); if(h.kind!=BulletHitKind::None) return Fail("sidearm range cap"); h=BulletRules::ResolveFirstHit(s,0.0F,1.7F,0.0F,0.0F,0.0F,1.0F,BulletRules::ProfileForWeapon(WeaponPower::Rifle),BulletEnvironment{}); if(h.kind!=BulletHitKind::Target) return Fail("rifle reaches farther"); }
    { PlaytestState s{}; s.targets={TargetState{0.0F,1.0F,30.0F,true}}; BulletProfile flat{40.0F,45.0F,0.0F,0.3F,0.8F}; BulletProfile dropping{40.0F,45.0F,22.0F,0.3F,0.8F}; if(BulletRules::ResolveFirstHit(s,0.0F,1.7F,0.0F,0.0F,0.0F,1.0F,flat,BulletEnvironment{}).kind!=BulletHitKind::Target) return Fail("flat ballistic hit"); if(BulletRules::ResolveFirstHit(s,0.0F,1.7F,0.0F,0.0F,0.0F,1.0F,dropping,BulletEnvironment{}).kind!=BulletHitKind::None) return Fail("gravity drop miss"); }
    { PlaytestState s{}; s.targets={TargetState{0.0F,1.0F,30.0F,true}}; BulletProfile profile{40.0F,50.0F,0.0F,0.25F,0.8F}; if(BulletRules::ResolveFirstHit(s,0.0F,1.7F,0.0F,0.0F,0.0F,1.0F,profile,BulletEnvironment{}).kind!=BulletHitKind::Target) return Fail("calm wind hit"); if(BulletRules::ResolveFirstHit(s,0.0F,1.7F,0.0F,0.0F,0.0F,1.0F,profile,BulletEnvironment{8.0F,0.0F}).kind!=BulletHitKind::None) return Fail("wind drift miss"); }
    { PlaytestState s{}; PlaytestInput i{}; i.resetRound=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.targets.size()!=5) return Fail("reset spawns targets"); }
    { PlaytestState s{}; s.camera.recoilPitchDeg=9.0F; PlaytestInput i{}; i.captureMode=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(!s.worldRules.captureMode||s.camera.recoilPitchDeg>0.01F) return Fail("capture mode state"); }
    { PlaytestState s{}; s.player.x=-6.0F; s.player.z=12.0F; PlaytestInput i{}; i.interact=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(std::string(s.worldRules.lastInteraction).find("Library opened")==std::string::npos) return Fail("library interact"); }
    { PlaytestState s{}; s.player.x=6.0F; s.player.z=10.0F; PlaytestInput i{}; i.placeStructure=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.worldRules.placedStructures!=1||s.worldRules.buildCredits!=3) return Fail("place structure in parcel"); }
    { PlaytestState s{}; s.targets={TargetState{0.0F,1.0F,8.0F,false}}; s.player.x=6.0F; s.player.z=10.0F; s.worldRules.buildCredits=1; PlaytestInput i{}; i.placeStructure=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.worldRules.parcelOwnership!=OwnershipState::PlayerOwned) return Fail("claim parcel ownership"); if(s.worldRules.parcelUpgradeLevel!=1) return Fail("parcel upgrade level"); bool foundStructure=false; for(const auto& o:s.worldObjects) foundStructure = foundStructure || o.kind==EntityKind::PlayerStructure; if(!foundStructure) return Fail("claim spawns player structure"); }
    { PlaytestState s{}; PlaytestInput i{}; i.placeStructure=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(std::string(s.worldRules.lastInteraction).find("move into a build parcel")==std::string::npos) return Fail("prevent place outside parcel"); }
    { PlaytestState s{}; PlaytestInput i{}; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(FindObjectByName(s,"Dining Room Table")<0) return Fail("dining table seeded"); if(CountPortableProps(s)<5) return Fail("tabletop portable props seeded"); bool glass=false,metal=false,water=false,energy=false; for(const auto& o:s.worldObjects){ glass = glass || o.properties.material==MaterialType::Glass; metal = metal || o.properties.material==MaterialType::Metal; water = water || o.properties.material==MaterialType::Water; energy = energy || o.properties.material==MaterialType::EnergyField; if(o.kind==EntityKind::PortableProp && !o.properties.interaction.grabbable) return Fail("portable props are grabbable"); } if(!glass||!metal||!water||!energy) return Fail("tabletop props cover material properties"); }
    { PlaytestState s{}; PlaytestInput i{}; PlaytestSimulation::Step(s,i,1.0F/60.0F); int glass=FindObjectByName(s,"Glass Tumbler"); if(glass<0) return Fail("glass snapshot object exists"); const auto& glassObj=s.worldObjects[static_cast<std::size_t>(glass)]; if(glassObj.simulation.composition.layers.empty()||glassObj.simulation.composition.layers[0].id!=sim::MaterialId::Glass) return Fail("legacy prop material snapshot"); if(!sim::HasFunctionTag(glassObj.simulation.functionTags,sim::FunctionTag::Vessel)) return Fail("vessel function snapshot"); int table=FindObjectByName(s,"Dining Room Table"); if(table<0) return Fail("table snapshot object exists"); if(!sim::HasFunctionTag(s.worldObjects[static_cast<std::size_t>(table)].simulation.functionTags,sim::FunctionTag::Support)) return Fail("support function snapshot"); }
    { PlaytestState s{}; PlaytestInput i{}; PlaytestSimulation::Step(s,i,1.0F/60.0F); int glass=FindObjectByName(s,"Glass Tumbler"); if(glass<0) return Fail("glass prop exists"); s.player.x=s.worldObjects[static_cast<std::size_t>(glass)].x; s.player.z=s.worldObjects[static_cast<std::size_t>(glass)].z-1.8F; i={}; i.interact=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.worldRules.heldObjectIndex>=0) return Fail("pickup requires pointing at prop"); i={}; PlaytestSimulation::Step(s,i,1.0F/60.0F); s.camera.pitchDeg=-23.0F; i.interact=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.worldRules.heldObjectIndex<0) return Fail("pickup held object index"); int held=s.worldRules.heldObjectIndex; if(!s.worldObjects[static_cast<std::size_t>(held)].portable.held) return Fail("pickup marks object held"); i={}; PlaytestSimulation::Step(s,i,1.0F/60.0F); i.interact=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.worldRules.heldObjectIndex>=0) return Fail("interact drops held prop"); if(s.worldObjects[static_cast<std::size_t>(held)].portable.held) return Fail("drop clears held flag"); }
    { PlaytestState s{}; PlaytestInput i{}; PlaytestSimulation::Step(s,i,1.0F/60.0F); int pan=FindObjectByName(s,"Metal Pan"); if(pan<0) return Fail("metal pan exists"); s.player.x=s.worldObjects[static_cast<std::size_t>(pan)].x; s.player.z=s.worldObjects[static_cast<std::size_t>(pan)].z-1.8F; s.camera.pitchDeg=-23.0F; i={}; i.interact=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); int held=s.worldRules.heldObjectIndex; if(held<0) return Fail("pickup before throw"); i={}; PlaytestSimulation::Step(s,i,1.0F/60.0F); i.throwHeld=true; PlaytestSimulation::Step(s,i,1.0F/60.0F); const auto& thrown=s.worldObjects[static_cast<std::size_t>(held)].portable; if(s.worldRules.heldObjectIndex>=0||thrown.held) return Fail("throw releases prop"); if(s.worldRules.thrownObjects!=1) return Fail("throw count"); if(thrown.vz<5.0F) return Fail("throw applies forward physics velocity"); }
    { PlaytestState s{}; PlaytestInput i{}; PlaytestSimulation::Step(s,i,1.0F/60.0F); int table=FindObjectByName(s,"Dining Room Table"); if(table<0) return Fail("table support exists"); const float tableTop=s.worldObjects[static_cast<std::size_t>(table)].y+s.worldObjects[static_cast<std::size_t>(table)].properties.collision.height; for(int k=0;k<90;++k){ i={}; PlaytestSimulation::Step(s,i,1.0F/60.0F); } for(const auto& o:s.worldObjects){ if(o.kind==EntityKind::PortableProp && o.portable.grounded && o.y<tableTop-0.01F) return Fail("portable props rest on table surface"); } }
    { if(!(VisualRules::PerspectiveScale(4.0F) > VisualRules::PerspectiveScale(20.0F))) return Fail("perspective scale depth rule"); }
    { PlaytestState s{}; PlaytestInput i{}; i.moveForward=true; for(int k=0;k<120;++k) PlaytestSimulation::Step(s,i,1.0F/60.0F); if(s.player.z>7.2F) return Fail("collision with target"); }

    std::cout << "[PASS] PlaytestSimulation tests\n";
    return 0;
}
