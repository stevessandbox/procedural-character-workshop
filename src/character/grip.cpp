#include "character/grip.hpp"

#include "humanoid/hands.hpp"

#include <cmath>

namespace pcw {
namespace {

BodySide side_from_attachment(const AttachmentPoint& point) {
    return point.bone.find("left") != std::string::npos ? BodySide::Left : BodySide::Right;
}

Vec3 transform_direction(const Mat4& matrix, Vec3 direction) {
    return {
        matrix.m[0] * direction.x + matrix.m[4] * direction.y + matrix.m[8] * direction.z,
        matrix.m[1] * direction.x + matrix.m[5] * direction.y + matrix.m[9] * direction.z,
        matrix.m[2] * direction.x + matrix.m[6] * direction.y + matrix.m[10] * direction.z,
    };
}

void orient_bone_axis(const Skeleton& skeleton, Pose& pose, int bone, Vec3 current_axis, Vec3 desired_axis) {
    current_axis = normalize(current_axis);
    desired_axis = normalize(desired_axis);
    if (length(current_axis) <= 1.0e-5f || length(desired_axis) <= 1.0e-5f) {
        return;
    }
    const std::vector<Mat4> globals = pose_global_matrices(skeleton, pose);
    const Quat current_world = quat_from_mat4(globals[static_cast<std::size_t>(bone)]);
    const Quat aimed = quat_normalize(quat_multiply(quat_from_to(current_axis, desired_axis), current_world));
    const int parent = skeleton.bones[static_cast<std::size_t>(bone)].parent;
    Quat local = aimed;
    if (parent >= 0) {
        local = quat_multiply(quat_conjugate(quat_from_mat4(globals[static_cast<std::size_t>(parent)])), aimed);
    }
    pose.local[static_cast<std::size_t>(bone)].rotation = quat_normalize(local);
}

Vec3 current_grip_axis(const Skeleton& skeleton, const Pose& pose, const AttachmentPoint& point,
                       const GripReference& grip) {
    const std::vector<Mat4> globals = pose_global_matrices(skeleton, pose);
    return grip_world_axis(attachment_world_matrix(skeleton, globals, point), grip);
}

Vec3 current_grip_origin(const Skeleton& skeleton, const Pose& pose, const AttachmentPoint& point,
                         const GripReference& grip) {
    const std::vector<Mat4> globals = pose_global_matrices(skeleton, pose);
    return mat4_transform_point(attachment_world_matrix(skeleton, globals, point), grip.local_position);
}

}  // namespace

float grip_axis_distance(Vec3 point, Vec3 grip_origin, Vec3 grip_axis) {
    const Vec3 axis = normalize(grip_axis);
    const Vec3 delta = point - grip_origin;
    return length(delta - axis * dot(delta, axis));
}

Vec3 grip_world_axis(const Mat4& attachment_world, const GripReference& grip) {
    const Vec3 axis = transform_direction(attachment_world, grip.local_axis);
    if (length(axis) <= 1.0e-6f) {
        return {0.0f, 1.0f, 0.0f};
    }
    return normalize(axis);
}

GripSolveResult solve_weapon_grip(const AssembledCharacter& character, Pose pose, const GripSolveRequest& request) {
    const Skeleton& skeleton = character.skinned.skeleton;
    if (pose.local.size() != skeleton.bones.size()) {
        throw IkError("grip solve requires a pose that matches the skeleton");
    }
    const AttachmentPoint* point = find_attachment(character.attachments, request.attachment);
    if (point == nullptr) {
        throw IkError("grip solve refers to missing attachment '" + request.attachment + "'");
    }
    if (!request.secondary_attachment.empty() &&
        find_attachment(character.attachments, request.secondary_attachment) == nullptr) {
        throw IkError("grip solve refers to missing secondary attachment '" + request.secondary_attachment + "'");
    }

    const BodySide side = side_from_attachment(*point);
    IkChain arm = make_humanoid_arm_chain(skeleton, side);
    const int hand = find_bone(skeleton, point->bone);
    const int wrist = arm.end;
    if (hand < 0) {
        throw IkError("grip solve is missing hand bone '" + point->bone + "'");
    }

    Vec3 pole = request.pole;
    if (length(pole) <= 1.0e-6f) {
        pole = default_humanoid_pole(skeleton, pose, arm);
    }

    // First pass: put the wrist close enough that the hand can reach the grip.
    const Vec3 wrist_now = pose_bone_position(skeleton, pose, wrist);
    const Vec3 grip_now = current_grip_origin(skeleton, pose, *point, request.grip);
    const Vec3 wrist_target = wrist_now + (request.target - grip_now);
    IkApplyResult solved = apply_two_bone_ik(skeleton, pose, arm, wrist_target, pole);
    pose = solved.pose;

    Vec3 desired_axis = request.weapon_axis;
    if (request.match_weapon_axis) {
        if (length(desired_axis) <= 1.0e-6f) {
            desired_axis = current_grip_axis(skeleton, pose, *point, request.grip);
        }
        orient_bone_axis(skeleton, pose, hand, current_grip_axis(skeleton, pose, *point, request.grip), desired_axis);
        orient_bone_axis(skeleton, pose, wrist, current_grip_axis(skeleton, pose, *point, request.grip), desired_axis);
    }

    // Second pass: correct the wrist after the hand orientation change.
    const Vec3 grip_after = current_grip_origin(skeleton, pose, *point, request.grip);
    const Vec3 wrist_after = pose_bone_position(skeleton, pose, wrist);
    solved = apply_two_bone_ik(skeleton, pose, arm, wrist_after + (request.target - grip_after), pole);
    pose = solved.pose;

    if (request.match_weapon_axis) {
        if (length(desired_axis) <= 1.0e-6f) {
            desired_axis = current_grip_axis(skeleton, pose, *point, request.grip);
        }
        orient_bone_axis(skeleton, pose, hand, current_grip_axis(skeleton, pose, *point, request.grip), desired_axis);
    }

    // Hand orientation rotates the palm-seated attachment, so correct the grip again.
    const Vec3 grip_oriented = current_grip_origin(skeleton, pose, *point, request.grip);
    const Vec3 wrist_oriented = pose_bone_position(skeleton, pose, wrist);
    solved = apply_two_bone_ik(skeleton, pose, arm, wrist_oriented + (request.target - grip_oriented), pole);
    pose = solved.pose;
    if (request.match_weapon_axis) {
        orient_bone_axis(skeleton, pose, hand, current_grip_axis(skeleton, pose, *point, request.grip), desired_axis);
        const Vec3 grip_final = current_grip_origin(skeleton, pose, *point, request.grip);
        const Vec3 wrist_final = pose_bone_position(skeleton, pose, wrist);
        solved = apply_two_bone_ik(skeleton, pose, arm, wrist_final + (request.target - grip_final), pole);
        pose = solved.pose;
    }

    if (request.apply_hand_pose) {
        pose = apply_hand_pose(skeleton, pose, request.hand_pose, side == BodySide::Left, side == BodySide::Right);
    }

    const std::vector<Mat4> globals = pose_global_matrices(skeleton, pose);
    const Mat4 attachment = attachment_world_matrix(skeleton, globals, *point);
    GripSolveResult result;
    result.pose = std::move(pose);
    result.grip_world = mat4_transform_point(attachment, request.grip.local_position);
    result.grip_axis = grip_world_axis(attachment, request.grip);
    result.hand_world = mat4_translation(globals[static_cast<std::size_t>(hand)]);
    result.wrist_world = mat4_translation(globals[static_cast<std::size_t>(wrist)]);
    result.reached = length(result.grip_world - request.target) <= 0.035f;
    return result;
}

}  // namespace pcw
