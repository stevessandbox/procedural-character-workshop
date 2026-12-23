# Development log

## 2026-12-23 — Setup milestone

Established the standalone repository foundation for the Procedural Character Workshop. This milestone stops at project setup. Stage 1 geometry work has not started.

### Work completed

- Converted `docs/PROJECT_PLAN.docx` to `docs/PROJECT_PLAN.md` and retained the original DOCX.
- Inspected the local toolchain without assuming tools were on `PATH`.
- Created the CMake / C++ foundation, application entry point, and separate test executable.
- Added README, architecture notes, and this log.
- Reserved `examples/` and `assets/` for later sample output and reference material.

### Environment recorded during setup

| Item | Result |
| --- | --- |
| Operating system | Microsoft Windows 11 Pro, version 10.0.26300, 64-bit |
| Architecture | AMD64 |
| C++ compiler | MSVC 19.44.35221.0 (`cl` 14.44.35207), Visual Studio Build Tools 2022 17.14.21 |
| CMake | 3.31.6-msvc6, bundled with Visual Studio Build Tools |
| CTest | 3.31.6-msvc6 |
| Ninja | 1.12.1, bundled with Visual Studio Build Tools |
| MSBuild | 17.14.23 |
| NMake | 14.44.35221.0 |
| Other compilers on `PATH` | None. `g++`, `gcc`, `clang++`, and `clang` were not found. |
| Default `PATH` | `cmake`, `ctest`, `cl`, `ninja`, `nmake`, and `msbuild` were not on the default `PATH`. They are available after Visual Studio developer environment initialisation. |
| Other tools present | Git 2.41.0.windows.1, Python 3.11.4, Windows SDK 10.0.26100.0 |
| Package managers / 3D tools checked | Chocolatey and winget present. vcpkg, Conan, Blender, Godot, and Unreal Engine were not found in the locations checked. |

### Dependencies selected

- C++17 standard library only
- CMake 3.20 or newer as the build system
- No third-party libraries
- No game engine
- No custom renderer

GLB remains the planned interchange format from the project plan. The specific export library is deferred to the start of Stage 1.

### Build and test commands

These commands were run from the repository root after initialising the Visual Studio x64 environment with `vcvars64.bat`. The `build/` directory was deleted first so the verification started from a clean tree.

```text
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
build\pcw.exe
build\pcw_tests.exe
ctest --test-dir build --output-on-failure
```

### Actual results

Configure succeeded with MSVC 19.44.35221.0. The Ninja build completed all 6 steps: `pcw_core`, `pcw.exe`, and `pcw_tests.exe`.

Application output:

```text
Procedural Character Workshop
Version: 0.1.0
Stage: Setup milestone
Repository foundation, CMake build, and test executable. Stage 1 geometry work has not started.
```

Application exit code: `0`

Test executable output:

```text
PASS: project name
PASS: project version
PASS: current stage
PASS: stage summary is present
All foundation tests passed
```

Test executable exit code: `0`

CTest:

```text
1/1 Test #1: foundation .......................   Passed    0.02 sec
100% tests passed, 0 tests failed out of 1
```

CTest exit code: `0`

### Plan conversion check

The Markdown plan was compared with the DOCX paragraph text. All source paragraphs are present, including the vision, guiding principles, seven architecture components, seven stages in order, Justiciar requirements, scope boundaries, and technology direction. The original DOCX remains in `docs/`.

### Outstanding issues

- CMake and the MSVC toolchain are installed with Visual Studio Build Tools 2022, but they are not on the default system `PATH`. Builds currently need a Visual Studio developer environment or explicit tool paths.
- No GCC, Clang, or MinGW toolchain was found. The project is written to be portable, but only MSVC has been verified on this machine.
- The Stage 1 GLB/export dependency has not been chosen yet. That choice belongs to the next implementation milestone.
- `examples/` and `assets/` are empty placeholders.
- Stage 1 geometry generation, validation, and GLB export have not started, by design.

### Next action

Choose the initial Stage 1 build/export dependencies if a library is needed, then implement the geometry foundation only. Do not begin humanoid construction, rigging, AI interpretation, or the workshop UI until Stage 1 has been demonstrated and verified.

## 2026-12-23 — Stage 1 geometry foundation

Implemented the reusable geometry core and the first GLB export path. Humanoid construction and later stages were not started.

### Work completed

- Added a mesh representation with positions, triangle indices, normals, UVs, and material indices.
- Documented right-handed, Y-up, metre, counter-clockwise conventions.
- Implemented cube, UV sphere, cylinder, and polygon extrusion generators.
- Added validation for empty meshes, non-finite data, bad indices, degenerate triangles, normals, and winding.
- Selected and vendored cgltf 1.15 for glTF 2.0 / GLB writing.
- Added a demonstration executable and generated sample assets under `assets/generated/`.
- Preserved the original project plan documents and the existing foundation tests.

### Dependency decision

Evaluated cgltf 1.15, tinygltf v3, the deprecated tinygltf C++ header, Assimp, and a hand-written GLB encoder.

Selected cgltf 1.15 because it is MIT-licensed, has no further dependencies, writes GLB, supports meshes and materials, and already covers future glTF features such as skins and animation. Geometry generation does not depend on it.

### Build and test commands

From a deleted `build/` directory, after `vcvars64.bat`:

```text
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
build\pcw_generate_primitives.exe assets\generated
```

Khronos glTF Validator 2.0.0-dev.3.10 was then run on the generated files.

### Actual results

The clean Ninja build completed with MSVC 19.44.35221.0.

CTest:

```text
1/3 Test #1: foundation .......................   Passed    0.22 sec
2/3 Test #2: geometry .........................   Passed    0.22 sec
3/3 Test #3: export ...........................   Passed    0.24 sec
100% tests passed, 0 tests failed out of 3
```

Geometry tests cover the four primitives, outward winding, and invalid inputs. Export tests parse each GLB, load buffers, call `cgltf_validate`, and check that base colours survive.

The demonstration wrote `cube.glb`, `uv_sphere.glb`, `cylinder.glb`, `extrusion.glb`, and `primitives.glb`.

Khronos validator results, all with exit code 0:

| File | Errors | Warnings |
| --- | --- | --- |
| `cube.glb` | 0 | 0 |
| `uv_sphere.glb` | 0 | 0 |
| `cylinder.glb` | 0 | 0 |
| `extrusion.glb` | 0 | 0 |
| `primitives.glb` | 0 | 0 |

Hints reported missing `bufferView.target` values and unused UV accessors. cgltf omits `target` because the glTF specification allows it to be inferred, and UVs are unused until textures exist.

A temporary three.js viewer opened every generated GLB:

- `primitives.glb`: 4 meshes, 1120 triangles, cube, sphere, cylinder, and L-shaped extrusion visible
- `cube.glb`: 1 mesh, 12 triangles, 1.00 × 1.00 × 1.00
- `uv_sphere.glb`: 1 mesh, 960 triangles, 1.00 × 1.00 × 1.00
- `cylinder.glb`: 1 mesh, 128 triangles, 0.80 × 1.00 × 0.80
- `extrusion.glb`: 1 mesh, 20 triangles, 0.90 × 0.90 × 0.25

### Outstanding issues

- CMake and MSVC remain off the default `PATH`.
- Only MSVC has been verified on this machine.
- Materials are colour-only. Texture images, texture coordinates in use, and `bufferView.target` hints are not addressed yet.
- Extrusion supports simple polygons. Self-intersecting polygons are not guaranteed to triangulate.
- There is no mesh welding, normal smoothing control, or transform hierarchy beyond one node per mesh.
- Stage 2 humanoid construction has not started.

### Next action

Begin Stage 2 only: a parameterised humanoid built from the existing primitive and extrusion generators. Do not add rigging, animation, AI interpretation, or a workshop UI in that step.

## 2026-12-23 — Stage 2 procedural humanoid

Added a parameterised stylised humanoid generator on top of the Stage 1 geometry core. Rigging, animation, clothing, and later stages were not started.

### Work completed

- Added `src/humanoid/` with `HumanoidParams`, layout, validation, and `make_humanoid`.
- Built the mannequin from named part meshes using the existing sphere, cylinder, and cube generators, plus a tapered torso.
- Placed the figure in a neutral A-pose on the ground plane, facing `+Z`.
- Added `pcw_generate_humanoid`, which writes `assets/generated/humanoid.glb` and `assets/generated/humanoid_alternate.glb`.
- Added humanoid tests and kept the Stage 1 tests passing.
- Updated README and architecture notes. The original project plan documents were left unchanged.

### Build and test commands

```text
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
build\pcw_generate_humanoid.exe assets\generated
```

### Actual results

A clean Ninja build from a deleted `build/` directory succeeded with MSVC 19.44.35221.0.

CTest:

```text
1/4 Test #1: foundation .......................   Passed    0.23 sec
2/4 Test #2: geometry .........................   Passed    0.23 sec
3/4 Test #3: export ...........................   Passed    0.24 sec
4/4 Test #4: humanoid .........................   Passed    0.23 sec
100% tests passed, 0 tests failed out of 4
```

The humanoid tests cover default generation, alternate proportions, part names, mesh validation, invalid parameters, ground placement, and GLB export.

Generated samples:

- `humanoid.glb` — default proportions, height 1.838 m, 16 parts
- `humanoid_alternate.glb` — broader and taller proportions, height 2.044 m, 16 parts

Khronos glTF Validator 2.0.0-dev.3.10 reported 0 errors and 0 warnings for both files.

A temporary three.js viewer opened both files. The default mannequin showed a head, neck, tapered torso, pelvis, A-pose arms, separated hands, legs, and forward-pointing feet. The alternate mannequin was visibly broader and taller.

### Outstanding issues

- CMake and MSVC remain off the default `PATH`.
- The mannequin is a set of overlapping part meshes, not a welded character mesh.
- Elbows and knees are straight. There is no skeleton or skinning.
- `height` must agree with the stacked body lengths.
- Stage 3 articulation has not started.

### Next action

Begin Stage 3 only: a joint hierarchy and bind pose for the existing humanoid. Do not add animation playback, clothing, AI interpretation, or a workshop UI in that step.

## 2026-12-23 — Stage 3 skeleton and bind pose

Added a reusable skeleton, a humanoid bind-pose hierarchy, rigid mesh association, and skinned GLB export. Animation playback, inverse kinematics, facial rigging, clothing, AI interpretation, and the workshop interface were not started.

### Work completed

- Added `src/skeleton/` with named bones, parent-child indices, local transforms, computed global transforms, inverse bind matrices, and skeleton validation.
- Generated a 22-bone humanoid hierarchy from `HumanoidParams` and `layout_humanoid`. Joint positions follow the generated dimensions and A-pose.
- Used the existing A-pose as the bind pose and stored inverse bind matrices from the global bind transforms.
- Associated each of the 16 existing part meshes with one bone and stored normalised rigid skin weights.
- Extended export with `export_skinned_glb` while leaving static `export_glb` unchanged.
- Updated `pcw_generate_humanoid` to write both static and skinned default and alternate humanoids.
- Added skeleton tests and kept the Stage 1 and Stage 2 tests passing.
- Updated README and architecture notes. The original project plan documents were left unchanged.

### Build and test commands

```text
cmake -E rm -rf build
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
build\pcw_generate_primitives.exe
build\pcw_generate_humanoid.exe assets\generated
```

### Actual results

A clean Ninja build from a deleted `build/` directory succeeded with MSVC 19.44.35221.0.

CTest:

```text
1/5 Test #1: foundation .......................   Passed    0.24 sec
2/5 Test #2: geometry .........................   Passed    0.24 sec
3/5 Test #3: export ...........................   Passed    0.23 sec
4/5 Test #4: humanoid .........................   Passed    0.23 sec
5/5 Test #5: skeleton .........................   Passed    0.24 sec
100% tests passed, 0 tests failed out of 5
```

The skeleton tests cover bone naming, parent-child hierarchy, transform composition, inverse bind matrices, validation failures, default and alternate joint positions, mesh-to-bone association, bind-pose reconstruction, static export, and skinned GLB read-back.

Generated samples:

- `humanoid.glb` — default proportions, height 1.838 m, 16 parts, static export
- `humanoid_alternate.glb` — broader and taller proportions, height 2.044 m, 16 parts, static export
- `humanoid_skinned.glb` — default humanoid, 16 parts, 22 bones
- `humanoid_alternate_skinned.glb` — alternate humanoid, 16 parts, 22 bones; shoulder, limb, and height joints follow the new dimensions

Khronos glTF Validator 2.0.0-dev.3.10 reported 0 errors and 0 warnings for the static and skinned humanoid files, and for the regenerated Stage 1 primitives.

A temporary three.js viewer opened both skinned files. The default skinned mannequin kept the Stage 2 A-pose silhouette, with bounds about 1.834 m by 1.838 m by 0.287 m and 22 bones. The alternate skinned mannequin was broader and taller, with height 2.044 m and the same 22-bone hierarchy.

### Outstanding issues

- CMake and MSVC remain off the default `PATH`.
- The mannequin is still a set of overlapping part meshes. Binding is rigid, so a later pose will move each part as a whole.
- Elbows and knees remain straight in the bind pose.
- `height` must agree with the stacked body lengths.
- Animation playback, inverse kinematics, clothing, and later stages have not started.

### Next action

Continue Stage 3 only when asked: constraints, inverse kinematics, or procedural posing. Do not add clothing, AI interpretation, or a workshop UI in that step.

## 2026-12-23 — Stage 4 animation foundation

Added a reusable skeletal animation system, demonstration idle/walk/attack clips, crossfade blending, and animated GLB export. Inverse kinematics, motion capture, physics, facial animation, clothing, AI interpretation, and the workshop interface were not started.

### Work completed

- Added `src/animation/` with named clips, durations, playback settings, bone channels, and translation, rotation, and scale keyframes.
- Implemented linear interpolation for translation and scale, and shortest-path SLERP for rotation.
- Added an animation player with play, pause, stop, looping, speed, time advance, completion, and pose evaluation.
- Kept bind-pose skeleton data unchanged during playback. Evaluation produces a separate pose.
- Added crossfade blending between two poses.
- Created reusable humanoid idle, walk, and attack clips that target bones by name.
- Extended export with `export_animated_glb` while leaving static and skinned export unchanged.
- Added `pcw_animate_humanoid` and updated `pcw_generate_humanoid` to write `humanoid_animated.glb`.
- Added animation tests and kept the earlier tests passing.
- Updated README and architecture notes. The original project plan documents were left unchanged.

### Build and test commands

```text
cmake -E rm -rf build
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
build\pcw_generate_primitives.exe
build\pcw_generate_humanoid.exe assets\generated
build\pcw_animate_humanoid.exe assets\generated
```

### Actual results

A clean Ninja build from a deleted `build/` directory succeeded with MSVC 19.44.35221.0.

CTest:

```text
1/6 Test #1: foundation .......................   Passed    0.21 sec
2/6 Test #2: geometry .........................   Passed    0.20 sec
3/6 Test #3: export ...........................   Passed    0.22 sec
4/6 Test #4: humanoid .........................   Passed    0.25 sec
5/6 Test #5: skeleton .........................   Passed    0.22 sec
6/6 Test #6: animation ........................   Passed    0.23 sec
100% tests passed, 0 tests failed out of 6
```

The animation tests cover interpolation, shortest-path SLERP, clip evaluation, missing channels, keyframe boundaries, playback speed, pause and resume, looping, clip completion, crossfade blending, posed bone transforms, bind-pose preservation, and animated GLB read-back.

Generated sample:

- `humanoid_animated.glb` — default skinned humanoid with clips `idle`, `walk`, and `attack`

`pcw_animate_humanoid` sampled each clip, wrapped looping idle and walk times, completed the attack clip, crossfaded idle and walk, and restored the bind-pose head, hand, and foot positions after stop.

Khronos glTF Validator 2.0.0-dev.3.10 reported 0 errors and 0 warnings for `humanoid_animated.glb`, and for the regenerated static and skinned humanoid files.

A temporary three.js viewer loaded the animated file and played the three named clips. Idle stayed close to the bind pose with a slight breath. Walk showed alternating legs and opposing arm swing. Attack moved the right arm forward and returned toward the bind pose.

### Outstanding issues

- CMake and MSVC remain off the default `PATH`.
- Mesh binding is still rigid, so large joint angles can open gaps between parts.
- The demonstration clips are simple test motions, not final character animation.
- Inverse kinematics, clothing, and later stages have not started.

### Next action

Continue only when asked. The next useful animation step is smoother deformation or constraints. Do not add clothing, AI interpretation, or a workshop UI unless that later stage is requested.

## 2026-12-23 — Stage 5 smooth skin deformation

Added connected deformable humanoid geometry, automatic vertex weights, CPU linear blend skinning, joint-bend checks, and deformable GLB export. Inverse kinematics, physics, muscle simulation, facial rigging, clothing, character-specific anatomy, AI interpretation, and the workshop interface were not started.

### Work completed

- Inspected the existing mesh, humanoid, skeleton, animation, and export path. The rigid mannequin remains available.
- Added `make_deformable_humanoid`, which builds continuous arm and leg tubes with extra rings at the shoulders, elbows, wrists, hips, knees, and ankles.
- Added `src/skinning/` with deterministic bone-segment weights and reusable linear blend skinning.
- Kept skin data on `MeshSkin`. The existing exporter already writes `JOINTS_0` and `WEIGHTS_0`.
- Reused idle, walk, and attack, and added a `bend` clip for clearer elbow, knee, shoulder, and hip motion.
- Added skinning tests and kept the earlier tests passing.
- Updated README and architecture notes. The original project plan documents were left unchanged.

### Weighting and deformation

Weights are generated from bind-pose bone segments and vertex positions. A vertex keeps only bones inside a local window of the nearest bone, then the strongest four influences are normalised. A root locator with children does not receive skin segments.

CPU linear blend skinning uses posed globals, inverse bind matrices, joint indices, and weights. Normals use the inverse transpose of the blended skin matrix. Bind-pose geometry is preserved.

### Build and test commands

```text
cmake -E rm -rf build
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
build\pcw_generate_primitives.exe assets\generated
build\pcw_generate_humanoid.exe assets\generated
build\pcw_animate_humanoid.exe assets\generated
```

### Actual results

A clean Ninja build from a deleted `build/` directory succeeded with MSVC 19.44.35221.0.

CTest:

```text
1/7 Test #1: foundation .......................   Passed    0.21 sec
2/7 Test #2: geometry .........................   Passed    0.22 sec
3/7 Test #3: export ...........................   Passed    0.23 sec
4/7 Test #4: humanoid .........................   Passed    0.22 sec
5/7 Test #5: skeleton .........................   Passed    0.23 sec
6/7 Test #6: animation ........................   Passed    0.23 sec
7/7 Test #7: skinning .........................   Passed    0.22 sec
100% tests passed, 0 tests failed out of 7
```

The skinning tests cover connected limb geometry, named regions, normalised weights, elbow/wrist/knee/ankle influence blends, bind-pose reconstruction, elbow bend, knee bend, shoulder rotation, hip rotation, combined upper-body movement, alternate proportions, idle/walk/attack/bend deformation, and animated GLB read-back.

Generated samples:

- `humanoid_deformable.glb` — connected deformable humanoid, 12 parts
- `humanoid_deformable_animated.glb` — the same character with clips `idle`, `walk`, `attack`, and `bend`
- The earlier rigid static, skinned, and animated humanoid files were regenerated as well

Khronos glTF Validator 2.0.0-dev.3.10 reported 0 errors and 0 warnings for the deformable files and for the regenerated rigid and primitive files.

A temporary three.js viewer opened the deformable assets:

- Bind pose: 12 meshes, height 1.838 m, continuous arms and legs, overlapping shoulders, hips, wrists, and ankles
- `bend` at 0.40 s: both elbows bent and the hands stayed attached
- `bend` at 0.80 s: both knees bent and the feet stayed attached
- `bend` at 1.20 s: shoulders raised, left hip swung, and the limbs remained connected
- `walk` at 0.25 s: the existing walk clip posed the deformable mesh, including a bent knee

### Outstanding issues

- CMake and MSVC remain off the default `PATH`.
- Linear blend skinning can lose volume at a sharp elbow or knee.
- The deformable body is still a set of named regions rather than one welded mesh.
- Inverse kinematics, clothing, and later stages have not started.

### Next action

Continue only when asked. The next useful articulated-movement step is constraints or inverse kinematics. Do not add clothing, AI interpretation, or a workshop UI unless that later stage is requested.

## 2026-12-23 — Stage 6 modular character construction

Added a reusable modular character construction system on top of the deformable humanoid. The Justiciar was not built as a hardcoded special case. Inverse kinematics, cloth simulation, physics, advanced facial anatomy, AI interpretation, and the workshop interface were not started.

### Work completed

- Inspected the Stage 5 deformable humanoid, 22-bone skeleton, skinning path, and GLB export.
- Refined the deformable neck, torso, and pelvis silhouettes while keeping the existing `HumanoidParams` and named body regions.
- Added a parameterised hand generator with a palm, thumb, four fingers, and three segments per finger.
- Kept `make_humanoid_skeleton()` as the original 22-bone hierarchy and added `make_articulated_humanoid_skeleton()` with 30 finger bones.
- Added reusable clothing, armour, attachment points, equipment, materials, and hand-pose definitions.
- Added `pcw_character` assembly that combines those modules into an exportable skinned character.
- Added a generic modular warrior demonstration, character tests, and documentation updates. The original project plan documents were left unchanged.

### Body, hands, and skeleton

The deformable neck now tapers toward the head. The torso has extra waist, chest, and shoulder rings. The pelvis meets the waist with an additional ring. The Stage 5 path still uses box hands so earlier tests remain valid. Modular assembly replaces those boxes with articulated hands.

Finger bones are named `{thumb|index|middle|ring|pinky}_0{1|2|3}_{left|right}` and are parented to the matching hand. Left and right hands share one layout with mirrored placement. Hand poses `open`, `relaxed`, `fist`, and `grip` curl finger bones as data. The assembled export stays in the bind pose.

### Clothing, armour, attachments, and materials

Tunic, trousers, boots, gloves, and a belt are generated from body proportions as separate meshes. They follow deformation through the same automatic skin weights as the body. Helmet, chest plate, pauldrons, vambraces, and greaves are optional independent pieces. Attachment points cover the right hand, left hand, back, belt, and head, with local offsets. Materials store base colour, metallic, and roughness, and are assigned per component.

### Build and test commands

```text
cmake -E rm -rf build
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
build\pcw_generate_primitives.exe assets\generated
build\pcw_generate_humanoid.exe assets\generated
build\pcw_animate_humanoid.exe assets\generated
build\pcw_generate_character.exe assets\generated
```

### Actual results

A clean Ninja build from a deleted `build/` directory succeeded with MSVC 19.44.35221.0.

CTest:

```text
1/8 Test #1: foundation .......................   Passed    0.23 sec
2/8 Test #2: geometry .........................   Passed    0.24 sec
3/8 Test #3: export ...........................   Passed    0.25 sec
4/8 Test #4: humanoid .........................   Passed    0.23 sec
5/8 Test #5: skeleton .........................   Passed    0.23 sec
6/8 Test #6: animation ........................   Passed    0.23 sec
7/8 Test #7: skinning .........................   Passed    0.27 sec
8/8 Test #8: character ........................   Passed    0.23 sec
100% tests passed, 0 tests failed out of 8
```

The character tests cover hand generation, finger geometry, the 52-bone hierarchy, hand poses, clothing, armour, attachment transforms, materials, assembly, fingertip weights, and GLB read-back.

Generated sample:

- `modular_warrior.glb` — 23 parts, 52 bones, deformable body, articulated hands, tunic, trousers, boots, gloves, belt, chest and shoulder armour, and a right-hand sword

Khronos glTF Validator 2.0.0-dev.3.10 reported 0 errors and 0 warnings for `modular_warrior.glb` and for the regenerated earlier GLB files.

A temporary three.js viewer opened the assembled warrior:

- Front view: tunic, trousers, boots, belt, chest armour, pauldrons, gloves, articulated hands, and a sword on the right hand
- Hand close-ups: palm, thumb, and four fingers with visible segments; the sword grip sits at the right-hand attachment
- The refined deformable body still shows a tapered neck, narrower waist, and fuller chest and shoulders

### Outstanding issues

- CMake and MSVC remain off the default `PATH`.
- Finger segments are simple cylinders and can show gaps at the joints.
- Clothing is inflated body geometry rather than simulated cloth.
- Armour is a small set of primitive or inflated shapes.
- The assembled export stays in the bind pose. Named hand poses are data only; IK is not implemented.
- Inverse kinematics, cloth simulation, AI interpretation, and the workshop interface have not started.

### Next action

Continue only when asked. The next useful construction step is tighter garment and armour fitting, or later IK for weapon grips. Do not add AI interpretation or a workshop UI unless that later stage is requested.

## 2026-12-23 — Stage 7 inverse kinematics and weapon handling

Added a reusable inverse kinematics system and a weapon-grip workflow. The Justiciar was not built as a hardcoded special case. Full-body motion capture, physics, foot planting, procedural walking, two-handed weapon animation, facial animation, AI interpretation, and the workshop interface were not started.

### Work completed

- Inspected the Stage 6 skeleton, animation pose path, hand poses, attachments, and modular warrior.
- Added `pcw_ik` with a two-bone solver, pole targets, reach clamping, and basic joint limits.
- Added humanoid arm and leg chain builders that look up bones by name.
- Applied the existing named hand poses to finger bones, curling toward the palm.
- Seated the hand attachments in the palm so a held handle can be wrapped.
- Added `solve_weapon_grip`, which reads a weapon grip reference, solves the supporting arm, applies a grip pose, and leaves the attachment system in place.
- Added IK tests, a modular-warrior demonstration, and documentation updates. The original project plan documents were left unchanged.

### IK, constraints, and grip

The two-bone solver uses the law of cosines and a pole projected onto the reach plane. Unreachable targets are clamped, and near-full extension stays finite. Arm chains use shoulder, elbow, and wrist. Leg chains use hip, knee, and ankle. Shoulder and hip swing limits, plus elbow and knee hinge limits, keep the bends from reversing. IK writes a copied pose only. Animation clips and bind-pose data stay unchanged, and a chain can be disabled.

Hand attachments now sit in the palm. The grip solver places the weapon grip on a target, aligns the grip axis, and applies the grip pose. The sword remains rigidly skinned to the attachment bone, so it follows the hand.

### Build and test commands

```text
cmake -E rm -rf build
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
build\pcw.exe
build\pcw_generate_primitives.exe assets\generated
build\pcw_generate_humanoid.exe assets\generated
build\pcw_animate_humanoid.exe assets\generated
build\pcw_generate_character.exe assets\generated
build\pcw_demonstrate_ik.exe assets\generated
```

### Actual results

A clean Ninja build from a deleted `build/` directory succeeded with MSVC 19.44.35221.0.

Application output:

```text
Procedural Character Workshop
Version: 0.8.0
Stage: Stage 7 - Inverse kinematics and weapon handling
Two-bone IK, joint constraints, hand-pose application, and weapon grip solving. Later animation and interface stages have not started.
```

CTest:

```text
1/9 Test #1: foundation .......................   Passed    1.38 sec
2/9 Test #2: geometry .........................   Passed    0.23 sec
3/9 Test #3: export ...........................   Passed    0.30 sec
4/9 Test #4: humanoid .........................   Passed    0.21 sec
5/9 Test #5: skeleton .........................   Passed    0.23 sec
6/9 Test #6: animation ........................   Passed    0.24 sec
7/9 Test #7: skinning .........................   Passed    0.25 sec
8/9 Test #8: character ........................   Passed    0.23 sec
9/9 Test #9: ik ...............................   Passed    0.23 sec
100% tests passed, 0 tests failed out of 9
```

The IK tests cover reachable and unreachable targets, pole direction, segment-length preservation, near-full extension, left and right chains, elbow and knee poles, joint limits, disabled chains, finger poses, weapon-grip alignment, fingertip wrap, animation composition, bind-pose preservation, and GLB read-back.

Generated samples:

- `modular_warrior_ik.glb` — clips `reach`, `elbow_pole`, `leg_reach`, `open_hand`, `fist`, `grip`, and `grip_reach`
- `modular_warrior_grip.glb` — posed right-hand sword grip
- `modular_warrior.glb` — regenerated bind-pose warrior with the palm-seated sword attachment

Khronos glTF Validator 2.0.0-dev.3.10 reported 0 errors and 0 warnings for `modular_warrior_ik.glb`, `modular_warrior_grip.glb`, and `modular_warrior.glb`.

A temporary three.js viewer opened the Stage 7 assets:

- `reach`: the right arm, then the left arm, moved to new wrist targets
- `elbow_pole`: the same wrist target produced a backward elbow bend and a downward elbow bend
- `leg_reach`: the left knee bent forward and the ankle lifted
- `open_hand` and `fist`: fingers opened along the handle, then closed into a fist on both hands
- `grip` and `modular_warrior_grip.glb`: the right hand held the sword, with fingers curling around the palm-seated handle
- `grip_reach`: the sword stayed in the right hand while the arm changed position

### Outstanding issues

- CMake and MSVC remain off the default `PATH`.
- Joint limits are coarse swing and hinge clamps, not a full anatomical rig.
- Finger wrap uses named curl poses on simple cylindrical fingers. It is not a contact solver.
- Two-handed weapon animation, foot planting, and procedural walking are not implemented.
- AI interpretation and the workshop interface have not started.

### Next action

Continue only when asked. The next useful articulated-movement step is tighter grip contact, two-handed holds, or later locomotion. Do not add AI interpretation or a workshop UI unless that later stage is requested.

## 2026-12-23 — Stage 8 weapon contact and two-handed grips

Improved hand-to-weapon contact and added foundational two-handed sword holds on top of the Stage 7 IK and grip path. The Justiciar was not introduced.

### Work completed

- Reviewed `pcw_ik`, `pcw_character`, skeleton, animation, attachments, equipment, and hand poses before changing the grip path.
- Kept the animation evaluation → IK → final pose → skin deformation order. Clips and bind-pose data stay unchanged.
- Rolled each holding hand so the palm faces the handle, with left and right hands using the same rules.
- Added parameterized curl scale, wrap clearance, palm facing, and wrap refinement. Named poses remain `open`, `relaxed`, `fist`, and `grip`.
- Overlapped neighbouring finger cylinders and seated the first segment in the palm to reduce visible joint gaps.
- Added reusable `one_handed_sword` and `two_handed_sword` grip definitions, including a secondary handle reference toward the pommel.
- Implemented `solve_two_handed_grip`: the primary hand places the weapon, the secondary target is derived from the weapon, and the second arm is solved to that shared object.
- Documented that the arms are solved sequentially. Coupled dual-arm IK is not used, because the second arm does not share bones with the first and therefore does not destabilise it.
- Added grip tests, a Stage 8 demonstration program, and documentation updates.

### Architecture notes

`pcw_ik` remains character-independent. Grip definitions and two-handed solving live in `pcw_character` because they need attachments and equipment. The weapon stays rigidly skinned to the primary attachment, so alignment is maintained after both hands are placed.

Two-handed demonstration assets use the skinned animation path. Baking those poses into a static mesh can invert a few linear-blend triangles near the shoulders.

### Build and test commands

```text
cmake -E rm -rf build
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
build\pcw.exe
build\pcw_generate_character.exe assets\generated
build\pcw_demonstrate_ik.exe assets\generated
build\pcw_demonstrate_grips.exe assets\generated
```

### Actual results

A clean Ninja build from a deleted `build/` directory succeeded with MSVC 19.44.35221.0.

Application output:

```text
Procedural Character Workshop
Version: 0.9.0
Stage: Stage 8 - Weapon contact and two-handed grips
Improved hand-to-weapon contact, reusable grip definitions, and two-handed weapon holds. Later animation and interface stages have not started.
```

CTest:

```text
1/10 Test  #1: foundation .......................   Passed    0.21 sec
2/10 Test  #2: geometry .........................   Passed    0.23 sec
3/10 Test  #3: export ...........................   Passed    0.24 sec
4/10 Test  #4: humanoid .........................   Passed    0.23 sec
5/10 Test  #5: skeleton .........................   Passed    0.23 sec
6/10 Test  #6: animation ........................   Passed    0.25 sec
7/10 Test  #7: skinning .........................   Passed    0.24 sec
8/10 Test  #8: character ........................   Passed    0.22 sec
9/10 Test  #9: ik ...............................   Passed    0.22 sec
10/10 Test #10: grips ............................   Passed    0.23 sec
100% tests passed, 0 tests failed out of 10
```

The grip tests cover left and right primary-hand grips, secondary grip positioning, two-handed weapon alignment, reachable and unreachable configurations, palm orientation, finger-pose application, grip maintenance during animation, bind-pose preservation, and one-handed regression.

Generated samples:

- `modular_warrior_grip_existing.glb` — Stage 7 one-handed sword hold
- `modular_warrior_grip.glb` — improved one-handed sword hold
- `modular_warrior_grips.glb` — clips `one_handed` and `one_handed_move`
- `modular_warrior_two_handed.glb` — two-handed sword hold
- `modular_warrior_two_handed_move.glb` — clips `two_handed` and `two_handed_move`

Khronos glTF Validator 2.0.0-dev.3.10 reported 0 errors and 0 warnings for those files, plus `modular_warrior.glb` and `modular_warrior_ik.glb`.

A temporary three.js viewer opened the Stage 8 assets:

- The improved one-handed hold seated the handle in the palm, with fingers wrapping the handle
- The two-handed hold placed both hands on the same sword, primary hand nearer the guard and secondary hand toward the pommel
- The moving two-handed clip kept both hands on the sword while the arms changed position

### Outstanding issues

- CMake and MSVC remain off the default `PATH`.
- Joint limits are coarse swing and hinge clamps, not a full anatomical rig.
- Finger wrap is a parameterized curl on simple cylindrical fingers. It is not a contact solver.
- Two-handed solving is sequential. There is no coupled dual-arm or full-body IK.
- Foot planting, procedural walking, AI interpretation, and the workshop interface have not started.

### Next action

Continue only when asked. The next useful step is richer weapon animation on this grip foundation, later locomotion, or the Justiciar reconstruction when that stage is requested. Do not add AI interpretation or a workshop UI unless that later stage is requested.

## 2026-12-23 — Stage 9B.1 Solace Justiciar reconstruction audit

Inspected the current workshop against the supplied Justiciar three-view sheet and wrote `docs/JUSTICIAR_RECONSTRUCTION_PLAN.md`. No character code, generated assets, or original plan documents were changed.

### Work completed

- Mapped the sheet to reusable components: unhelmeted athletic warrior, mid-thigh asymmetric mantle, blackened layered plate, removable T-slit helm, left-arm round shield, right-hand arming sword, and gold chest cross.
- Recorded that the workshop can already provide the body, 52-bone rig, assembly, skinning, attachments, one-handed sword grip, metallic-roughness materials, and GLB export.
- Recorded the remaining gaps: inflated or primitive visible armour, category-wide `metal` assignment, automatic body weights on plates, and missing generators for the mantle, layered plate, enclosed helmet, round shield, chest emblem, hair, and beard.
- Recommended Milestone 9B.2 as the first implementation step.

### Next action

Start Milestone 9B.2 only when asked.

## 2026-12-23 — Stage 9B.2 materials, binding, and attachments

Made assembly able to host later Justiciar pieces. Helmet, shield, plate, mantle, hair, and beard generators were not started.

### Work completed

- Added `make_workshop_material_library()` with `hair`, `cloth_dark`, `leather_dark`, `steel_blackened`, and `gold_worn`, while keeping the default `skin`, `cloth`, `leather`, `metal`, and `dark_metal` names.
- Assigned assembled materials by mesh name instead of painting every armour mesh as `metal`.
- Added rigid-versus-skinned binding. Plate pieces bind to one bone with weight 1. Body, clothing, gloves, and later gauntlets stay skinned.
- Added `left_forearm`, `right_forearm`, and `chest_front` attachment points. Confirmed that `head` and `left_forearm` can carry equipment.
- Kept the modular warrior on `cloth`, `leather`, and `metal`. Its chest plate and pauldrons now bind rigidly, while the tunic stays skinned.
- Added character tests and documentation updates.

### Architecture notes

`pcw_character` now includes a small name-based binding table. Assembly still places equipment by attachment transform and skins it rigidly to the attachment bone. The modular warrior library now also carries the unused worn materials so later pieces can request them without a second library swap.

### Build and test commands

```text
cmake -E rm -rf build
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
build\pcw.exe
build\pcw_generate_character.exe assets\generated
build\pcw_demonstrate_ik.exe assets\generated
build\pcw_demonstrate_grips.exe assets\generated
```

### Actual results

A clean Ninja build from a deleted `build/` directory succeeded with MSVC 19.44.35221.0.

Application output:

```text
Procedural Character Workshop
Version: 0.9.1
Stage: Stage 9B.2 - Materials, binding, and attachments
Worn materials, per-mesh assignment, rigid plate binding, and forearm equipment attachments. Justiciar generators have not started.
```

CTest:

```text
1/10 Test  #1: foundation .......................   Passed    0.22 sec
2/10 Test  #2: geometry .........................   Passed    0.27 sec
3/10 Test  #3: export ...........................   Passed    0.30 sec
4/10 Test  #4: humanoid .........................   Passed    0.27 sec
5/10 Test  #5: skeleton .........................   Passed    0.33 sec
6/10 Test  #6: animation ........................   Passed    0.28 sec
7/10 Test  #7: skinning .........................   Passed    0.27 sec
8/10 Test  #8: character ........................   Passed    0.29 sec
9/10 Test  #9: ik ...............................   Passed    0.27 sec
10/10 Test #10: grips ............................   Passed    0.31 sec
100% tests passed, 0 tests failed out of 10
```

The character tests cover the worn-material library, name-based assignment, rigid plate binding, skinned tunic weights, warrior cloth and metal materials, forearm and head attachments, dummy equipment on those points, and an existing helmet mesh bound rigidly to the head with `steel_blackened`.

Regenerated samples:

- `modular_warrior.glb`
- `modular_warrior_ik.glb`
- `modular_warrior_grip.glb`
- `modular_warrior_grip_existing.glb`
- `modular_warrior_grips.glb`
- `modular_warrior_two_handed.glb`
- `modular_warrior_two_handed_move.glb`

Khronos glTF Validator 2.0.0-dev.3.10 reported 0 errors and 0 warnings for those files.

### Outstanding issues

- CMake and MSVC remain off the default `PATH`.
- Visible armour is still the Stage 6 primitive set. Layered plate, helmet, shield, mantle, hair, and beard generators have not started.
- Worn materials are available, but the modular warrior still uses the original cloth, leather, and metal names.
- Textures, cloth simulation, extra mantle bones, and facial animation remain later work.

### Next action

Continue only when asked. The next reconstruction step is Milestone 9B.3: hard-surface equipment generators for the helmet, shield, sword furniture, and chest emblem. Do not add AI interpretation or a workshop UI unless that later stage is requested.

## 2026-12-23 — Stage 9B.3 hard-surface equipment generators

Added reusable helmet, shield, chest-emblem, and refined sword generators on the Stage 9B.2 material, binding, and attachment path. The complete Justiciar was not assembled.

### Work completed

- Added lathe, convex-disc, and ring helpers for hard-surface equipment.
- Added an enclosed helmet generator with configurable dimensions, crown shape, visor slit, optional ridges, and optional trim.
- Added a round shield generator with configurable diameter, depth, rim, boss, and optional face details.
- Added a reusable chest emblem generator with configurable cross proportions and a circular centre.
- Refined the sword with a fuller, guard fittings, grip rings, and a pommel, while keeping the existing grip origin and axis.
- Extended `EquipmentItem` so multi-part pieces can carry explicit material names.
- Added `steel_weathered` to the workshop material library.
- Added equipment tests, a demonstration program, and documentation updates.

### Architecture notes

Helmet, shield, and emblem meshes stay in attachment local space. Assembly places every equipment part with the existing attachment transform and binds it rigidly to the attachment bone. The modular warrior still uses `make_sword_item` and the original cloth, leather, and metal names.

### Build and test commands

```text
cmake -E rm -rf build
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
build\pcw.exe
build\pcw_generate_character.exe assets\generated
build\pcw_demonstrate_ik.exe assets\generated
build\pcw_demonstrate_grips.exe assets\generated
build\pcw_generate_equipment.exe assets\generated
```

### Actual results

A clean Ninja build from a deleted `build/` directory succeeded with MSVC 19.44.35221.0.

Application output:

```text
Procedural Character Workshop
Version: 0.9.2
Stage: Stage 9B.3 - Hard-surface equipment generators
Reusable helmet, shield, chest emblem, and refined sword generators. The complete Justiciar has not been assembled.
```

CTest:

```text
1/11 Test  #1: foundation .......................   Passed    0.26 sec
2/11 Test  #2: geometry .........................   Passed    0.31 sec
3/11 Test  #3: export ...........................   Passed    0.27 sec
4/11 Test  #4: humanoid .........................   Passed    0.24 sec
5/11 Test  #5: skeleton .........................   Passed    0.25 sec
6/11 Test  #6: animation ........................   Passed    0.27 sec
7/11 Test  #7: skinning .........................   Passed    0.26 sec
8/11 Test  #8: character ........................   Passed    0.26 sec
9/11 Test  #9: ik ...............................   Passed    0.26 sec
10/11 Test #10: grips ............................   Passed    0.26 sec
11/11 Test #11: equipment ........................   Passed    0.29 sec
100% tests passed, 0 tests failed out of 11
```

The equipment tests cover valid and invalid helmet, shield, and emblem parameters, mesh validation, shield dimensions and materials, rigid helmet/shield/emblem attachment, sword grip regression, and GLB export.

Generated samples:

- `equipment_helmet.glb`
- `equipment_shield.glb`
- `equipment_emblem.glb`
- `equipment_sword.glb`
- `modular_warrior_equipment.glb`
- regenerated modular warrior, IK, and grip assets after the sword mesh refinement

Khronos glTF Validator 2.0.0-dev.3.10 reported 0 errors and 0 warnings for those files.

A temporary three.js viewer opened the Stage 9B.3 assets:

- The helmet read as an enclosed helm with a rounded crown, visor slit, ridges, and gold trim
- The shield showed a dark round face, gold rim, gold boss, and restrained face details
- The emblem showed a raised gold cross with a circular centre
- The refined sword showed a weathered blade, leather grip, gold guard, and gold pommel
- The warrior demonstration placed the helmet on the head and the shield on the left forearm

### Outstanding issues

- CMake and MSVC remain off the default `PATH`.
- Helmet, shield, emblem, and sword geometry is simplified hard-surface construction.
- Visible body armour is still the Stage 6 primitive set.
- Layered plate, mantle, hair, and beard generators have not started.
- The complete Justiciar has not been assembled.

### Next action

Continue only when asked. The next reconstruction step is Milestone 9B.4: the layered plate armour kit. Do not add AI interpretation or a workshop UI unless that later stage is requested.

## 2026-12-23 — Stage 9B.4 layered plate armour kit

Added a reusable layered plate armour kit on the Stage 9B.2 material and binding path and the Stage 9B.3 hard-surface helpers. The complete Justiciar was not assembled.

### Work completed

- Added wrapped-plate and elliptical-shell helpers for hard-surface armour.
- Added `PlateArmourParams` and `make_plate_armour` for gorget, breastplate, backplate, faulds, pauldrons, shoulder lames, rerebraces, couters, vambraces, gauntlets, cuisses, poleyns, greaves, and sabatons.
- Gave each generated piece an explicit material and target bone, with independent left and right scale and offset.
- Kept the primitive `make_armour` path and the modular warrior loadout unchanged.
- Added `make_armoured_humanoid_spec`, a plate-kit demonstration, armour tests, and documentation updates.

### Architecture notes

Plate pieces are generated in bind-pose body space. Rigid plates bind to one bone. Joint movement is handled by overlapping cops and lames rather than by deforming a single plate across a joint. Gauntlets stay skinned to the articulated hands. The breastplate remains a separate chest mesh so a later emblem can still use `chest_front`.

### Build and test commands

```text
cmake -E rm -rf build
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
build\pcw.exe
build\pcw_generate_character.exe assets\generated
build\pcw_demonstrate_ik.exe assets\generated
build\pcw_demonstrate_grips.exe assets\generated
build\pcw_generate_equipment.exe assets\generated
build\pcw_generate_armour.exe assets\generated
```

### Actual results

A clean Ninja build from a deleted `build/` directory succeeded with MSVC 19.44.35221.0.

Application output:

```text
Procedural Character Workshop
Version: 0.9.3
Stage: Stage 9B.4 - Layered plate armour kit
Reusable layered plate armour generators for torso, arms, and legs. The complete Justiciar has not been assembled.
```

CTest:

```text
1/12 Test  #1: foundation .......................   Passed    0.24 sec
2/12 Test  #2: geometry .........................   Passed    0.22 sec
3/12 Test  #3: export ...........................   Passed    0.22 sec
4/12 Test  #4: humanoid .........................   Passed    0.24 sec
5/12 Test  #5: skeleton .........................   Passed    0.23 sec
6/12 Test  #6: animation ........................   Passed    0.25 sec
7/12 Test  #7: skinning .........................   Passed    0.24 sec
8/12 Test  #8: character ........................   Passed    0.24 sec
9/12 Test  #9: ik ...............................   Passed    0.25 sec
10/12 Test #10: grips ............................   Passed    0.25 sec
11/12 Test #11: equipment ........................   Passed    0.28 sec
12/12 Test #12: armour ...........................   Passed    0.25 sec
100% tests passed, 0 tests failed out of 12
```

The armour tests cover valid and invalid plate parameters, mesh validation, left/right symmetry and independent configuration, explicit materials, rigid bone binding, animated plate follow, joint overlap, IK elbow and knee poses, modular warrior and equipment regression, and GLB export.

Generated samples:

- `armour_plate_kit.glb`
- `armoured_humanoid.glb`
- `armoured_humanoid_animated.glb`
- regenerated modular warrior, IK, grip, and equipment assets

Khronos glTF Validator 2.0.0-dev.3.10 reported 0 errors and 0 warnings for the plate kit, armoured humanoid, animated armoured humanoid, modular warrior, equipment warrior, and helmet files.

A temporary three.js viewer opened the Stage 9B.4 assets:

- The plate kit read as layered hard-surface armour rather than inflated primitives
- The breastplate and backplate formed a distinct torso shell, with overlapping faulds at the waist
- Pauldrons sat over the shoulders with visible lames, and couters bridged the arm plates
- Poleyns bridged the thigh and shin plates
- Bind pose, bent-elbow, and bent-knee views kept the plates on their assigned bones
- Existing idle, walk, attack, and bend clips remained available on the animated export

### Outstanding issues

- CMake and MSVC remain off the default `PATH`.
- Plate geometry is simplified hard-surface construction.
- Rigid plates can open small gaps at extreme elbow or knee bends.
- Sabatons sit over the existing boot blocks rather than replacing them.
- Mantle, hair, and beard generators have not started.
- The complete Justiciar has not been assembled.

### Next action

Continue only when asked. The next reconstruction step is Milestone 9B.5: mantle, underlayers, hair, and beard. Do not add AI interpretation or a workshop UI unless that later stage is requested.

## 2026-12-23 — Stage 9B.5 mantle and clothing underlayers

Added reusable clothing underlayers and an asymmetric mantle. The modular warrior clothing and armour paths remain unchanged. Hair, beard, and the complete Justiciar have not been assembled.

### Work completed

- Added `UnderlayerParams` and `make_underlayers` for a padded gambeson, collar, upper-arm and forearm sleeves, waist and thigh hose, and a leather under-belt.
- Added `MantleParams` and `make_mantle` for a thick asymmetric mantle with configurable attachment side, length, width, thickness, drape, clearance, opening, trim, clasps, and materials.
- Kept underlayers and mantle cloth skinned to the existing skeleton. Clasps bind rigidly to the shoulder bones.
- Added `make_mantled_humanoid_spec` and `make_mantled_unarmoured_spec`. The mantled armoured demonstration raises plate clearance so the kit sits over the underlayers.
- Added `pcw_generate_mantle` and `pcw_mantle_tests`.
- Updated README, architecture notes, and the Justiciar reconstruction plan. The original project plan documents were left unchanged.

### Build and test commands

```text
cmake -E rm -rf build
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
build\pcw.exe
build\pcw_generate_character.exe assets\generated
build\pcw_demonstrate_ik.exe assets\generated
build\pcw_demonstrate_grips.exe assets\generated
build\pcw_generate_equipment.exe assets\generated
build\pcw_generate_armour.exe assets\generated
build\pcw_generate_mantle.exe assets\generated
```

### Actual results

A clean Ninja build from a deleted `build/` directory succeeded with MSVC 19.44.35221.0.

Application output:

```text
Procedural Character Workshop
Version: 0.9.4
Stage: Stage 9B.5 - Mantle and clothing underlayers
Reusable clothing underlayers and an asymmetric mantle. The complete Justiciar has not been assembled.
```

CTest:

```text
1/13 Test  #1: foundation .......................   Passed    0.21 sec
2/13 Test  #2: geometry .........................   Passed    0.30 sec
3/13 Test  #3: export ...........................   Passed    0.22 sec
4/13 Test  #4: humanoid .........................   Passed    0.22 sec
5/13 Test  #5: skeleton .........................   Passed    0.21 sec
6/13 Test  #6: animation ........................   Passed    0.23 sec
7/13 Test  #7: skinning .........................   Passed    0.23 sec
8/13 Test  #8: character ........................   Passed    0.26 sec
9/13 Test  #9: ik ...............................   Passed    0.23 sec
10/13 Test #10: grips ............................   Passed    0.26 sec
11/13 Test #11: equipment ........................   Passed    0.25 sec
12/13 Test #12: armour ...........................   Passed    0.25 sec
13/13 Test #13: mantle ...........................   Passed    0.26 sec
100% tests passed, 0 tests failed out of 13
```

The mantle tests cover parameter validation, mesh validity, mantle dimensions and attachment, left/right asymmetry, independent material assignment, clothing deformation, modular warrior and plate-armour regression, and GLB export.

Generated samples:

- `mantle_underlayer_kit.glb`
- `mantled_humanoid.glb`
- `mantled_unarmoured.glb`
- `mantled_humanoid_animated.glb`
- regenerated modular warrior, IK, grip, equipment, and plate-armour assets

Khronos glTF Validator 2.0.0-dev.3.10 reported 0 errors and 0 warnings for the mantle kit, mantled humanoid, unarmoured mantled humanoid, animated mantled humanoid, plate kit, armoured humanoid, animated armoured humanoid, modular warrior, equipment warrior, and helmet files.

A temporary three.js viewer opened the Stage 9B.5 assets:

- The gambeson, collar, sleeves, hose, and belt read as fitted underlayers rather than inflated body copies
- The mantle covered the back and shoulders, left the chest and outer pauldrons readable, and fell to mid-thigh
- Front, side, and rear views showed a deliberate drape, gold edging, and a longer hem on the attachment side
- The unarmoured demonstration kept the same mantle and underlayer silhouette without plate
- The walk clip kept the mantle and gambeson with the animated body

### Outstanding issues

- CMake and MSVC remain off the default `PATH`.
- Underlayer sleeves still leave a small gap at the inner shoulder.
- The mantle is a bind-pose drape with automatic skin weights. It has no dedicated mantle bones or cloth simulation.
- Hair and beard generators have not started.
- The complete Justiciar has not been assembled.

### Next action

Continue only when asked. The next reconstruction step is hair and beard masses, then Justiciar assembly. Do not add AI interpretation or a workshop UI unless that later stage is requested.

## 2026-12-23 — Stage 9B.6 hair, beard and head construction

Added reusable hair and beard generators for unhelmeted head construction. The modular warrior, plate, mantle, and primitive clothing paths remain unchanged. The complete Justiciar has not been assembled.

### Work completed

- Added `HairParams` and `make_hair` for a short skull-following hair shell with a defined hairline, fuller sides and nape, and configurable length, volume, shape, hairline, and material.
- Added `BeardParams` and `make_beard` for a full trimmed beard with cheek, jaw, and chin coverage plus a moustache band. Configurable values include length, width, fullness, shape, and material.
- Added a separate `beard` material and kept `hair` as its own material so colour can vary independently.
- Bound hair and beard rigidly to the existing `head` bone. The helmet remains separate removable equipment.
- Added `make_haired_humanoid_spec`, `make_hair_only_humanoid_spec`, `make_beard_only_humanoid_spec`, and `make_helmeted_humanoid_spec`.
- Added `pcw_generate_head` and `pcw_head_tests`.
- Updated README, architecture notes, and the Justiciar reconstruction plan. The original project plan documents were left unchanged.

### Build and test commands

```text
cmake -E rm -rf build
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
build\pcw.exe
build\pcw_generate_character.exe assets\generated
build\pcw_demonstrate_ik.exe assets\generated
build\pcw_demonstrate_grips.exe assets\generated
build\pcw_generate_equipment.exe assets\generated
build\pcw_generate_armour.exe assets\generated
build\pcw_generate_mantle.exe assets\generated
build\pcw_generate_head.exe assets\generated
```

### Actual results

A clean Ninja build from a deleted `build/` directory succeeded with MSVC 19.44.35221.0.

Application output:

```text
Procedural Character Workshop
Version: 0.9.5
Stage: Stage 9B.6 - Hair, beard and head construction
Reusable hair and beard generators for unhelmeted head construction. The complete Justiciar has not been assembled.
```

CTest:

```text
1/14 Test  #1: foundation .......................   Passed    0.23 sec
2/14 Test  #2: geometry .........................   Passed    0.21 sec
3/14 Test  #3: export ...........................   Passed    0.23 sec
4/14 Test  #4: humanoid .........................   Passed    0.35 sec
5/14 Test  #5: skeleton .........................   Passed    0.32 sec
6/14 Test  #6: animation ........................   Passed    0.30 sec
7/14 Test  #7: skinning .........................   Passed    0.27 sec
8/14 Test  #8: character ........................   Passed    0.23 sec
9/14 Test  #9: ik ...............................   Passed    0.24 sec
10/14 Test #10: grips ............................   Passed    0.24 sec
11/14 Test #11: equipment ........................   Passed    0.27 sec
12/14 Test #12: armour ...........................   Passed    0.30 sec
13/14 Test #13: mantle ...........................   Passed    0.29 sec
14/14 Test #14: head .............................   Passed    0.24 sec
100% tests passed, 0 tests failed out of 14
```

The head tests cover parameter validation, mesh validity, hair and beard proportions, independent material assignment, rigid head-bone binding, hair-only and beard-only assembly, helmet compatibility without rebuilding the head mesh, modular warrior and mantle regression, walk follow, and GLB export.

Generated samples:

- `head_detail_kit.glb`
- `haired_humanoid.glb`
- `hair_only_humanoid.glb`
- `beard_only_humanoid.glb`
- `helmeted_humanoid.glb`
- `haired_humanoid_animated.glb`
- regenerated modular warrior, IK, grip, equipment, plate-armour, and mantle assets

Khronos glTF Validator 2.0.0-dev.3.10 reported 0 errors and 0 warnings for the head-detail kit, haired humanoid, hair-only humanoid, beard-only humanoid, helmeted humanoid, animated haired humanoid, mantle kit, mantled humanoid, unarmoured mantled humanoid, animated mantled humanoid, plate kit, armoured humanoid, animated armoured humanoid, modular warrior, equipment warrior, and helmet files.

A temporary three.js viewer opened the Stage 9B.6 assets:

- Short hair followed the skull, kept a visible forehead, and covered the sides and nape
- The beard sat on the lower face and jaw, stayed trimmed at the chin, and met the hair at the sides
- Hair-only and beard-only demonstrations isolated each piece
- Front, side, and rear views kept the unhelmeted head readable at full-body distance
- The helmeted demonstration used the same head mesh with the existing helmet and omitted hair and beard

### Outstanding issues

- CMake and MSVC remain off the default `PATH`.
- Hair and beard are mass shells fitted to the spherical head. They are not strand cards or a groom.
- The moustache is a separate shell overlapping the beard, but it reads mainly as the upper edge of the beard mass on the featureless head.
- Helmeted assembly omits hair and beard so those volumes do not occupy the same space as the enclosed helm.
- The complete Justiciar has not been assembled.

### Next action

Continue only when asked. The next reconstruction step is Justiciar assembly and demonstration. Do not add AI interpretation or a workshop UI unless that later stage is requested.

## 2026-12-23 — Stage 9B.7 Solace Justiciar assembly and visual demonstration

Assembled the first complete Solace Justiciar from the existing reusable systems. Generic generators stay independent of Justiciar identity. The modular warrior and earlier demonstration loadouts remain available.

### Pre-work review

README, architecture notes, the development log, the reconstruction plan, and the current assembly path were reviewed before implementation. The reconstruction plan capability tables remain the Stage 9B.1 baseline and are stale by design. Current README, architecture, and later milestone notes matched the code: reusable plate, mantle, equipment, hair, and beard systems existed, and the Justiciar had not yet been assembled. No blocking documentation conflict was found.

### Work completed

- Added `make_justiciar_body_params`, `make_solace_justiciar_spec`, and `make_solace_justiciar_helmeted_spec`.
- Configured a taller athletic body, dark underlayers, the full plate kit with restrained gold trim, the mid-thigh mantle, hair, beard, helmet, shield, refined one-handed sword, and chest emblem.
- Kept Justiciar proportions, materials, and attachment offsets in the named specifications.
- Built unhelmeted and helmeted variants from the same underlying specification. The helmet remains removable equipment. Hair and beard are omitted from the helmeted visible loadout.
- Extended the upper underlayer sleeves slightly toward the torso. A small inner-shoulder opening remains.
- Added `pcw_generate_justiciar` and `pcw_justiciar_tests`.
- Updated README, architecture notes, and the Justiciar reconstruction plan. The original project plan documents were left unchanged.

### Build and test commands

```text
cmake -E rm -rf build
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
build\pcw.exe
build\pcw_generate_character.exe assets\generated
build\pcw_demonstrate_ik.exe assets\generated
build\pcw_demonstrate_grips.exe assets\generated
build\pcw_generate_equipment.exe assets\generated
build\pcw_generate_armour.exe assets\generated
build\pcw_generate_mantle.exe assets\generated
build\pcw_generate_head.exe assets\generated
build\pcw_generate_justiciar.exe assets\generated
```

### Actual results

A clean Ninja build from a deleted `build/` directory succeeded with MSVC 19.44.35221.0.

Application output:

```text
Procedural Character Workshop
Version: 0.9.6
Stage: Stage 9B.7 - Solace Justiciar assembly and visual demonstration
Assembled unhelmeted and helmeted Solace Justiciar loadouts from the existing reusable systems.
```

CTest:

```text
1/15 Test  #1: foundation .......................   Passed    0.22 sec
2/15 Test  #2: geometry .........................   Passed    0.20 sec
3/15 Test  #3: export ...........................   Passed    0.23 sec
4/15 Test  #4: humanoid .........................   Passed    0.21 sec
5/15 Test  #5: skeleton .........................   Passed    0.22 sec
6/15 Test  #6: animation ........................   Passed    0.23 sec
7/15 Test  #7: skinning .........................   Passed    0.24 sec
8/15 Test  #8: character ........................   Passed    0.23 sec
9/15 Test  #9: ik ...............................   Passed    0.25 sec
10/15 Test #10: grips ............................   Passed    0.24 sec
11/15 Test #11: equipment ........................   Passed    0.24 sec
12/15 Test #12: armour ...........................   Passed    0.25 sec
13/15 Test #13: mantle ...........................   Passed    0.26 sec
14/15 Test #14: head .............................   Passed    0.24 sec
15/15 Test #15: justiciar ........................   Passed    0.27 sec
100% tests passed, 0 tests failed out of 15
```

The Justiciar tests cover specification validity, unhelmeted and helmeted assembly, material assignments, equipment attachments, armour and mantle integration, walk follow, existing IK and one-handed grip compatibility, modular warrior regression, and GLB export.

Generated samples:

- `justiciar_unhelmeted.glb`
- `justiciar_helmeted.glb`
- `justiciar_unhelmeted_animated.glb`
- `justiciar_helmeted_animated.glb`
- `justiciar_armed.glb`
- regenerated modular warrior, IK, grip, equipment, plate-armour, mantle, and head-detail assets

Khronos glTF Validator 2.0.0-dev.3.10 reported 0 errors and 0 warnings for the unhelmeted Justiciar, helmeted Justiciar, both animated Justiciar exports, the armed inspection export, modular warrior, equipment warrior, plate kit, armoured humanoid, animated armoured humanoid, mantle kit, mantled humanoid, unarmoured mantled humanoid, animated mantled humanoid, head-detail kit, haired humanoid, helmeted humanoid, animated haired humanoid, and the helmet, shield, sword, and emblem files.

A temporary three.js viewer opened the Stage 9B.7 assets:

- The unhelmeted figure reads as a tall armoured warrior with blackened plate, weathered joint cops, and restrained gold on the emblem, shield rim, mantle trim, and sword fittings
- Front, side, and rear views keep the mid-thigh mantle, front opening, and rear drape readable without covering the outer pauldrons
- The round shield sits on the left forearm and faces forward, with the gold rim and boss visible
- In bind pose the sword follows the right-hand attachment along the A-pose arm. After the existing grip solve, the sword is held forward in the right hand
- The helmeted variant uses the same body and loadout, shows the enclosed helm with a T-shaped visor, and omits hair and beard
- Hair and beard are readable in profile. The featureless head still limits the mature male read from the front
- Animated exports load with the existing demonstration clips

### Outstanding issues

- CMake and MSVC remain off the default `PATH`.
- The assembled Justiciar still uses simplified hard-surface plates, a bind-pose mantle, and mass hair and beard shells.
- Underlayer sleeves still leave a small opening at the inner shoulder.
- Bind-pose sword alignment follows the hanging A-pose arm. The ready hold is a later posed solve.
- Rigid plates can open small gaps at elbow or knee bends.
- The head has no facial anatomy, so the unhelmeted face remains a stylised sphere.
- Plate, helmet, shield, and sword geometry remain simplified constructions.

### Next action

Continue only when asked. The next reconstruction step is a focused Justiciar visual refinement pass. Do not add AI interpretation or a workshop UI unless that later stage is requested.

## 2026-12-23 — Stage 9B.8 Solace Justiciar visual refinement

Refined the assembled Solace Justiciar using the existing procedural generators and named specifications. This is a visual refinement milestone, not a new character construction system. The bind pose stays unchanged. Generic generators remain independent of Justiciar identity. The modular warrior and earlier demonstration loadouts remain available.

### Pre-work review

README, architecture notes, the development log, the reconstruction plan, the Justiciar specifications, and the relevant generators were reviewed before implementation. The reconstruction plan capability tables remain the Stage 9B.1 baseline and are stale by design. Current README, architecture, and later milestone notes matched the Stage 9B.7 code: the Justiciar was assembled, the head was still a featureless sphere, and a small inner-shoulder opening remained. No blocking documentation conflict was found.

The 9B.7 assets were inspected against the reference sheet before changes. Actual defects included the featureless head, the beard covering the face, the pale inner-shoulder opening, the gorget-to-breastplate gap, simplified plate transitions, and the raised armed inspection hold. Expected limitations included the A-pose bind stance, simplified wrapped plates, bind-pose mantle drape, and the absence of cloth simulation or facial animation.

### Work completed

- Added a shared stylised head surface in `src/humanoid/head.hpp` and `src/humanoid/head.cpp`. The deformable head keeps the existing skeleton envelope and adds modest forehead, brow, cheek, nose, jaw, chin, and eye-socket structure.
- Hair and beard now sample that same surface. The moustache sits below the nose so the brow and nose remain readable from the front and three-quarter views.
- Added chest-weighted inner-shoulder cloth yokes rather than pulling the sleeves off the arms.
- Modestly refined pauldrons, gorget drop, couters, poleyns, gauntlet cuffs, helmet depth, and Justiciar mantle clearance.
- Added `make_solace_justiciar_armed_pose`. The pose copies the bind pose, seats the existing one-handed grip in a lowered ready hold, and lowers the left arm so the shield stays on the forearm.
- Armed presentation files keep the skinned bind-pose mesh and play a hold clip named `armed`, because a posed static export inverted linear-blend triangles.
- Updated head, mantle, and Justiciar tests. The modular warrior path stays unchanged.
- Updated README, architecture notes, and the Justiciar reconstruction plan. The original project plan documents were left unchanged.

### Build and test commands

```text
cmake -E rm -rf build
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
build\pcw.exe
build\pcw_generate_primitives.exe assets\generated
build\pcw_generate_humanoid.exe assets\generated
build\pcw_animate_humanoid.exe assets\generated
build\pcw_generate_character.exe assets\generated
build\pcw_demonstrate_ik.exe assets\generated
build\pcw_demonstrate_grips.exe assets\generated
build\pcw_generate_equipment.exe assets\generated
build\pcw_generate_armour.exe assets\generated
build\pcw_generate_mantle.exe assets\generated
build\pcw_generate_head.exe assets\generated
build\pcw_generate_justiciar.exe assets\generated
```

### Actual results

A clean Ninja build from a deleted `build/` directory succeeded with MSVC 19.44.35221.0.

Application output:

```text
Procedural Character Workshop
Version: 0.9.7
Stage: Stage 9B.8 - Solace Justiciar visual refinement
Refined the assembled Solace Justiciar head, underlayers, armour fit, and armed presentation.
```

CTest:

```text
1/15 Test  #1: foundation .......................   Passed    0.22 sec
2/15 Test  #2: geometry .........................   Passed    0.21 sec
3/15 Test  #3: export ...........................   Passed    0.23 sec
4/15 Test  #4: humanoid .........................   Passed    0.20 sec
5/15 Test  #5: skeleton .........................   Passed    0.24 sec
6/15 Test  #6: animation ........................   Passed    0.26 sec
7/15 Test  #7: skinning .........................   Passed    0.23 sec
8/15 Test  #8: character ........................   Passed    0.25 sec
9/15 Test  #9: ik ...............................   Passed    0.23 sec
10/15 Test #10: grips ............................   Passed    0.31 sec
11/15 Test #11: equipment ........................   Passed    0.26 sec
12/15 Test #12: armour ...........................   Passed    0.27 sec
13/15 Test #13: mantle ...........................   Passed    0.27 sec
14/15 Test #14: head .............................   Passed    0.24 sec
15/15 Test #15: justiciar ........................   Passed    0.28 sec
100% tests passed, 0 tests failed out of 15
```

The head tests cover refined head validity, nose projection, hair and beard integration, and helmet enclosure. The Justiciar tests cover head readability, inner-shoulder yokes in bind and walk poses, mantle and pauldron clearance, helmet enclosure, armed presentation, weapon grip, shield attachment, existing animation and IK, warrior regression, and GLB export.

Generated samples:

- `justiciar_unhelmeted.glb`
- `justiciar_helmeted.glb`
- `justiciar_unhelmeted_animated.glb`
- `justiciar_helmeted_animated.glb`
- `justiciar_unhelmeted_armed.glb`
- `justiciar_armed.glb`
- `justiciar_helmeted_armed.glb`
- regenerated primitive, humanoid, warrior, IK, grip, equipment, plate-armour, mantle, and head-detail assets

Khronos glTF Validator 2.0.0-dev.3.10 reported 0 errors and 0 warnings for all 44 generated GLB files, including the unhelmeted, helmeted, animated, and armed Justiciar exports.

A temporary three.js viewer opened the Stage 9B.8 assets:

- The unhelmeted head now shows a readable brow, nose, moustache, and beard from the front and three-quarter views. The face remains stylised, without eyes or sculpted lips
- Hair stays on the crown and sides. The beard follows the jaw and chin and stays behind the nose tip
- The helmet still encloses the refined head and keeps the narrow T-shaped visor readable
- Inner-shoulder yokes reduce the pale opening. A lower armpit strip can still show in the A-pose
- The gorget now meets the breastplate more closely. Pauldrons, couters, poleyns, and cuffs remain simplified wrapped plates
- The mantle keeps the asymmetric attachment, mid-thigh length, front opening, and rear drape, and leaves the outer pauldron silhouette readable
- Bind-pose front, side, and rear views keep the A-pose stance. The armed presentation lowers the sword at the right hip and keeps the shield on the left forearm
- Animated exports load with the existing demonstration clips

### Outstanding issues

- CMake and MSVC remain off the default `PATH`.
- The refined head is still a stylised mass. It has no eyes, lips, or facial animation.
- A lower armpit strip can still show. Further closure was not forced, because it would risk torso intersection or weaker shoulder deformation.
- The assembled Justiciar still uses simplified hard-surface plates, a bind-pose mantle, and mass hair and beard shells.
- Bind-pose stance remains the A-pose. The armed presentation is a separate copied pose.
- Rigid plates can open small gaps at elbow or knee bends.
- Plate, helmet, shield, and sword geometry remain simplified constructions.

### Next action

Continue only when asked. The next reconstruction step is further Justiciar likeness work: remaining facial readability, lower-armpit closure if a stable deformation path appears, and closer armour silhouette against the reference. Do not add AI interpretation or a workshop UI unless that later stage is requested.

## 2026-12-23 — Stage 9B.9 Solace Justiciar armour and equipment shape refinement

Refined the geometry of the existing Solace Justiciar armour and equipment. This is a shape milestone, not a new construction system. The bind pose, skeleton, attachments, grip solver, and assembly path stay in place. Generic generators remain independent of Justiciar identity. The modular warrior still uses its original primitive armour path, with the shared sword mesh now using the tapered blade.

### Pre-work review

README, architecture notes, the development log, the reconstruction plan, and the armour, shield, sword, helmet, mantle, and Justiciar generators were reviewed before implementation. The Stage 9B.8 assets were then inspected against the Knight Templar turnaround. The largest differences were geometric rather than material or placement failures: the breastplate was a flat elliptical panel, limb plates were uniform wraps, the shield read as an exposed hoop, the sword used a rectangular blade, and the helmet remained a rounded lathe shell with applied visor boxes. Materials already followed the worn hierarchy. Shield and sword attachments were working.

### Work completed

- Added profiled torso-plate and shaped-wrap helpers. The breastplate and backplate now use a convex chest, waist taper, centre keel, and shaped lower edge. Faulds follow the same torso construction.
- Pauldrons use a larger rounded cap and overlapping lames. Rerebraces, couters, vambraces, cuffs, cuisses, poleyns, greaves, and sabatons use radius profiles, oval sections, and modest front keels.
- Rebuilt the shield as a solid round body with a dark face, closed back and wall, rolled rim, and a seated boss. Justiciar shield details stay off so the face remains readable.
- Replaced the rectangular sword blade with a tapered diamond section and pointed tip. The grip origin, axis, radius, and length stay compatible with the existing grip solver. The pommel is a disc rather than a sphere.
- Refined the helmet crown and chin profile and reseated the T visor so the slit remains readable. Ornament stays restrained.
- Raised blackened and weathered steel roughness slightly so major plates are less uniformly shiny than the gold fittings.
- Updated armour, equipment, and Justiciar tests for breastplate shaping, cuisse taper, solid shield coverage, blade taper, and Justiciar shield construction.
- Updated README, architecture notes, and the Justiciar reconstruction plan. The original project plan documents were left unchanged.

### Build and test commands

```text
cmake -E rm -rf build
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
build\pcw.exe
build\pcw_generate_primitives.exe assets\generated
build\pcw_generate_humanoid.exe assets\generated
build\pcw_animate_humanoid.exe assets\generated
build\pcw_generate_character.exe assets\generated
build\pcw_demonstrate_ik.exe assets\generated
build\pcw_demonstrate_grips.exe assets\generated
build\pcw_generate_equipment.exe assets\generated
build\pcw_generate_armour.exe assets\generated
build\pcw_generate_mantle.exe assets\generated
build\pcw_generate_head.exe assets\generated
build\pcw_generate_justiciar.exe assets\generated
```

### Actual results

A clean Ninja build from a deleted `build/` directory succeeded with MSVC 19.44.35221.0.

Application output:

```text
Procedural Character Workshop
Version: 0.9.8
Stage: Stage 9B.9 - Solace Justiciar armour and equipment shape refinement
Refined the Solace Justiciar armour, shield, helmet, and sword geometry.
```

CTest:

```text
1/15 Test  #1: foundation .......................   Passed    0.22 sec
2/15 Test  #2: geometry .........................   Passed    0.20 sec
3/15 Test  #3: export ...........................   Passed    0.21 sec
4/15 Test  #4: humanoid .........................   Passed    0.20 sec
5/15 Test  #5: skeleton .........................   Passed    0.21 sec
6/15 Test  #6: animation ........................   Passed    0.22 sec
7/15 Test  #7: skinning .........................   Passed    0.21 sec
8/15 Test  #8: character ........................   Passed    0.24 sec
9/15 Test  #9: ik ...............................   Passed    0.24 sec
10/15 Test #10: grips ............................   Passed    0.25 sec
11/15 Test #11: equipment ........................   Passed    0.24 sec
12/15 Test #12: armour ...........................   Passed    0.24 sec
13/15 Test #13: mantle ...........................   Passed    0.26 sec
14/15 Test #14: head .............................   Passed    0.25 sec
15/15 Test #15: justiciar ........................   Passed    0.28 sec
100% tests passed, 0 tests failed out of 15
```

Generated samples include the unhelmeted, helmeted, animated, and armed Justiciar files, plus regenerated primitive, humanoid, warrior, IK, grip, equipment, plate-armour, mantle, and head-detail assets.

Khronos glTF Validator 2.0.0-dev.3.10 reported 0 errors and 0 warnings for all 44 generated GLB files.

A temporary three.js viewer opened the Stage 9B.9 assets:

- The breastplate now has a visible chest projection in side view, a waist taper, and a shaped lower edge. From the front it still reads flatter than the reference globose plate
- Pauldrons have a larger rounded cap. Arm and leg plates taper and swell, but still read as simplified wraps rather than fully articulated plate
- The shield now reads as a solid dark round shield with a gold rim and central boss from front, side, rear, and three-quarter views
- The sword keeps a one-handed grip and now has a tapered pointed blade
- The helmet keeps the enclosed silhouette and a readable T visor, with a less spherical crown
- Bind-pose, walk, IK, grip, and armed presentation checks remained compatible. The shield stays on the left forearm and the sword stays in the right hand

### Outstanding issues

- CMake and MSVC remain off the default `PATH`.
- The refined head is still a stylised mass. It has no eyes, lips, or facial animation.
- A lower armpit strip can still show. Further closure was not forced, because it would risk torso intersection or weaker shoulder deformation.
- Limb plates still read as simplified wraps. Pauldron lames and knee cops are clearer than before, but they are not yet fully articulated plate.
- The breastplate is shaped, but the front view still looks flatter than the reference chest.
- Bind-pose stance remains the A-pose. The armed presentation is a separate copied pose.
- Rigid plates can open small gaps at elbow or knee bends.
- The mantle remains a bind-pose drape.

### Next action

Continue only when asked. The next reconstruction step is closer limb-plate articulation and remaining Justiciar likeness work: facial readability and lower-armpit closure if a stable deformation path appears. Do not add AI interpretation or a workshop UI unless that later stage is requested.

## 2026-12-23 — Stage 9B.10 Reference-guided hybrid breastplate proof of concept

Tested a hybrid construction path: one externally authored Justiciar breastplate imported into the existing PCW assembly. The original procedural breastplate generator remains available. Generic assembly does not hardcode the Justiciar asset. The bind pose is unchanged.

### Pre-work review

README, architecture notes, the development log, the reconstruction plan, the Stage 9B.9 audit findings, and the geometry, material, assembly, attachment, and GLB export code were reviewed before implementation.

Git state at the start of this milestone:

- Branch `master`, ahead of `origin/master` by 2 commits
- `HEAD` `27654556715e9e4ff3d351ccbd5235649bd19870` — `2765455 Stage 9B.9 - Solace Justiciar Armour and Equipment Shape Refinement`
- Working tree clean
- Version identity 0.9.8 / Stage 9B.9 in CMake, application strings, tests, and documentation

The earlier 0.9.8 implementation report described that work as uncommitted. That work was later committed as `ae027c2` and `2765455`. The audit's clean-tree report was the actual 0.9.8 baseline. No work was discarded.

### Work completed

- Recorded approximate breastplate landmarks from the Knight Templar front and side views, scaled to the Justiciar bind pose.
- Authored one breastplate in Blender 4.5.10 LTS with `assets/authored/author_justiciar_breastplate.py`. The plate has chest volume, a medial ridge, waist taper, shaped upper and lower contours, arm openings, 0.010 m thickness, an inner surface, and gold trim. The source asset is `assets/authored/justiciar_breastplate.glb`.
- Added a small GLB import path using vendored cgltf. `ImportedAssetRef` lets a character specification load, place, material-map, and rigidly bind authored meshes without a general asset framework.
- Kept the procedural breastplate generator. The default Justiciar loadout uses the authored plate. `make_solace_justiciar_procedural_spec` keeps the original plate for comparison.
- Reseated the chest emblem on the authored plate front.
- Added import tests and comparative demonstration outputs.
- Updated README, architecture notes, and the Justiciar reconstruction plan. The original project plan documents were left unchanged.

### Build and test commands

```text
cmake -E rm -rf build
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
build\pcw.exe
build\pcw_generate_primitives.exe assets\generated
build\pcw_generate_humanoid.exe assets\generated
build\pcw_animate_humanoid.exe assets\generated
build\pcw_generate_character.exe assets\generated
build\pcw_demonstrate_ik.exe assets\generated
build\pcw_demonstrate_grips.exe assets\generated
build\pcw_generate_equipment.exe assets\generated
build\pcw_generate_armour.exe assets\generated
build\pcw_generate_mantle.exe assets\generated
build\pcw_generate_head.exe assets\generated
build\pcw_generate_justiciar.exe assets\generated
```

### Actual results

A clean Ninja build from a deleted `build/` directory succeeded with MSVC 19.44.35221.0.

Application output:

```text
Procedural Character Workshop
Version: 0.9.9
Stage: Stage 9B.10 - Reference-guided hybrid breastplate proof of concept
Imported an authored Justiciar breastplate into the existing character pipeline.
```

CTest:

```text
1/16 Test  #1: foundation .......................   Passed    0.20 sec
2/16 Test  #2: geometry .........................   Passed    0.20 sec
3/16 Test  #3: export ...........................   Passed    0.22 sec
4/16 Test  #4: humanoid .........................   Passed    0.21 sec
5/16 Test  #5: skeleton .........................   Passed    0.21 sec
6/16 Test  #6: animation ........................   Passed    0.20 sec
7/16 Test  #7: skinning .........................   Passed    0.21 sec
8/16 Test  #8: character ........................   Passed    0.21 sec
9/16 Test  #9: ik ...............................   Passed    0.21 sec
10/16 Test #10: grips ............................   Passed    0.22 sec
11/16 Test #11: equipment ........................   Passed    0.22 sec
12/16 Test #12: armour ...........................   Passed    0.23 sec
13/16 Test #13: mantle ...........................   Passed    0.24 sec
14/16 Test #14: head .............................   Passed    0.24 sec
15/16 Test #15: justiciar ........................   Passed    0.29 sec
16/16 Test #16: import ...........................   Passed    0.26 sec
100% tests passed, 0 tests failed out of 16
```

Generated samples include the unhelmeted, helmeted, animated, and armed Justiciar files, the procedural Justiciar comparison, standalone procedural and authored breastplates, and regenerated primitive, humanoid, warrior, IK, grip, equipment, plate-armour, mantle, and head-detail assets.

Khronos glTF Validator 2.0.0-dev.3.10 reported 0 errors and 0 warnings for all 47 generated GLB files and for `assets/authored/justiciar_breastplate.glb`.

Inspection of front, side, and three-quarter views:

- The procedural breastplate still reads as a wrapped elliptical shell with a modest chest point and a rounded hem
- The authored plate has a wider chest, a clearer waist taper, a shaped centre-drop hem, a continuous medial ridge, and stronger side projection
- Measured authored bounds are width 0.447 m, height 0.442 m, chest-centre `z` 0.299 m, and waist-centre `z` 0.194 m. The procedural plate measured chest-centre `z` 0.257 m
- The assembled hybrid Justiciar keeps the same body, remaining armour, mantle, weapons, and bind pose. The emblem sits on the authored plate with a 0.002 m gap
- The authored plate remains a lofted station surface. The upper chest is still somewhat faceted, the gold rim is clearer from the side and rear than from the front, and a small side opening remains under the arms

### Outstanding issues

- CMake and MSVC remain off the default `PATH`.
- The refined head is still a stylised mass. It has no eyes, lips, or facial animation.
- A lower armpit strip can still show. Further closure was not forced, because it would risk torso intersection or weaker shoulder deformation.
- Limb plates still read as simplified wraps. Pauldrons remain the strongest remaining assembled-silhouette mismatch beside the new breastplate.
- The authored breastplate improves likeness, but it is not a fully sculpted historical cuirass.
- Bind-pose stance remains the A-pose. The armed presentation is a separate copied pose.
- Rigid plates can open small gaps at elbow or knee bends.
- The mantle remains a bind-pose drape.
- The import path handles static triangle meshes only. It does not import animation, skins, or textures.

### Next action

Continue only when asked. The next reconstruction step is the next authored hero piece. Pauldrons are the strongest remaining assembled-silhouette mismatch; the helmet is the next strongest identity piece. Do not add AI interpretation or a workshop UI unless that later stage is requested.
