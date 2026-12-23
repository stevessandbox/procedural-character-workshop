#pragma once

#include "character/assembly.hpp"
#include "humanoid/params.hpp"
#include "skeleton/skeleton.hpp"

namespace pcw {

// Tall athletic Justiciar body. Values live here so generic generators stay
// independent of this named loadout.
HumanoidParams make_justiciar_body_params();

// Unhelmeted Solace Justiciar: hair, beard, underlayers, plate, mantle, sword,
// shield, and chest emblem. This is a named configuration of existing systems.
// The default loadout uses the authored hybrid breastplate.
CharacterSpec make_solace_justiciar_spec();

// Same Justiciar loadout with the original procedural breastplate generator.
CharacterSpec make_solace_justiciar_procedural_spec();

// Same underlying body and loadout with the removable helmet equipped. Hair and
// beard are omitted so they do not occupy the helmet volume.
CharacterSpec make_solace_justiciar_helmeted_spec();

// Armed/ready presentation pose. This copies the bind pose and then applies
// the existing grip and IK systems. It does not change the skeleton bind pose.
Pose make_solace_justiciar_armed_pose(const AssembledCharacter& character);

}  // namespace pcw
