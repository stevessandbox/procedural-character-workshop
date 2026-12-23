#pragma once

#include "geometry/mesh.hpp"
#include "humanoid/params.hpp"

namespace pcw {

// Builds a stylised mannequin as a Model of named part meshes.
// Independent of GLB export, character identity, rendering, and AI systems.
//
// Pose:
//   - Right-handed, +Y up, +Z forward, metres.
//   - Neutral A-pose: arms drop by `arm_drop_degrees` below horizontal,
//     elbows straight, hands clear of the torso.
//   - Legs angle slightly outward so the ankles sit about 84% of shoulder
//     width apart, while the hips stay inside the pelvis.
//   - Feet rest on y = 0 and point toward +Z.
//   - The figure is centred on the origin in X and Z.
//
// Parts overlap at the joints so neighbouring volumes meet. The overlap is a
// construction rule, not a skeleton. Extremely thin parts can still look
// disconnected; validation rejects radii that are too small to read as joined.
Model make_humanoid(const HumanoidParams& params = {});

}  // namespace pcw
