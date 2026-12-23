#pragma once

#include "animation/animation.hpp"
#include "humanoid/hands.hpp"
#include "skeleton/skeleton.hpp"

namespace pcw {

enum class HandPoseId {
    Open,
    Relaxed,
    Fist,
    Grip,
};

const char* hand_pose_name(HandPoseId pose);

// Applies a named finger pose on top of the supplied pose. Missing finger bones
// are ignored so the 22-bone skeleton remains usable. `curl_scale` multiplies
// the named curl so grip tightness can be adjusted without a new pose name.
Pose apply_hand_pose(const Skeleton& skeleton, Pose pose, HandPoseId hand_pose, bool left, bool right,
                     float curl_scale = 1.0f);

}  // namespace pcw
