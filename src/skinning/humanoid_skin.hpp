#pragma once

#include "humanoid/params.hpp"
#include "skeleton/skeleton.hpp"

namespace pcw {

// Builds the deformable humanoid, the matching skeleton, and automatic
// multi-bone vertex weights. The rigid skinned mannequin remains available
// through make_skinned_humanoid.
SkinnedModel make_skinned_deformable_humanoid(const HumanoidParams& params = {});

}  // namespace pcw
