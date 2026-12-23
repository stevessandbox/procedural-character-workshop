#pragma once

#include "humanoid/params.hpp"
#include "skeleton/skeleton.hpp"

#include <string>
#include <vector>

namespace pcw {

// Builds the humanoid hierarchy from the same layout used to place the meshes.
// Joint positions are derived from HumanoidParams; they are not hardcoded for
// the default figure.
Skeleton make_humanoid_skeleton(const HumanoidParams& params = {});

// Builds the Stage 2 mannequin and binds each part mesh rigidly to one bone.
SkinnedModel make_skinned_humanoid(const HumanoidParams& params = {});

const char* humanoid_bone_for_part(const std::string& part_name);

const std::vector<const char*>& humanoid_bone_names();

}  // namespace pcw
