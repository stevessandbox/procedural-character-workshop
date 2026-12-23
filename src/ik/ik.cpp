#include "ik/ik.hpp"

#include <algorithm>
#include <cmath>

namespace pcw {
namespace {

constexpr float kEpsilon = 1.0e-5f;
constexpr float kPi = 3.14159265358979323846f;

float clamp_float(float value, float lo, float hi) {
    return value < lo ? lo : (value > hi ? hi : value);
}

Vec3 project_on_plane(Vec3 vector, Vec3 normal) {
    return vector - normal * dot(vector, normal);
}

Vec3 fallback_pole(Vec3 direction) {
    const Vec3 reference = std::fabs(direction.y) < 0.9f ? Vec3{0.0f, 1.0f, 0.0f} : Vec3{1.0f, 0.0f, 0.0f};
    return normalize(cross(direction, reference));
}

float bend_angle(Vec3 root, Vec3 mid, Vec3 end) {
    const Vec3 a = normalize(root - mid);
    const Vec3 b = normalize(end - mid);
    const float cosine = clamp_float(dot(a, b), -1.0f, 1.0f);
    return std::acos(cosine);
}

Vec3 clamp_swing(Vec3 rest_direction, Vec3 desired_direction, float max_swing) {
    rest_direction = normalize(rest_direction);
    desired_direction = normalize(desired_direction);
    if (length(rest_direction) <= 0.0f || length(desired_direction) <= 0.0f) {
        return desired_direction;
    }
    const float cosine = clamp_float(dot(rest_direction, desired_direction), -1.0f, 1.0f);
    const float angle = std::acos(cosine);
    if (angle <= max_swing) {
        return desired_direction;
    }
    const Quat swing = quat_from_to(rest_direction, desired_direction);
    return normalize(quat_rotate(quat_slerp(Quat{}, swing, max_swing / angle), rest_direction));
}

void set_bone_world_rotation(const Skeleton& skeleton, Pose& pose, int bone, Quat world_rotation,
                             const std::vector<Mat4>& globals) {
    const int parent = skeleton.bones[static_cast<std::size_t>(bone)].parent;
    Quat local = world_rotation;
    if (parent >= 0) {
        const Quat parent_world = quat_from_mat4(globals[static_cast<std::size_t>(parent)]);
        local = quat_multiply(quat_conjugate(parent_world), world_rotation);
    }
    pose.local[static_cast<std::size_t>(bone)].rotation = quat_normalize(local);
}

void aim_bone_child(const Skeleton& skeleton, Pose& pose, int bone, Vec3 current_child, Vec3 desired_child) {
    const std::vector<Mat4> globals = pose_global_matrices(skeleton, pose);
    const Vec3 origin = mat4_translation(globals[static_cast<std::size_t>(bone)]);
    const Vec3 current_dir = current_child - origin;
    const Vec3 desired_dir = desired_child - origin;
    if (length(current_dir) <= kEpsilon || length(desired_dir) <= kEpsilon) {
        return;
    }
    const Quat current_world = quat_from_mat4(globals[static_cast<std::size_t>(bone)]);
    const Quat aimed = quat_normalize(quat_multiply(quat_from_to(current_dir, desired_dir), current_world));
    set_bone_world_rotation(skeleton, pose, bone, aimed, globals);
}

}  // namespace

TwoBoneIkSolution solve_two_bone_ik(const TwoBoneIkRequest& request) {
    if (!is_finite(request.root) || !is_finite(request.mid) || !is_finite(request.end) || !is_finite(request.target) ||
        !is_finite(request.pole)) {
        throw IkError("two-bone IK inputs must be finite");
    }

    TwoBoneIkSolution solution;
    solution.length_root_mid =
        request.length_root_mid > 0.0f ? request.length_root_mid : length(request.mid - request.root);
    solution.length_mid_end = request.length_mid_end > 0.0f ? request.length_mid_end : length(request.end - request.mid);
    if (solution.length_root_mid <= kEpsilon || solution.length_mid_end <= kEpsilon) {
        throw IkError("two-bone IK segment lengths must be greater than zero");
    }

    const float max_reach = std::max(kEpsilon, solution.length_root_mid + solution.length_mid_end - 1.0e-4f);
    const float min_reach = std::fabs(solution.length_root_mid - solution.length_mid_end) + 1.0e-4f;

    Vec3 to_target = request.target - request.root;
    float distance = length(to_target);
    Vec3 direction;
    if (distance <= kEpsilon) {
        direction = normalize(request.end - request.root);
        if (length(direction) <= kEpsilon) {
            direction = {0.0f, 1.0f, 0.0f};
        }
        distance = min_reach;
        solution.clamped = true;
    } else {
        direction = to_target * (1.0f / distance);
    }

    if (distance > max_reach) {
        distance = max_reach;
        solution.clamped = true;
    } else if (distance < min_reach) {
        distance = min_reach;
        solution.clamped = true;
    }
    solution.clamped_target = request.root + direction * distance;
    solution.reached = !solution.clamped && length(request.target - solution.clamped_target) <= 1.0e-4f;

    const float l1 = solution.length_root_mid;
    const float l2 = solution.length_mid_end;
    const float a = (l1 * l1 - l2 * l2 + distance * distance) / (2.0f * distance);
    float height_sq = l1 * l1 - a * a;
    if (height_sq < 0.0f) {
        height_sq = 0.0f;
    }
    const float height = std::sqrt(height_sq);

    Vec3 pole_dir = project_on_plane(request.pole - request.root, direction);
    if (length(pole_dir) <= kEpsilon) {
        pole_dir = fallback_pole(direction);
    } else {
        pole_dir = normalize(pole_dir);
    }

    solution.mid = request.root + direction * a + pole_dir * height;
    solution.end = solution.clamped_target;
    return solution;
}

Vec3 pose_bone_position(const Skeleton& skeleton, const Pose& pose, int bone) {
    if (bone < 0 || bone >= static_cast<int>(skeleton.bones.size())) {
        throw IkError("pose bone index is out of range");
    }
    const std::vector<Mat4> globals = pose_global_matrices(skeleton, pose);
    return mat4_translation(globals[static_cast<std::size_t>(bone)]);
}

IkApplyResult apply_two_bone_ik(const Skeleton& skeleton, Pose pose, const IkChain& chain, Vec3 target, Vec3 pole) {
    if (pose.local.size() != skeleton.bones.size()) {
        throw IkError("IK pose bone count does not match the skeleton");
    }
    if (chain.root < 0 || chain.mid < 0 || chain.end < 0 || chain.root >= static_cast<int>(skeleton.bones.size()) ||
        chain.mid >= static_cast<int>(skeleton.bones.size()) || chain.end >= static_cast<int>(skeleton.bones.size())) {
        throw IkError("IK chain refers to a missing bone");
    }

    IkApplyResult result;
    result.pose = std::move(pose);
    if (!chain.enabled) {
        return result;
    }

    const Vec3 root = pose_bone_position(skeleton, result.pose, chain.root);
    const Vec3 mid = pose_bone_position(skeleton, result.pose, chain.mid);
    const Vec3 end = pose_bone_position(skeleton, result.pose, chain.end);

    Vec3 rest = end - root;
    Vec3 desired = target - root;
    if (chain.root_limit.max_swing > 0.0f && length(rest) > kEpsilon && length(desired) > kEpsilon) {
        desired = clamp_swing(rest, desired, chain.root_limit.max_swing) * length(desired);
        target = root + desired;
    }

    TwoBoneIkRequest request;
    request.root = root;
    request.mid = mid;
    request.end = end;
    request.target = target;
    request.pole = pole;
    request.length_root_mid = length(mid - root);
    request.length_mid_end = length(end - mid);
    TwoBoneIkSolution solution = solve_two_bone_ik(request);

    if (chain.mid_limit.prevent_reverse) {
        const Vec3 axis = solution.end - root;
        const Vec3 pole_side = project_on_plane(pole - root, normalize(axis));
        const Vec3 mid_side = project_on_plane(solution.mid - root, normalize(axis));
        if (length(pole_side) > kEpsilon && length(mid_side) > kEpsilon && dot(pole_side, mid_side) < 0.0f) {
            solution.mid = solution.mid - normalize(mid_side) * (2.0f * length(mid_side));
        }
    }

    if (chain.mid_limit.kind == JointKind::Hinge) {
        const float interior = bend_angle(root, solution.mid, solution.end);
        const float bend = kPi - interior;
        const float clamped_bend = clamp_float(bend, chain.mid_limit.min_angle, chain.mid_limit.max_angle);
        if (std::fabs(clamped_bend - bend) > 1.0e-4f) {
            const float clamped_interior = kPi - clamped_bend;
            const float l1 = solution.length_root_mid;
            const float l2 = solution.length_mid_end;
            float distance = std::sqrt(std::max(0.0f, l1 * l1 + l2 * l2 - 2.0f * l1 * l2 * std::cos(clamped_interior)));
            const float max_reach = std::max(kEpsilon, l1 + l2 - 1.0e-4f);
            distance = clamp_float(distance, 1.0e-4f, max_reach);
            Vec3 direction = normalize(solution.end - root);
            if (length(direction) <= kEpsilon) {
                direction = normalize(target - root);
            }
            request.target = root + direction * distance;
            request.pole = pole;
            solution = solve_two_bone_ik(request);
            solution.reached = false;
            solution.clamped = true;
        }
    }

    aim_bone_child(skeleton, result.pose, chain.root, mid, solution.mid);
    const Vec3 posed_mid = pose_bone_position(skeleton, result.pose, chain.mid);
    const Vec3 posed_end = pose_bone_position(skeleton, result.pose, chain.end);
    aim_bone_child(skeleton, result.pose, chain.mid, posed_end, solution.end);

    result.solution = solution;
    result.applied = true;
    return result;
}

}  // namespace pcw
