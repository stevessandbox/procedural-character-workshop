# PROCEDURAL CHARACTER WORKSHOP

*Project vision, architecture and staged development plan*

A standalone, reusable tool for turning artwork and structured design intent into editable 3D geometry, articulated characters, animation and exportable game assets.

Converted from `docs/PROJECT_PLAN.docx`. The original DOCX is retained.

## 1. Vision

Build our own procedural 3D asset-generation pipeline rather than relying entirely on external image-to-3D services that may reinterpret or drift away from our designs. The system should let us describe a character or object, construct it from reusable mathematical components, inspect and edit the result, animate it where appropriate, and export it for use in different game engines.

The first proving ground is the Justiciar: reconstruct a recognisable 3D version of the existing 2D character, give it articulated movement, and preserve its distinctive visual identity.

## 2. Guiding principles

- **Control over one-off generation** — Generated assets should remain editable, not merely produce a pleasing render.
- **Modular and reusable** — Separate geometry, materials, rigging, animation, interpretation and export.
- **Artwork remains authoritative** — AI interpretation proposes structure and proportions; approved artwork remains the design authority.
- **Engine-independent outputs** — Prefer portable formats such as GLB for Godot, Unreal and other tools.
- **Incremental proof** — Build and verify one capability at a time rather than implementing everything at once.
- **Maintainability** — Keep code documented, tested and understandable to future models and human developers.

## 3. Proposed architecture

- **Geometry core** — Mesh construction and validation: vertices, faces, normals, UVs, primitives, custom shapes and mesh operations.
- **Materials and surfaces** — Material assignment, colour, texture coordinates and exportable surface data.
- **Rigging system** — Joint hierarchy, bind poses, limb lengths, constraints, attachment points and deformation.
- **Animation system** — Procedural poses, inverse kinematics, pose blending, idle and locomotion, plus authored action poses.
- **AI artwork interpreter** — Analyses sprites and references and produces structured character descriptions and parameter proposals.
- **Asset assembly and export** — Combines generated components, validates assets and exports GLB and other interchange formats.
- **Workshop interface and viewer** — A later interface for importing references, editing parameters, previewing models and managing exports.

## 4. Staged development roadmap

### Stage 1 — Geometry foundation

- Create a small C++ mesh-generation core.
- Generate a cube, sphere, cylinder and custom extruded shapes.
- Support vertices, faces, normals, UV coordinates and material assignment.
- Validate invalid indices, degenerate faces and basic topology issues.
- Export a simple GLB and inspect it in an external viewer or engine.

### Stage 2 — Procedural humanoid

- Create a parameterised humanoid from reusable body parts and joint positions.
- Control proportions and basic body shape.
- Focus on predictable geometry and useful construction parameters.

### Stage 3 — Articulated movement

- Implement a joint hierarchy and bind pose.
- Add limb-length constraints and inverse kinematics.
- Prototype idle and walking using procedural pose calculations.
- Compare procedural surface construction with conventional skeletal skin deformation.

### Stage 4 — Character construction

- Add modular armour, clothing, helmets, weapons, shields and accessories.
- Use rigid attachments for armour and equipment, and deformable surfaces for skin and cloth.
- Build a recognisable Justiciar reconstruction while preserving the original design.

### Stage 5 — AI artwork interpretation

- Import a sprite and supporting reference images.
- Use an AI vision model to identify components, proportions, colours and design details.
- Convert the interpretation into a structured, reviewable parameter description.
- Allow manual correction before geometry generation.

### Stage 6 — Workshop interface

- Provide reference import, parameter editing and model preview.
- Support component-level edits without rebuilding unrelated parts.
- Manage versions, validation results and exports.

### Stage 7 — Expansion

- Extend to additional humanoids, creatures and character families.
- Explore procedural boats, buildings, windmills, props and environmental assets.
- Add advanced animation, materials and geometry operations as needs are demonstrated.

## 5. First milestone: a working geometry pipeline

The first implementation milestone is deliberately small: generate several basic shapes, validate their meshes, assign simple materials, export them as GLB, and inspect the result. This proves the core data structures and asset pipeline before character complexity is introduced.

- A cube, sphere, cylinder and at least one custom extruded shape can be generated.
- Mesh data has valid indices and usable normals and UV coordinates.
- Validation reports malformed geometry rather than silently accepting it.
- Material assignments survive export where supported.
- The exported GLB opens correctly in a separate viewer or target engine.
- A repeatable test or sample-generation command is documented.

## 6. Technology direction

C++ is the proposed language for the geometry and animation core, taking inspiration from GRIDLOCK '02's procedural construction and pose-driven animation techniques. This is a direction to validate, not a commitment to reproduce GRIDLOCK's single-file architecture.

Use established libraries or file-format implementations where sensible. GLB is the initial target interchange format. Blender may be used for optional inspection or refinement, but should not be a required step in the generation pipeline.

## 7. Scope boundaries and risks

- A single sprite does not reveal hidden sides, depth, thickness or construction. Additional references and deliberate design decisions will be needed.
- Procedural mesh assembly does not automatically solve rigging, skin weights, cloth behaviour or convincing animation.
- AI interpretations can be wrong. Keep them reviewable and editable rather than allowing silent redesign.
- Do not build a universal character generator before a small humanoid and one recognisable character prove the approach.
- GRIDLOCK's source is inspiration, not a drop-in reusable rigging library; implement and test our own systems.
- Keep this workshop in its own repository, separate from the Godot auto-battler and Little Boat Game.

## 8. First test character: the Justiciar

Use the existing Justiciar sprite as the primary design reference, supported by additional views or approved concept art where available. Preserve the enclosed helmet, dark armour, gold detailing, sunburst-cross chest emblem, cloak, sword and shield. The original sprite remains authoritative; inferred rear and side details are proposals for review.

Evaluate recognisability, silhouette, proportion, component editability, articulation and export—not production-ready detail or a complete animation library.

## 9. Project independence and documentation

Create a separate repository. Maintain a README with setup, build and run instructions; architecture documentation; milestone notes; test instructions; and a clear record of generated sample assets. The project should remain understandable without depending on a particular AI model or editor workflow.

## 10. Immediate next action

Establish the standalone repository and choose the initial build/export dependencies. Then implement Stage 1 only. Do not begin the humanoid, rigging, AI interpretation or workshop UI until the geometry foundation has been demonstrated and verified.

*Working plan — decisions remain open to revision as experiments provide evidence.*
