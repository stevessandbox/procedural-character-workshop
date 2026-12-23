#pragma once

#include "geometry/mesh.hpp"
#include "humanoid/params.hpp"

#include <vector>

namespace pcw {

// Continuous deformable humanoid. Limb chains are single meshes with extra
// rings around the joints. The Stage 2 rigid mannequin remains available
// through make_humanoid / make_skinned_humanoid.
Model make_deformable_humanoid(const HumanoidParams& params = {});

const std::vector<const char*>& deformable_humanoid_part_names();

}  // namespace pcw
