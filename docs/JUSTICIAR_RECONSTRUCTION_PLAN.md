# Solace Justiciar reconstruction plan

This document is the Stage 9B.1 audit for the first real character-production milestone. It records what the current workshop can already do, what the supplied Justiciar reference requires, and the reusable work that must land before the character is assembled.

The audit itself included no character implementation. Existing character functionality, generated assets, and the original project plan documents were left unchanged at that point. The capability tables later in this document remain the Stage 9B.1 baseline. Later milestone notes record what has since been implemented.

## Implementation status

Milestone 9B.2 added the worn-material set, per-mesh material assignment, rigid plate binding, and forearm and chest attachments. Milestone 9B.3 added reusable helmet, shield, chest-emblem, and refined sword generators. Milestone 9B.4 added a reusable layered plate armour kit and a generic armoured humanoid demonstration. Milestone 9B.5 added reusable clothing underlayers and an asymmetric mantle. Milestone 9B.6 added reusable hair and beard generators and unhelmeted head-detail demonstrations. Milestone 9B.7 assembled the unhelmeted and helmeted Solace Justiciar loadouts from those reusable systems. Milestone 9B.8 refined the assembled Justiciar head, underlayer shoulder closure, armour and helmet fit, mantle clearance, and armed presentation. Milestone 9B.9 refined the armour and equipment shapes: a profiled breastplate, shaped limb plates, a solid round shield, a tapered one-handed sword, and a more practical helmet silhouette. Milestone 9B.10 added a hybrid proof: one authored breastplate imported into the existing assembly, with the procedural breastplate generator kept for comparison. The modular warrior still uses its original cloth, metal, and primitive armour path.

## Authority and scope

The visual authority for this milestone is the supplied Solace Justiciar three-view sheet: front, side, and back views of the unhelmeted warrior, plus callouts for the enclosed helmet, round shield, and one-handed sword.

The original project plan also names the Justiciar as the first proving-ground character and asks for a recognisable reconstruction: enclosed helmet, dark armour, gold detailing, chest emblem, cloak, sword, and shield. Where the new three-view sheet and the earlier plan agree, follow the sheet. Do not invent additional lore, faction history, or religious iconography.

The current design direction for construction is:

- Tall, mature, imposing athletic male warrior
- Short hair and a full trimmed beard
- Predominantly blackened steel plate armour
- Heavy asymmetric dark mantle, approximately mid-thigh length
- Prominent gold religious emblem on the chest
- Removable enclosed black helmet
- Round dark shield with gold edging, carried on the left arm
- Practical one-handed sword with restrained gold detailing
- Weathered, grounded materials rather than polished ceremonial equipment

Out of scope for the reconstruction work that follows this audit:

- Physics or cloth simulation
- Motion capture
- Full-body IK
- Facial animation systems
- Character AI
- Workshop GUI
- A new rendering engine
- Texture painting as a required first deliverable

Evaluation remains recognisability, silhouette, proportion, component editability, articulation, and export. Production-film density is not required.

## Coordinate and assembly conventions

These existing conventions stay in force:

- Right-handed, `+X` right, `+Y` up, `+Z` forward, metres
- The character faces `+Z`. The character’s right side is `-X`
- Meshes use counter-clockwise front faces
- Assembled characters export in the skeleton bind pose
- Hand poses, IK, and weapon grips are applied later to a copied pose
- Equipment is authored in attachment local space, placed by `bone_global * local_offset`, then rigidly skinned to the attachment bone
- Each `Mesh` has one `material_index`. Multi-material objects must be split into named meshes

The 52-bone articulated skeleton is the rig. Relevant bones already exist: `root`, `pelvis`, `spine`, `chest`, `neck`, `head`, `shoulder_*`, `elbow_*`, `wrist_*`, `hand_*`, finger chains, `hip_*`, `knee_*`, `ankle_*`, and `foot_*`.

## 1. Character construction breakdown

The Justiciar should be assembled from independent, named components. Hidden body regions may remain under armour, but every visible silhouette piece should be editable on its own.

### 1.1 Body and identity

| Component | Visible requirement | Notes from the sheet |
| --- | --- | --- |
| Body | Tall athletic adult male, broad shoulders, narrow waist relative to chest | Use `HumanoidParams`. Default height is about 1.84 m; the Justiciar should read taller and heavier through shoulder, chest, and limb parameters |
| Head | Mature face volume, short dark hair, full trimmed beard | Current head is a scaled UV sphere. Reusable hair and beard masses now exist; facial planes remain absent |
| Neck / gorget gap | High dark collar under the mantle | Current neck is a skin tube. A gorget or arming collar is needed so the unhelmeted neck does not read as bare mannequin |

The three-view sheet shows the character unhelmeted. The helmet is a separate removable piece. Both states are required for a complete reconstruction.

### 1.2 Mantle and underlayers

| Component | Visible requirement |
| --- | --- |
| Mantle | Heavy dark cloth, gold or bronze edging, asymmetric drape, covers the back and both shoulders, falls to about mid-thigh |
| Shoulder clasps | Round gold discs at the front shoulder points of the mantle |
| Under-tunic / arming cloth | Dark cloth visible at the neck, inner arms, and gaps between plates |
| Belt | Dark leather belt with a rectangular buckle, sitting over the faulds |

The mantle is a primary silhouette element. A tunic inflated from the torso cannot produce this shape.

Front view: the mantle opens enough to show the breastplate and emblem, with gold clasps on both shoulders.  
Side view: the mantle hangs behind the sword arm and over the shield shoulder.  
Back view: the mantle covers most of the back plates and ends above the knees, with a gold hem.

### 1.3 Plate armour

The sheet shows layered plate, not a single inflated shell.

| Region | Visible pieces |
| --- | --- |
| Chest | Breastplate with a raised centre ridge, gold edge trim, chest emblem |
| Abdomen / hips | Horizontal fauld lames over the belt line, longer tassets or skirt plates to mid-thigh |
| Shoulders | Articulated pauldrons with gold trim, sitting over the mantle or just under its front edge |
| Upper arms | Rerebraces |
| Elbows | Couters |
| Forearms | Vambraces with gold trim |
| Hands | Dark plate gauntlets, not bare hands or simple leather gloves |
| Thighs | Cuisses |
| Knees | Poleyns with gold trim |
| Shins | Greaves with horizontal bands and gold trim |
| Feet | Sabatons, not plain boots |

Gold trim is restrained: edges, rivets, clasps, emblem, shield rim and boss, sword guard and pommel. The steel itself is blackened and worn.

### 1.4 Helmet

The helmet callout is an enclosed blackened great helm or close helm:

- Rounded crown
- Brow ridge
- Narrow horizontal vision slit with a short vertical stem, forming a T or cross-slit
- Gold or bronze trim along the brow, slit, and lower edge
- Lower bevor / neck plate

It must be removable. The unhelmeted assembly keeps hair and beard. The helmeted assembly hides them and sits on the `head` bone.

### 1.5 Shield

The shield callout is a round dark shield:

- Dark, slightly domed face
- Gold rim with evenly spaced rivets
- Central gold boss
- Carried on the character’s left arm

In the front view the shield is on the viewer’s right, which is the character’s left. The left hand is not shown gripping a sword. The shield is an arm-carried piece, not a second hand weapon.

### 1.6 Sword

The sword callout is a practical one-handed arming sword:

- Straight double-edged blade with a fuller
- Simple gold crossguard
- Dark wrapped grip
- Gold pommel
- Held in the character’s right hand in the three-view

The existing one-handed grip solver can place this sword. The current demonstration sword mesh is too simple: box blade, plain cylinder grip, no fuller, no distinct pommel.

### 1.7 Chest emblem

The breastplate carries a gold emblem: a cross with a circular centre and short radiating bars. The original plan calls this a sunburst-cross. Reconstruct only that visible motif. Do not add extra symbols, lettering, or invented order marks.

Because each mesh has one material, the emblem must be a separate gold mesh sitting on the breastplate.

## 2. Existing system mapping

### 2.1 Module capabilities

| Module | Reusable capability | Limitation for the Justiciar |
| --- | --- | --- |
| `pcw_geometry` | Cube, UV sphere, cylinder, polygon extrusion, validation | No plate, shell, lathe, rim, or cloth-drape generators. Extrusion can make a cross or a simple plate outline, but not a fitted breastplate by itself |
| `pcw_humanoid` | Parameterised body, layout, deformable limbs, articulated hands | Head is a sphere. No hair, beard, or facial planes. Hands are cylindrical fingers |
| `pcw_skeleton` | 22-bone and 52-bone humanoid hierarchies from `HumanoidParams` | No mantle, pauldron, or shield bones. Head, chest, elbows, and knees exist and are sufficient for a first reconstruction |
| `pcw_animation` | Clips, playback, blending, idle/walk/attack/bend | No Justiciar clips. Existing clips can later prove that armour and equipment follow the rig |
| `pcw_skinning` | Automatic four-influence weights and CPU linear blend skinning | Weights are distance-based. Rigid plates can pick up neighbouring bones and deform. No per-piece binding policy |
| `pcw_character` | Assembly, clothing, simple armour, attachments, sword, materials, hand poses, grips | Armour is primitive. All armour is forced to `metal`. No mantle, shield, helmet equipment path, emblem, hair, or beard |
| `pcw_ik` | Two-bone IK, arm/leg chains, joint limits | Useful later for shield-arm posing. Not required to generate the bind-pose character |
| `MaterialLibrary` | Named metallic-roughness materials | Defaults are generic skin/cloth/leather/metal/dark_metal. Assembly looks up materials by name and currently requires `skin`, `cloth`, `leather`, and `metal` |
| Attachments | `right_hand`, `left_hand`, `back`, `belt`, `head` | Hand points are palm-seated for grips. There is no forearm shield point. `head` can hold a helmet if helmets become equipment |
| Clothing | Inflated tunic/trousers, primitive boots/belt, inflated gloves | Useful as hidden or partial underlayers. Not a mantle, fauld, or sabaton system |
| Armour | Sphere helmet, inflated torso chest, sphere pauldrons, optional cylinder vambraces and greaves | Not layered plate. Helmet is a stretched sphere. Pauldrons are spheres. No couters, poleyns, gauntlets, sabatons, faulds, or gorget |
| Equipment | Sword mesh, grip references, one-handed and two-handed definitions | Sword only. No shield, helmet item, or emblem item |
| Export | Static, skinned, and animated GLB | Sufficient. One material per mesh is already the export model |

### 2.2 Component-by-component mapping

| Component | Existing module sufficient? | Geometry generators sufficient? | New reusable generator needed? | Skeleton attachment | Skinning | Parameterisation | Export |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Body | Yes, `make_deformable_humanoid` | Yes, current body generators | No, only Justiciar `HumanoidParams` | Existing bones | Automatic body weights | Height, widths, limb lengths, arm drop | Skinned GLB mesh `torso`, `arm_*`, etc. |
| Head | Partial | Sphere only | Yes, for hair and beard masses; optional later face planes | `head` | Rigid or mostly `head` | Hair length, beard length, mass offsets | Separate `hair` and `beard` meshes |
| Under-tunic | Partial, inflated tunic | Inflation is enough for a hidden liner | Optional thicker arming coat | Body bones | Skinned | `cloth_offset`, coverage flags | `undertunic` or reused `tunic` |
| Belt | Partial | Cylinder belt exists | Yes, add a buckle mesh and darker leather material | `pelvis` | Skinned or rigid to `pelvis` | Width, height, buckle size | `belt`, `belt_buckle` |
| Mantle | No | No | Yes, reusable mantle/cloak generator | `chest`, with shoulder influence | Skinned to `chest`, `spine`, `shoulder_*` | Length, width, thickness, drape bias, hem height, trim | `mantle`, `mantle_trim`, `clasp_left`, `clasp_right` |
| Gorget / collar | No | Cylinder or short loft could work | Yes, small reusable collar/gorget piece | `neck` / `chest` | Mostly rigid to `neck` or `chest` | Radius, height, thickness | `gorget` |
| Breastplate | Partial, inflated torso | Inflation is not a plate | Yes, fitted plate or layered shell generator | `chest` | Prefer rigid or chest-primary weights | Thickness, ridge, trim width, coverage | `breastplate`, `breastplate_trim` |
| Chest emblem | No | Extrusion can make the cross motif | Yes, reusable emblem generator | Chest / breastplate | Rigid to `chest` | Size, depth, arm width | `chest_emblem` |
| Faulds / tassets | No | Cubes or extruded plates can start this | Yes, layered lame generator | `pelvis` / `chest` | Upper lames `chest`/`pelvis`, lower lames `pelvis` | Lame count, drop, overlap | `fauld_*`, `tasset_*` |
| Pauldrons | Partial, spheres | Spheres are not enough | Yes, shaped pauldron generator | `shoulder_*` | Rigid or shoulder-primary | Width, drop, lame count, trim | `pauldron_left/right` plus trim meshes |
| Rerebrace / vambrace | Partial, cylinders | Cylinders are a start | Yes, tapered plate shells with trim | `shoulder_*` / `elbow_*` | Rigid to the limb bone | Length, radii, trim | Named limb plates |
| Couter / poleyn | No | Spheres or short shells | Yes, joint cop generator | `elbow_*` / `knee_*` | Rigid to the joint bone | Size, wing depth | `couter_*`, `poleyn_*` |
| Gauntlets | Partial, inflated gloves | Inflation is not plate | Yes, plate gauntlet or armoured glove | Hand and finger bones | Hand-weight window, same as gloves | Cuff length, plate thickness | `gauntlet_left/right` |
| Cuisse / greave | Partial, greave cylinders | Cylinders are a start | Yes, tapered plates with bands | `hip_*` / `knee_*` | Rigid to the limb bone | Length, radii, band count | Named leg plates |
| Sabatons | No, boots are boxes and cylinders | Cubes and cylinders can block this in | Yes, simple sabaton generator | `foot_*` | Rigid to `foot_*` | Length, width, lame count | `sabaton_left/right` |
| Helmet | Partial, stretched sphere | Sphere is not an enclosed helm | Yes, helmet generator with slit and trim | `head` attachment | Rigid to `head` | Scale, slit size, trim | Equipment mesh `helmet` plus `helmet_trim` |
| Shield | No | Cylinder or extrusion can make a disc | Yes, round shield generator with rim and boss | New left-forearm attachment | Rigid to `elbow_left` | Radius, depth, rim, boss | `shield`, `shield_rim`, `shield_boss` |
| Sword | Partial | Current sword is too plain | Extend `SwordParams` / `make_sword_mesh` | `right_hand` | Rigid to `hand_right` | Blade, fuller, guard, grip, pommel | `sword` plus optional gold guard/pommel meshes |
| Materials | Partial | N/A | Extend the library and assembly lookup | N/A | N/A | Colour, metallic, roughness | glTF metallic-roughness factors |

### 2.3 What can be reused immediately

- Parametric body and articulated skeleton
- Assembly, validation, skinning, and GLB export
- Attachment evaluation and rigid equipment skinning
- One-handed sword grip solve and hand poses
- Material library mechanism
- Mesh append, transform, inflate, and oriented-cylinder helpers
- Existing tests as regression cover for the modular warrior

### 2.4 What current armour and clothing cannot stand in for

The modular warrior’s inflated chest, sphere pauldrons, tunic, and boots will not read as the Justiciar. They remain useful as construction tests and as hidden underlayers. They should not be shipped as the character’s visible armour.

## 3. Missing reusable capabilities

### 3.1 Essential

These gaps block a recognisable Justiciar.

1. **Per-mesh material assignment**  
   Assembly currently paints every armour mesh with `metal` and every garment with `cloth` or `leather`. The Justiciar needs blackened steel, gold trim, dark cloth, leather, skin, hair, and beard on the correct pieces.

2. **Rigid versus skinned binding policy**  
   Assembly skins every non-equipment mesh with automatic body weights. Plate pieces, the helmet, shield, emblem, and clasps should stay rigid or bone-primary. Underlayers and the mantle can remain skinned.

3. **Layered plate generators**  
   Breastplate, faulds, tassets, shaped pauldrons, limb plates, joint cops, gauntlets, and sabatons need reusable generators driven by `HumanoidParams` and plate parameters.

4. **Mantle generator**  
   A reusable hanging mantle with thickness, asymmetric drape, hem length, and separate trim/clasps.

5. **Helmet generator and removable equipment path**  
   An enclosed helm with vision slit and trim, attached to the existing `head` point, omitted or included by assembly flags.

6. **Shield generator and left-arm attachment**  
   A round shield with rim and boss, carried on the left forearm rather than gripped in the palm.

7. **Chest emblem generator**  
   A gold cross/sunburst-cross mesh fitted to the breastplate.

8. **Hair and beard generators**  
   Simple masses are enough for the unhelmeted sheet. Facial animation is not required.

9. **Improved one-handed sword mesh**  
   Fuller, distinct guard, wrapped grip, and pommel, still using the existing grip reference and solver.

10. **Assembly support for the new component set**  
    `CharacterSpec` must be able to request mantle, layered armour, helmet on/off, shield, emblem, hair, and beard without hardcoding a second warrior path that bypasses assembly.

### 3.2 Optional later refinements

These improve quality and are not required for the first reconstruction:

- Texture maps, wear masks, or painted trim
- Extra mantle or cloth bones
- Cloth simulation
- Corrective shapes at shoulders, elbows, and knees
- High-resolution rivet and engraving geometry
- Facial blendshapes
- Shield-arm IK presets
- Authored Justiciar combat clips
- Dual-quaternion skinning

### 3.3 Architecture questions from the brief

| Question | Current support | Verdict |
| --- | --- | --- |
| Layered armour over deformable body geometry | Separate armour meshes can sit outside the body, but only primitive or inflated shapes exist | Essential gap: layered plate generators. The assembly model of separate meshes is already correct |
| Armour following shoulders, elbows, knees, and other moving joints | Automatic LBS can move any mesh, but rigid plates deform | Essential gap: binding policy. Existing bones are sufficient |
| Mantle with convincing shape and future animation potential | No mantle. Skinning can later follow chest and shoulders | Essential gap: mantle generator and skinned bind shape. Extra bones are optional |
| Removable helmet equipment | `head` attachment exists. Current helmet is an armour sphere, not equipment | Essential gap: helmet generator and assembly include/exclude. Attachment point can be reused |
| Shield attachment and positioning on the left arm | `left_hand` is a palm grip. No shield mesh | Essential gap: forearm attachment and shield generator |
| Chest-mounted insignia | No emblem mesh. Chest bone exists | Essential gap: emblem generator and chest placement |
| Consistent materials across multiple components | `MaterialLibrary` exists. Assembly assignment is hardcoded | Essential gap: named material assignment per mesh |

## 4. Proposed module and API changes

Keep new generators reusable and free of Justiciar identity. The character spec should only choose parameters and which pieces to assemble.

### 4.1 Materials

Extend `make_default_material_library()` or add `make_workshop_material_library()` with at least:

| Name | Role | Suggested factors |
| --- | --- | --- |
| `skin` | Face and any visible skin | Existing warm skin, slightly less plastic |
| `hair` | Short hair and beard | Dark brown-black, metallic 0, high roughness |
| `cloth_dark` | Mantle and under-tunic | Near-black cloth, metallic 0, roughness ~0.85 |
| `leather_dark` | Belt, grip wrap, straps | Dark brown-black, low metallic, roughness ~0.6 |
| `steel_blackened` | Plate, helmet, shield face | Dark grey, metallic ~0.8, roughness ~0.45 to read as worn steel |
| `gold_worn` | Trim, emblem, clasps, shield rim/boss, sword guard/pommel | Muted gold, metallic ~0.9, roughness ~0.35 |

Assembly should read a material name from each generated piece, or from a small assignment table, and fail clearly if a required name is missing. The modular warrior can keep the current names by mapping `metal` and `cloth` as aliases or by leaving the warrior library unchanged.

### 4.2 Binding policy

Add an explicit binding mode for assembled meshes:

```text
RigidToBone     helmet, shield, sword, emblem, clasps, most plates, joint cops
SkinnedAuto     body, underlayers, mantle, gauntlets if finger motion is required
```

A first implementation can encode this by mesh-name rules inside assembly, then later store it on the component. Rigid plates should use one bone with weight 1. Gauntlets may keep the existing hand-weight window so fingers can still curl.

### 4.3 Attachments

Keep the current points. Add:

| Name | Bone | Purpose |
| --- | --- | --- |
| `left_forearm` | `elbow_left` | Shield carry. Local offset places the shield outside the left vambrace, face outward |
| `right_forearm` | `elbow_right` | Optional symmetry for later characters |
| `chest_front` | `chest` | Optional emblem or breastplate equipment path |

The existing `head` point can carry the helmet. Its current local translation `{0, 0.08, 0}` may need a helmet-specific offset so the helm encloses the head rather than floating above it.

The existing `left_hand` point remains the palm grip. The shield should not use it.

### 4.4 Geometry helpers

Add reusable helpers, either in `pcw_geometry` or `pcw_character`, without character names:

- `make_tapered_shell` — open or closed limb plate between two joints
- `make_rimmed_disc` — shield face, rim, and boss as separate meshes
- `make_plate_lames` — overlapping fauld or tasset plates
- `make_extruded_emblem` — cross / sunburst-cross from a parameterised outline
- `make_mantle_mesh` — shoulder drape with thickness and hem
- `make_helmet_mesh` — enclosed helm, slit, and trim
- `make_hair_mass` / `make_beard_mass` — simple volumes fitted to the head layout

Existing cube, sphere, cylinder, extrusion, inflate, and oriented-cylinder functions remain the building blocks.

### 4.5 Armour API

Replace the Justiciar-facing use of primitive `ArmourParams` with a layered kit, while leaving the current simple armour available for the modular warrior:

```text
PlateArmourParams
  enabled pieces
  thickness, trim_width
  pauldron size
  fauld / tasset counts
  joint-cop size
```

`make_plate_armour(body, params)` returns named meshes in bind-pose body space. Gold trim is a separate mesh wherever the steel and gold must differ.

### 4.6 Clothing API

Implemented as:

```text
UnderlayerParams
  gambeson, collar, sleeves, hose, belt
  padding, clearance
  cloth_material, belt_material

MantleParams
  enabled
  attachment_side
  length, width, thickness
  drape_bias, clearance, open_degrees
  trim, clasps
  cloth_material, trim_material, clasp_material
```

`make_underlayers(body, params)` returns named skinned pieces: `gambeson`, `collar`, `sleeve_upper_*`, `sleeve_lower_*`, `hose_waist`, `hose_*`, and `under_belt`.

`make_mantle(body, params)` returns `mantle`, optional `mantle_trim`, and optional `clasp_left` / `clasp_right`. The cloth stays one skinned mesh so later mantle bones can be added without rebuilding the generator.

`make_clothing` remains the modular warrior path. The generic mantled demonstration disables the primitive tunic, trousers, and belt, and uses the shaped underlayers instead.

### 4.7 Equipment API

Add:

- `HelmetParams` / `make_helmet_item("head")`
- `ShieldParams` / `make_shield_item("left_forearm")`
- Extended `SwordParams`: fuller, pommel radius, grip wrap, gold guard and pommel as optional extra meshes or a second equipment item

Helmet and shield follow the existing `EquipmentItem` path: local mesh, attachment name, material name, bind-pose placement, rigid skin.

If gold guard and pommel must be separate materials, export them as `sword_guard` and `sword_pommel` rigidly bound to the same hand bone, or accept a first-pass single-material sword and split materials in the next pass. Separate meshes are the consistent choice.

### 4.8 Character assembly

Extend `CharacterSpec` with optional component groups rather than a Justiciar-only assembler:

```text
CharacterSpec
  body, hands
  clothing, mantle
  simple armour          // existing warrior path
  plate armour           // new layered path
  hair / beard flags
  helmet / shield / emblem equipment
  materials, attachments
```

`make_solace_justiciar_spec()` may exist as a named loadout, in the same way `make_modular_warrior_spec()` exists. Generators themselves stay generic.

Provide two assembly variants:

- Unhelmeted, matching the three-view sheet
- Helmeted, matching the helmet callout

Both keep sword and shield.

### 4.9 Export

No new exporter is required. Each named mesh becomes a glTF mesh with its material, skin, and optional animation. Keep bind-pose skinned export as the primary character asset. Posed or gripped exports can follow the Stage 8 path after the bind-pose character exists.

## 5. Recommended implementation sequence

Build reusable capabilities first. Assemble the Justiciar only after those pieces can be generated, bound, and exported on their own.

### Milestone 9B.2 — Materials, binding, and attachments

Goal: make assembly able to host the later pieces.

- Add the worn-material set
- Assign materials per mesh instead of by armour/clothing category alone
- Add rigid-versus-skinned binding
- Add `left_forearm` and confirm `head` can carry equipment
- Keep the modular warrior exporting as it does now

This is the first implementation milestone. It is small, testable, and unblocks every later component.

### Milestone 9B.3 — Hard-surface equipment generators

Goal: produce the callout gear as reusable equipment.

- Enclosed helmet with slit and trim
- Round shield with rim and boss
- Extended one-handed sword
- Chest emblem mesh

Export a component sheet GLB of these pieces on a neutral rig or as static meshes.

### Milestone 9B.4 — Layered plate armour kit

Goal: replace primitive visible armour with parameterised plates.

- Gorget, breastplate, faulds/tassets
- Pauldrons, rerebraces, couters, vambraces
- Gauntlets, cuisses, poleyns, greaves, sabatons
- Rigid or bone-primary binding
- Gold trim as separate meshes

Demonstrate the kit on the generic humanoid before applying Justiciar proportions.

This milestone is now implemented as `PlateArmourParams` and `make_plate_armour`. The generic demonstration is `make_armoured_humanoid_spec`. Optional gold trim exists as separate meshes. Justiciar-specific mantle and insignia are still omitted.

### Milestone 9B.5 — Mantle, underlayers, hair, and beard

Goal: complete the unhelmeted silhouette.

- Dark undertunic and belt
- Mid-thigh asymmetric mantle with trim and clasps
- Hair and beard masses
- Skin the mantle to chest, spine, and shoulders

This milestone now includes reusable underlayers and the asymmetric mantle. Hair and beard masses were deferred to the following head-construction milestone.

### Milestone 9B.6 — Hair, beard, and head construction

Goal: complete the unhelmeted head silhouette with reusable hair and beard masses.

- Short hair following the skull, with a defined hairline and fuller sides and back
- A full trimmed beard connected visually to a moustache
- Separate hair and beard materials
- Rigid attachment to the existing `head` bone
- Helmet remaining a separate removable equipment item

This milestone is now implemented as `HairParams` / `make_hair` and `BeardParams` / `make_beard`. Generic demonstrations cover hair and beard together, hair only, beard only, and the existing helmet on the same head mesh. The generators stay independent of Justiciar identity.

### Milestone 9B.7 — Justiciar assembly and demonstration

Goal: assemble the character from the reusable parts.

- Justiciar `HumanoidParams` and material choices
- Unhelmeted and helmeted specs
- Right-hand sword grip and left-arm shield
- Bind-pose exports and a simple armed pose using existing grip solving
- Documentation and regression tests

This milestone is now implemented as `make_solace_justiciar_spec` and `make_solace_justiciar_helmeted_spec`. Both variants share one underlying body and loadout. The helmet remains removable equipment. Hair and beard are omitted from the helmeted visible loadout. Bind-pose, animated, and grip-solve inspection exports are generated separately from the modular warrior assets.

### Milestone 9B.8 — Justiciar visual refinement

Goal: refine the assembled Justiciar against the reference without introducing a new construction system.

- Modest facial structure on the existing head, with hair and beard following the same surface
- Inner-shoulder clothing closure that keeps sleeve deformation stable
- Armour, helmet, and mantle fit refinements
- A dedicated armed presentation pose that leaves the bind pose unchanged

This milestone is now implemented. The deformable head, hair, and beard share `sample_head_surface`. Underlayers add chest-weighted inner-shoulder yokes. Plate, helmet, and Justiciar parameters close small fit gaps without adding decorative detail. `make_solace_justiciar_armed_pose` seats the existing one-handed grip in a lowered ready hold and keeps the shield on the left forearm. Bind-pose exports stay in the bind pose. Armed presentation files play a hold clip named `armed`.

Remaining differences from the reference include the stylised face without eyes or sculpted lips, simplified hard-surface plates, the A-pose bind stance, a remaining lower-armpit strip, and the bind-pose mantle drape.

### Milestone 9B.9 — Justiciar armour and equipment shape refinement

Goal: improve the geometry of the existing armour and equipment so the assembled character approaches the reference silhouette.

- Profiled breastplate and backplate with chest convexity, waist taper, and a shaped lower edge
- Pauldron caps and shaped arm and leg plates rather than uniform cylinders
- A solid round shield with a dark face, rolled rim, and seated boss
- A tapered one-handed sword and a more practical enclosed helmet with the established T visor

This milestone is now implemented. The reusable plate, shield, sword, and helmet generators produce the shaped geometry. Justiciar specifications keep the same skeleton, attachments, materials, and armed presentation. Bind-pose exports stay in the bind pose.

Remaining differences from the reference include the stylised face, limb plates that still read as simplified wraps, the A-pose bind stance, a remaining lower-armpit strip, and the bind-pose mantle drape.

### Milestone 9B.10 — Reference-guided hybrid breastplate proof of concept

Goal: test whether one externally authored hero piece can be imported into the existing PCW pipeline and improve Justiciar likeness without replacing the procedural generators.

The Stage 9B.9 audit concluded that the current wrap and shell generators can assemble a modular armoured figure, but cannot reproduce the reference breastplate through parameter refinement alone. This milestone authors one breastplate outside the workshop and imports it through a small reusable GLB path.

#### Breastplate landmark specification

The Knight Templar turnaround is the visual authority. Measurements below are approximate reconstruction targets in PCW bind-pose space: metres, `+X` right, `+Y` up, `+Z` forward, origin at the world origin. They are scaled to the Justiciar body of about 1.94 m. They are not exact physical measurements.

| Landmark | Approximate target | Authored result |
| --- | --- | --- |
| Overall width at the chest | 0.44–0.45 m | 0.447 m |
| Overall height | 0.42–0.44 m | 0.442 m, `y` 1.132–1.574 |
| Chest projection at the centre ridge | 0.285–0.300 m | 0.299 m |
| Upper chest contour | Broad chest below the gorget, around `y` 1.53 | Top near `y` 1.574, neck scoop, chest widening below the shoulders |
| Shoulder and arm openings | Openings at the upper sides so the arms can pass | Upper-side openings; plate width narrows beside the shoulders |
| Waist taper | Noticeable narrowing toward the waist, around `y` 1.24 | Waist half-width 0.177 m against chest half-width 0.224 m |
| Lower hem contour | Hem around `y` 1.13–1.16 with a centre drop, overlapping the first fauld | Hem `y` 1.132 with a centre drop; overlaps `fauld_0` |
| Centre ridge | Readable medial ridge from upper chest to hem | Gold ridge strip on the authored plate |
| Plate edge and border | Defined plate edge with restrained gold trim | 0.010 m thickness, inner surface, gold rim |
| Gorget relationship | Plate top sits below the gorget | Plate top `y` 1.574; gorget `y` 1.578–1.695 |
| Fauld relationship | Hem overlaps the first fauld rather than stopping at the waist | Hem overlaps `fauld_0` at `y` 1.141–1.223 |

Assumptions:

- Front and side views of the turnaround are the measurable authorities. The back view hides the breastplate.
- The figure is reconstructed in the existing Justiciar bind pose, not in the reference's more upright stance.
- Chest projection is measured at the medial ridge, not at the emblem.
- The emblem remains a separate attachment on `chest_front`.

Hidden or uncertain areas:

- Exact plate thickness and the inner surface
- The rear side edge under the arms and mantle
- The precise overlap under the gorget and pauldrons
- Any rear fastening or strap construction

The authored plate keeps those hidden areas simple: a closed inner surface, a modest side wrap that meets the existing backplate, and no invented straps.

This milestone is now implemented. The default Justiciar loadout uses the authored breastplate. `make_solace_justiciar_procedural_spec` keeps the original generator. The imported plate binds rigidly to `chest` and remains compatible with the existing emblem attachment. Bind-pose exports stay in the bind pose.

The authored plate has a closer front silhouette, stronger chest projection, clearer waist taper, readable medial ridge, and a shaped hem. Remaining differences include a still-faceted upper chest, simplified gold edge treatment from the front, a small remaining side opening under the arms, the stylised face, simplified limb plates, the A-pose bind stance, and the bind-pose mantle drape.

## 6. Testing strategy

Keep the existing CTest suite as regression cover. Add tests beside each new capability.

### 6.1 Unit and module tests

- Material library contains the new names and stable metallic-roughness values
- Assembly assigns the requested material to each mesh
- Rigid-bound plate vertices use one bone with weight 1
- Skinned mantle or undertunic weights remain normalised
- `left_forearm` and `head` attachments resolve and produce finite world matrices
- Helmet, shield, sword, emblem, mantle, and plate meshes validate
- Helmet local origin and shield local origin match their attachment conventions
- Hair and beard stay inside a reasonable head bound and validate
- Existing warrior, IK, and grip tests still pass

### 6.2 Assembly tests

- Unhelmeted Justiciar contains hair, beard, mantle, emblem, sword, and shield, and does not contain the helmet
- Helmeted Justiciar contains the helmet and can omit hair and beard
- Shield is bound to `elbow_left`, sword to `hand_right`, helmet to `head`
- Bind-pose data is unchanged by assembly
- Modular warrior assembly is unchanged

### 6.3 Export and visual tests

- Skinned GLB export succeeds for component demos and both Justiciar variants
- Khronos glTF Validator reports 0 errors
- Read-back shows the expected mesh names, materials, skins, and joint counts
- External viewer checks: front, side, and back silhouette; mantle length; shield on the left arm; sword in the right hand; emblem on the chest; helmet fit

### 6.4 Articulation smoke tests

After the bind-pose character exists:

- Shoulder, elbow, and knee bends keep plates with their bones
- Helmet follows the head
- Shield follows the left forearm
- Sword grip solve still seats the right hand
- Mantle follows the chest without tearing the validation rules

These smoke tests do not require cloth simulation.

## 7. Expected generated assets

During the reusable milestones:

- `assets/generated/equipment_helmet.glb`
- `assets/generated/equipment_shield.glb`
- `assets/generated/equipment_sword.glb`
- `assets/generated/armour_plate_kit.glb`
- `assets/generated/mantle_underlayer_kit.glb`
- `assets/generated/mantled_humanoid.glb`
- `assets/generated/mantled_unarmoured.glb`
- `assets/generated/mantled_humanoid_animated.glb`
- `assets/generated/head_detail_kit.glb`
- `assets/generated/haired_humanoid.glb`
- `assets/generated/hair_only_humanoid.glb`
- `assets/generated/beard_only_humanoid.glb`
- `assets/generated/helmeted_humanoid.glb`
- `assets/generated/haired_humanoid_animated.glb`

For the assembled character:

- `assets/generated/justiciar_unhelmeted.glb` — three-view reconstruction, sword and shield
- `assets/generated/justiciar_helmeted.glb` — same loadout with the enclosed helm
- `assets/generated/justiciar_unhelmeted_animated.glb` — unhelmeted Justiciar with demonstration clips
- `assets/generated/justiciar_helmeted_animated.glb` — helmeted Justiciar with demonstration clips
- `assets/generated/justiciar_armed.glb` — unhelmeted armed presentation hold clip
- `assets/generated/justiciar_unhelmeted_armed.glb` — the same unhelmeted armed presentation
- `assets/generated/justiciar_helmeted_armed.glb` — helmeted armed presentation hold clip
- `assets/generated/justiciar_procedural.glb` — Justiciar loadout with the original procedural breastplate
- `assets/generated/breastplate_procedural.glb` — procedural breastplate comparison asset
- `assets/generated/breastplate_authored.glb` — authored breastplate comparison asset
- `assets/authored/justiciar_breastplate.glb` — authored source asset used by the default Justiciar loadout

The modular warrior assets should remain available and unchanged in role.

## 8. Known risks and limitations

- **Reference coverage.** The sheet is a strong three-view plus gear callouts. Inner-arm construction, exact lame counts, and some rear plate edges still require conservative reconstruction. Inferred details should stay simple and reviewable.
- **Silhouette versus primitive armour.** If layered plates slip, the character will read as the modular warrior. Pauldrons, mantle, faulds, helmet, and shield carry most of the likeness.
- **Automatic skin weights.** Distance-based weights will bend rigid plates unless binding policy changes.
- **Linear blend skinning.** Even with good weights, sharp joints can lose volume. Joint cops should be rigid to the elbow or knee bone.
- **One material per mesh.** Gold trim, emblem, shield rim, and sword furniture must be separate meshes. Forgetting this will force steel and gold to share one look.
- **Mantle intersection.** A mid-thigh mantle can collide with the sword, shield, and faulds. The first mantle should be a stable bind-pose shape with clearance, not a simulated cloth.
- **Shield versus left hand.** The left hand remains free. The shield rides the forearm. Grip solving should not pull the left hand onto the shield as if it were a weapon haft.
- **Helmet versus hair.** Helmeted and unhelmeted assemblies must not occupy the same volume. Hair and beard should be omitted or hidden when the helmet is equipped.
- **Weathering without textures.** Metallic-roughness factors can suggest worn steel and muted gold. They cannot reproduce painted scratches. That is acceptable for this milestone.
- **Scale and proportion.** The Justiciar must remain a valid `HumanoidParams` figure. Height must still match the stacked body lengths within the existing tolerance.
- **Part count.** Separate trim meshes will increase mesh count. That is preferable to welded multi-material geometry the exporter does not support.
- **Scope pressure.** Facial animation, cloth, textures, and a GUI would delay the reconstruction. They stay out of the first implementation sequence.

## First implementation milestone

The first implementation milestone was **Milestone 9B.2 — Materials, binding, and attachments**. Milestones 9B.3 through 9B.10 have since added the equipment generators, the layered plate kit, clothing underlayers, the asymmetric mantle, reusable hair and beard masses, the assembled Justiciar loadouts, a visual refinement pass, a shape-refinement pass on the armour and equipment, and a hybrid authored-breastplate proof.

The next reconstruction step is the next authored hero piece. The pauldrons are the strongest remaining assembled-silhouette mismatch beside the new breastplate. The helmet is the next strongest identity piece. Do not add AI interpretation or a workshop UI unless that later stage is requested.
