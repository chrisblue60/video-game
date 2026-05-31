# Video Game Engine Prototype

Initial scaffold for a custom open-world FPS engine targeting Xbox and PC.

## Current milestone
- Core lifecycle and config-driven fixed-timestep loop
- Subsystem pipeline with renderer/physics/world-sim stubs
- ECS-style world foundation with `Entity`, `Transform`, `Velocity`, `Gravity`, and `Collider` components
- Reusable physics stepping with force accumulation, substep caps, damping, and collider-aware ground contact
- Object permanence records for stable open-world object IDs across runtime despawn/restore
- Material-world architecture contracts for universal verbs, function recognition, attention depth, compact material snapshots, and multi-material crafting chains
- SDL playtest app supporting SDL3-first detection with SDL2 fallback
- Pseudo-3D debug renderer with projected targets, parallax ground grid, pitch-shift horizon, and hit flash feedback
- Vertical-slice gameplay loop foundation: enemies award build credits, parcels can become player-owned, and claimed parcels spawn visible player structures
- "Hold the Block" core loop: escalating enemy waves that advance and attack, player health with win (survive all waves) and lose (you fall) states, a between-wave build window, and parcel ownership that regenerates health
- Dining-room physics test table with grabbable glass, wood, metal, water, and energy-field props for pickup/drop/throw behavior
- Early production interfaces for gameplay entities, render packets/backends, platform input, and static glTF-style asset references
- Recoil kick/recovery integrated into aiming and simulation
- Automated tests for world clock, config loader, subsystem pipeline, world storage, playtest simulation logic, asset validation, and renderer backend smoke coverage

## Build + Playtest on Windows (recommended)
```powershell
cmake --preset windows-vs2022 -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build --preset windows-vs2022-debug
ctest --preset windows-vs2022-debug
.\build-vs2022\Debug\engine_playtest.exe
```

## Playtest controls
- `W/A/S/D`: move
- `LShift`: sprint
- `Space`: jump
- Left mouse / `LCTRL` / `RCTRL`: fire
- `1` / `2` / `3`: select sidearm / rifle / marksman weapon power
- `R`: reload
- `T`: restart the run (use after a win/loss, or to reset anytime)
- `E`: interact with terminals/parcels or pick up/drop nearby tabletop physics props
- Right mouse / `F`: throw held prop
- `B`: place/claim parcel structure
- `C`: capture-mode golden-hour setup
- Mouse: free-look
- `Esc`: quit

## Playtest verification checklist
When you run `engine_playtest`, verify the following visually:
1. **WASD movement feedback**
   - Ground grid and target projections should shift with movement.
2. **Look direction feedback**
   - Mouse look should rotate projected targets left/right and shift horizon up/down.
3. **Jump/vertical motion feedback**
   - Press `Space`; horizon and target vertical placement should respond while airborne.
4. **Target aiming/hit feedback**
   - Aim crosshair at red target markers and fire.
   - On hit: target flashes yellow briefly, then disappears, `Hits` increases, `Alive` decreases.
5. **Recoil behavior**
   - Firing should kick aim upward (`Recoil` value increases) and recover smoothly over time.
6. **Wave progression and stakes**
   - Clear a wave and confirm a short build window precedes a larger next wave.
   - Let enemies reach you and confirm health drops; dying ends the run (lose), surviving all waves wins.
   - Claim the parcel and confirm holding it regenerates health.
7. **Reload/ammo flow**
   - Fire until magazine drops, press `R`, confirm ammo transfers from reserve.

## Non-Windows quick build
```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Package a shareable build (Windows)
```powershell
pwsh -File scripts/package.ps1
```
Produces `dist/HoldTheBlock.zip` — a Release `engine_playtest.exe` with the SDL runtime, assets, and the player guide. See [docs/how_to_play.md](docs/how_to_play.md) and the [one-page pitch](docs/pitch.md).

Runtime settings (environment variables): `PLAYTEST_SENSITIVITY` (mouse multiplier), `PLAYTEST_MUTE` (disable audio), `PLAYTEST_MAX_FRAMES` (auto-exit, used for smoke runs).

## Source layout
- `src/core`: engine lifecycle, fixed timestep, ECS-style stores, object permanence, physics rules, world clock, and reusable subsystem plumbing.
- `src/subsystems`: prototype runtime subsystems built on the core engine.
- `src/simulation`: material-world contracts for hierarchical simulation depth, material composition, universal verbs, affordance scanning, functional recognition, and compact snapshots.
- `src/gameplay`: product-facing entity/component vocabulary shared by simulation, rendering, and content.
- `src/content`: slice content seeding and asset reference validation.
- `src/rendering`: renderer-facing contracts and backend smoke-test implementation.
- `src/platform`: input/platform abstraction types that keep SDL details out of gameplay.
- `src/audio`: audio backend seam (`IAudioBackend`) and a procedural SDL SFX implementation.
- `src/playtest`: SDL harness, pseudo-3D visual rules, combat/build rules, and the current vertical-slice simulation.

## Rule Libraries (World Stack)
- `src/playtest/VisualRules.*`: camera projection, perspective scaling, and near-camera clamped projection for stable world-space rendering.
- `src/playtest/BulletRules.*`: first-hit resolution, occlusion priority, and penetration-aware shot handling.
- `src/playtest/PropInteractionRules.*`: pickup/drop/throw handling plus tabletop prop physics that routes through `PhysicsRules`.
- `src/core/PhysicsRules.*`: shared force, impulse, gravity, substepped body integration, ground contact, and projectile equations used by bullets and player jump/fall motion.
- `src/core/ObjectPermanence.*`: stable object records that keep player-built structures, parcel objects, and future streamed world props addressable beyond a single live entity.
- `src/simulation/MaterialWorld.*`: contracts and deterministic rules for material properties, tool verbs, affordances, transformations, functional tags, attention depth, and save/load snapshots.
- `src/simulation/MaterialCrafting.*`: multi-material crafting recipes for clay, glass, metals, textiles, leather, food, medicine, adhesives, fuel, soil chains, electronics components, and assembled objects like a cell phone.
- `src/simulation/LegacyMaterialBridge.*`: compatibility map from today's `MaterialType` buckets into richer material compositions used by seeded slice objects.
- `src/playtest/WorldProperties.hpp`: shared property vocabulary (`MaterialType`, `CollisionProperties`, `InteractionProperties`, `CombatProperties`) used to scale world behaviors safely.
- `src/gameplay/GameTypes.hpp`: vertical-slice entity/component vocabulary (`EntityKind`, `Transform3D`, `RenderableAssetRef`, `CombatComponent`, `ParcelComponent`, `OwnershipState`).
- `src/rendering/RenderInterfaces.hpp`: renderer-facing contracts (`IRenderBackend`, `SceneRenderPacket`, `MeshAsset`, `MaterialAsset`, `DebugDraw`) for the custom 3D path.
- `src/content/SliceContent.*`: one-block slice content seeding for enemies, parcel objects, terminals, and player-owned structures.

### Property usage guidance
- `CollisionProperties`: Use for movement blocking and projectile blocking semantics; `radius/height` should represent the same physical envelope used by rendering and interaction.
- `InteractionProperties`: Use for generic action routing (`interact`, future `grab`, `use`, `build`).
- `CombatProperties`: Use to determine damageability/targetability and penetrable behavior (`shootThrough`) for projectiles.
- `MaterialType`: Use as a high-level classification for future rule branches (audio, VFX, penetration, ricochet, tools, destruction).
- `SimulationSnapshot`: Use for compact player-created or content-authored object meaning. Keep micro-detail out of snapshots unless a future detailed crafting station explicitly owns that data.

This stack is designed to expand toward broad world simulation without re-implementing behavior per object type.

## Marketable Slice Roadmap
- **Milestone 1 (active)**: Clean prototype foundation, modularize playtest/content/render/platform seams, and prove the Build The City loop in the SDL harness.
- **Milestone 2**: Replace pseudo-3D drawing with a custom real-3D renderer bootstrap: camera, mesh rendering, materials, and glTF static mesh loading.
- **Milestone 3**: Complete the one-block core loop: clear threats, earn credits, claim parcel, spawn/upgrade player structure, escalate threat.
- **Milestone 4**: Trailer-quality pass: lighting, material polish, city dressing, HUD/audio/VFX hooks, capture mode, and a deterministic 3-5 minute play path.
- **Milestone 5**: Market test package with private playable build, capture footage, known issues, and a one-page product pitch.

The product target is a custom-engine open-world city block where combat and ownership visibly reshape the world. Scope stays intentionally narrow until the first trailer-quality slice feels excellent.

## Real Graphics Pipeline
- Windows builds now include a first OpenGL 3.3 render backend that renders the slice through the shared `IRenderBackend` contract and falls back to the SDL pseudo-3D renderer when OpenGL context creation is unavailable.
- Runtime assets are addressed through stable manifest IDs in `src/content/AssetManifest.*` (`enemy_basic`, `parcel_pad`, `library_terminal`, `player_outpost`, `city_block_proxy`) so curated art can replace proxy geometry without gameplay rewrites.
- `AssetManifest` entries now carry source-art bounds and physics defaults so replacing a mesh can also update selection, collision, interaction, and throw behavior in one place.
- First art drop flow: collect license-clean curated assets, normalize in Blender, rig/animate the first enemy in Mixamo, export runtime `.glb` files into `assets/characters` and `assets/city`, then bind them through `AssetManifest`.
- Detailed import/export rules live in `docs/art_pipeline.md`.
- Binary art formats are marked for Git LFS in `.gitattributes`; install Git LFS before committing real `.blend`, `.fbx`, `.glb`, texture, or audio files.
