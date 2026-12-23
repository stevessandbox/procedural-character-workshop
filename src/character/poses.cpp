#include "character/poses.hpp"

#include <string>

namespace pcw {
namespace {

float curl_for_pose(HandPoseId pose, int finger, int joint) {
    switch (pose) {
        case HandPoseId::Open:
            return 0.0f;
        case HandPoseId::Relaxed:
            return finger == 0 ? 0.18f + 0.06f * static_cast<float>(joint) : 0.22f + 0.08f * static_cast<float>(joint);
        case HandPoseId::Fist:
            return finger == 0 ? 0.55f + 0.18f * static_cast<float>(joint) : 0.85f + 0.12f * static_cast<float>(joint);
        case HandPoseId::Grip:
            return finger == 0 ? 0.42f + 0.12f * static_cast<float>(joint) : 0.62f + 0.10f * static_cast<float>(joint);
    }
    return 0.0f;
}

void curl_hand(const Skeleton& skeleton, Pose& pose, BodySide side, HandPoseId hand_pose) {
    for (int finger = 0; finger < 5; ++finger) {
        for (int joint = 1; joint <= 3; ++joint) {
            const int bone = find_bone(skeleton, finger_bone_name(side, finger, joint));
            if (bone < 0) {
                continue;
            }
            const float curl = curl_for_pose(hand_pose, finger, joint);
            const Quat local = pose.local[static_cast<std::size_t>(bone)].rotation;
            pose.local[static_cast<std::size_t>(bone)].rotation =
                quat_normalize(quat_multiply(local, quat_from_axis_angle({1.0f, 0.0f, 0.0f}, curl)));
        }
    }
}

}  // namespace

const char* hand_pose_name(HandPoseId pose) {
    switch (pose) {
        case HandPoseId::Open:
            return "open";
        case HandPoseId::Relaxed:
            return "relaxed";
        case HandPoseId::Fist:
            return "fist";
        case HandPoseId::Grip:
            return "grip";
    }
    return "open";
}

Pose apply_hand_pose(const Skeleton& skeleton, Pose pose, HandPoseId hand_pose, bool left, bool right) {
    if (pose.local.size() != skeleton.bones.size()) {
        throw AnimationError("hand pose requires a pose that matches the skeleton");
    }
    if (left) {
        curl_hand(skeleton, pose, BodySide::Left, hand_pose);
    }
    if (right) {
        curl_hand(skeleton, pose, BodySide::Right, hand_pose);
    }
    return pose;
}

}  // namespace pcw
