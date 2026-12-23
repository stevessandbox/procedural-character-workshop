#include "ik/humanoid_ik.hpp"

#include <string>

namespace pcw {
namespace {

int require_bone(const Skeleton& skeleton, const std::string& name) {
    const int index = find_bone(skeleton, name);
    if (index < 0) {
        throw IkError("humanoid IK chain requires bone '" + name + "'");
    }
    return index;
}

const char* side_name(BodySide side) {
    return side == BodySide::Left ? "left" : "right";
}

}  // namespace

IkChain make_humanoid_arm_chain(const Skeleton& skeleton, BodySide side) {
    const std::string suffix = side_name(side);
    IkChain chain;
    chain.name = "arm_" + suffix;
    chain.root = require_bone(skeleton, "shoulder_" + suffix);
    chain.mid = require_bone(skeleton, "elbow_" + suffix);
    chain.end = require_bone(skeleton, "wrist_" + suffix);
    chain.root_limit.kind = JointKind::Ball;
    chain.root_limit.max_swing = 2.30f;
    chain.mid_limit.kind = JointKind::Hinge;
    chain.mid_limit.min_angle = 0.05f;
    chain.mid_limit.max_angle = 2.55f;
    chain.mid_limit.prevent_reverse = true;
    return chain;
}

IkChain make_humanoid_leg_chain(const Skeleton& skeleton, BodySide side) {
    const std::string suffix = side_name(side);
    IkChain chain;
    chain.name = "leg_" + suffix;
    chain.root = require_bone(skeleton, "hip_" + suffix);
    chain.mid = require_bone(skeleton, "knee_" + suffix);
    chain.end = require_bone(skeleton, "ankle_" + suffix);
    chain.root_limit.kind = JointKind::Ball;
    chain.root_limit.max_swing = 1.80f;
    chain.mid_limit.kind = JointKind::Hinge;
    chain.mid_limit.min_angle = 0.04f;
    chain.mid_limit.max_angle = 2.40f;
    chain.mid_limit.prevent_reverse = true;
    return chain;
}

Vec3 default_humanoid_pole(const Skeleton& skeleton, const Pose& pose, const IkChain& chain) {
    const Vec3 mid = pose_bone_position(skeleton, pose, chain.mid);
    if (chain.name.find("leg") != std::string::npos) {
        return mid + Vec3{0.0f, 0.0f, 0.28f};
    }
    return mid + Vec3{0.0f, -0.04f, -0.28f};
}

}  // namespace pcw
