#include "animation/animation.hpp"
#include "animation/humanoid_clips.hpp"
#include "character/assembly.hpp"
#include "character/equipment.hpp"
#include "character/grip.hpp"
#include "character/grips.hpp"
#include "character/poses.hpp"
#include "export/glb.hpp"
#include "humanoid/hands.hpp"
#include "skeleton/humanoid_skeleton.hpp"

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

pcw::Vec3 projected(pcw::Vec3 value, pcw::Vec3 axis) {
    axis = pcw::normalize(axis);
    return value - axis * pcw::dot(value, axis);
}

pcw::CharacterSpec two_handed_spec(const std::string& attachment) {
    pcw::CharacterSpec spec = pcw::make_modular_warrior_spec();
    spec.equipment.clear();
    spec.equipment.push_back(pcw::make_sword_item(attachment, pcw::make_two_handed_sword_params()));
    return spec;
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
            const float time =
                poses.size() == 1 ? 0.0f : duration * static_cast<float>(i) / static_cast<float>(poses.size() - 1);
            rotation.rotation_keys.push_back({time, poses[i].local[bone].rotation});
        }
        clip.channels.push_back(rotation);
    }
    return clip;
}

}  // namespace

int main() {
    const pcw::WeaponGripDefinition one_handed = pcw::make_one_handed_sword_grip_definition();
    const pcw::WeaponGripDefinition two_handed = pcw::make_two_handed_sword_grip_definition();
    expect_true(one_handed.name == "one_handed_sword" && !one_handed.two_handed, "one-handed sword grip definition exists");
    expect_true(two_handed.two_handed && two_handed.secondary.local_position.y < -0.04f,
                "two-handed sword grip definition stores a secondary handle reference");
    expect_true(pcw::make_two_handed_sword_params().grip_length > pcw::SwordParams{}.grip_length,
                "two-handed sword uses a longer handle than the one-handed sword");

    const pcw::AssembledCharacter warrior = pcw::assemble_character(pcw::make_modular_warrior_spec());
    const pcw::Skeleton& skeleton = warrior.skinned.skeleton;
    const pcw::Pose bind = pcw::make_bind_pose(skeleton);
    const int index_left = pcw::find_bone(skeleton, "index_02_left");
    const int index_right = pcw::find_bone(skeleton, "index_02_right");

    pcw::GripSolveRequest right_request;
    right_request.attachment = "right_hand";
    right_request.grip = one_handed.primary;
    right_request.target = {-0.26f, 1.16f, 0.24f};
    right_request.weapon_axis = {0.0f, 0.20f, 1.0f};
    right_request.contact = one_handed.contact;
    const pcw::GripSolveResult right_held = pcw::solve_weapon_grip(warrior, bind, right_request);
    expect_true(right_held.reached && finite_pose(right_held.pose), "right primary-hand grip reaches its target");
    expect_true(pcw::length(right_held.grip_world - right_request.target) < 0.02f,
                "right primary-hand grip stays on the requested target");
    expect_true(pcw::length(right_held.grip_axis - pcw::normalize(right_request.weapon_axis)) < 0.08f,
                "right primary-hand grip axis follows the weapon axis");
    expect_true(pcw::dot(projected(right_held.palm_normal, right_held.grip_axis),
                         projected(pcw::default_palm_facing(pcw::BodySide::Right), right_held.grip_axis)) > 0.35f,
                "right palm faces the configured handle direction");
    expect_true(!nearly_equal(right_held.pose.local[static_cast<std::size_t>(index_right)].rotation.w,
                              bind.local[static_cast<std::size_t>(index_right)].rotation.w, 1.0e-4f),
                "right grip solve applies the named finger pose");

    pcw::GripSolveRequest left_request = right_request;
    left_request.attachment = "left_hand";
    left_request.target = {0.26f, 1.16f, 0.24f};
    const pcw::GripSolveResult left_held = pcw::solve_weapon_grip(warrior, bind, left_request);
    expect_true(left_held.reached && pcw::length(left_held.grip_world - left_request.target) < 0.03f,
                "left primary-hand grip reaches its target");
    expect_true(pcw::dot(projected(left_held.palm_normal, left_held.grip_axis),
                         projected(pcw::default_palm_facing(pcw::BodySide::Left), left_held.grip_axis)) > 0.35f,
                "left palm faces the configured handle direction");
    expect_true(!nearly_equal(left_held.pose.local[static_cast<std::size_t>(index_left)].rotation.w,
                              bind.local[static_cast<std::size_t>(index_left)].rotation.w, 1.0e-4f),
                "left grip solve applies the named finger pose");

    pcw::GripSolveRequest legacy = right_request;
    legacy.improve_contact = false;
    const pcw::GripSolveResult legacy_held = pcw::solve_weapon_grip(warrior, bind, legacy);
    expect_true(legacy_held.reached, "existing one-handed grip path still reaches the target");

    pcw::GripSolveRequest scaled = right_request;
    scaled.contact.curl_scale = 1.25f;
    scaled.contact.refine_wrap = false;
    pcw::GripSolveRequest unscaled = right_request;
    unscaled.contact.refine_wrap = false;
    const pcw::GripSolveResult scaled_held = pcw::solve_weapon_grip(warrior, bind, scaled);
    const pcw::GripSolveResult unscaled_held = pcw::solve_weapon_grip(warrior, bind, unscaled);
    expect_true(scaled_held.reached &&
                    !nearly_equal(scaled_held.pose.local[static_cast<std::size_t>(index_right)].rotation.w,
                                  unscaled_held.pose.local[static_cast<std::size_t>(index_right)].rotation.w, 1.0e-5f),
                "grip curl scale changes finger placement without a new pose name");

    const pcw::AssembledCharacter two_hand_warrior = pcw::assemble_character(two_handed_spec("right_hand"));
    pcw::TwoHandedGripRequest two_request;
    two_request.primary_attachment = "right_hand";
    two_request.secondary_attachment = "left_hand";
    two_request.grip = two_handed;
    two_request.primary_target = {-0.14f, 1.18f, 0.26f};
    two_request.weapon_axis = {0.08f, 0.45f, 0.90f};
    const pcw::TwoHandedGripResult two_held =
        pcw::solve_two_handed_grip(two_hand_warrior, pcw::make_bind_pose(two_hand_warrior.skinned.skeleton), two_request);
    expect_true(finite_pose(two_held.pose), "two-handed solve produces a finite pose");
    expect_true(two_held.primary_reached, "two-handed primary grip reaches its target");
    expect_true(two_held.secondary_reached, "secondary hand reaches the derived weapon grip");
    expect_true(two_held.aligned, "two-handed solve keeps the weapon aligned after both hands are placed");
    expect_true(pcw::length(two_held.secondary_grip_world - two_held.primary_grip_world) > 0.05f,
                "secondary grip is offset from the primary grip on the shared weapon");
    expect_true(!nearly_equal(two_held.pose.local[static_cast<std::size_t>(index_left)].rotation.w,
                              bind.local[static_cast<std::size_t>(index_left)].rotation.w, 1.0e-4f) &&
                    !nearly_equal(two_held.pose.local[static_cast<std::size_t>(index_right)].rotation.w,
                                  bind.local[static_cast<std::size_t>(index_right)].rotation.w, 1.0e-4f),
                "two-handed solve applies grip poses to both hands");
    expect_true(pcw::dot(projected(two_held.primary_palm_normal, two_held.weapon_axis),
                         projected(pcw::default_palm_facing(pcw::BodySide::Right), two_held.weapon_axis)) > 0.25f &&
                    pcw::dot(projected(two_held.secondary_palm_normal, two_held.weapon_axis),
                             projected(pcw::default_palm_facing(pcw::BodySide::Left), two_held.weapon_axis)) > 0.25f,
                "both palms face the shared handle");

    const pcw::AssembledCharacter left_primary_warrior = pcw::assemble_character(two_handed_spec("left_hand"));
    pcw::TwoHandedGripRequest left_primary = two_request;
    left_primary.primary_attachment = "left_hand";
    left_primary.secondary_attachment = "right_hand";
    left_primary.primary_target = {0.14f, 1.18f, 0.26f};
    const pcw::TwoHandedGripResult left_two =
        pcw::solve_two_handed_grip(left_primary_warrior, pcw::make_bind_pose(left_primary_warrior.skinned.skeleton),
                                   left_primary);
    expect_true(left_two.primary_reached && left_two.secondary_reached,
                "left primary and right secondary grips are independently selectable");

    pcw::TwoHandedGripRequest far = two_request;
    far.primary_target = {0.0f, 3.40f, 0.0f};
    const pcw::TwoHandedGripResult unreachable =
        pcw::solve_two_handed_grip(two_hand_warrior, pcw::make_bind_pose(two_hand_warrior.skinned.skeleton), far);
    expect_true(finite_pose(unreachable.pose) && !unreachable.primary_reached,
                "unreachable two-handed target stays finite and reports that it was not reached");

    pcw::TwoHandedGripRequest secondary_far = two_request;
    secondary_far.primary_target = {-0.42f, 1.52f, -0.18f};
    secondary_far.weapon_axis = {0.0f, 0.0f, 1.0f};
    const pcw::TwoHandedGripResult secondary_limit =
        pcw::solve_two_handed_grip(two_hand_warrior, pcw::make_bind_pose(two_hand_warrior.skinned.skeleton),
                                   secondary_far);
    expect_true(finite_pose(secondary_limit.pose), "a difficult secondary configuration stays finite");

    const pcw::AnimationClip idle = pcw::make_humanoid_idle_clip(skeleton);
    const pcw::Pose idle_pose = pcw::evaluate_clip(idle, skeleton, 0.35f);
    const pcw::GripSolveResult idle_hold = pcw::solve_weapon_grip(warrior, idle_pose, right_request);
    expect_true(idle_hold.reached, "one-handed grip is maintained after switching from an animation pose");

    pcw::GripSolveRequest moving = right_request;
    moving.target = {-0.20f, 1.22f, 0.20f};
    const pcw::GripSolveResult moved = pcw::solve_weapon_grip(warrior, idle_hold.pose, moving);
    expect_true(moved.reached && pcw::length(moved.grip_world - moving.target) < 0.03f,
                "moving one-handed hold keeps the grip on the new target");

    const pcw::Pose two_idle =
        pcw::evaluate_clip(pcw::make_humanoid_idle_clip(two_hand_warrior.skinned.skeleton),
                           two_hand_warrior.skinned.skeleton, 0.35f);
    const pcw::TwoHandedGripResult two_idle_hold =
        pcw::solve_two_handed_grip(two_hand_warrior, two_idle, two_request);
    expect_true(two_idle_hold.primary_reached && two_idle_hold.secondary_reached,
                "stationary two-handed hold can start from an animation pose");

    pcw::TwoHandedGripRequest two_moving = two_request;
    two_moving.primary_target = {-0.10f, 1.24f, 0.22f};
    const pcw::TwoHandedGripResult two_moved =
        pcw::solve_two_handed_grip(two_hand_warrior, two_idle_hold.pose, two_moving);
    expect_true(two_moved.primary_reached && two_moved.secondary_reached && two_moved.aligned,
                "moving two-handed hold keeps both hands on the shared weapon");

    bool bind_preserved = true;
    const pcw::Skeleton before = two_hand_warrior.skinned.skeleton;
    pcw::solve_two_handed_grip(two_hand_warrior, pcw::make_bind_pose(before), two_request);
    for (std::size_t i = 0; i < before.bones.size(); ++i) {
        if (!nearly_equal(before.bones[i].local.translation, two_hand_warrior.skinned.skeleton.bones[i].local.translation) ||
            !nearly_equal(before.bones[i].inverse_bind.m[12],
                          two_hand_warrior.skinned.skeleton.bones[i].inverse_bind.m[12])) {
            bind_preserved = false;
        }
    }
    expect_true(bind_preserved, "two-handed grip solving does not write skeleton bind-pose data");
    expect_true(idle.channels.size() == pcw::make_humanoid_idle_clip(skeleton).channels.size(),
                "grip maintenance does not modify the original animation clip");

    const pcw::AnimationClip demo =
        clip_from_poses("two_handed", two_hand_warrior.skinned.skeleton, {two_held.pose, two_moved.pose}, 1.0f);
    const std::filesystem::path path = std::filesystem::temp_directory_path() / "pcw_stage8_grips.glb";
    const pcw::ExportResult exported = pcw::export_animated_glb(two_hand_warrior.skinned, {demo}, path.string());
    expect_true(exported.ok, std::string("exports a two-handed grip animation") +
                                 (exported.ok ? "" : " (" + exported.error + ")"));

    cgltf_options options{};
    cgltf_data* data = nullptr;
    const cgltf_result parse_result = cgltf_parse_file(&options, path.string().c_str(), &data);
    expect_true(parse_result == cgltf_result_success, "two-handed grip export parses as glTF");
    if (parse_result == cgltf_result_success) {
        expect_true(cgltf_load_buffers(&options, data, path.string().c_str()) == cgltf_result_success,
                    "two-handed grip export loads buffers");
        expect_true(cgltf_validate(data) == cgltf_result_success, "two-handed grip export passes cgltf_validate");
        expect_true(data->skins_count == 1 && data->animations_count == 1, "two-handed grip export keeps skin and clip");
        cgltf_free(data);
    }

    if (g_failures != 0) {
        std::cerr << g_failures << " grip test(s) failed\n";
        return 1;
    }
    std::cout << "All grip tests passed\n";
    return 0;
}
