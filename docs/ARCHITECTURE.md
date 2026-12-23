# Architecture

This document describes the Procedural Character Workshop architecture. Implemented Stage 1 features are listed separately from later planned systems.

## Proposed system architecture

The workshop is intended as a modular, engine-independent pipeline.

| Component | Planned responsibility | Status |
| --- | --- | --- |
| Geometry core | Mesh construction and validation: vertices, faces, normals, UVs, primitives, custom shapes, and mesh operations. | Implemented for Stage 1 primitives |
| Materials and surfaces | Material assignment, colour, texture coordinates, and exportable surface data. | Basic materials and UVs implemented |
| Rigging system | Joint hierarchy, bind poses, limb lengths, constraints, attachment points, and deformation. | Future |
| Animation system | Procedural poses, inverse kinematics, pose blending, idle and locomotion, plus authored action poses. | Future |
| AI artwork interpreter | Analyses sprites and references and produces structured character descriptions and parameter proposals. | Future |
| Asset assembly and export | Combines generated components, validates assets, and exports GLB and other interchange formats. | Basic GLB export implemented |
| Workshop interface and viewer | A later interface for importing references, editing parameters, previewing models, and managing exports. | Future |

The intended long-term flow remains:

1. Artwork and structured design intent remain the design authority.
2. Optional AI interpretation proposes parameters for review.
3. Geometry, materials, rigging, and animation systems construct editable assets.
4. Assembly and export produce portable files such as GLB for Godot, Unreal, and other tools.
5. A later workshop interface supports inspection and editing.

The first test character is the Justiciar. Evaluation criteria are recognisability, silhouette, proportion, component editability, articulation, and export.

## Implemented Stage 1 modules

Geometry generation is independent of file export.

```text
src/geometry/     mesh representation, conventions, primitives, validation
src/export/       GLB writer
examples/         demonstration program
third_party/cgltf vendored glTF writer/reader used only by export and export tests
```

CMake targets:

| Target | Role |
| --- | --- |
| `pcw_core` | Project identity strings used by the existing application and foundation tests |
| `pcw_geometry` | Mesh types, primitive generators, and validation |
| `pcw_cgltf` | Vendored cgltf implementation |
| `pcw_export` | GLB export; depends on `pcw_geometry` |
| `pcw` | Existing command-line application |
| `pcw_generate_primitives` | Stage 1 demonstration |
| `pcw_tests` | Foundation tests |
| `pcw_geometry_tests` | Primitive and validation tests |
| `pcw_export_tests` | GLB export and read-back tests |

## Geometry API

Public headers live under `src/geometry/` and `src/export/`.

### Mesh representation

`pcw::Vertex` stores:

- `position` (`Vec3`)
- `normal` (`Vec3`)
- `uv` (`Vec2`)

`pcw::Mesh` stores:

- `name`
- `vertices`
- `indices` — triangle list, three indices per face
- `material_index`

`pcw::Material` stores a name, linear RGB base colour, metallic, roughness, and alpha.

`pcw::Model` is the exportable assembly of meshes and materials.

### Generators

| Function | Parameters | Result |
| --- | --- | --- |
| `make_cube` | full extents `size`, `center` | 24-vertex cube with per-face normals and UVs |
| `make_uv_sphere` | `radius`, `segments`, `rings`, `center` | Y-up UV sphere |
| `make_cylinder` | `radius`, `height`, `segments`, `capped`, `center` | Y-up cylinder, optionally capped |
| `make_extrusion` | XY `polygon`, `depth`, `center` | Extrusion along Z; concave simple polygons allowed |

Invalid generator parameters throw `pcw::GeometryError`.

### Validation

`validate_mesh` and `validate_model` return a `ValidationReport`. Validation reports errors rather than accepting malformed geometry.

Checked conditions include:

- Non-empty vertices and indices
- Finite positions, UVs, and normals
- Index count divisible by 3
- Indices inside the vertex range
- No repeated-index or near-zero-area triangles
- Unit-length normals
- Triangle winding consistent with vertex normals
- Material indices inside the model material list

Export calls `validate_model` and refuses to write an invalid model.

## Coordinate conventions

These conventions belong to the geometry core and are documented in `src/geometry/conventions.hpp`.

| Topic | Convention |
| --- | --- |
| Handedness | Right-handed |
| Axes | `+X` right, `+Y` up, `+Z` forward |
| Units | Metres |
| Winding | Counter-clockwise front faces |
| Mesh UVs | `(0, 0)` lower-left, U right, V up |
| Cube / sphere / cylinder placement | Centred on the supplied `center` |
| Cylinder axis | `+Y` |
| Extrusion | Polygon in XY, extruded along Z and centred on `center.z` |

GLB export flips V because glTF 2.0 texture space places `(0, 0)` at the upper left. No axis conversion is required because the core already matches glTF's right-handed Y-up system.

## GLB export

`pcw::export_glb(model, path)` writes a glTF 2.0 binary file containing:

- One node and mesh per `Mesh`
- `POSITION`, `NORMAL`, and `TEXCOORD_0`
- 32-bit indices
- One metallic-roughness material per `Material`

The writer uses vendored cgltf 1.15. Geometry headers do not include cgltf.

## Technology choices and rationale

| Choice | Status | Rationale |
| --- | --- | --- |
| C++17 | Selected | Matches the existing foundation and is sufficient for the geometry core. |
| CMake + Ninja | Selected | Reproducible builds on the verified Windows toolchain. |
| In-house mesh core | Selected | Keeps generation, validation, and later character construction under project control. |
| cgltf 1.15 | Selected for export | MIT, no extra dependencies, C99, writes GLB, supports meshes and materials, and can grow to skins and animation later. |
| tinygltf C++ v2 | Not selected | The upstream project now treats the C++ header as legacy/`attic` code. |
| tinygltf v3 | Not selected | Current mainline is a C11 rewrite; heavier than needed for Stage 1 export. |
| Hand-written GLB encoder | Not selected | An established writer reduces format risk as the asset schema grows. |
| Assimp | Not selected | Far larger than Stage 1 needs. |
| Game engine or custom renderer | Out of scope | Preview remains an external viewer or engine. |
| Blender | Optional later | Useful for inspection, not required by the pipeline. |

## Not implemented (future plans)

1. **Stage 2 — Procedural humanoid**
2. **Stage 3 — Articulated movement**
3. **Stage 4 — Character construction**, including the Justiciar reconstruction
4. **Stage 5 — AI artwork interpretation**
5. **Stage 6 — Workshop interface**
6. **Stage 7 — Expansion**

Stage 1 also leaves textures, skinning, morph targets, and multi-format export for later work.

## Scope boundaries

- Approved artwork remains authoritative.
- Generated assets should stay editable.
- Additional modules should be introduced only when a stage needs them.
- The workshop stays independent of a game engine and of the Godot auto-battler and Little Boat Game.
