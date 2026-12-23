#pragma once

#include "animation/animation.hpp"
#include "skeleton/skeleton.hpp"
#include "skeleton/transform.hpp"

#include <stdexcept>
#include <string>
#include <vector>

namespace pcw {

class IkError : public std::invalid_argument {
public:
    explicit IkError(const std::string& message) : std::invalid_argument(message) {}
};

enum class JointKind {
    Ball,
    Hinge,
};

// Extensible joint limit. Hinge joints clamp bend away from a straight pose.
// Ball joints clamp swing from the chain rest direction.
struct JointConstraint {
    JointKind kind = JointKind::Ball;
    float min_angle = 0.0f;
    float max_angle = 2.60f;
    float max_swing = 2.20f;
    bool prevent_reverse = true;
};

struct TwoBoneIkRequest {
    Vec3 root;
    Vec3 mid;
    Vec3 end;
    Vec3 target;
    Vec3 pole;
    float length_root_mid = 0.0f;
    float length_mid_end = 0.0f;
};

struct TwoBoneIkSolution {
    Vec3 mid;
    Vec3 end;
    Vec3 clamped_target;
    float length_root_mid = 0.0f;
    float length_mid_end = 0.0f;
    bool reached = false;
    bool clamped = false;
};

struct IkChain {
    std::string name;
    int root = -1;
    int mid = -1;
    int end = -1;
    JointConstraint root_limit;
    JointConstraint mid_limit;
    bool enabled = true;
};

struct IkApplyResult {
    Pose pose;
    TwoBoneIkSolution solution;
    bool applied = false;
};

TwoBoneIkSolution solve_two_bone_ik(const TwoBoneIkRequest& request);

Vec3 pose_bone_position(const Skeleton& skeleton, const Pose& pose, int bone);

// Applies one chain solve to a copy of `pose`. Disabled chains leave the pose
// unchanged. The skeleton bind pose is never written.
IkApplyResult apply_two_bone_ik(const Skeleton& skeleton, Pose pose, const IkChain& chain, Vec3 target, Vec3 pole);

}  // namespace pcw
