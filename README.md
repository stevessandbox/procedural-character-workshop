# Procedural Character Workshop

A standalone, reusable toolkit for turning artwork and structured design intent into editable 3D geometry, articulated characters, animation, and exportable game assets.

The first proving ground is the **Justiciar**: reconstruct a recognisable 3D version of the existing 2D character, give it articulated movement, and preserve its distinctive visual identity.

This repository currently implements **Stage 3 — Skeleton and bind pose foundation**. It provides a reusable mesh core, primitive generators, validation, GLB export, a parameterised stylised humanoid generator, and a skeletal hierarchy with bind-pose data. Animation playback, inverse kinematics, AI interpretation, and graphical interfaces belong to later stages.

See [docs/PROJECT_PLAN.md](docs/PROJECT_PLAN.md) for the full vision and staged roadmap, and [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the geometry API, skeleton conventions, and export design.

## Current development stage

**Stage 3 — Skeleton and bind pose foundation**

Implemented now:

- Indexed triangle meshes with positions, normals, UVs, and material indices
- Cube, UV sphere, cylinder, and polygon extrusion generators
- Mesh and model validation
- glTF 2.0 / GLB export with basic PBR materials
- A parameterised stylised humanoid mannequin in a neutral A-pose
- A reusable skeleton with named bones, local and global transforms, and inverse bind matrices
- Rigid association of the existing humanoid part meshes with that skeleton
- Skinned GLB export that keeps the earlier static mesh export path
- Demonstration programs for primitives and the humanoid

## Prerequisites

- A C++17 compiler
- A C compiler, used only to build the vendored cgltf writer
- CMake 3.20 or newer
- A CMake-supported build tool (Ninja, Visual Studio / MSBuild, NMake, or Make)

This machine was verified with:

- Windows 11 Pro 64-bit
- Visual Studio Build Tools 2022 (MSVC 19.44)
- CMake 3.31.6 bundled with those Build Tools
- Ninja 1.12.1 bundled with those Build Tools

CMake and the compiler may not be on the default `PATH`. On Windows, use a Visual Studio developer environment, or invoke the Build Tools copies of CMake and Ninja directly.

No game engine or custom renderer is required. GLB export uses vendored [cgltf 1.15](https://github.com/jkuhlmann/cgltf) (MIT).

## Build and run

From the repository root, in a shell that can find CMake and a C++ compiler:

```text
cmake -S . -B build
cmake --build build
```

On Windows with Visual Studio Build Tools and Ninja:

```text
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Run the application:

```text
build/pcw
```

On Windows the executable is typically `build\pcw.exe`, or `build\Release\pcw.exe` with a multi-config generator.

Run the tests:

```text
ctest --test-dir build --output-on-failure
```

Or run the test executables directly:

```text
build/pcw_tests
build/pcw_geometry_tests
build/pcw_export_tests
build/pcw_humanoid_tests
build/pcw_skeleton_tests
```

Use a clean build directory when verifying from scratch:

```text
cmake -E rm -rf build
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Generate and export primitives

The demonstration is separate from the reusable libraries:

```text
build/pcw_generate_primitives
```

By default it writes:

- `assets/generated/cube.glb`
- `assets/generated/uv_sphere.glb`
- `assets/generated/cylinder.glb`
- `assets/generated/extrusion.glb`
- `assets/generated/primitives.glb`

An optional output directory can be passed as the first argument.

Open the GLB files in any glTF 2.0 compatible viewer or engine. The generator validates each model before export and refuses to write malformed geometry.

## Generate and export a humanoid

The humanoid demonstration is separate from the reusable generator:

```text
build/pcw_generate_humanoid
```

By default it writes:

- `assets/generated/humanoid.glb` — default stylised adult proportions, static export
- `assets/generated/humanoid_alternate.glb` — a taller, broader proportion set, static export
- `assets/generated/humanoid_skinned.glb` — the default humanoid with its bind-pose skeleton
- `assets/generated/humanoid_alternate_skinned.glb` — the alternate humanoid with a skeleton that follows those proportions

An optional output directory can be passed as the first argument. Invalid proportions are rejected before export.

## Geometry conventions

- Right-handed coordinates: `+X` right, `+Y` up, `+Z` forward
- Units are metres
- Front faces use counter-clockwise winding
- Mesh UVs use a lower-left origin; GLB export flips V to match glTF

Full API notes are in [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Repository layout

```text
procedural-character-workshop/
  CMakeLists.txt
  README.md
  docs/
    PROJECT_PLAN.docx
    PROJECT_PLAN.md
    ARCHITECTURE.md
    DEVELOPMENT_LOG.md
  src/
    main.cpp
    geometry/
    humanoid/
    skeleton/
    export/
  tests/
  examples/
    generate_primitives.cpp
    generate_humanoid.cpp
  assets/
    generated/
  third_party/
    cgltf/
```

## Documentation

- [docs/PROJECT_PLAN.md](docs/PROJECT_PLAN.md) — vision, principles, architecture, and seven-stage roadmap
- [docs/PROJECT_PLAN.docx](docs/PROJECT_PLAN.docx) — original plan document
- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) — implemented geometry, skeleton, and export architecture, plus future plans
- [docs/DEVELOPMENT_LOG.md](docs/DEVELOPMENT_LOG.md) — milestone notes, build results, and outstanding issues
- [third_party/README.md](third_party/README.md) — vendored dependency notes
