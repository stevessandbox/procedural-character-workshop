# Procedural Character Workshop

A standalone, reusable toolkit for turning artwork and structured design intent into editable 3D geometry, articulated characters, animation, and exportable game assets.

The first proving ground is the **Justiciar**: reconstruct a recognisable 3D version of the existing 2D character, give it articulated movement, and preserve its distinctive visual identity.

This repository currently implements **Stage 9B.10 — Reference-guided hybrid breastplate proof of concept**. It provides a reusable mesh core, primitive generators, validation, GLB export, a parameterised stylised humanoid generator, a skeletal hierarchy with bind-pose data, a reusable skeletal animation system, connected deformable humanoid geometry, automatic vertex weights, CPU linear blend skinning, a modular assembly path for hands, clothing, armour, equipment, and materials, a reusable IK and weapon-grip path, foundational two-handed weapon holds, reusable helmet, shield, chest-emblem, and sword generators, a reusable layered plate armour kit, reusable clothing underlayers with an asymmetric mantle, reusable hair and beard generators, assembled unhelmeted and helmeted Solace Justiciar loadouts, and a small GLB import path that can place an authored breastplate into that assembly. Cloth simulation, AI interpretation, and graphical interfaces belong to later stages.

See [docs/PROJECT_PLAN.md](docs/PROJECT_PLAN.md) for the full vision and staged roadmap, and [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the geometry API, skeleton conventions, animation system, character construction, IK, and export design.

## Current development stage

**Stage 9B.10 — Reference-guided hybrid breastplate proof of concept**

Implemented now:

- Indexed triangle meshes with positions, normals, UVs, and material indices
- Cube, UV sphere, cylinder, and polygon extrusion generators
- Mesh and model validation
- glTF 2.0 / GLB export with basic PBR materials
- A parameterised stylised humanoid mannequin in a neutral A-pose
- A reusable skeleton with named bones, local and global transforms, and inverse bind matrices
- Rigid association of the existing humanoid part meshes with that skeleton
- Connected deformable humanoid geometry with continuous arms and legs
- Automatic four-influence vertex weights and CPU linear blend skinning
- Skinned GLB export that keeps the earlier static mesh export path
- Named animation clips, interpolation, playback, and crossfade blending
- Demonstration idle, walk, attack, and bend clips with animated GLB export
- Parameterised hands with a palm, thumb, four fingers, and finger joints
- An articulated 52-bone humanoid skeleton that keeps the original 22-bone hierarchy
- Reusable clothing, armour, attachment points, equipment, and metallic-roughness materials
- Modular character assembly that exports a complete skinned GLB
- Two-bone inverse kinematics with pole targets, reach clamping, and basic joint limits
- Humanoid arm and leg chains resolved from skeleton bone names
- Applied hand poses and a reusable weapon-grip solve that keeps the existing attachment points
- Parameterised palm alignment, finger wrap, and reusable one-handed and two-handed sword grip definitions
- Two-handed grip solving that treats the weapon as the shared object held by both hands
- Worn reconstruction materials, per-mesh material assignment, and rigid plate binding
- Forearm and chest attachment points for later shield and emblem equipment
- Reusable enclosed helmet, round shield, chest emblem, and refined sword generators
- Multi-part equipment with explicit material assignments and rigid attachment binding
- Reusable layered plate armour generators for torso, shoulders, arms, hands, and legs
- Reusable clothing underlayers and an asymmetric mantle with configurable materials
- Reusable short-hair and trimmed-beard generators with separate materials and rigid head-bone attachment
- Named Solace Justiciar specifications that assemble the existing reusable systems into unhelmeted and helmeted loadouts
- A shared stylised head surface with readable brow, nose, cheeks, jaw, and eye-socket definition, used by the deformable head, hair, and beard
- Inner-shoulder cloth yokes, modest plate and helmet fit refinements, and a dedicated armed presentation pose that leaves the bind pose unchanged
- Shaped breastplate, limb plates, solid round shield, tapered one-handed sword, and a more practical enclosed helmet silhouette
- A reusable GLB import path that loads authored meshes, preserves geometry, normals, and UVs, maps materials, and binds them rigidly through `CharacterSpec`
- An authored Justiciar breastplate used by the default Justiciar loadout, with the original procedural breastplate generator kept for comparison
- Demonstration programs for primitives, the humanoid, animation playback, a modular warrior, IK weapon handling, two-handed grips, hard-surface equipment, the plate armour kit, the mantle, head details, and the Justiciar

## Prerequisites

- A C++17 compiler
- A C compiler, used to build the vendored cgltf reader and writer
- CMake 3.20 or newer
- A CMake-supported build tool (Ninja, Visual Studio / MSBuild, NMake, or Make)

This machine was verified with:

- Windows 11 Pro 64-bit
- Visual Studio Build Tools 2022 (MSVC 19.44)
- CMake 3.31.6 bundled with those Build Tools
- Ninja 1.12.1 bundled with those Build Tools

CMake and the compiler may not be on the default `PATH`. On Windows, use a Visual Studio developer environment, or invoke the Build Tools copies of CMake and Ninja directly.

No game engine or custom renderer is required. GLB export and the authored-mesh import path use vendored [cgltf 1.15](https://github.com/jkuhlmann/cgltf) (MIT).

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
build/pcw_animation_tests
build/pcw_skinning_tests
build/pcw_character_tests
build/pcw_ik_tests
build/pcw_grip_tests
build/pcw_equipment_tests
build/pcw_armour_tests
build/pcw_mantle_tests
build/pcw_head_tests
build/pcw_justiciar_tests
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
- `assets/generated/humanoid_animated.glb` — the default skinned humanoid with idle, walk, and attack clips
- `assets/generated/humanoid_deformable.glb` — the connected deformable humanoid in the bind pose
- `assets/generated/humanoid_deformable_animated.glb` — the deformable humanoid with idle, walk, attack, and bend clips

An optional output directory can be passed as the first argument. Invalid proportions are rejected before export. The rigid mannequin files remain available.

## Play and export demonstration animations

```text
build/pcw_animate_humanoid
```

This writes `assets/generated/humanoid_animated.glb` and `assets/generated/humanoid_deformable_animated.glb`. It prints sampled bone positions for idle, walk, attack, looping, crossfade, and bind-pose restoration, then reports a deformed arm sample from the bend clip.

## Assemble and export a modular character

The character demonstration uses the reusable construction modules. It does not hardcode a named character.

```text
build/pcw_generate_character
```

By default it writes `assets/generated/modular_warrior.glb`: a deformable humanoid with articulated hands, tunic, trousers, boots, gloves, belt, chest and shoulder armour, and a sword placed on the right-hand attachment point.

An optional output directory can be passed as the first argument. Clothing, armour, and equipment remain separate meshes. Garments stay skinned with automatic body weights. Plate pieces bind rigidly to one bone. Materials are assigned per mesh name. Equipment is placed by attachment transforms and bound rigidly to the attachment bone. The modular warrior still uses `cloth` and `metal`.

## Demonstrate inverse kinematics and weapon handling

```text
build/pcw_demonstrate_ik
```

By default it writes:

- `assets/generated/modular_warrior_ik.glb` — the modular warrior with clips `reach`, `elbow_pole`, `leg_reach`, `open_hand`, `fist`, `grip`, and `grip_reach`
- `assets/generated/modular_warrior_grip.glb` — a posed export of the same warrior holding the sword in the right hand

An optional output directory can be passed as the first argument. The demonstration uses the existing modular warrior. The IK module itself does not depend on that character.

## Demonstrate weapon contact and two-handed grips

```text
build/pcw_demonstrate_grips
```

By default it writes:

- `assets/generated/modular_warrior_grip_existing.glb` — the Stage 7 one-handed sword hold
- `assets/generated/modular_warrior_grip.glb` — the improved one-handed sword hold with palm alignment and finger wrap
- `assets/generated/modular_warrior_grips.glb` — clips `one_handed` and `one_handed_move`
- `assets/generated/modular_warrior_two_handed.glb` — a two-handed sword hold
- `assets/generated/modular_warrior_two_handed_move.glb` — clips `two_handed` and `two_handed_move`

An optional output directory can be passed as the first argument. The demonstration uses the existing modular warrior. Grip definitions stay independent of character identity.

## Generate hard-surface equipment

```text
build/pcw_generate_equipment
```

By default it writes:

- `assets/generated/equipment_helmet.glb` — enclosed helmet with ridges and trim
- `assets/generated/equipment_shield.glb` — round shield with rim, boss, and face details
- `assets/generated/equipment_emblem.glb` — raised chest emblem
- `assets/generated/equipment_sword.glb` — refined sword with separate blade, grip, guard, and pommel
- `assets/generated/modular_warrior_equipment.glb` — the modular warrior with the helmet on `head` and the shield on `left_forearm`

An optional output directory can be passed as the first argument. The generators stay independent of character identity. The complete Justiciar is not assembled in this stage.

## Generate layered plate armour

```text
build/pcw_generate_armour
```

By default it writes:

- `assets/generated/armour_plate_kit.glb` — the standalone plate kit in bind-pose body space
- `assets/generated/armoured_humanoid.glb` — a generic armoured humanoid using the modular warrior body, clothing, and sword, with the plate kit instead of primitive armour
- `assets/generated/armoured_humanoid_animated.glb` — the same character with idle, walk, attack, bend, bent-elbow, and bent-knee clips

An optional output directory can be passed as the first argument. The plate generators stay independent of character identity. The modular warrior still uses the original primitive armour path. The complete Justiciar is not assembled in this stage.

## Generate mantle and clothing underlayers

```text
build/pcw_generate_mantle
```

By default it writes:

- `assets/generated/mantle_underlayer_kit.glb` — standalone underlayers, mantle, trim, and clasps
- `assets/generated/mantled_humanoid.glb` — a generic mantled humanoid using underlayers, the plate kit, and the mantle
- `assets/generated/mantled_unarmoured.glb` — the same underlayers and mantle without plate armour
- `assets/generated/mantled_humanoid_animated.glb` — the armoured mantled character with idle, walk, attack, and bend clips

An optional output directory can be passed as the first argument. The underlayer and mantle generators stay independent of character identity. The modular warrior still uses the original clothing path. Hair, beard, and the complete Justiciar are not assembled in this stage.

## Generate hair, beard, and head details

```text
build/pcw_generate_head
```

By default it writes:

- `assets/generated/head_detail_kit.glb` — standalone hair and beard meshes
- `assets/generated/haired_humanoid.glb` — a generic unhelmeted humanoid with short hair and a trimmed beard
- `assets/generated/hair_only_humanoid.glb` — the same body with hair and no beard
- `assets/generated/beard_only_humanoid.glb` — the same body with a beard and no hair
- `assets/generated/helmeted_humanoid.glb` — the same head construction with the existing helmet attached and hair omitted
- `assets/generated/haired_humanoid_animated.glb` — the haired humanoid with idle, walk, attack, and bend clips

An optional output directory can be passed as the first argument. The hair and beard generators stay independent of character identity. The helmet remains separate removable equipment.

## Assemble and export the Solace Justiciar

```text
build/pcw_generate_justiciar
```

By default it writes:

- `assets/generated/justiciar_unhelmeted.glb` — the unhelmeted Justiciar in bind pose, with hair, beard, underlayers, the authored breastplate, remaining plate, mantle, sword, shield, and chest emblem
- `assets/generated/justiciar_helmeted.glb` — the same underlying character with the enclosed helmet equipped and hair and beard omitted
- `assets/generated/justiciar_unhelmeted_animated.glb` — the unhelmeted Justiciar with idle, walk, attack, and bend clips
- `assets/generated/justiciar_helmeted_animated.glb` — the helmeted Justiciar with the same clips
- `assets/generated/justiciar_unhelmeted_armed.glb` — the unhelmeted Justiciar in the armed presentation pose
- `assets/generated/justiciar_armed.glb` — the same unhelmeted armed presentation, kept for continuity
- `assets/generated/justiciar_helmeted_armed.glb` — the helmeted Justiciar in the same armed presentation pose
- `assets/generated/justiciar_procedural.glb` — the same Justiciar loadout with the original procedural breastplate
- `assets/generated/breastplate_procedural.glb` — the procedural breastplate and trim alone
- `assets/generated/breastplate_authored.glb` — the authored breastplate and trim alone

An optional output directory can be passed as the first argument. The Justiciar values live in the named specifications. Generic generators stay independent of character identity. The modular warrior assets remain separate. The helmet remains removable equipment. Bind-pose exports stay in the bind pose. Armed presentation files keep the skinned bind-pose mesh and play a hold clip named `armed`.

The authored breastplate lives at `assets/authored/justiciar_breastplate.glb`. It is built in PCW bind-pose coordinates: metres, `+X` right, `+Y` up, `+Z` forward, origin at the world origin. Mesh names are `breastplate` and `breastplate_trim`. Material names match the workshop library: `steel_blackened` and `gold_worn`. `assets/authored/author_justiciar_breastplate.py` rebuilds that file in Blender. The default Justiciar specification references the authored file through `ImportedAssetRef`. `make_solace_justiciar_procedural_spec` keeps the original generator. Replacing the authored breastplate does not require a change to generic assembly code.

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
    JUSTICIAR_RECONSTRUCTION_PLAN.md
  src/
    main.cpp
    geometry/
    humanoid/
    skeleton/
    animation/
    skinning/
    character/
    ik/
    export/
  tests/
  examples/
    generate_primitives.cpp
    generate_humanoid.cpp
    animate_humanoid.cpp
    generate_character.cpp
    demonstrate_ik.cpp
    demonstrate_grips.cpp
    generate_equipment.cpp
    generate_armour.cpp
    generate_mantle.cpp
    generate_head.cpp
    generate_justiciar.cpp
  assets/
    authored/
    generated/
  third_party/
    cgltf/
```

## Documentation

- [docs/PROJECT_PLAN.md](docs/PROJECT_PLAN.md) — vision, principles, architecture, and seven-stage roadmap
- [docs/PROJECT_PLAN.docx](docs/PROJECT_PLAN.docx) — original plan document
- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) — implemented geometry, skeleton, animation, skinning, character construction, IK, weapon contact, and export architecture, plus future plans
- [docs/JUSTICIAR_RECONSTRUCTION_PLAN.md](docs/JUSTICIAR_RECONSTRUCTION_PLAN.md) — Stage 9B.1 reconstruction audit and later Justiciar milestones
- [docs/DEVELOPMENT_LOG.md](docs/DEVELOPMENT_LOG.md) — milestone notes, build results, and outstanding issues
- [third_party/README.md](third_party/README.md) — vendored dependency notes
