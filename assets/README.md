# Art Pipeline Drop Zones

This tree is intentionally small for the first trailer-quality one-block slice.

- `source/`: original vendor files, Blender work files, and Mixamo FBX exports.
- `characters/`: normalized runtime-ready character `.glb` files and animation clips.
- `city/`: runtime-ready city block, parcel, terminal, prop, and player-structure `.glb` files.
- `props/`: runtime-ready portable object `.glb` files such as tabletop physics test objects.
- `materials/`: shared texture sets and future cooked `.dds` output.

Runtime code should reference stable manifest IDs from `AssetManifest` instead of hardcoding vendor file names.
See `docs/art_pipeline.md` for naming, bounds, collider, and export conventions.
