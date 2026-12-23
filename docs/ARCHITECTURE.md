# Architecture

This document describes the Procedural Character Workshop architecture. Implemented features are listed separately from later planned systems.

## Proposed system architecture

The workshop is intended as a modular, engine-independent pipeline.

| Component | Planned responsibility | Status |
| --- | --- | --- |
| Geometry core | Mesh construction and validation: vertices, faces, normals, UVs, primitives, custom shapes, and mesh operations. | Implemented, including Stage 2 humanoid parts |
| Materials and surfaces | Material assignment, colour, texture coordinates, and exportable surface data. | Reusable metallic-roughness materials, worn reconstruction materials, per-mesh assignment, and UVs implemented. Textures remain future work |
| Rigging system | Joint hierarchy, bind poses, limb lengths, constraints, attachment points, and deformation. | Skeleton, bind pose, finger bones, rigid association, automatic weights, linear blend skinning, rigid plate binding, attachment points, and basic joint limits implemented |
| Animation system | Procedural poses, inverse kinematics, pose blending, idle and locomotion, plus authored action poses. | Clip playback, interpolation, crossfade blending, named hand-pose application, two-bone IK, weapon-grip solving, and two-handed holds implemented |
| AI artwork interpreter | Analyses sprites and references and produces structured character descriptions and parameter proposals. | Future |
| Asset assembly and export | Combines generated components, validates assets, and exports GLB and other interchange formats. | Static, skinned, animated, and assembled-character GLB export implemented |
| Workshop interface and viewer | A later interface for importing references, editing parameters, previewing models, and managing exports. | Future |

The intended long-term flow remains:

1. Artwork and structured design intent remain the design authority.
2. Optional AI interpretation proposes parameters for review.
3. Geometry, materials, rigging, and animation systems construct editable assets.
4. Assembly and export produce portable files such as GLB for Godot, Unreal, and other tools.
5. A later workshop interface supports inspection and editing.

The first test character is the Justiciar. Evaluation criteria are recognisability, silhouette, proportion, component editability, articulation, and export.

## Implemented modules

Geometry generation is independent of file export. Humanoid construction depends on the geometry core and does not depend on the GLB writer. The generic skeleton types do not depend on character identity or rendering. The humanoid skeleton builder reads `HumanoidParams` and the existing layout.

```text
src/geometry/     mesh representation, conventions, primitives, validation
src/humanoid/     parameterised humanoid layout, construction, and shared stylised head surface
src/skeleton/     reusable skeleton, bind pose, and humanoid hierarchy
src/animation/    clips, interpolation, playback, blending, and demo clips
src/skinning/     automatic vertex weights and CPU linear blend skinning
src/character/    materials, binding, clothing, underlayers, mantle, hair, beard, armour, plate armour, attachments, equipment, helmet, shield, emblem, poses, assembly, authored-mesh import, Justiciar specifications, and grip solving
src/ik/           two-bone IK, joint constraints, and humanoid chain definitions
src/export/       static, skinned, and animated GLB writers
examples/         demonstration programs
third_party/cgltf vendored glTF writer/reader used by export, authored-mesh import, and related tests
```

CMake targets:

| Target | Role |
| --- | --- |
| `pcw_core` | Project identity strings used by the existing application and foundation tests |
| `pcw_geometry` | Mesh types, primitive generators, and validation |
| `pcw_cgltf` | Vendored cgltf implementation |
| `pcw_humanoid` | Humanoid parameters, layout, construction, shared stylised head surface, and articulated hands; depends on `pcw_geometry` |
| `pcw_skeleton` | Skeleton, bind pose, skin data, and humanoid hierarchy; depends on `pcw_humanoid` |
| `pcw_animation` | Clips, interpolation, playback, blending, and humanoid demo clips; depends on `pcw_skeleton` |
| `pcw_skinning` | Vertex-weight assignment and CPU linear blend skinning; depends on `pcw_skeleton` |
| `pcw_ik` | Two-bone IK, joint constraints, and humanoid arm/leg chains; depends on `pcw_animation` |
| `pcw_character` | Modular character construction, authored-mesh import, hand-pose application, grip definitions, and weapon-grip solving; depends on `pcw_skinning`, `pcw_animation`, and `pcw_ik` |
| `pcw_export` | Static, skinned, and animated GLB export; depends on `pcw_geometry`, `pcw_skeleton`, and `pcw_animation` |
| `pcw` | Existing command-line application |
| `pcw_generate_primitives` | Stage 1 demonstration |
| `pcw_generate_humanoid` | Stage 2 to Stage 5 demonstration |
| `pcw_animate_humanoid` | Animation playback and export demonstration |
| `pcw_generate_character` | Stage 6 modular warrior demonstration |
| `pcw_demonstrate_ik` | Stage 7 IK and weapon-grip demonstration |
| `pcw_demonstrate_grips` | Stage 8 weapon-contact and two-handed grip demonstration |
| `pcw_generate_equipment` | Stage 9B.3 helmet, shield, emblem, sword, and warrior equipment demonstration |
| `pcw_generate_armour` | Stage 9B.4 plate kit and generic armoured humanoid demonstration |
| `pcw_generate_mantle` | Stage 9B.5 underlayer, mantle, and generic mantled humanoid demonstration |
| `pcw_generate_head` | Stage 9B.6 hair, beard, and unhelmeted or helmeted head-detail demonstration |
| `pcw_generate_justiciar` | Stage 9B.10 unhelmeted, helmeted, armed, and comparative Solace Justiciar demonstration |
| `pcw_tests` | Foundation tests |
| `pcw_geometry_tests` | Primitive and validation tests |
| `pcw_export_tests` | GLB export and read-back tests |
| `pcw_humanoid_tests` | Humanoid generation, validation, and export tests |
| `pcw_skeleton_tests` | Skeleton, bind pose, association, and skinned export tests |
| `pcw_animation_tests` | Interpolation, playback, blending, and animated export tests |
| `pcw_skinning_tests` | Deformable geometry, weights, skinning, and animated export tests |
| `pcw_character_tests` | Hands, clothing, armour, attachments, materials, binding, assembly, and GLB export tests |
| `pcw_ik_tests` | Two-bone IK, constraints, hand poses, weapon grip, animation composition, and GLB export tests |
| `pcw_grip_tests` | Palm orientation, left and right grips, two-handed alignment, reach limits, animation maintenance, and GLB export tests |
| `pcw_equipment_tests` | Helmet, shield, emblem, refined sword, rigid attachment, and GLB export tests |
| `pcw_armour_tests` | Plate armour parameters, mesh validation, left/right configuration, rigid binding, joint overlap, animation follow, and GLB export tests |
| `pcw_mantle_tests` | Underlayer and mantle parameters, mesh validation, asymmetry, materials, clothing deformation, armour regression, and GLB export tests |
| `pcw_head_tests` | Hair and beard parameters, mesh validation, proportions, materials, head-bone attachment, helmet compatibility, character regression, and GLB export tests |
| `pcw_justiciar_tests` | Justiciar specification validity, unhelmeted and helmeted assembly, materials, attachments, head and shoulder checks, armed presentation, animation, IK, grip solving, warrior regression, and GLB export tests |
| `pcw_import_tests` | Authored GLB loading, missing and invalid assets, geometry and normal preservation, coordinate and scale handling, material assignment, rigid chest binding, emblem seating, procedural breastplate regression, warrior regression, and GLB export tests |

## Geometry API

Public headers live under `src/geometry/`, `src/humanoid/`, `src/skeleton/`, `src/animation/`, `src/skinning/`, `src/ik/`, `src/character/`, and `src/export/`.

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

`pcw::export_skinned_glb(skinned, path)` writes the same mesh data plus a joint hierarchy and skin. Static export is unchanged.

`pcw::export_animated_glb(skinned, clips, path)` writes the skinned asset plus glTF animations.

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

## Humanoid construction

`pcw::make_humanoid` builds a stylised mannequin as a `Model` of named part meshes. The generator has no character identity and no export dependency. Skeleton association is a separate step.

### Parameters

`HumanoidParams` stores absolute metre dimensions:

| Group | Fields |
| --- | --- |
| Overall | `height` |
| Head | `head_height`, `head_width`, `head_depth` |
| Neck | `neck_length`, `neck_radius` |
| Torso | `shoulder_width`, `chest_width`, `chest_depth`, `waist_width`, `waist_depth`, `torso_length` |
| Pelvis | `pelvis_width`, `pelvis_height`, `pelvis_depth` |
| Arms | `upper_arm_length`, `lower_arm_length`, `arm_radius` |
| Hands | `hand_length`, `hand_width`, `hand_thickness` |
| Legs | `upper_leg_length`, `lower_leg_length`, `leg_radius` |
| Feet | `foot_length`, `foot_width`, `foot_height` |
| Pose | `arm_drop_degrees` |

Default values describe a stylised adult about 1.84 m tall. `height` must match the stacked crown height within `kHumanoidHeightTolerance` (0.03 m). `humanoid_crown_height` reports that stacked height so a caller can set `height` after changing other lengths.

Validation rejects non-finite or non-positive dimensions, shoulders narrower than the chest, a neck wider than the head or chest, legs thick enough to intersect, feet narrower than the ankle, an arm drop outside 8–40 degrees, and a height that does not match the body lengths.

### Pose and placement

The humanoid uses the project conventions: right-handed, `+Y` up, `+Z` forward, metres, counter-clockwise winding.

- The figure stands on `y = 0` and is centred on the origin in X and Z.
- The character faces `+Z`. The character's right side is `-X`.
- Arms drop 20 degrees below horizontal by default. Elbows stay straight.
- Hands continue along the arm and remain outside the torso.
- Hips stay inside the pelvis. Ankles sit at least 84% of shoulder width apart, so the thighs angle slightly outward when the shoulders are wider than the pelvis.
- Feet point toward `+Z`.

Joint positions are computed by `layout_humanoid` before any mesh is built. Neighbouring parts overlap at the joints so the volumes meet. That overlap remains a construction rule. The Stage 3 skeleton uses the same layout positions.

### Parts

| Part | Construction |
| --- | --- |
| Head | UV sphere scaled to head width, height, and depth |
| Neck | Cylinder bridging the torso top and the head |
| Torso | Three-ring tapered solid: waist, chest, then shoulders |
| Pelvis | Cube |
| Upper arms and forearms | Cylinders aligned to the A-pose arm direction |
| Hands | Oriented boxes |
| Thighs and shins | Cylinders from hip to knee and knee to ankle |
| Feet | Cubes pointing forward |

Each region has a simple colour material: head, neck, torso, pelvis, arm, hand, leg, and foot.

### Known limitations

- The rigid mannequin is assembled from separate part meshes. Smooth bending uses the separate deformable generator described below.
- There is no facial detail.
- Joint overlap can hide a short section of a limb inside a neighbouring volume.
- Very thin parts are rejected because they would look disconnected even when joint centres meet.
- `height` is not an independent scale. Changing limb or torso lengths requires updating `height` to the new crown height.

## Skeleton and bind pose

`pcw_skeleton` stores a reusable hierarchy. It does not know about character identity, rendering, or file export.

### Representation

`pcw::Bone` stores:

- `name`
- `parent` — bone index, or `-1` for a root
- `local` — translation, rotation quaternion `(x, y, z, w)`, and scale
- `global_bind` — bind-pose world matrix
- `inverse_bind` — inverse of `global_bind`

`pcw::Skeleton` stores a name and an ordered bone list. Parents must appear before children. `compute_bind_pose` fills the global and inverse bind matrices. `validate_skeleton` checks names, parent indices, finite transforms, transform composition, and inverse bind matrices.

Bone indices are the positions of bones in `skeleton.bones`. Those same indices are written as glTF joint indices.

### Matrix conventions

The skeleton uses the same coordinate system as the geometry core: right-handed, `+X` right, `+Y` up, `+Z` forward, metres.

Matrices are column-major 4x4 values, matching glTF:

- A point is transformed as `p' = M * p`.
- Transform composition is `global = parent_global * local`.
- A local transform is translation, then rotation, then scale.
- Inverse bind matrices are the inverses of the bind-pose global matrices.

At the bind pose, `global_bind * inverse_bind` is the identity. Applying that product to a bind-pose vertex therefore reconstructs the original point.

### Humanoid hierarchy

`make_humanoid_skeleton` builds this hierarchy from `layout_humanoid` and `HumanoidParams`. Joint positions come from the generated layout. They are not hardcoded for the default figure.

```text
root
  pelvis
    spine
      chest
        neck
          head
        shoulder_left
          elbow_left
            wrist_left
              hand_left
        shoulder_right
          elbow_right
            wrist_right
              hand_right
    hip_left
      knee_left
        ankle_left
          foot_left
    hip_right
      knee_right
        ankle_right
          foot_right
```

Hand and foot bones are included because those meshes already exist and later articulation will need them.

Placement rules:

- `root` is at the origin.
- `pelvis`, `neck`, `head`, shoulders, elbows, wrists, hips, knees, ankles, and feet use the matching layout points.
- `spine` sits at the torso base derived from the torso centre and length.
- `chest` sits on the centre line at shoulder height.
- Each hand sits at the generated hand centre: wrist plus 42% of `hand_length` along the arm.
- Spine-chain bones use an upright orientation. Limb bones point their local `+Y` axis toward the next joint. Foot bones point toward `+Z`.

The existing humanoid A-pose is the bind pose.

### Mesh association

`make_skinned_humanoid` keeps the 16 independent part meshes. It does not weld the character.

| Mesh | Bone |
| --- | --- |
| `head` | `head` |
| `neck` | `neck` |
| `torso` | `chest` |
| `pelvis` | `pelvis` |
| `upper_arm_left` / `upper_arm_right` | `shoulder_left` / `shoulder_right` |
| `forearm_left` / `forearm_right` | `elbow_left` / `elbow_right` |
| `hand_left` / `hand_right` | `hand_left` / `hand_right` |
| `thigh_left` / `thigh_right` | `hip_left` / `hip_right` |
| `shin_left` / `shin_right` | `knee_left` / `knee_right` |
| `foot_left` / `foot_right` | `foot_left` / `foot_right` |

Each vertex stores up to four joint indices and weights, matching glTF `JOINTS_0` and `WEIGHTS_0`. For the rigid mannequin every vertex of a part is weighted to one bone with weight `1`. Weights are normalised. The deformable humanoid uses the automatic multi-bone weights described below.

### Skinned GLB export

`export_skinned_glb` writes:

- One node per bone, with local translation, rotation, and scale
- Parent-child links that match the skeleton
- One skin whose joints are those bone nodes
- Inverse bind matrices as a `MAT4` accessor
- One skinned node per part mesh, with `JOINTS_0` and `WEIGHTS_0`

Mesh vertices stay in bind-pose model space. glTF ignores the transform of a skinned mesh node, so those nodes are identity transforms in the scene. The bind pose is recovered from the joint hierarchy and inverse bind matrices.

### Articulated hands

`make_humanoid_skeleton` remains the original 22-bone hierarchy so earlier tests and the Stage 5 deformable path stay valid.

`make_articulated_humanoid_skeleton` appends 30 finger bones after those 22 bones. Finger names are `{thumb|index|middle|ring|pinky}_0{1|2|3}_{left|right}`. Each finger chain is parented to `hand_left` or `hand_right`. Joint positions come from the same `layout_hand` used to build the hand mesh. Parents still appear before children.

### Skeleton limitations

- The rigid mannequin still binds each part to one bone.
- The skeleton follows the current straight-elbow, straight-knee A-pose.
- Finger bones are optional. Clips that do not mention them leave the bind-pose finger transforms unchanged.

## Animation

`pcw_animation` stores clips and evaluates poses. It uses skeleton bone indices and the existing transform conventions. It does not generate geometry, write GLB files, or depend on a renderer. Humanoid demonstration clips look up bones by name, so another character can reuse them if it shares the same bone names.

### Data structures

- `AnimationClip` — name, duration, default looping flag, and channels
- `AnimationChannel` — one bone index and one path: translation, rotation, or scale
- Keyframes — time plus a `Vec3` or quaternion value
- `PlaybackSettings` — looping and speed
- `Pose` — one local transform per bone
- `AnimationPlayer` — play, pause, stop, time advance, completion, and pose evaluation

Clip data stays separate from the skeleton bind pose. Evaluation starts from `make_bind_pose` and never writes `Bone::local`, `global_bind`, or `inverse_bind`.

### Interpolation

- Translation and scale use linear interpolation.
- Rotation uses quaternion SLERP.
- SLERP flips a quaternion when needed so the interpolation takes the shortest path.
- Times before the first key use the first key. Times after the last key use the last key.
- A missing channel keeps the bind-pose local transform.

### Playback and blending

The player advances `time += delta * speed`. A looping clip wraps time into `[0, duration)`. A non-looping clip clamps to the end and reports completion. Pause freezes time. Stop returns the player to the bind pose.

`blend_poses` crossfades two poses with a weight in `[0, 1]`. Translations and scales lerp. Rotations slerp. There is no animation state machine.

Posed globals are computed as `parent_global * local` from the evaluated pose. Skinning uses `posed_global * inverse_bind`. At the bind pose this reconstructs the original vertices.

### Demonstration clips

| Clip | Duration | Loop | Motion |
| --- | --- | --- | --- |
| `idle` | 2.0 s | yes | Pelvis bob, chest breath scale and pitch, head yaw, slight arm sway |
| `walk` | 1.0 s | yes | Alternating hip swing, knee bend, opposing arm swing, pelvis bob and twist |
| `attack` | 1.2 s | no | Chest yaw, right-arm wind-up and forward strike, return to bind pose |

These clips are system tests. They are not final character animation.

### Rigid binding during animation

The rigid mannequin remains available for compatibility. Each of its part meshes is fully weighted to one bone, so a posed bone moves that part as a solid piece. Neighbouring rigid parts can separate or overlap at a joint when the angle becomes large, and a rigid limb segment cannot bend internally.

The deformable humanoid uses the same clips and pose format. Smooth joint bending comes from connected limb meshes and multi-bone weights.

### Animated GLB export

`export_animated_glb` writes the skinned humanoid plus:

- One glTF animation per clip, using the clip name
- LINEAR samplers
- Channels targeting bone translation, rotation, or scale
- Input timelines whose first and last keys can support looping playback

Static `export_glb` and unanimated `export_skinned_glb` remain available.

### Animation limitations

- There is no motion capture, physics, or facial animation.
- Locomotion is a simple repeating pose cycle, not a foot-planting solver.
- Smooth deformation is provided by the skinning module. The clips themselves only pose the skeleton.
- Inverse kinematics is a separate pose adjustment. Clips and bind-pose data stay unchanged.

## Smooth skin deformation

`pcw_skinning` assigns vertex weights and deforms meshes on the CPU. It does not render, write GLB files, or change the animation clip format. The rigid `make_humanoid` / `make_skinned_humanoid` path remains available.

### Deformable geometry

`make_deformable_humanoid` builds a connected mannequin from the same `HumanoidParams` and `layout_humanoid` used by the rigid generator. Named regions are preserved:

| Part | Construction |
| --- | --- |
| Head | Shared stylised head surface: a scaled UV sphere with modest brow, nose, cheek, jaw, and eye-socket deformation |
| Neck | Multi-ring tube that tapers from the torso toward the head |
| Torso | Elliptical multi-ring tube with extra rings at the waist, chest, and shoulders |
| Pelvis | Elliptical multi-ring tube that meets the waist |
| Arms | One continuous tube per side through shoulder, elbow, and wrist, with extra rings at the joints |
| Hands | Oriented boxes that overlap the wrist on the Stage 5 path; modular assembly replaces them with articulated hands |
| Legs | One continuous tube per side through hip, knee, and ankle, with extra rings at the joints |
| Feet | Boxes that overlap the ankle |

The arms start inside the torso and the legs start inside the pelvis so the shoulder and hip regions have overlapping volume. This is connected limb geometry, not a reweighting of the old disconnected cylinders.

`make_skinned_deformable_humanoid` builds that mesh, the existing 22-bone skeleton, and automatic weights.

### Vertex weights

`assign_skin_weights` is deterministic for a given mesh and skeleton.

1. Build bind-pose bone segments from parent and child joint positions. A leaf bone adds a short continuation along its bind `+Y` axis. A root bone that has children is treated as a locator and does not receive segments.
2. For each vertex, measure the distance to every bone's nearest segment.
3. Keep only bones within a local window of the nearest bone. The window width is `max(minimum_radius, nearest_distance * radius_scale)`.
4. Score each kept bone with `(1 - (distance - nearest) / window) ^ falloff_power`.
5. Keep the four strongest bones and normalise the weights so they sum to 1.

Default options are `radius_scale = 0.85`, `minimum_radius = 0.045`, and `falloff_power = 2`. The same rules are used for every proportion set. Weights are not hardcoded per character.

The local window keeps a shin vertex on the knee and ankle rather than on a distant torso or root bone. Joint rings then receive blended parent and child influences.

### Linear blend skinning

`deform_mesh` and `deform_skinned_model` evaluate

```text
skin_matrix = sum_i weight_i * (posed_global_i * inverse_bind_i)
position' = skin_matrix * position
normal' = normalize(inverse_transpose(skin_matrix_3x3) * normal)
```

The bind-pose mesh is not modified. At the bind pose, `posed_global * inverse_bind` is the identity, so the original positions and normals are reconstructed within numerical tolerance.

CPU cost is linear in the vertex count. Weight assignment is `O(vertices * segments)` and is done once per generated character. Pose deformation is `O(vertices * 4)` matrix blends and is independent of rendering. The same joint indices, weights, inverse bind matrices, and posed globals can later be uploaded for GPU skinning.

### Demonstration bend clip

`make_humanoid_bend_clip` is an extra test clip. It bends both elbows, both knees, raises the shoulders, swings the left hip, and yaws the chest. Idle, walk, and attack are unchanged.

### Skinning limitations

- Linear blend skinning can lose volume at a sharp elbow or knee.
- The body is still a set of named regions, not one welded character mesh.
- Hands, feet, and the head remain separate meshes that overlap the neighbouring limb.
- There are no corrective shapes, dual-quaternion blends, or muscle simulation.

## Modular character construction

`pcw_character` assembles a complete character from independent modules. It does not encode a named character, faction, or workshop interface.

```text
HumanoidParams / HandParams
        -> deformable body + articulated hands
        -> clothing, armour, equipment
        -> materials and attachment points
        -> articulated skeleton + skin weights
        -> exportable SkinnedModel
```

`assemble_character` is the assembly entry point. `CharacterSpec` holds body proportions, hand parameters, clothing flags, armour flags, materials, attachment points, equipment, imported asset references, and a requested hand pose. The assembled mesh stays in the skeleton bind pose. Hand poses are pose data applied later; they are not baked into the exported bind-pose vertices.

### Hands and fingers

`layout_hand` builds a mirrored left/right layout from body proportions and `HandParams`: width, palm length, finger length, palm thickness, and finger thickness. `make_hand_mesh` builds one combined mesh per hand: an oriented palm box plus three cylindrical segments for the thumb and each finger. Neighbouring finger segments overlap, and the first segment is seated into the palm, so the simple cylinders leave smaller visual gaps.

Reusable hand poses are `open`, `relaxed`, `fist`, and `grip`. `apply_hand_pose` curls finger bones toward the palm. Missing finger bones are ignored, so the 22-bone skeleton remains usable. Left and right hands can be posed independently.

Finger geometry can deform with the existing skinning system. Hands and gloves use a tighter weight window than the body because the default radius is large relative to finger thickness.

### Clothing

`make_clothing` generates separate garment meshes from body proportions:

| Garment | Construction |
| --- | --- |
| Tunic | Inflated torso |
| Trousers | Inflated pelvis and legs |
| Boots | Foot box plus a lower-leg cylinder |
| Gloves | Inflated articulated hand meshes |
| Belt | Waist cylinder scaled to waist depth |

Garment geometry stays separate from the body. Each garment is skinned with the same automatic weights as the body, so it follows skeletal deformation. There is no cloth simulation. Gloves and other close-fitting pieces use the tighter hand weight options. The modular warrior still uses this primitive clothing path.

### Clothing underlayers

`make_underlayers` builds fitted garments for use beneath plate. Flags default off, so existing loadouts stay unchanged. `make_full_underlayer_params` enables the complete set.

The underlayers contain:

- A padded gambeson made from overlapping front and back elliptical shells plus a short skirt
- A wrapped neck collar
- Upper-arm and forearm sleeves, plus short inner-shoulder cloth yokes
- Waist hose and upper-leg hose
- A leather under-belt

These pieces follow body proportions with configurable padding, clearance, and independent cloth and belt materials. They are skinned with automatic body weights. They are shaped garment shells rather than inflated copies of the body meshes.

### Mantle

`make_mantle` builds a reusable asymmetric mantle from `MantleParams`. The default demonstration uses dark cloth, a mid-thigh hem, a front opening, gold hem and edge trim, and shoulder clasps. Configurable values include attachment side, length, width, thickness, drape bias, clearance, opening, and materials.

The cloth is a thick draped wrap with inner and outer surfaces. The front opening is shifted by the attachment side, and the hem drops farther on that side. Shoulder coverage stays inside the outer pauldron silhouette. The cloth and trim stay skinned so later mantle bones or articulated folds can be added without rebuilding the generator. Clasps bind rigidly to the shoulder bones. There is no cloth simulation.

`make_mantled_humanoid_spec` demonstrates underlayers, the plate kit, and the mantle. `make_mantled_unarmoured_spec` keeps the same garments without plate so the underlying silhouette can be checked.

### Hair and beard

`sample_head_surface` and `make_head_mesh` define a shared stylised head. The deformable humanoid starts from the existing scaled UV sphere, then applies modest forehead, brow, cheek, nose, jaw, chin, and eye-socket offsets. The Stage 2 rigid mannequin keeps the original scaled sphere. Hair and beard sample the same refined surface so those masses stay fitted to the skull. There is no facial animation, eyeball geometry, or sculpting system.

`make_hair` builds a reusable short-hair shell from `HairParams`. Flags default off, so existing loadouts stay unchanged. Configurable values include length, volume, shape, hairline, and material. The mesh follows the refined head surface rather than sitting on it as a sphere or helmet. The hairline is higher across the forehead, drops around the temples and ears, and continues farther down the sides and nape. Inner and outer surfaces give the mass thickness. The default demonstration uses the `hair` material.

`make_beard` builds a reusable trimmed beard from `BeardParams`. Configurable values include length, width, fullness, shape, and material. A jaw and cheek wrap tapers toward the chin, and a separate moustache band sits below the nose and overlaps the beard. The default demonstration uses the `beard` material. Both pieces are generated in bind-pose body space and bind rigidly to the existing `head` bone.

`make_haired_humanoid_spec` demonstrates hair and beard together. `make_hair_only_humanoid_spec` and `make_beard_only_humanoid_spec` isolate each piece. `make_helmeted_humanoid_spec` keeps the same head mesh, omits hair and beard, and attaches the existing helmet as removable equipment.

### Armour

`make_armour` builds optional independent pieces: helmet, chest plate, pauldrons, vambraces, and greaves. Dimensions come from body proportions plus simple thickness and scale parameters. Pieces are generated in body space. Assembly then binds plate meshes rigidly to one bone, while body, clothing, gloves, and later gauntlets stay skinned. No faction or character identity is hardcoded. The modular warrior still uses this primitive path.

### Layered plate armour

`make_plate_armour` builds a reusable hard-surface kit from `PlateArmourParams`. Flags default off, so existing loadouts stay unchanged. `make_full_plate_armour_params` enables the complete kit.

The kit contains:

- Torso: gorget, breastplate, backplate, and overlapping faulds
- Shoulders and arms: shaped pauldrons, layered shoulder lames, rerebraces, couters, vambraces, gauntlets, and gauntlet cuffs
- Legs: cuisses, poleyns, greaves, and overlapping sabaton lames

Torso plates use profiled shells with a convex chest, waist taper, centre keel, and a shaped lower edge. Limb plates wrap a shaped shell around the assigned bone axis, with a radius profile, oval cross-section, and a modest front keel. Joint cops are shorter plates with a mid-joint bulge that overlap the neighbouring limb plates. Pauldrons combine a rounded shoulder cap with overlapping lames. Gauntlets inflate the existing articulated hand mesh. Left and right pieces can take independent scale and offset values.

Each generated piece stores its own mesh, material name, and target bone. Assembly assigns those materials explicitly and binds rigid plates to the stored bone. Gauntlets stay skinned to the hand. Default materials are `steel_blackened` for main plates and `steel_weathered` for cops and lames. Optional trim can use `gold_worn`.

`make_armoured_humanoid_spec` demonstrates the kit on the modular warrior body with primitive armour and gloves turned off. The breastplate remains a separate chest mesh so a later emblem can still attach to `chest_front`.

### Attachment points and equipment

`make_humanoid_attachment_points` defines `right_hand`, `left_hand`, `back`, `belt`, `head`, `left_forearm`, `right_forearm`, and `chest_front`. Each point stores a bone name and a local transform. The world matrix is `bone_global * local_offset`. Hand attachments sit slightly along the hand and into the palm, so a held handle can be wrapped by the fingers. Forearm points sit along the elbow-to-wrist axis and outside the arm, so a carried shield does not use the palm grip. `chest_front` is available for later emblem or breastplate equipment. The existing `head` point can carry equipment.

Equipment meshes stay in attachment local space until assembly. The demonstration sword uses a grip centre at the origin and a blade along local `+Y`, matching the hand-bone axis. `make_sword_grip` stores that grip centre, axis, radius, and length. `make_sword_secondary_grip` stores a second handle reference toward the pommel for two-handed swords. After placement, equipment is rigidly skinned to the attachment bone.

`EquipmentItem` can carry one mesh or a list of `EquipmentPart` meshes. Each part stores its own material name, so shield rim, helmet trim, and sword furniture do not depend on mesh-name tables. Assembly places every part with the same attachment transform and binds it rigidly to the attachment bone.

### Hard-surface equipment

`make_helmet_parts` builds an enclosed helm in `head` attachment space: a practical crown and chin profile, visor plates with a narrow T-shaped slit, optional structural ridges, and optional trim. `helmet_params_from_humanoid` sizes the helm from head proportions and leaves enough depth for the refined nose. The helmet remains removable equipment.

`make_shield_parts` builds a solid round shield: a convex dark face, closed back and side wall, rolled outer rim, and a boss seated on the face. Optional radial or concentric details remain available. The shield is authored with its face along local `+Z` and is intended for `left_forearm`.

`make_emblem_parts` builds a raised cross-like insignia with a circular centre. It attaches to `chest_front`. The motif is a visual fitting and is not locked lore.

`make_refined_sword_parts` keeps the existing grip origin and axis, and splits the sword into a tapered blade, leather grip, gold guard, disc pommel, and grip fittings. `make_sword_item` still produces the modular warrior's single metal sword mesh, now with the same tapered blade, disc pommel, fuller, and simple guard fittings.

### Materials

`MaterialLibrary` stores named metallic-roughness materials: base colour, metallic factor, and roughness factor. The default library contains `skin`, `cloth`, `leather`, `metal`, and `dark_metal`. `make_workshop_material_library` adds `hair`, `cloth_dark`, `leather_dark`, `steel_blackened`, `gold_worn`, `steel_weathered`, and `beard`. Clothing and simple armour still receive materials by mesh name. Equipment parts and plate-armour pieces assign materials explicitly. The modular warrior still maps tunic and trousers to `cloth`, boots and belt to `leather`, and its simple armour to `metal`. Missing material names fail assembly. GLB export already writes metallic-roughness factors. Textures remain a later capability.

### Binding

`bind_target_for_mesh` chooses how an assembled mesh follows the skeleton. Body, clothing, mantle, gloves, and gauntlets use automatic skin weights. Hair and beard bind rigidly to the `head` bone. Plate pieces, including the current chest plate, pauldrons, vambraces, greaves, and helmet, bind rigidly to one bone with weight 1. Generated plate-kit pieces use the bone stored on the piece, with `bind_target_for_mesh` remaining as a fallback. Equipment continues to bind rigidly to its attachment bone.

### Demonstration warrior

`make_modular_warrior_spec` is a generic loadout: deformable body, articulated hands, tunic, trousers, boots, gloves, belt, chest and shoulder armour, grip-pose data, and a sword on `right_hand`. The exported file is `modular_warrior.glb`.

`make_armoured_humanoid_spec` starts from that warrior loadout, disables primitive armour and gloves, and enables the full plate kit. The exported files are `armoured_humanoid.glb` and `armoured_humanoid_animated.glb`.

`make_mantled_humanoid_spec` starts from the armoured humanoid, disables the primitive tunic, trousers, and belt, and enables the underlayers and mantle. The exported files are `mantled_humanoid.glb` and `mantled_humanoid_animated.glb`. `make_mantled_unarmoured_spec` writes `mantled_unarmoured.glb`.

`make_haired_humanoid_spec` starts from the default humanoid, enables boots, and adds default hair and beard. The exported files are `haired_humanoid.glb` and `haired_humanoid_animated.glb`. Hair-only, beard-only, and helmeted demonstrations write `hair_only_humanoid.glb`, `beard_only_humanoid.glb`, and `helmeted_humanoid.glb`.

### Authored mesh import

`load_glb_meshes` reads a GLB or glTF file through vendored cgltf and returns named triangle meshes. The loader keeps positions, normals, and UVs. glTF stores V with an upper-left origin, so import flips V back to the PCW lower-left convention. Node world transforms are applied. Missing normals are recomputed. Each imported mesh is validated before assembly.

`resolve_workshop_asset` looks for a relative path in the current directory, the parent directory, and the configured source root. Missing, unreadable, or empty assets fail with `std::runtime_error`.

`ImportedAssetRef` is the reusable assembly reference. It stores a path, a fallback material, a target bone, a rigid-binding flag, an optional translation, and a uniform scale. Assembly loads every referenced file, rejects mesh-name collisions, maps a GLB material name onto the workshop library when that name exists, and otherwise uses the fallback material. Imported meshes then bind rigidly to the requested bone, or use automatic body weights if rigid binding is turned off.

This is a small import path for authored pieces. It is not a general asset framework. The original procedural generators remain available.

Authored files for this proof use PCW bind-pose coordinates: metres, `+X` right, `+Y` up, `+Z` forward, origin at the world origin. The Justiciar breastplate is stored as `assets/authored/justiciar_breastplate.glb` with meshes `breastplate` and `breastplate_trim`.

### Solace Justiciar specifications

`make_justiciar_body_params` defines a taller, broader athletic body. `make_solace_justiciar_spec` is a named loadout of the existing reusable systems: underlayers, the plate kit with restrained gold trim, the authored breastplate, the mid-thigh mantle, short hair, a trimmed beard, the round shield on `left_forearm`, the refined one-handed sword on `right_hand`, and the chest emblem on `chest_front`. The procedural breastplate flag is off in this default loadout so the imported plate can occupy the `breastplate` and `breastplate_trim` names. Justiciar proportions, materials, attachment offsets, and the authored asset path live in this specification. Generic generators stay unchanged.

`make_solace_justiciar_procedural_spec` keeps the same loadout with the original procedural breastplate generator. `make_solace_justiciar_helmeted_spec` copies the default hybrid specification, omits hair and beard, and attaches the existing helmet as removable equipment. Both variants keep the sword, shield, mantle, and armour.

The exported files are `justiciar_unhelmeted.glb`, `justiciar_helmeted.glb`, `justiciar_unhelmeted_animated.glb`, `justiciar_helmeted_animated.glb`, `justiciar_procedural.glb`, `breastplate_procedural.glb`, and `breastplate_authored.glb`. `make_solace_justiciar_armed_pose` copies the bind pose, seats the existing one-handed sword grip in a lowered ready hold, and lowers the left arm so the shield stays on the forearm. `justiciar_unhelmeted_armed.glb`, `justiciar_armed.glb`, and `justiciar_helmeted_armed.glb` keep the skinned bind-pose mesh and play a hold clip named `armed`. Bind-pose exports stay in the bind pose.

### Character construction limitations

- Hands, clothing, armour, and equipment remain separate meshes rather than one welded character.
- Finger segments are simple cylinders. Overlap reduces joint gaps, but the fingers are not a continuous skin.
- Primitive warrior clothing is inflated body geometry. Underlayers and the mantle are shaped garment shells, not simulated cloth.
- The modular warrior still uses the primitive armour path. The plate kit is a separate reusable loadout.
- The assembled export stays in the bind pose. Named hand poses and IK are applied later to a copied pose.
- Helmet, shield, emblem, sword, and plate generators are shaped hard-surface constructions, not production-film armour.
- Rigid plates can open small gaps at extreme elbow or knee bends.
- Hair and beard are readable mass shells fitted to the refined head surface. They are not strand cards, grooms, or facial anatomy.
- The deformable head has modest stylised facial structure. It has no eyeballs, lips, wrinkles, or facial animation.
- The assembled Justiciar uses the shaped armour and equipment generators, plus one authored breastplate. It is a hybrid loadout, not a finished production character.
- The authored breastplate is a lofted plate with thickness, a medial ridge, arm openings, and a shaped hem. It is closer to the reference silhouette than the procedural wrap, but it is not a fully sculpted historical cuirass.
- Imported meshes are rigid bind-pose pieces. They do not add a general scene graph, animation import, or texture pipeline.
- The mantle is a bind-pose drape. It follows existing bones and does not yet have dedicated mantle joints or cloth simulation.
- Helmeted assembly omits hair and beard so those volumes do not occupy the same space as the enclosed helm.
- Bind-pose sword placement follows the right-hand attachment. The armed presentation uses the existing grip and IK systems on a copied pose.
- Inner-shoulder yokes close most of the sleeve-to-gambeson opening. A lower armpit strip can still show in the A-pose, and further closure would risk torso intersection or weaker shoulder deformation.
- Posed static export of the armed presentation can invert linear-blend triangles, so the armed files keep the skinned animation path.

## Inverse kinematics and weapon handling

`pcw_ik` consumes a skeleton and a pose, then returns an updated pose. It does not generate geometry, store animation clips, write GLB files, or depend on character identity or rendering. Bind-pose bone data is never written.

The intended composition order is:

```text
animation evaluation -> IK adjustments -> final pose -> skin deformation
```

Each chain has an `enabled` flag. A disabled chain leaves the pose unchanged.

### Two-bone solver

`solve_two_bone_ik` takes a root, intermediate joint, end effector, target, pole target, and optional segment lengths. It places the middle joint with the law of cosines and the pole projected onto the plane perpendicular to the reach direction.

Targets beyond maximum reach, or closer than `|L1 - L2|`, are clamped along the root-to-target line. Near full extension the solver stays finite and keeps the original segment lengths. A pole that lies on the reach axis falls back to a stable perpendicular.

`apply_two_bone_ik` measures the current chain from the pose, solves, then aims the root and middle bones at the solved joints.

### Humanoid chains

`make_humanoid_arm_chain` looks up `shoulder_*`, `elbow_*`, and `wrist_*`. `make_humanoid_leg_chain` looks up `hip_*`, `knee_*`, and `ankle_*`. Bone indices are not hardcoded.

`default_humanoid_pole` places leg poles forward and arm poles behind the current middle joint.

### Joint constraints

`JointConstraint` is intentionally small and extensible:

- Shoulder and hip ball joints clamp swing from the current chain direction.
- Elbow and knee hinge joints clamp bend and can reject a reverse bend.

These limits keep the solver from producing obviously reversed or anatomically implausible bends. They are not a full anatomical rig.

### Hand poses and weapon grip

`apply_hand_pose` writes finger rotations onto a copied pose. `open` keeps the bind pose. `relaxed`, `fist`, and `grip` curl toward the palm. `grip` uses a wrap curl so the fingers can close around a palm-seated handle. An optional curl scale adjusts tightness without adding a new pose name.

`solve_weapon_grip` lives in `pcw_character` because it needs attachments and equipment:

1. Read the weapon `GripReference`.
2. Place that grip on the requested target.
3. Solve the supporting arm with IK.
4. Optionally align the grip axis.
5. When contact improvement is enabled, roll the hand so the palm faces the handle.
6. Apply the requested hand pose.
7. Optionally refine finger curl toward the handle surface.
8. Leave the existing attachment and rigid equipment skin in place, so the weapon follows the hand.

A secondary attachment name is validated when present. Two-handed holds use `solve_two_handed_grip`.

## Weapon contact and two-handed grips

Grip definitions live in `pcw_character` and stay independent of character identity. `WeaponGripDefinition` stores the primary and secondary `GripReference` transforms, palm-facing requirements, contact parameters, and the named hand pose. Stage 8 provides `one_handed_sword` and `two_handed_sword`.

Contact settings are parameters: curl scale, wrap clearance, palm facing, palm alignment, and wrap refinement. Left and right hands use the same rules. Default palm facing points each palm toward the midline so the handle sits in the palm.

### Two-handed solving

`solve_two_handed_grip` treats the weapon as the shared object:

1. Solve the primary hand onto the primary grip target, using the existing one-handed path.
2. Read the weapon transform from the primary attachment.
3. Derive the secondary target from the weapon's secondary grip reference.
4. Solve the secondary arm onto that derived point and align it to the same weapon axis.
5. Leave the primary arm unchanged after the secondary solve.

The two arms do not share bones, so solving the second arm does not move the first. Simultaneous coupled arm IK is not used. If either target is unreachable, the existing two-bone clamp keeps the pose finite and the result reports that the grip was not reached.

Weapon alignment is maintained because the weapon stays rigidly attached to the primary hand. After both hands are placed, the secondary hand is measured against the secondary reference on that same weapon transform.

The composition order remains:

```text
animation evaluation -> IK adjustments -> final pose -> skin deformation
```

Animation clips and bind-pose data are not written.

### Contact and two-handed limitations

- Finger wrap is a parameterized curl toward the handle. It is not a physics or collision solver.
- Finger segments remain simple cylinders, so small joint gaps can still appear.
- Two-handed solving is sequential. There is no coupled full-body or dual-arm IK.
- Baked two-handed poses can invert a few linear-blend triangles near the shoulders. Demonstration two-handed assets therefore keep the skinned animation path.

### IK limitations

- Only two-bone chains are solved. There is no full-body IK or centre-of-mass control.
- Joint limits are coarse swing and hinge clamps.
- There is no foot planting, procedural walking, or physics.
- Finger wrap uses named curl poses and a parameterized handle wrap on simple cylindrical fingers. It is not a contact or collision solver.

## Not implemented (future plans)

1. Further Justiciar likeness work: remaining facial readability, lower-armpit closure if a stable deformation path appears, and the next authored hero pieces such as the pauldrons or helmet
2. **Stage 5 — AI artwork interpretation** in the original plan
3. **Stage 6 — Workshop interface** in the original plan
4. **Stage 7 — Expansion**

Later work also includes textures, morph targets, cloth simulation, richer two-handed weapon animation, and multi-format export.

## Scope boundaries

- Approved artwork remains authoritative.
- Generated assets should stay editable.
- Additional modules should be introduced only when a stage needs them.
- The workshop stays independent of a game engine and of the Godot auto-battler and Little Boat Game.
