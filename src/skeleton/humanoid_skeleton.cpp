#include "skeleton/humanoid_skeleton.hpp"

#include "humanoid/hands.hpp"
#include "humanoid/humanoid.hpp"

#include <string>
#include <unordered_map>
#include <vector>

namespace pcw {
namespace {

struct BonePlacement {
    const char* name;
    const char* parent;
    Vec3 position;
    Quat rotation;
};

Quat upright() {
    return {};
}

void add_bone(Skeleton& skeleton, const BonePlacement& placement, const std::vector<Vec3>& world_positions,
              const std::vector<Quat>& world_rotations) {
    Bone bone;
    bone.name = placement.name;
    bone.parent = placement.parent == nullptr ? -1 : find_bone(skeleton, placement.parent);
    if (placement.parent != nullptr && bone.parent < 0) {
        throw SkeletonError(std::string("missing parent bone '") + placement.parent + "'");
    }

    if (bone.parent < 0) {
        bone.local.translation = placement.position;
        bone.local.rotation = placement.rotation;
    } else {
        const Quat parent_inverse = quat_conjugate(world_rotations[static_cast<std::size_t>(bone.parent)]);
        bone.local.translation =
            quat_rotate(parent_inverse, placement.position - world_positions[static_cast<std::size_t>(bone.parent)]);
        bone.local.rotation = quat_normalize(quat_multiply(parent_inverse, placement.rotation));
    }
    skeleton.bones.push_back(bone);
}

Vec3 hand_center(Vec3 wrist, Vec3 elbow, float hand_length) {
    const Vec3 direction = normalize(wrist - elbow);
    return wrist + direction * (hand_length * 0.42f);
}

}  // namespace

const std::vector<const char*>& humanoid_bone_names() {
    static const std::vector<const char*> names = {
        "root",           "pelvis",         "spine",          "chest",          "neck",
        "head",           "shoulder_left",  "elbow_left",     "wrist_left",     "hand_left",
        "shoulder_right", "elbow_right",    "wrist_right",    "hand_right",     "hip_left",
        "knee_left",      "ankle_left",     "foot_left",      "hip_right",      "knee_right",
        "ankle_right",    "foot_right",
    };
    return names;
}

const char* humanoid_bone_for_part(const std::string& part_name) {
    static const std::unordered_map<std::string, const char*> mapping = {
        {"head", "head"},
        {"neck", "neck"},
        {"torso", "chest"},
        {"pelvis", "pelvis"},
        {"upper_arm_left", "shoulder_left"},
        {"upper_arm_right", "shoulder_right"},
        {"forearm_left", "elbow_left"},
        {"forearm_right", "elbow_right"},
        {"hand_left", "hand_left"},
        {"hand_right", "hand_right"},
        {"thigh_left", "hip_left"},
        {"thigh_right", "hip_right"},
        {"shin_left", "knee_left"},
        {"shin_right", "knee_right"},
        {"foot_left", "foot_left"},
        {"foot_right", "foot_right"},
    };
    const auto found = mapping.find(part_name);
    if (found == mapping.end()) {
        throw SkeletonError("no humanoid bone is defined for part '" + part_name + "'");
    }
    return found->second;
}

Skeleton make_humanoid_skeleton(const HumanoidParams& params) {
    const HumanoidLayout layout = layout_humanoid(params);
    const float torso_bottom = layout.torso_center.y - params.torso_length * 0.5f;
    const Vec3 left_arm = normalize(layout.elbow_left - layout.shoulder_left);
    const Vec3 right_arm = normalize(layout.elbow_right - layout.shoulder_right);
    const Vec3 left_hand = hand_center(layout.wrist_left, layout.elbow_left, params.hand_length);
    const Vec3 right_hand = hand_center(layout.wrist_right, layout.elbow_right, params.hand_length);

    const std::vector<BonePlacement> placements = {
        {"root", nullptr, {0.0f, 0.0f, 0.0f}, upright()},
        {"pelvis", "root", layout.pelvis_center, upright()},
        {"spine", "pelvis", {0.0f, torso_bottom, 0.0f}, upright()},
        {"chest", "spine", {0.0f, layout.shoulder_left.y, 0.0f}, upright()},
        {"neck", "chest", layout.neck_center, upright()},
        {"head", "neck", layout.head_center, upright()},
        {"shoulder_left", "chest", layout.shoulder_left, quat_from_y_axis(left_arm)},
        {"elbow_left", "shoulder_left", layout.elbow_left, quat_from_y_axis(left_arm)},
        {"wrist_left", "elbow_left", layout.wrist_left, quat_from_y_axis(left_arm)},
        {"hand_left", "wrist_left", left_hand, quat_from_y_axis(left_arm)},
        {"shoulder_right", "chest", layout.shoulder_right, quat_from_y_axis(right_arm)},
        {"elbow_right", "shoulder_right", layout.elbow_right, quat_from_y_axis(right_arm)},
        {"wrist_right", "elbow_right", layout.wrist_right, quat_from_y_axis(right_arm)},
        {"hand_right", "wrist_right", right_hand, quat_from_y_axis(right_arm)},
        {"hip_left", "pelvis", layout.hip_left, quat_from_y_axis(layout.knee_left - layout.hip_left)},
        {"knee_left", "hip_left", layout.knee_left, quat_from_y_axis(layout.ankle_left - layout.knee_left)},
        {"ankle_left", "knee_left", layout.ankle_left, quat_from_y_axis(layout.foot_left - layout.ankle_left)},
        {"foot_left", "ankle_left", layout.foot_left, quat_from_z_axis({0.0f, 0.0f, 1.0f})},
        {"hip_right", "pelvis", layout.hip_right, quat_from_y_axis(layout.knee_right - layout.hip_right)},
        {"knee_right", "hip_right", layout.knee_right, quat_from_y_axis(layout.ankle_right - layout.knee_right)},
        {"ankle_right", "knee_right", layout.ankle_right, quat_from_y_axis(layout.foot_right - layout.ankle_right)},
        {"foot_right", "ankle_right", layout.foot_right, quat_from_z_axis({0.0f, 0.0f, 1.0f})},
    };

    Skeleton skeleton;
    skeleton.name = "humanoid";
    std::vector<Vec3> world_positions;
    std::vector<Quat> world_rotations;
    world_positions.reserve(placements.size());
    world_rotations.reserve(placements.size());
    for (const BonePlacement& placement : placements) {
        add_bone(skeleton, placement, world_positions, world_rotations);
        world_positions.push_back(placement.position);
        world_rotations.push_back(placement.rotation);
    }

    compute_bind_pose(skeleton);
    validate_skeleton(skeleton);
    return skeleton;
}

const std::vector<std::string>& articulated_humanoid_bone_names() {
    static const std::vector<std::string> names = []() {
        std::vector<std::string> result;
        for (const char* name : humanoid_bone_names()) {
            result.emplace_back(name);
        }
        for (BodySide side : {BodySide::Left, BodySide::Right}) {
            for (int finger = 0; finger < 5; ++finger) {
                for (int joint = 1; joint <= 3; ++joint) {
                    result.push_back(finger_bone_name(side, finger, joint));
                }
            }
        }
        return result;
    }();
    return names;
}

Skeleton make_articulated_humanoid_skeleton(const HumanoidParams& params) {
    Skeleton skeleton = make_humanoid_skeleton(params);
    const HandParams hands = hand_params_from_humanoid(params);

    auto append_finger_bones = [&](BodySide side) {
        const HandLayout layout = layout_hand(params, hands, side);
        const char* hand_name = side == BodySide::Left ? "hand_left" : "hand_right";
        for (int finger = 0; finger < 5; ++finger) {
            std::string parent = hand_name;
            for (int joint = 1; joint <= 3; ++joint) {
                const std::string name = finger_bone_name(side, finger, joint);
                const Vec3 position = layout.fingers[finger].joints[joint - 1];
                const Vec3 next = layout.fingers[finger].joints[joint];
                BonePlacement placement{name.c_str(), parent.c_str(), position, quat_from_y_axis(next - position)};

                std::vector<Vec3> world_positions;
                std::vector<Quat> world_rotations;
                world_positions.reserve(skeleton.bones.size());
                world_rotations.reserve(skeleton.bones.size());
                for (const Bone& bone : skeleton.bones) {
                    world_positions.push_back(bone_bind_position(bone));
                    world_rotations.push_back(quat_from_basis(
                        {bone.global_bind.m[0], bone.global_bind.m[1], bone.global_bind.m[2]},
                        {bone.global_bind.m[4], bone.global_bind.m[5], bone.global_bind.m[6]},
                        {bone.global_bind.m[8], bone.global_bind.m[9], bone.global_bind.m[10]}));
                }
                add_bone(skeleton, placement, world_positions, world_rotations);
                compute_bind_pose(skeleton);
                parent = name;
            }
        }
    };

    append_finger_bones(BodySide::Left);
    append_finger_bones(BodySide::Right);
    validate_skeleton(skeleton);
    return skeleton;
}

SkinnedModel make_skinned_humanoid(const HumanoidParams& params) {
    SkinnedModel skinned;
    skinned.model = make_humanoid(params);
    skinned.skeleton = make_humanoid_skeleton(params);
    skinned.skins.reserve(skinned.model.meshes.size());

    for (const Mesh& mesh : skinned.model.meshes) {
        MeshSkin skin;
        skin.mesh_name = mesh.name;
        skin.bone_index = find_bone(skinned.skeleton, humanoid_bone_for_part(mesh.name));
        if (skin.bone_index < 0) {
            throw SkeletonError("humanoid skeleton is missing the bone for '" + mesh.name + "'");
        }
        skin.vertices.assign(mesh.vertices.size(), SkinInfluence{});
        for (SkinInfluence& influence : skin.vertices) {
            influence.joints[0] = static_cast<std::uint16_t>(skin.bone_index);
            influence.weights[0] = 1.0f;
            influence.joints[1] = 0;
            influence.joints[2] = 0;
            influence.joints[3] = 0;
            influence.weights[1] = 0.0f;
            influence.weights[2] = 0.0f;
            influence.weights[3] = 0.0f;
        }
        skinned.skins.push_back(std::move(skin));
    }

    validate_skinned_model(skinned);
    return skinned;
}

}  // namespace pcw
