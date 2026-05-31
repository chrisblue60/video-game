# Art Pipeline

This project treats artwork as replaceable data behind stable manifest IDs. Gameplay code should ask for an asset ID such as `tabletop_glass`; the manifest decides which `.glb` file, material, bounds, and physics defaults belong to that ID.

## Runtime Format

- Use `.glb` for runtime assets in `assets/characters`, `assets/city`, and `assets/props`.
- Keep editable source files in `assets/source`.
- Track binary art through Git LFS. The repo already marks `.blend`, `.fbx`, `.glb`, `.gltf`, texture, and audio extensions in `.gitattributes`.

## Scale And Orientation

- Model in real-world meters.
- Apply transforms before export so scale is `1,1,1`.
- Engine space is `X` right, `Y` up, `Z` forward/depth.
- Put object origins at the gameplay placement point:
  - characters: feet midpoint on the floor
  - props: center of the contact patch on the table or floor
  - buildings/terminals/tables: base center on the floor

## Bounds And Hitboxes

Every runtime asset entry in `src/content/AssetManifest.*` has `AssetBounds`:

```cpp
Bounds(halfWidth, height, depth, collisionRadius, interactionRadius, centerY)
```

These values are the current source of truth for selection, collision, interaction, and placeholder render sizing. Measure the art bounds in Blender, then update the manifest entry when replacing art. This keeps art swaps local to the manifest instead of scattering collision changes through gameplay code.

For future importer work, keep this naming convention in source files:

- `COL_main`: optional exact gameplay collider mesh.
- `GRAB_main`: optional grab/interaction volume.
- `LOC_<name>`: optional attachment or spawn locator.
- `FX_<name>`: optional effect locator.

The current runtime does not parse those nodes yet, but using those names now lets a later glTF importer promote them into `AssetBounds`, interaction volumes, sockets, and physics shapes without re-exporting all art.

## Blender Export Checklist

1. Put source `.blend` under `assets/source`.
2. Apply transforms and clean pivots.
3. Use simple materials first: base color, roughness, metallic, alpha where needed.
4. Export selected object(s) to `.glb`.
5. Place the `.glb` in:
   - `assets/characters` for characters and animation clips
   - `assets/city` for city/block/building/parcel assets
   - `assets/props` for table props and portable objects
6. Add or update the matching `AssetManifest` entry.
7. Run:

```powershell
cmake --preset windows-vs2022
cmake --build --preset windows-vs2022-debug
ctest --preset windows-vs2022-debug
```

## Character Notes

Humanoid characters can be rigged through Mixamo from FBX/OBJ/ZIP source uploads, then normalized in Blender and exported to runtime `.glb`. Keep animation clips named by action (`idle`, `run`, `hit`, `death`, `attack`) so `AssetManifest` can map them predictably.
