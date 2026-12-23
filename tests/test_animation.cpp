#include "animation/animation.hpp"
#include "animation/humanoid_clips.hpp"
#include "export/glb.hpp"
#include "skeleton/humanoid_skeleton.hpp"
#include "skeleton/transform.hpp"

#include <cgltf.h>

#include <cmath>
#include <filesystem>
#include <fstream>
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

bool nearly_equal(float a, float b, float tolerance = 1.0e-4f) {
    return std::fabs(a - b) <= tolerance;
}

bool nearly_equal(pcw::Vec3 a, pcw::Vec3 b, float tolerance = 1.0e-4f) {
    return nearly_equal(a.x, b.x, tolerance) && nearly_equal(a.y, b.y, tolerance) &&
           nearly_equal(a.z, b.z, tolerance);
}

bool nearly_equal(pcw::Quat a, pcw::Quat b, float tolerance = 1.0e-4f) {
    a = pcw::quat_normalize(a);
    b = pcw::quat_normalize(b);
    if (pcw::quat_dot(a, b) < 0.0f) {
        b = {-b.x, -b.y, -b.z, -b.w};
    }
    return nearly_equal(a.x, b.x, tolerance) && nearly_equal(a.y, b.y, tolerance) &&
           nearly_equal(a.z, b.z, tolerance) && nearly_equal(a.w, b.w, tolerance);
}

pcw::Skeleton make_test_skeleton() {
    pcw::Skeleton skeleton;
    skeleton.name = "test";
    pcw::Bone root;
    root.name = "root";
    skeleton.bones.push_back(root);
    pcw::Bone child;
    child.name = "child";
    child.parent = 0;
    child.local.translation = {0.0f, 1.0f, 0.0f};
    skeleton.bones.push_back(child);
    pcw::compute_bind_pose(skeleton);
    return skeleton;
}

pcw::AnimationClip make_translation_clip() {
    pcw::AnimationClip clip;
    clip.name = "slide";
    clip.duration = 1.0f;
    pcw::AnimationChannel channel;
    channel.bone_index = 1;
    channel.path = pcw::ChannelPath::Translation;
    channel.vec3_keys = {{0.0f, {0.0f, 1.0f, 0.0f}}, {1.0f, {0.0f, 2.0f, 0.0f}}};
    clip.channels.push_back(channel);
    return clip;
}

}  // namespace

int main() {
    expect_true(nearly_equal(pcw::lerp({0.0f, 0.0f, 0.0f}, {2.0f, 4.0f, 6.0f}, 0.5f), {1.0f, 2.0f, 3.0f}),
                "linear interpolation reaches the midpoint");

    const pcw::Quat identity{};
    const pcw::Quat quarter = pcw::quat_from_axis_angle({0.0f, 1.0f, 0.0f}, 1.57079632679f);
    const pcw::Quat halfway = pcw::quat_slerp(identity, quarter, 0.5f);
    const pcw::Quat expected_half = pcw::quat_from_axis_angle({0.0f, 1.0f, 0.0f}, 0.78539816339f);
    expect_true(nearly_equal(halfway, expected_half), "quaternion slerp reaches the halfway rotation");

    const pcw::Quat negated{-quarter.x, -quarter.y, -quarter.z, -quarter.w};
    expect_true(nearly_equal(pcw::quat_slerp(identity, negated, 0.5f), expected_half),
                "quaternion slerp takes the shortest path");

    const pcw::Skeleton skeleton = make_test_skeleton();
    const pcw::AnimationClip slide = make_translation_clip();
    pcw::validate_clip(slide, skeleton);

    const pcw::Pose start = pcw::evaluate_clip(slide, skeleton, 0.0f);
    const pcw::Pose mid = pcw::evaluate_clip(slide, skeleton, 0.5f);
    const pcw::Pose end = pcw::evaluate_clip(slide, skeleton, 1.0f);
    expect_true(nearly_equal(start.local[1].translation, {0.0f, 1.0f, 0.0f}), "clip evaluation uses the first key");
    expect_true(nearly_equal(mid.local[1].translation, {0.0f, 1.5f, 0.0f}), "clip evaluation interpolates between keys");
    expect_true(nearly_equal(end.local[1].translation, {0.0f, 2.0f, 0.0f}), "clip evaluation uses the last key");
    expect_true(nearly_equal(mid.local[0].translation, skeleton.bones[0].local.translation),
                "missing channels keep the bind-pose transform");

    const pcw::Pose before_keys = pcw::evaluate_clip(slide, skeleton, -0.25f);
    const pcw::Pose after_keys = pcw::evaluate_clip(slide, skeleton, 1.5f);
    expect_true(nearly_equal(before_keys.local[1].translation, start.local[1].translation),
                "times before the first key clamp to the first key");
    expect_true(nearly_equal(after_keys.local[1].translation, end.local[1].translation),
                "times after the last key clamp to the last key");

    pcw::AnimationPlayer player;
    player.set_skeleton(skeleton);
    player.set_clip(slide);
    player.set_settings({false, 2.0f});
    player.play();
    player.update(0.25f);
    expect_true(nearly_equal(player.time(), 0.5f), "playback speed advances clip time");
    expect_true(nearly_equal(player.pose().local[1].translation, {0.0f, 1.5f, 0.0f}),
                "player pose follows the advanced time");

    player.pause();
    player.update(0.25f);
    expect_true(nearly_equal(player.time(), 0.5f), "pause stops time advancement");
    player.play();
    player.update(0.25f);
    expect_true(nearly_equal(player.time(), 1.0f) && player.completed(), "resume continues and can complete the clip");
    expect_true(player.state() == pcw::PlaybackState::Stopped, "a completed non-looping clip stops");

    player.stop();
    expect_true(nearly_equal(player.time(), 0.0f) && !player.completed(), "stop resets playback");
    expect_true(nearly_equal(player.pose().local[1].translation, skeleton.bones[1].local.translation),
                "stop restores the bind pose");

    pcw::AnimationClip looping = slide;
    looping.looping = true;
    player.set_clip(looping);
    player.set_settings({true, 1.0f});
    player.play();
    player.update(1.25f);
    expect_true(nearly_equal(player.time(), 0.25f) && !player.completed(), "looping wraps clip time");

    const pcw::Pose blended = pcw::blend_poses(start, end, 0.5f);
    expect_true(nearly_equal(blended.local[1].translation, {0.0f, 1.5f, 0.0f}), "crossfade blends translations");
    expect_true(nearly_equal(pcw::blend_poses(start, end, 0.0f).local[1].translation, start.local[1].translation),
                "crossfade weight 0 keeps the first pose");
    expect_true(nearly_equal(pcw::blend_poses(start, end, 1.0f).local[1].translation, end.local[1].translation),
                "crossfade weight 1 keeps the second pose");

    pcw::AnimationClip turn;
    turn.name = "turn";
    turn.duration = 1.0f;
    pcw::AnimationChannel rotation;
    rotation.bone_index = 1;
    rotation.path = pcw::ChannelPath::Rotation;
    rotation.rotation_keys = {{0.0f, identity}, {1.0f, quarter}};
    turn.channels.push_back(rotation);
    const pcw::Pose turned = pcw::evaluate_clip(turn, skeleton, 1.0f);
    const std::vector<pcw::Mat4> posed = pcw::pose_global_matrices(skeleton, turned);
    expect_true(!nearly_equal(posed[1].m[0], skeleton.bones[1].global_bind.m[0]) ||
                    !nearly_equal(posed[1].m[8], skeleton.bones[1].global_bind.m[8]),
                "bone transform evaluation changes the posed global matrix");

    const std::vector<pcw::Transform> bind_locals = pcw::make_bind_pose(skeleton).local;
    player.set_clip(slide);
    player.play();
    player.update(0.4f);
    const pcw::Pose playing = player.pose();
    expect_true(!nearly_equal(playing.local[1].translation, bind_locals[1].translation),
                "playback produces a pose that differs from bind");
    expect_true(nearly_equal(skeleton.bones[1].local.translation, bind_locals[1].translation),
                "playback does not modify the skeleton bind pose");

    const pcw::SkinnedModel humanoid = pcw::make_skinned_humanoid();
    const std::vector<pcw::AnimationClip> clips = pcw::make_humanoid_demo_clips(humanoid.skeleton);
    expect_true(clips.size() == 3 && clips[0].name == "idle" && clips[1].name == "walk" && clips[2].name == "attack",
                "humanoid demonstration clips are named idle, walk, and attack");

    const pcw::Pose idle_mid = pcw::evaluate_clip(clips[0], humanoid.skeleton, 1.0f);
    const pcw::Pose walk_mid = pcw::evaluate_clip(clips[1], humanoid.skeleton, 0.0f);
    const pcw::Pose attack_hit = pcw::evaluate_clip(clips[2], humanoid.skeleton, 0.55f);
    const int chest = pcw::find_bone(humanoid.skeleton, "chest");
    const int hip_left = pcw::find_bone(humanoid.skeleton, "hip_left");
    const int shoulder_right = pcw::find_bone(humanoid.skeleton, "shoulder_right");
    expect_true(idle_mid.local[static_cast<std::size_t>(chest)].scale.y > 1.01f, "idle clip breathes through chest scale");
    expect_true(!nearly_equal(walk_mid.local[static_cast<std::size_t>(hip_left)].rotation,
                              humanoid.skeleton.bones[static_cast<std::size_t>(hip_left)].local.rotation),
                "walk clip rotates the left hip");
    expect_true(!nearly_equal(attack_hit.local[static_cast<std::size_t>(shoulder_right)].rotation,
                              humanoid.skeleton.bones[static_cast<std::size_t>(shoulder_right)].local.rotation),
                "attack clip rotates the right shoulder");

    const pcw::Pose idle_end = pcw::evaluate_clip(clips[0], humanoid.skeleton, clips[0].duration);
    const pcw::Pose walk_end = pcw::evaluate_clip(clips[1], humanoid.skeleton, clips[1].duration);
    const pcw::Pose attack_end = pcw::evaluate_clip(clips[2], humanoid.skeleton, clips[2].duration);
    const pcw::Pose bind = pcw::make_bind_pose(humanoid.skeleton);
    expect_true(nearly_equal(idle_end.local[static_cast<std::size_t>(chest)].rotation,
                             bind.local[static_cast<std::size_t>(chest)].rotation),
                "idle clip returns to the bind pose at the loop boundary");
    expect_true(nearly_equal(walk_end.local[static_cast<std::size_t>(hip_left)].rotation,
                             pcw::evaluate_clip(clips[1], humanoid.skeleton, 0.0f)
                                 .local[static_cast<std::size_t>(hip_left)]
                                 .rotation),
                "walk clip matches its start pose at the loop boundary");
    expect_true(nearly_equal(attack_end.local[static_cast<std::size_t>(shoulder_right)].rotation,
                             bind.local[static_cast<std::size_t>(shoulder_right)].rotation),
                "attack clip returns to the bind pose");

    const pcw::Pose crossfade = pcw::blend_poses(idle_mid, walk_mid, 0.5f);
    expect_true(crossfade.local.size() == humanoid.skeleton.bones.size(), "crossfade keeps the skeleton bone count");

    const std::vector<pcw::Mat4> idle_globals = pcw::pose_global_matrices(humanoid.skeleton, idle_mid);
    const pcw::MeshSkin& head_skin = humanoid.skins[0];
    const pcw::Vec3 posed_head =
        pcw::skin_posed_point(humanoid.skeleton, idle_globals, humanoid.model.meshes[0].vertices[0].position,
                              head_skin.vertices[0]);
    expect_true(pcw::is_finite(posed_head), "posed skinning produces a finite vertex");

    const std::filesystem::path static_path =
        std::filesystem::temp_directory_path() / "pcw_stage4_static.glb";
    const std::filesystem::path skinned_path =
        std::filesystem::temp_directory_path() / "pcw_stage4_skinned.glb";
    expect_true(pcw::export_glb(humanoid.model, static_path.string()).ok, "static export still succeeds");
    expect_true(pcw::export_skinned_glb(humanoid, skinned_path.string()).ok, "skinned export still succeeds");

    const std::filesystem::path animated_path =
        std::filesystem::temp_directory_path() / "pcw_stage4_animated.glb";
    const pcw::ExportResult animated = pcw::export_animated_glb(humanoid, clips, animated_path.string());
    expect_true(animated.ok, std::string("exports the animated humanoid") +
                                 (animated.ok ? "" : " (" + animated.error + ")"));

    std::ifstream in(animated_path, std::ios::binary);
    char magic[4] = {};
    in.read(magic, 4);
    expect_true(in.good() && magic[0] == 'g' && magic[1] == 'l' && magic[2] == 'T' && magic[3] == 'F',
                "animated export has GLB magic");

    cgltf_options options{};
    cgltf_data* data = nullptr;
    const cgltf_result parse_result = cgltf_parse_file(&options, animated_path.string().c_str(), &data);
    expect_true(parse_result == cgltf_result_success, "animated export parses as glTF");
    if (parse_result == cgltf_result_success) {
        expect_true(cgltf_load_buffers(&options, data, animated_path.string().c_str()) == cgltf_result_success,
                    "animated export loads buffers");
        expect_true(cgltf_validate(data) == cgltf_result_success, "animated export passes cgltf_validate");
        expect_true(data->skins_count == 1, "animated export keeps the skin");
        expect_true(data->animations_count == 3, "animated export contains three clips");
        bool named = data->animations_count == 3 && data->animations[0].name != nullptr &&
                     data->animations[1].name != nullptr && data->animations[2].name != nullptr &&
                     std::string(data->animations[0].name) == "idle" &&
                     std::string(data->animations[1].name) == "walk" &&
                     std::string(data->animations[2].name) == "attack";
        expect_true(named, "exported clips keep their names");
        bool has_paths = false;
        bool has_duration = false;
        if (data->animations_count > 0 && data->animations[0].channels_count > 0) {
            has_paths = true;
            for (cgltf_size i = 0; i < data->animations[0].channels_count; ++i) {
                const cgltf_animation_path_type path = data->animations[0].channels[i].target_path;
                has_paths = has_paths && (path == cgltf_animation_path_type_translation ||
                                          path == cgltf_animation_path_type_rotation ||
                                          path == cgltf_animation_path_type_scale);
            }
            const cgltf_accessor* input = data->animations[0].samplers[0].input;
            has_duration = input != nullptr && input->has_max && input->max[0] > 0.0f;
        }
        expect_true(has_paths, "exported channels target translation, rotation, or scale");
        expect_true(has_duration, "exported samplers store a positive clip timeline");
        cgltf_free(data);
    }

    if (g_failures != 0) {
        std::cerr << g_failures << " animation test(s) failed\n";
        return 1;
    }
    std::cout << "All animation tests passed\n";
    return 0;
}
