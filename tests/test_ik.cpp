#include "animation/animation.hpp"
#include "animation/humanoid_clips.hpp"
#include "character/assembly.hpp"
#include "character/equipment.hpp"
#include "character/grip.hpp"
#include "character/poses.hpp"
#include "export/glb.hpp"
#include "ik/humanoid_ik.hpp"
#include "ik/ik.hpp"
#include "humanoid/hands.hpp"
#include "skeleton/humanoid_skeleton.hpp"
#include "skinning/skinning.hpp"

#include <cgltf.h>

#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace {

int g_failures = 0;

void expect_true(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++g_failures;
    } else {
        std::cout << "PASS: " << message << '\n';
    }
}

bool nearly_equal(float a, float b, float tolerance = 1.0e-3f) {
    return std::fabs(a - b) <= tolerance;
}

bool nearly_equal(pcw::Vec3 a, pcw::Vec3 b, float tolerance = 1.0e-3f) {
    return nearly_equal(a.x, b.x, tolerance) && nearly_equal(a.y, b.y, tolerance) &&
           nearly_equal(a.z, b.z, tolerance);
}

bool finite_pose(const pcw::Pose& pose) {
    for (const pcw::Transform& local : pose.local) {
        if (!pcw::is_finite(local.translation) || !pcw::is_finite(local.scale) || !pcw::is_finite(local.rotation.x) ||
            !pcw::is_finite(local.rotation.y) || !pcw::is_finite(local.rotation.z) || !pcw::is_finite(local.rotation.w)) {
            return false;
        }
    }
    return true;
}

pcw::AnimationClip clip_from_poses(const std::string& name, const pcw::Skeleton& skeleton,
                                  const std::vector<pcw::Pose>& poses, float duration) {
    pcw::AnimationClip clip;
    clip.name = name;
    clip.duration = duration;
    clip.looping = false;
    for (std::size_t bone = 0; bone < skeleton.bones.size(); ++bone) {
        pcw::AnimationChannel rotation;
        rotation.bone_index = static_cast<int>(bone);
        rotation.path = pcw::ChannelPath::Rotation;
        for (std::size_t i = 0; i < poses.size(); ++i) {
            const float time = poses.size() == 1 ? 0.0f : duration * static_cast<float>(i) / static_cast<float>(poses.size() - 1);
            rotation.rotation_keys.push_back({time, poses[i].local[bone].rotation});
        }
        clip.channels.push_back(rotation);
    }
    return clip;
}

}  // namespace

int main() {
    pcw::TwoBoneIkRequest request;
    request.root = {0.0f, 0.0f, 0.0f};
    request.mid = {0.0f, 1.0f, 0.0f};
    request.end = {0.0f, 2.0f, 0.0f};
    request.target = {0.8f, 1.2f, 0.0f};
    request.pole = {0.0f, 1.0f, 1.0f};
    const pcw::TwoBoneIkSolution reached = pcw::solve_two_bone_ik(request);
    expect_true(reached.reached, "reachable target is reported as reached");
    expect_true(nearly_equal(reached.end, request.target, 1.0e-4f), "reachable solve places the end effector on the target");
    expect_true(nearly_equal(pcw::length(reached.mid - request.root), 1.0f, 1.0e-4f) &&
                    nearly_equal(pcw::length(reached.end - reached.mid), 1.0f, 1.0e-4f),
                "reachable solve preserves segment lengths");
    expect_true(reached.mid.z > 0.0f, "pole target places the mid joint on the pole side");

    request.pole = {0.0f, 1.0f, -1.0f};
    const pcw::TwoBoneIkSolution flipped = pcw::solve_two_bone_ik(request);
    expect_true(flipped.mid.z < 0.0f, "opposite pole target flips the mid-joint bend");

    request.target = {0.0f, 4.0f, 0.0f};
    request.pole = {0.0f, 1.0f, 1.0f};
    const pcw::TwoBoneIkSolution far = pcw::solve_two_bone_ik(request);
    expect_true(!far.reached && far.clamped, "unreachable far target is clamped");
    expect_true(pcw::length(far.end - request.root) < 2.0f, "far target stays inside maximum reach");
    expect_true(nearly_equal(pcw::length(far.mid - request.root), 1.0f, 1.0e-4f) &&
                    nearly_equal(pcw::length(far.end - far.mid), 1.0f, 1.0e-4f),
                "unreachable solve still preserves segment lengths");
    expect_true(pcw::is_finite(far.mid) && pcw::is_finite(far.end), "unreachable solve keeps finite joint positions");

    request.mid = {0.0f, 1.5f, 0.0f};
    request.end = {0.0f, 2.0f, 0.0f};
    request.target = {0.0f, 0.20f, 0.0f};
    const pcw::TwoBoneIkSolution near = pcw::solve_two_bone_ik(request);
    expect_true(near.clamped && pcw::is_finite(near.mid) && pcw::length(near.end - request.root) > 0.9f,
                "too-close target is clamped without invalid joints");

    request.mid = {0.0f, 1.0f, 0.0f};
    request.end = {0.0f, 2.0f, 0.0f};
    request.target = {0.0f, 1.999f, 0.0f};
    const pcw::TwoBoneIkSolution extended = pcw::solve_two_bone_ik(request);
    expect_true(pcw::is_finite(extended.mid) && nearly_equal(pcw::length(extended.mid - request.root), 1.0f, 1.0e-3f),
                "near-full extension remains stable");

    const pcw::Skeleton skeleton = pcw::make_articulated_humanoid_skeleton();
    const pcw::Pose bind = pcw::make_bind_pose(skeleton);
    const pcw::IkChain left_arm = pcw::make_humanoid_arm_chain(skeleton, pcw::BodySide::Left);
    const pcw::IkChain right_arm = pcw::make_humanoid_arm_chain(skeleton, pcw::BodySide::Right);
    const pcw::IkChain left_leg = pcw::make_humanoid_leg_chain(skeleton, pcw::BodySide::Left);
    const pcw::IkChain right_leg = pcw::make_humanoid_leg_chain(skeleton, pcw::BodySide::Right);
    expect_true(skeleton.bones[static_cast<std::size_t>(left_arm.root)].name == "shoulder_left" &&
                    skeleton.bones[static_cast<std::size_t>(right_arm.end)].name == "wrist_right",
                "arm chains resolve shoulder, elbow, and wrist by name");
    expect_true(skeleton.bones[static_cast<std::size_t>(left_leg.root)].name == "hip_left" &&
                    skeleton.bones[static_cast<std::size_t>(right_leg.end)].name == "ankle_right",
                "leg chains resolve hip, knee, and ankle by name");

    const pcw::Vec3 left_wrist = pcw::pose_bone_position(skeleton, bind, left_arm.end);
    const pcw::Vec3 right_wrist = pcw::pose_bone_position(skeleton, bind, right_arm.end);
    const pcw::IkApplyResult left_reach =
        pcw::apply_two_bone_ik(skeleton, bind, left_arm, left_wrist + pcw::Vec3{-0.08f, 0.10f, 0.12f},
                               pcw::default_humanoid_pole(skeleton, bind, left_arm));
    const pcw::IkApplyResult right_reach =
        pcw::apply_two_bone_ik(skeleton, bind, right_arm, right_wrist + pcw::Vec3{0.08f, 0.10f, 0.12f},
                               pcw::default_humanoid_pole(skeleton, bind, right_arm));
    expect_true(left_reach.applied && right_reach.applied && finite_pose(left_reach.pose) && finite_pose(right_reach.pose),
                "left and right arm IK produce finite poses");
    expect_true(pcw::length(pcw::pose_bone_position(skeleton, left_reach.pose, left_arm.end) -
                            (left_wrist + pcw::Vec3{-0.08f, 0.10f, 0.12f})) < 0.03f,
                "left arm reaches a nearby target");
    expect_true(pcw::length(pcw::pose_bone_position(skeleton, right_reach.pose, right_arm.end) -
                            (right_wrist + pcw::Vec3{0.08f, 0.10f, 0.12f})) < 0.03f,
                "right arm reaches a nearby target");

    const pcw::Vec3 left_ankle = pcw::pose_bone_position(skeleton, bind, left_leg.end);
    const pcw::IkApplyResult leg_reach =
        pcw::apply_two_bone_ik(skeleton, bind, left_leg, left_ankle + pcw::Vec3{0.0f, 0.08f, 0.10f},
                               pcw::default_humanoid_pole(skeleton, bind, left_leg));
    expect_true(leg_reach.applied && finite_pose(leg_reach.pose), "left leg IK produces a finite pose");
    const pcw::Vec3 knee = pcw::pose_bone_position(skeleton, leg_reach.pose, left_leg.mid);
    const pcw::Vec3 hip = pcw::pose_bone_position(skeleton, leg_reach.pose, left_leg.root);
    const pcw::Vec3 ankle = pcw::pose_bone_position(skeleton, leg_reach.pose, left_leg.end);
    expect_true(knee.z > 0.5f * (hip.z + ankle.z) - 0.02f, "knee pole keeps the knee bending forward");

    const pcw::Vec3 elbow_target = right_wrist + pcw::Vec3{0.22f, 0.10f, 0.18f};
    const pcw::Vec3 elbow_mid = pcw::pose_bone_position(skeleton, bind, right_arm.mid);
    const pcw::IkApplyResult elbow_back =
        pcw::apply_two_bone_ik(skeleton, bind, right_arm, elbow_target, elbow_mid + pcw::Vec3{0.0f, 0.0f, -0.45f});
    const pcw::IkApplyResult elbow_down =
        pcw::apply_two_bone_ik(skeleton, bind, right_arm, elbow_target, elbow_mid + pcw::Vec3{0.0f, -0.45f, 0.0f});
    expect_true(pcw::length(pcw::pose_bone_position(skeleton, elbow_back.pose, right_arm.mid) -
                            pcw::pose_bone_position(skeleton, elbow_down.pose, right_arm.mid)) > 0.04f,
                "opposite elbow poles place the elbow in different bend directions");

    pcw::IkChain locked = right_arm;
    locked.mid_limit.max_angle = 0.20f;
    const pcw::IkApplyResult constrained =
        pcw::apply_two_bone_ik(skeleton, bind, locked, right_wrist + pcw::Vec3{0.0f, 0.25f, 0.20f},
                               pcw::default_humanoid_pole(skeleton, bind, locked));
    const pcw::Vec3 c_root = pcw::pose_bone_position(skeleton, constrained.pose, locked.root);
    const pcw::Vec3 c_mid = pcw::pose_bone_position(skeleton, constrained.pose, locked.mid);
    const pcw::Vec3 c_end = pcw::pose_bone_position(skeleton, constrained.pose, locked.end);
    const float interior = std::acos(std::max(-1.0f, std::min(1.0f, pcw::dot(pcw::normalize(c_root - c_mid),
                                                                            pcw::normalize(c_end - c_mid)))));
    expect_true(3.14159265f - interior <= 0.35f, "elbow constraint prevents a deep reverse or over-bend");

    pcw::IkChain disabled = left_arm;
    disabled.enabled = false;
    const pcw::IkApplyResult skipped =
        pcw::apply_two_bone_ik(skeleton, bind, disabled, left_wrist + pcw::Vec3{0.0f, 0.2f, 0.0f},
                               pcw::default_humanoid_pole(skeleton, bind, disabled));
    expect_true(!skipped.applied && nearly_equal(skipped.pose.local[static_cast<std::size_t>(left_arm.root)].rotation.w,
                                                 bind.local[static_cast<std::size_t>(left_arm.root)].rotation.w),
                "disabled IK chains leave the pose unchanged");

    const pcw::Pose open = pcw::apply_hand_pose(skeleton, bind, pcw::HandPoseId::Open, true, true);
    const pcw::Pose fist = pcw::apply_hand_pose(skeleton, bind, pcw::HandPoseId::Fist, true, true);
    const pcw::Pose grip = pcw::apply_hand_pose(skeleton, bind, pcw::HandPoseId::Grip, false, true);
    const int index_left = pcw::find_bone(skeleton, "index_02_left");
    const int index_right = pcw::find_bone(skeleton, "index_02_right");
    expect_true(nearly_equal(open.local[static_cast<std::size_t>(index_left)].rotation.w,
                             bind.local[static_cast<std::size_t>(index_left)].rotation.w),
                "open pose keeps bind-pose fingers");
    expect_true(!nearly_equal(fist.local[static_cast<std::size_t>(index_left)].rotation.w,
                              bind.local[static_cast<std::size_t>(index_left)].rotation.w, 1.0e-4f),
                "fist pose changes the left fingers");
    expect_true(nearly_equal(grip.local[static_cast<std::size_t>(index_left)].rotation.w,
                             bind.local[static_cast<std::size_t>(index_left)].rotation.w),
                "right-hand grip leaves the left hand unchanged");

    const pcw::AssembledCharacter warrior = pcw::assemble_character(pcw::make_modular_warrior_spec());
    pcw::GripSolveRequest grip_request;
    grip_request.grip = pcw::make_sword_grip();
    grip_request.target = {-0.28f, 1.18f, 0.22f};
    grip_request.weapon_axis = {0.0f, 0.15f, 1.0f};
    const pcw::GripSolveResult held =
        pcw::solve_weapon_grip(warrior, pcw::make_bind_pose(warrior.skinned.skeleton), grip_request);
    expect_true(held.reached, "weapon grip solve places the right-hand attachment on the target");
    expect_true(pcw::length(held.grip_world - grip_request.target) < 0.02f, "solved grip stays on the requested target");

    pcw::GripSolveRequest left_grip = grip_request;
    left_grip.attachment = "left_hand";
    left_grip.target = {0.28f, 1.18f, 0.22f};
    const pcw::GripSolveResult left_held =
        pcw::solve_weapon_grip(warrior, pcw::make_bind_pose(warrior.skinned.skeleton), left_grip);
    expect_true(left_held.reached && pcw::length(left_held.grip_world - left_grip.target) < 0.03f,
                "left-hand grip solve reaches its target");
    expect_true(!nearly_equal(left_held.pose.local[static_cast<std::size_t>(index_left)].rotation.w,
                              bind.local[static_cast<std::size_t>(index_left)].rotation.w, 1.0e-4f),
                "left-hand grip solve curls the left fingers");

    const pcw::Model posed = pcw::deform_skinned_model(
        warrior.skinned, pcw::pose_global_matrices(warrior.skinned.skeleton, held.pose));
    const pcw::Mesh* sword = nullptr;
    const pcw::Mesh* glove = nullptr;
    for (const pcw::Mesh& mesh : posed.meshes) {
        if (mesh.name == "sword") {
            sword = &mesh;
        }
        if (mesh.name == "glove_right") {
            glove = &mesh;
        }
    }
    expect_true(sword != nullptr && glove != nullptr, "posed warrior keeps the sword and right glove");
    expect_true(pcw::length(held.grip_axis - pcw::normalize(grip_request.weapon_axis)) < 0.08f,
                "solved grip axis follows the requested weapon axis");
    int wrapped_tips = 0;
    const pcw::Skeleton& posed_skeleton = warrior.skinned.skeleton;
    for (int finger = 1; finger < 5; ++finger) {
        const int bone = pcw::find_bone(posed_skeleton, pcw::finger_bone_name(pcw::BodySide::Right, finger, 3));
        const std::vector<pcw::Mat4> globals = pcw::pose_global_matrices(posed_skeleton, held.pose);
        const pcw::Mat4& distal = globals[static_cast<std::size_t>(bone)];
        const pcw::Vec3 origin = pcw::mat4_translation(distal);
        const pcw::Vec3 direction = pcw::normalize(pcw::mat4_axis(distal, 1));
        const int parent = posed_skeleton.bones[static_cast<std::size_t>(bone)].parent;
        const float segment =
            pcw::length(origin - pcw::mat4_translation(globals[static_cast<std::size_t>(parent)]));
        const pcw::Vec3 tip = origin + direction * segment;
        const float along = pcw::dot(tip - held.grip_world, pcw::normalize(held.grip_axis));
        const float distance = pcw::grip_axis_distance(tip, held.grip_world, held.grip_axis);
        if (along > -0.06f && along < grip_request.grip.length * 0.5f + 0.02f &&
            distance < grip_request.grip.radius + 0.024f) {
            ++wrapped_tips;
        }
    }
    expect_true(wrapped_tips >= 3, "grip pose wraps the right fingertips around the handle");
    int wrapped = 0;
    if (sword != nullptr && glove != nullptr) {
        for (const pcw::Vertex& vertex : glove->vertices) {
            const float along = pcw::dot(vertex.position - held.grip_world, pcw::normalize(held.grip_axis));
            if (along < -0.05f || along > 0.07f) {
                continue;
            }
            const float distance = pcw::grip_axis_distance(vertex.position, held.grip_world, held.grip_axis);
            if (distance < grip_request.grip.radius + 0.028f) {
                ++wrapped;
            }
        }
    }
    expect_true(wrapped >= 8, "grip pose brings finger or glove vertices around the handle");

    const pcw::AnimationClip idle = pcw::make_humanoid_idle_clip(warrior.skinned.skeleton);
    const pcw::Pose animated = pcw::evaluate_clip(idle, warrior.skinned.skeleton, 0.4f);
    const pcw::IkApplyResult composed =
        pcw::apply_two_bone_ik(warrior.skinned.skeleton, animated, right_arm,
                               pcw::pose_bone_position(warrior.skinned.skeleton, animated, right_arm.end) +
                                   pcw::Vec3{0.05f, 0.08f, 0.10f},
                               pcw::default_humanoid_pole(warrior.skinned.skeleton, animated, right_arm));
    expect_true(composed.applied && finite_pose(composed.pose), "IK can adjust an evaluated animation pose");
    expect_true(idle.channels.size() == pcw::make_humanoid_idle_clip(warrior.skinned.skeleton).channels.size(),
                "IK composition does not modify the original clip");

    bool bind_preserved = true;
    const pcw::Skeleton before = warrior.skinned.skeleton;
    pcw::apply_two_bone_ik(warrior.skinned.skeleton, bind, right_arm, grip_request.target,
                           pcw::default_humanoid_pole(warrior.skinned.skeleton, bind, right_arm));
    for (std::size_t i = 0; i < before.bones.size(); ++i) {
        if (!nearly_equal(before.bones[i].local.translation, warrior.skinned.skeleton.bones[i].local.translation) ||
            !nearly_equal(before.bones[i].inverse_bind.m[12], warrior.skinned.skeleton.bones[i].inverse_bind.m[12])) {
            bind_preserved = false;
        }
    }
    expect_true(bind_preserved, "IK does not write skeleton bind-pose data");

    const pcw::AnimationClip demo =
        clip_from_poses("grip", warrior.skinned.skeleton, {held.pose, held.pose}, 1.0f);
    const std::filesystem::path path = std::filesystem::temp_directory_path() / "pcw_stage7_grip.glb";
    const pcw::ExportResult exported = pcw::export_animated_glb(warrior.skinned, {demo}, path.string());
    expect_true(exported.ok, std::string("exports a posed grip animation") +
                                 (exported.ok ? "" : " (" + exported.error + ")"));

    cgltf_options options{};
    cgltf_data* data = nullptr;
    const cgltf_result parse_result = cgltf_parse_file(&options, path.string().c_str(), &data);
    expect_true(parse_result == cgltf_result_success, "grip export parses as glTF");
    if (parse_result == cgltf_result_success) {
        expect_true(cgltf_load_buffers(&options, data, path.string().c_str()) == cgltf_result_success,
                    "grip export loads buffers");
        expect_true(cgltf_validate(data) == cgltf_result_success, "grip export passes cgltf_validate");
        expect_true(data->skins_count == 1 && data->skins[0].joints_count == warrior.skinned.skeleton.bones.size(),
                    "grip export keeps the articulated skin");
        expect_true(data->animations_count == 1, "grip export contains the demonstration clip");
        cgltf_free(data);
    }

    if (g_failures != 0) {
        std::cerr << g_failures << " IK test(s) failed\n";
        return 1;
    }
    std::cout << "All IK tests passed\n";
    return 0;
}
