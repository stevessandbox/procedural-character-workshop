#pragma once

#include "humanoid/hands.hpp"
#include "ik/ik.hpp"
#include "skeleton/skeleton.hpp"

namespace pcw {

// Builds arm or leg chains by looking up humanoid bone names. Bone indices are
// not hardcoded.
IkChain make_humanoid_arm_chain(const Skeleton& skeleton, BodySide side);
IkChain make_humanoid_leg_chain(const Skeleton& skeleton, BodySide side);

Vec3 default_humanoid_pole(const Skeleton& skeleton, const Pose& pose, const IkChain& chain);

}  // namespace pcw
