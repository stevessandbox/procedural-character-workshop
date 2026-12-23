#include "character/poses.hpp"

#include "skeleton/transform.hpp"

#include <string>

namespace pcw {
namespace {

float curl_for_pose(HandPoseId pose, int finger, int joint) {
    switch (pose) {
        case HandPoseId::Open:
            return 0.0f;
        case HandPoseId::Relaxed:
            return finger == 0 ? 0.22f + 0.08f * static_cast<float>(joint) : 0.28f + 0.10f * static_cast<float>(joint);
        case HandPoseId::Fist:
            return finger == 0 ? 0.70f + 0.22f * static_cast<float>(joint) : 1.05f + 0.18f * static_cast<float>(joint);
        case HandPoseId::Grip:
            // A wrap curl, lighter than a fist, so fingertips close around a palm-seated handle.
            return finger == 0 ? 0.18f + 0.06f * static_cast<float>(joint) : 0.22f + 0.07f * static_cast<float>(joint);
    }
    return 0.0f;
}

Vec3 palm_normal_from_hand(const Mat4& hand_global) {
    // Bind-pose hands keep local -Z facing the palm.
    return normalize(mat4_axis(hand_global, 2) * -1.0f);
}

void curl_hand(const Skeleton& skeleton, Pose& pose, BodySide side, HandPoseId hand_pose, float curl_scale) {
    const int hand = find_bone(skeleton, side == BodySide::Left ? "hand_left" : "hand_right");
    if (hand < 0) {
        return;
    }

    for (int finger = 0; finger < 5; ++finger) {
        for (int joint = 1; joint <= 3; ++joint) {
            const int bone = find_bone(skeleton, finger_bone_name(side, finger, joint));
            if (bone < 0) {
                continue;
            }
            const float curl = curl_for_pose(hand_pose, finger, joint) * curl_scale;
            if (curl == 0.0f) {
                continue;
            }
            const std::vector<Mat4> globals = pose_global_matrices(skeleton, pose);
            const Vec3 palm_normal = palm_normal_from_hand(globals[static_cast<std::size_t>(hand)]);
            const Mat4& bone_global = globals[static_cast<std::size_t>(bone)];
            const Vec3 finger_dir = normalize(mat4_axis(bone_global, 1));
            Vec3 axis_world = cross(finger_dir, palm_normal);
            if (finger == 0) {
                axis_world = cross(finger_dir, palm_normal * 0.65f + mat4_axis(globals[static_cast<std::size_t>(hand)], 0) *
                                                                         (side == BodySide::Left ? 0.35f : -0.35f));
            }
            if (length(axis_world) <= 1.0e-5f) {
                axis_world = mat4_axis(bone_global, 0);
            }
            const Quat world = quat_from_mat4(bone_global);
            const Vec3 axis_local = quat_rotate(quat_conjugate(world), normalize(axis_world));
            const Quat local = pose.local[static_cast<std::size_t>(bone)].rotation;
            pose.local[static_cast<std::size_t>(bone)].rotation =
                quat_normalize(quat_multiply(local, quat_from_axis_angle(axis_local, curl)));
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

Pose apply_hand_pose(const Skeleton& skeleton, Pose pose, HandPoseId hand_pose, bool left, bool right,
                     float curl_scale) {
    if (pose.local.size() != skeleton.bones.size()) {
        throw AnimationError("hand pose requires a pose that matches the skeleton");
    }
    if (curl_scale < 0.0f) {
        throw AnimationError("hand pose curl scale must be zero or greater");
    }
    if (left) {
        curl_hand(skeleton, pose, BodySide::Left, hand_pose, curl_scale);
    }
    if (right) {
        curl_hand(skeleton, pose, BodySide::Right, hand_pose, curl_scale);
    }
    return pose;
}

}  // namespace pcw
