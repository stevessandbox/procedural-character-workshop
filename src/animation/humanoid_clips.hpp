#pragma once

#include "animation/animation.hpp"
#include "skeleton/skeleton.hpp"

#include <vector>

namespace pcw {

// Builds demonstration clips for any skeleton that uses the humanoid bone names.
// Missing required bones throw AnimationError. Clips store absolute local
// transforms derived from the supplied bind pose.
AnimationClip make_humanoid_idle_clip(const Skeleton& skeleton);
AnimationClip make_humanoid_walk_clip(const Skeleton& skeleton);
AnimationClip make_humanoid_attack_clip(const Skeleton& skeleton);

std::vector<AnimationClip> make_humanoid_demo_clips(const Skeleton& skeleton);

// Extra demonstration clip with clearer elbow, knee, shoulder, and hip bends.
AnimationClip make_humanoid_bend_clip(const Skeleton& skeleton);

}  // namespace pcw
