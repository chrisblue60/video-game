# Art Pipeline & Asset Guide

Artwork is **replaceable data behind stable manifest IDs**. Gameplay asks for an ID
(e.g. `enemy_basic`); `src/content/AssetManifest.*` decides which `.glb`, material,
bounds, and physics belong to it. Drop a correctly named `.glb` in the right folder
and the engine loads it automatically — no code change needed unless dimensions change.

The renderer already loads `.glb` meshes for any placed object; until a real file
exists it falls back to a colored proxy box. So you can replace the game's look
incrementally, one asset at a time.

---

## 1. Art direction (the look we are aiming for)

The current visuals read as gray boxes because the art does not exist yet. Target a
**clean, stylized low-poly look** with **bold, readable silhouettes** and **strong
color-coding by role**, so a player instantly understands what each object is:

| Role | Color language | Examples |
|------|----------------|----------|
| Threat | desaturated **red** | enemies |
| Player / owned | **green** | player outpost, claimed parcel highlight |
| Neutral structure | **concrete gray** | buildings, cover |
| Interactive | **emissive blue** | terminals |
| Claimable | **amber/orange** | build parcel pad |
| Hazard / energy | **emissive purple** | energy props |

Guidelines:
- **Low-poly, flat or lightly shaded.** No baked lighting; the engine shades meshes.
- **One material per asset** (flat base color + roughness/metallic). Textures are
  optional and not required for v1 — match the base colors in the table below.
- **Silhouette first.** Readable at distance beats surface detail.
- **Poly budgets:** props ≤ ~1k tris, characters ≤ ~6k tris, buildings ≤ ~2k tris.
- **Real-world scale in meters** (a person is ~1.7 m tall).

---

## 2. Folders & naming

```
assets/
  characters/   # animated characters         -> enemy_basic.glb
  city/         # buildings, structures, props -> player_outpost.glb, library_terminal.glb, ...
  props/        # portable / tabletop props    -> tabletop_glass.glb, ...
  materials/    # shared textures (optional)
  source/       # editable .blend / .fbx (NOT shipped)
```

**Rule: the runtime file name equals the manifest ID, with a `.glb` extension, in
the folder the manifest points to.** Example: ID `player_outpost` →
`assets/city/player_outpost.glb`. If a file name and ID disagree, the engine cannot
find the art.

---

## 3. Asset spec (what to make)

Dimensions are the live values from `AssetManifest`. Width = `2 × halfWidth`,
Depth is the full Z extent. If your model differs, update the manifest `Bounds(...)`
entry (see section 6) — that one line keeps collision/selection/placeholder sizing in sync.

| Manifest ID | File | What it is | Size W×H×D (m) | Base color (RGB 0-1) | Notes |
|-------------|------|-----------|----------------|----------------------|-------|
| `enemy_basic` | `assets/characters/enemy_basic.glb` | Humanoid attacker | 0.64 × 1.74 × 0.42 | 0.72, 0.16, 0.18 (red) | Rigged + animated (see §5) |
| `player_outpost` | `assets/city/player_outpost.glb` | Player-built structure | 2.10 × 2.25 × 1.35 | 0.12, 0.66, 0.38 (green) | Reads as "yours" |
| `library_terminal` | `assets/city/library_terminal.glb` | Interactive kiosk | 1.04 × 1.55 × 0.55 | 0.10, 0.44, 0.95 (blue) | Emissive |
| `parcel_pad` | `assets/city/parcel_pad.glb` | Claimable ground pad | 4.20 × 0.12 × 3.40 | 0.86, 0.50, 0.14 (amber) | Flat, thin |
| `city_block_proxy` | `assets/city/city_block_proxy.glb` | Modular building / cover | 4.00 × 4.00 × 2.40 | 0.42, 0.46, 0.48 (concrete) | Reused for many buildings; make 2-3 variants later |
| `dining_table` | `assets/city/dining_table.glb` | Physics test table | 3.20 × 0.74 × 1.10 | 0.42, 0.24, 0.12 (wood) | Flat top surface |
| `tabletop_glass` | `assets/props/tabletop_glass.glb` | Tumbler (grabbable) | 0.32 × 0.34 × 0.16 | 0.58, 0.88, 0.96 | Light/fragile |
| `tabletop_metal` | `assets/props/tabletop_metal.glb` | Pan (grabbable) | 0.72 × 0.18 × 0.32 | 0.62, 0.66, 0.70 | Metallic 0.75 |
| `tabletop_wood` | `assets/props/tabletop_wood.glb` | Bowl (grabbable) | 0.60 × 0.24 × 0.30 | 0.64, 0.34, 0.14 | — |
| `tabletop_water` | `assets/props/tabletop_water.glb` | Pitcher (grabbable) | 0.48 × 0.46 × 0.24 | 0.20, 0.54, 0.92 | — |
| `tabletop_energy` | `assets/props/tabletop_energy.glb` | Energy cube (grabbable) | 0.48 × 0.28 × 0.24 | 0.50, 0.20, 0.95 | Emissive |

**Highest impact first:** `enemy_basic`, `player_outpost`, `city_block_proxy`,
`parcel_pad`, `library_terminal` — those fill the city block you see while playing.

---

## 4. Coordinate system & origin

- Engine space: **X right, Y up, Z forward/depth**. Model **Y-up**, facing **−Z**
  (the glTF default, and what the camera looks down). Blender's glTF exporter writes
  Y-up by default — keep that.
- **Origin = gameplay placement point, on the floor:**
  - characters & buildings & terminals & tables: **base center on the floor** (feet/footprint at the origin, model extending up +Y).
  - tabletop props: **center of the contact patch** (the bottom that rests on a surface).
- **Apply all transforms** so scale is `1,1,1` and rotation is `0` before export.

The renderer normalizes a loaded mesh into its gameplay box, so getting **up**,
**facing**, and **origin** right matters more than matching exact dimensions.

---

## 5. Animated characters (enemy_basic)

The enemy needs animation clips. Pipeline:

1. Model or source a humanoid; upload to **Mixamo**, auto-rig, and grab clips.
2. Export the needed actions and combine in Blender into one `.glb` with **named
   actions** (the engine maps clips by name):
   - `idle` — standing (shown when alive and not hit)
   - `run` — moving toward the player
   - `hit` — flinch (shown briefly when shot)
   - `death` — death (shown when killed)
   - `attack` — melee swing (optional, for when it reaches you)
3. Keep the rig modest; export skin + animations in the single `enemy_basic.glb`.

The manifest already registers these clip names for `enemy_basic`; the loader plays
them by name, so matching the names is what matters.

---

## 6. Binding into the engine

Each asset is one entry in `src/content/AssetManifest.cpp`:

```cpp
{"player_outpost",
 MeshAsset{"player_outpost_mesh", "assets/city/player_outpost.glb"},
 MaterialAsset{"player_owned_material", 0.12F, 0.66F, 0.38F, /*metallic*/0.10F, /*rough*/0.62F, /*emissive*/false},
 Bounds(/*halfWidth*/1.05F, /*height*/2.25F, /*depth*/1.35F, /*collisionRadius*/1.0F, /*interactionRadius*/2.0F, /*centerY*/1.125F),
 ...}
```

- To **replace art only:** drop the correctly named `.glb` in the folder. Done — it
  loads next run. (No manifest edit needed if dimensions are unchanged.)
- To **change size/feel:** update `Bounds(...)` and the `MaterialAsset` color to match
  your model. Measure the model's bounding box in Blender (N-panel → Item → Dimensions).
- `centerY` is the model's vertical center above the floor (≈ height ÷ 2 for a
  floor-standing object).

Optional source-mesh node names a future importer will promote automatically:
`COL_main` (collider), `GRAB_main` (grab volume), `LOC_<name>` (socket), `FX_<name>` (effect).

---

## 7. Blender export checklist

1. Save the editable `.blend` in `assets/source/` (e.g. `assets/source/player_outpost.blend`).
2. Scene units: **Metric**, scale 1.0; model in meters.
3. Set the **origin** per §4 (Object → Set Origin), place the object at world origin.
4. **Apply All Transforms** (Object → Apply → All Transforms).
5. One **material** with the base color from the table (Principled BSDF: Base Color,
   Roughness, Metallic; enable Emission for emissive entries).
6. `File → Export → glTF 2.0 (.glb)`:
   - Format: **glTF Binary (.glb)**
   - Include: **Selected Objects** (and, for characters, **Animation** + skinning)
   - Transform: **+Y Up** (default)
7. Save to the folder/name from the table (e.g. `assets/city/player_outpost.glb`).
8. Update the `AssetManifest` entry only if dimensions/material changed.
9. Verify:

```powershell
cmake --build --preset windows-vs2022-debug
ctest --preset windows-vs2022-debug
.\build-vs2022\Debug\engine_playtest.exe
```

---

## 8. Git LFS

Binary art (`.blend`, `.fbx`, `.glb`, `.gltf`, textures, audio) is tracked via Git
LFS (see `.gitattributes`). Run `git lfs install` once before committing new art so
the files are stored as LFS objects, not raw blobs.
