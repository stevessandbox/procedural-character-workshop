#include "character/grip.hpp"

#include "humanoid/hands.hpp"

#include <cmath>

namespace pcw {
namespace {

constexpr float kReachTolerance = 0.035f;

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

Vec3 project_on_plane(Vec3 value, Vec3 normal) {
    return value - normal * dot(value, normal);
}

void set_bone_world_rotation(const Skeleton& skeleton, Pose& pose, int bone, Quat world) {
    const std::vector<Mat4> globals = pose_global_matrices(skeleton, pose);
    const int parent = skeleton.bones[static_cast<std::size_t>(bone)].parent;
    Quat local = world;
    if (parent >= 0) {
        local = quat_multiply(quat_conjugate(quat_from_mat4(globals[static_cast<std::size_t>(parent)])), world);
    }
    pose.local[static_cast<std::size_t>(bone)].rotation = quat_normalize(local);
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
    set_bone_world_rotation(skeleton, pose, bone, aimed);
}

Vec3 current_palm_normal(const Skeleton& skeleton, const Pose& pose, int hand) {
    const std::vector<Mat4> globals = pose_global_matrices(skeleton, pose);
    return normalize(mat4_axis(globals[static_cast<std::size_t>(hand)], 2) * -1.0f);
}

void orient_hand_to_grip(const Skeleton& skeleton, Pose& pose, int hand, Vec3 grip_axis, Vec3 palm_facing) {
    grip_axis = normalize(grip_axis);
    if (length(grip_axis) <= 1.0e-5f) {
        return;
    }

    Vec3 palm = project_on_plane(palm_facing, grip_axis);
    if (length(palm) <= 1.0e-4f) {
        palm = project_on_plane(current_palm_normal(skeleton, pose, hand), grip_axis);
    }
    if (length(palm) <= 1.0e-4f) {
        palm = project_on_plane({0.0f, 1.0f, 0.0f}, grip_axis);
    }
    if (length(palm) <= 1.0e-4f) {
        palm = project_on_plane({1.0f, 0.0f, 0.0f}, grip_axis);
    }
    palm = normalize(palm);

    const Vec3 y = grip_axis;
    Vec3 z = palm * -1.0f;
    Vec3 x = cross(y, z);
    if (length(x) <= 1.0e-5f) {
        return;
    }
    x = normalize(x);
    z = normalize(cross(x, y));
    set_bone_world_rotation(skeleton, pose, hand, quat_from_basis(x, y, z));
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

Vec3 resolved_palm_facing(const GripSolveRequest& request, BodySide side) {
    if (length(request.contact.palm_facing) > 1.0e-5f) {
        return request.contact.palm_facing;
    }
    return default_palm_facing(side);
}

void apply_hand_orientation(const Skeleton& skeleton, Pose& pose, int hand, int wrist, const AttachmentPoint& point,
                            const GripSolveRequest& request, BodySide side, Vec3& desired_axis) {
    if (!request.match_weapon_axis) {
        return;
    }
    if (length(desired_axis) <= 1.0e-6f) {
        desired_axis = current_grip_axis(skeleton, pose, point, request.grip);
    }
    if (request.improve_contact && request.contact.align_palm) {
        orient_hand_to_grip(skeleton, pose, hand, desired_axis, resolved_palm_facing(request, side));
        orient_bone_axis(skeleton, pose, wrist, current_grip_axis(skeleton, pose, point, request.grip), desired_axis);
        orient_hand_to_grip(skeleton, pose, hand, desired_axis, resolved_palm_facing(request, side));
    } else {
        orient_bone_axis(skeleton, pose, hand, current_grip_axis(skeleton, pose, point, request.grip), desired_axis);
        orient_bone_axis(skeleton, pose, wrist, current_grip_axis(skeleton, pose, point, request.grip), desired_axis);
    }
}

Vec3 finger_tip(const Skeleton& skeleton, const Pose& pose, BodySide side, int finger) {
    const int bone = find_bone(skeleton, finger_bone_name(side, finger, 3));
    if (bone < 0) {
        return {};
    }
    const std::vector<Mat4> globals = pose_global_matrices(skeleton, pose);
    const Mat4& distal = globals[static_cast<std::size_t>(bone)];
    const Vec3 origin = mat4_translation(distal);
    const Vec3 direction = normalize(mat4_axis(distal, 1));
    const int parent = skeleton.bones[static_cast<std::size_t>(bone)].parent;
    const float segment =
        parent >= 0 ? length(origin - mat4_translation(globals[static_cast<std::size_t>(parent)])) : 0.02f;
    return origin + direction * segment;
}

void add_finger_curl(const Skeleton& skeleton, Pose& pose, BodySide side, int finger, int joint, float curl) {
    const int bone = find_bone(skeleton, finger_bone_name(side, finger, joint));
    const int hand = find_bone(skeleton, side == BodySide::Left ? "hand_left" : "hand_right");
    if (bone < 0 || hand < 0 || curl == 0.0f) {
        return;
    }
    const std::vector<Mat4> globals = pose_global_matrices(skeleton, pose);
    const Vec3 palm_normal = current_palm_normal(skeleton, pose, hand);
    const Mat4& bone_global = globals[static_cast<std::size_t>(bone)];
    const Vec3 finger_dir = normalize(mat4_axis(bone_global, 1));
    Vec3 axis_world = cross(finger_dir, palm_normal);
    if (finger == 0) {
        axis_world = cross(finger_dir, palm_normal * 0.65f +
                                           mat4_axis(globals[static_cast<std::size_t>(hand)], 0) *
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

float tip_handle_error(float distance, float radius, float clearance) {
    const float target = radius + clearance;
    return std::fabs(distance - target);
}

void wrap_hand_around_handle(const Skeleton& skeleton, Pose& pose, BodySide side, Vec3 grip_origin, Vec3 grip_axis,
                             float radius, float clearance) {
    // Close each finger toward the handle surface. A trial curl is kept only
    // when it reduces the tip error, so the wrap cannot curl through the handle.
    for (int finger = 0; finger < 5; ++finger) {
        for (int step = 0; step < 8; ++step) {
            const float before =
                tip_handle_error(grip_axis_distance(finger_tip(skeleton, pose, side, finger), grip_origin, grip_axis),
                                 radius, clearance);
            if (before <= 0.003f) {
                break;
            }
            const Pose saved = pose;
            add_finger_curl(skeleton, pose, side, finger, 1, 0.04f);
            add_finger_curl(skeleton, pose, side, finger, 2, 0.05f);
            add_finger_curl(skeleton, pose, side, finger, 3, 0.05f);
            const float after =
                tip_handle_error(grip_axis_distance(finger_tip(skeleton, pose, side, finger), grip_origin, grip_axis),
                                 radius, clearance);
            if (after + 1.0e-4f >= before) {
                pose = saved;
                break;
            }
        }
    }
}

void correct_grip_to_target(const Skeleton& skeleton, Pose& pose, const IkChain& arm, const AttachmentPoint& point,
                            const GripReference& grip, Vec3 target, Vec3 pole) {
    const int wrist = arm.end;
    const Vec3 grip_now = current_grip_origin(skeleton, pose, point, grip);
    const Vec3 wrist_now = pose_bone_position(skeleton, pose, wrist);
    const IkApplyResult solved = apply_two_bone_ik(skeleton, pose, arm, wrist_now + (target - grip_now), pole);
    pose = solved.pose;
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

Vec3 default_palm_facing(BodySide side) {
    // Character right is -X, so each palm faces the midline.
    return side == BodySide::Right ? Vec3{1.0f, 0.0f, 0.0f} : Vec3{-1.0f, 0.0f, 0.0f};
}

Vec3 hand_palm_world_normal(const Skeleton& skeleton, const Pose& pose, BodySide side) {
    const int hand = find_bone(skeleton, side == BodySide::Left ? "hand_left" : "hand_right");
    if (hand < 0) {
        throw IkError("palm normal requires a hand bone");
    }
    return current_palm_normal(skeleton, pose, hand);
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

    correct_grip_to_target(skeleton, pose, arm, *point, request.grip, request.target, pole);

    Vec3 desired_axis = request.weapon_axis;
    apply_hand_orientation(skeleton, pose, hand, wrist, *point, request, side, desired_axis);
    correct_grip_to_target(skeleton, pose, arm, *point, request.grip, request.target, pole);

    if (request.match_weapon_axis) {
        apply_hand_orientation(skeleton, pose, hand, wrist, *point, request, side, desired_axis);
        correct_grip_to_target(skeleton, pose, arm, *point, request.grip, request.target, pole);
        if (request.improve_contact && request.contact.align_palm) {
            orient_hand_to_grip(skeleton, pose, hand, desired_axis, resolved_palm_facing(request, side));
            correct_grip_to_target(skeleton, pose, arm, *point, request.grip, request.target, pole);
        }
    }

    if (request.apply_hand_pose) {
        const float curl_scale = request.improve_contact ? request.contact.curl_scale : 1.0f;
        pose = apply_hand_pose(skeleton, pose, request.hand_pose, side == BodySide::Left, side == BodySide::Right,
                               curl_scale);
        if (request.improve_contact && request.contact.refine_wrap && request.hand_pose == HandPoseId::Grip) {
            const Vec3 origin = current_grip_origin(skeleton, pose, *point, request.grip);
            const Vec3 axis = current_grip_axis(skeleton, pose, *point, request.grip);
            wrap_hand_around_handle(skeleton, pose, side, origin, axis, request.grip.radius,
                                    request.contact.wrap_clearance);
        }
    }

    const std::vector<Mat4> globals = pose_global_matrices(skeleton, pose);
    const Mat4 attachment = attachment_world_matrix(skeleton, globals, *point);
    GripSolveResult result;
    result.pose = std::move(pose);
    result.grip_world = mat4_transform_point(attachment, request.grip.local_position);
    result.grip_axis = grip_world_axis(attachment, request.grip);
    result.hand_world = mat4_translation(globals[static_cast<std::size_t>(hand)]);
    result.wrist_world = mat4_translation(globals[static_cast<std::size_t>(wrist)]);
    result.palm_normal = current_palm_normal(skeleton, result.pose, hand);
    result.reached = length(result.grip_world - request.target) <= kReachTolerance;
    return result;
}

TwoHandedGripResult solve_two_handed_grip(const AssembledCharacter& character, Pose pose,
                                          const TwoHandedGripRequest& request) {
    if (request.primary_attachment == request.secondary_attachment) {
        throw IkError("two-handed grip requires distinct primary and secondary attachments");
    }
    if (find_attachment(character.attachments, request.primary_attachment) == nullptr) {
        throw IkError("two-handed grip refers to missing primary attachment '" + request.primary_attachment + "'");
    }
    if (find_attachment(character.attachments, request.secondary_attachment) == nullptr) {
        throw IkError("two-handed grip refers to missing secondary attachment '" + request.secondary_attachment + "'");
    }

    GripSolveRequest primary;
    primary.attachment = request.primary_attachment;
    primary.grip = request.grip.primary;
    primary.target = request.primary_target;
    primary.pole = request.primary_pole;
    primary.weapon_axis = request.weapon_axis;
    primary.hand_pose = request.grip.hand_pose;
    primary.apply_hand_pose = request.apply_hand_pose;
    primary.improve_contact = request.improve_contact;
    primary.contact = request.grip.contact;
    if (length(request.grip.primary_palm_facing) > 1.0e-5f) {
        primary.contact.palm_facing = request.grip.primary_palm_facing;
    }

    const GripSolveResult primary_solved = solve_weapon_grip(character, pose, primary);

    const AttachmentPoint* primary_point = find_attachment(character.attachments, request.primary_attachment);
    const std::vector<Mat4> primary_globals =
        pose_global_matrices(character.skinned.skeleton, primary_solved.pose);
    const Mat4 weapon_world = attachment_world_matrix(character.skinned.skeleton, primary_globals, *primary_point);
    const Vec3 secondary_target = mat4_transform_point(weapon_world, request.grip.secondary.local_position);
    const Vec3 weapon_axis = grip_world_axis(weapon_world, request.grip.primary);

    // The secondary hand holds the derived weapon point. Its attachment origin
    // is the contact point; the secondary GripReference lives on the weapon.
    GripSolveRequest secondary;
    secondary.attachment = request.secondary_attachment;
    secondary.grip.local_position = {0.0f, 0.0f, 0.0f};
    secondary.grip.local_axis = request.grip.secondary.local_axis;
    secondary.grip.radius = request.grip.secondary.radius;
    secondary.grip.length = request.grip.secondary.length;
    secondary.target = secondary_target;
    secondary.pole = request.secondary_pole;
    secondary.weapon_axis = weapon_axis;
    secondary.hand_pose = request.grip.hand_pose;
    secondary.apply_hand_pose = request.apply_hand_pose;
    secondary.improve_contact = request.improve_contact;
    secondary.contact = request.grip.contact;
    if (length(request.grip.secondary_palm_facing) > 1.0e-5f) {
        secondary.contact.palm_facing = request.grip.secondary_palm_facing;
    }

    const GripSolveResult secondary_solved = solve_weapon_grip(character, primary_solved.pose, secondary);

    // Re-read the weapon from the primary attachment. The secondary solve does
    // not move the primary arm, so the shared object stays aligned.
    const std::vector<Mat4> solved_globals =
        pose_global_matrices(character.skinned.skeleton, secondary_solved.pose);
    const Mat4 weapon_after =
        attachment_world_matrix(character.skinned.skeleton, solved_globals, *primary_point);
    const Vec3 secondary_on_weapon = mat4_transform_point(weapon_after, request.grip.secondary.local_position);

    TwoHandedGripResult result;
    result.pose = secondary_solved.pose;
    result.primary_grip_world = current_grip_origin(character.skinned.skeleton, result.pose, *primary_point,
                                                    request.grip.primary);
    result.secondary_grip_world = secondary_on_weapon;
    result.primary_hand_world = mat4_translation(
        solved_globals[static_cast<std::size_t>(find_bone(character.skinned.skeleton, primary_point->bone))]);
    const AttachmentPoint* secondary_point = find_attachment(character.attachments, request.secondary_attachment);
    result.secondary_hand_world = mat4_translation(
        solved_globals[static_cast<std::size_t>(find_bone(character.skinned.skeleton, secondary_point->bone))]);
    result.weapon_axis = grip_world_axis(weapon_after, request.grip.primary);
    result.primary_palm_normal =
        hand_palm_world_normal(character.skinned.skeleton, result.pose, side_from_attachment(*primary_point));
    result.secondary_palm_normal =
        hand_palm_world_normal(character.skinned.skeleton, result.pose, side_from_attachment(*secondary_point));
    result.primary_reached = length(result.primary_grip_world - request.primary_target) <= kReachTolerance;
    result.secondary_reached = length(secondary_solved.grip_world - secondary_on_weapon) <= kReachTolerance;
    const float expected_span = length(request.grip.secondary.local_position - request.grip.primary.local_position);
    const float actual_span = length(secondary_solved.grip_world - result.primary_grip_world);
    result.aligned = result.primary_reached && result.secondary_reached &&
                     std::fabs(actual_span - expected_span) <= 0.04f &&
                     length(result.weapon_axis - normalize(weapon_axis)) <= 0.12f;
    return result;
}

}  // namespace pcw
