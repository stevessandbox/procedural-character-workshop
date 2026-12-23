#include "animation/humanoid_clips.hpp"

#include <string>
#include <vector>

namespace pcw {
namespace {

int require_bone(const Skeleton& skeleton, const char* name) {
    const int index = find_bone(skeleton, name);
    if (index < 0) {
        throw AnimationError(std::string("humanoid clip requires bone '") + name + "'");
    }
    return index;
}

Quat bind_rotation(const Skeleton& skeleton, int bone) {
    return skeleton.bones[static_cast<std::size_t>(bone)].local.rotation;
}

Vec3 bind_translation(const Skeleton& skeleton, int bone) {
    return skeleton.bones[static_cast<std::size_t>(bone)].local.translation;
}

Vec3 bind_scale(const Skeleton& skeleton, int bone) {
    return skeleton.bones[static_cast<std::size_t>(bone)].local.scale;
}

Quat rotated(const Skeleton& skeleton, int bone, Vec3 axis, float radians) {
    return quat_normalize(quat_multiply(bind_rotation(skeleton, bone), quat_from_axis_angle(axis, radians)));
}

void add_rotation_keys(AnimationClip& clip, int bone, const std::vector<QuatKey>& keys) {
    AnimationChannel channel;
    channel.bone_index = bone;
    channel.path = ChannelPath::Rotation;
    channel.rotation_keys = keys;
    clip.channels.push_back(channel);
}

void add_vec3_keys(AnimationClip& clip, int bone, ChannelPath path, const std::vector<Vec3Key>& keys) {
    AnimationChannel channel;
    channel.bone_index = bone;
    channel.path = path;
    channel.vec3_keys = keys;
    clip.channels.push_back(channel);
}

}  // namespace

AnimationClip make_humanoid_idle_clip(const Skeleton& skeleton) {
    AnimationClip clip;
    clip.name = "idle";
    clip.duration = 2.0f;
    clip.looping = true;

    const int pelvis = require_bone(skeleton, "pelvis");
    const int chest = require_bone(skeleton, "chest");
    const int head = require_bone(skeleton, "head");
    const int shoulder_left = require_bone(skeleton, "shoulder_left");
    const int shoulder_right = require_bone(skeleton, "shoulder_right");

    const Vec3 pelvis_bind = bind_translation(skeleton, pelvis);
    add_vec3_keys(clip, pelvis, ChannelPath::Translation,
                  {{0.0f, pelvis_bind},
                   {1.0f, pelvis_bind + Vec3{0.0f, 0.012f, 0.0f}},
                   {2.0f, pelvis_bind}});

    const Vec3 chest_scale = bind_scale(skeleton, chest);
    add_vec3_keys(clip, chest, ChannelPath::Scale,
                  {{0.0f, chest_scale},
                   {1.0f, {chest_scale.x * 1.02f, chest_scale.y * 1.03f, chest_scale.z * 1.02f}},
                   {2.0f, chest_scale}});
    add_rotation_keys(clip, chest,
                      {{0.0f, bind_rotation(skeleton, chest)},
                       {1.0f, rotated(skeleton, chest, {1.0f, 0.0f, 0.0f}, 0.04f)},
                       {2.0f, bind_rotation(skeleton, chest)}});
    add_rotation_keys(clip, head,
                      {{0.0f, bind_rotation(skeleton, head)},
                       {0.7f, rotated(skeleton, head, {0.0f, 1.0f, 0.0f}, 0.08f)},
                       {1.4f, rotated(skeleton, head, {0.0f, 1.0f, 0.0f}, -0.06f)},
                       {2.0f, bind_rotation(skeleton, head)}});
    add_rotation_keys(clip, shoulder_left,
                      {{0.0f, bind_rotation(skeleton, shoulder_left)},
                       {1.0f, rotated(skeleton, shoulder_left, {1.0f, 0.0f, 0.0f}, 0.06f)},
                       {2.0f, bind_rotation(skeleton, shoulder_left)}});
    add_rotation_keys(clip, shoulder_right,
                      {{0.0f, bind_rotation(skeleton, shoulder_right)},
                       {1.0f, rotated(skeleton, shoulder_right, {1.0f, 0.0f, 0.0f}, -0.06f)},
                       {2.0f, bind_rotation(skeleton, shoulder_right)}});
    return clip;
}

AnimationClip make_humanoid_walk_clip(const Skeleton& skeleton) {
    AnimationClip clip;
    clip.name = "walk";
    clip.duration = 1.0f;
    clip.looping = true;

    const int pelvis = require_bone(skeleton, "pelvis");
    const int hip_left = require_bone(skeleton, "hip_left");
    const int hip_right = require_bone(skeleton, "hip_right");
    const int knee_left = require_bone(skeleton, "knee_left");
    const int knee_right = require_bone(skeleton, "knee_right");
    const int shoulder_left = require_bone(skeleton, "shoulder_left");
    const int shoulder_right = require_bone(skeleton, "shoulder_right");

    const Vec3 pelvis_bind = bind_translation(skeleton, pelvis);
    add_vec3_keys(clip, pelvis, ChannelPath::Translation,
                  {{0.0f, pelvis_bind},
                   {0.25f, pelvis_bind + Vec3{0.0f, 0.018f, 0.0f}},
                   {0.5f, pelvis_bind},
                   {0.75f, pelvis_bind + Vec3{0.0f, 0.018f, 0.0f}},
                   {1.0f, pelvis_bind}});
    add_rotation_keys(clip, pelvis,
                      {{0.0f, bind_rotation(skeleton, pelvis)},
                       {0.25f, rotated(skeleton, pelvis, {0.0f, 1.0f, 0.0f}, 0.08f)},
                       {0.5f, bind_rotation(skeleton, pelvis)},
                       {0.75f, rotated(skeleton, pelvis, {0.0f, 1.0f, 0.0f}, -0.08f)},
                       {1.0f, bind_rotation(skeleton, pelvis)}});

    add_rotation_keys(clip, hip_left,
                      {{0.0f, rotated(skeleton, hip_left, {1.0f, 0.0f, 0.0f}, 0.38f)},
                       {0.5f, rotated(skeleton, hip_left, {1.0f, 0.0f, 0.0f}, -0.38f)},
                       {1.0f, rotated(skeleton, hip_left, {1.0f, 0.0f, 0.0f}, 0.38f)}});
    add_rotation_keys(clip, hip_right,
                      {{0.0f, rotated(skeleton, hip_right, {1.0f, 0.0f, 0.0f}, -0.38f)},
                       {0.5f, rotated(skeleton, hip_right, {1.0f, 0.0f, 0.0f}, 0.38f)},
                       {1.0f, rotated(skeleton, hip_right, {1.0f, 0.0f, 0.0f}, -0.38f)}});
    add_rotation_keys(clip, knee_left,
                      {{0.0f, bind_rotation(skeleton, knee_left)},
                       {0.25f, rotated(skeleton, knee_left, {1.0f, 0.0f, 0.0f}, 0.45f)},
                       {0.5f, bind_rotation(skeleton, knee_left)},
                       {0.75f, rotated(skeleton, knee_left, {1.0f, 0.0f, 0.0f}, 0.12f)},
                       {1.0f, bind_rotation(skeleton, knee_left)}});
    add_rotation_keys(clip, knee_right,
                      {{0.0f, bind_rotation(skeleton, knee_right)},
                       {0.25f, rotated(skeleton, knee_right, {1.0f, 0.0f, 0.0f}, 0.12f)},
                       {0.5f, bind_rotation(skeleton, knee_right)},
                       {0.75f, rotated(skeleton, knee_right, {1.0f, 0.0f, 0.0f}, 0.45f)},
                       {1.0f, bind_rotation(skeleton, knee_right)}});
    add_rotation_keys(clip, shoulder_left,
                      {{0.0f, rotated(skeleton, shoulder_left, {1.0f, 0.0f, 0.0f}, -0.32f)},
                       {0.5f, rotated(skeleton, shoulder_left, {1.0f, 0.0f, 0.0f}, 0.32f)},
                       {1.0f, rotated(skeleton, shoulder_left, {1.0f, 0.0f, 0.0f}, -0.32f)}});
    add_rotation_keys(clip, shoulder_right,
                      {{0.0f, rotated(skeleton, shoulder_right, {1.0f, 0.0f, 0.0f}, 0.32f)},
                       {0.5f, rotated(skeleton, shoulder_right, {1.0f, 0.0f, 0.0f}, -0.32f)},
                       {1.0f, rotated(skeleton, shoulder_right, {1.0f, 0.0f, 0.0f}, 0.32f)}});
    return clip;
}

AnimationClip make_humanoid_attack_clip(const Skeleton& skeleton) {
    AnimationClip clip;
    clip.name = "attack";
    clip.duration = 1.2f;
    clip.looping = false;

    const int chest = require_bone(skeleton, "chest");
    const int shoulder_right = require_bone(skeleton, "shoulder_right");
    const int elbow_right = require_bone(skeleton, "elbow_right");
    const int shoulder_left = require_bone(skeleton, "shoulder_left");

    add_rotation_keys(clip, chest,
                      {{0.0f, bind_rotation(skeleton, chest)},
                       {0.25f, rotated(skeleton, chest, {0.0f, 1.0f, 0.0f}, 0.28f)},
                       {0.55f, rotated(skeleton, chest, {0.0f, 1.0f, 0.0f}, -0.34f)},
                       {0.85f, rotated(skeleton, chest, {0.0f, 1.0f, 0.0f}, -0.12f)},
                       {1.2f, bind_rotation(skeleton, chest)}});
    add_rotation_keys(clip, shoulder_right,
                      {{0.0f, bind_rotation(skeleton, shoulder_right)},
                       {0.25f, rotated(skeleton, shoulder_right, {1.0f, 0.0f, 0.0f}, -0.55f)},
                       {0.55f, rotated(skeleton, shoulder_right, {1.0f, 0.0f, 0.0f}, 0.85f)},
                       {0.85f, rotated(skeleton, shoulder_right, {1.0f, 0.0f, 0.0f}, 0.25f)},
                       {1.2f, bind_rotation(skeleton, shoulder_right)}});
    add_rotation_keys(clip, elbow_right,
                      {{0.0f, bind_rotation(skeleton, elbow_right)},
                       {0.25f, rotated(skeleton, elbow_right, {1.0f, 0.0f, 0.0f}, 0.35f)},
                       {0.55f, rotated(skeleton, elbow_right, {1.0f, 0.0f, 0.0f}, 0.10f)},
                       {1.2f, bind_rotation(skeleton, elbow_right)}});
    add_rotation_keys(clip, shoulder_left,
                      {{0.0f, bind_rotation(skeleton, shoulder_left)},
                       {0.55f, rotated(skeleton, shoulder_left, {1.0f, 0.0f, 0.0f}, -0.18f)},
                       {1.2f, bind_rotation(skeleton, shoulder_left)}});
    return clip;
}

std::vector<AnimationClip> make_humanoid_demo_clips(const Skeleton& skeleton) {
    return {make_humanoid_idle_clip(skeleton), make_humanoid_walk_clip(skeleton),
            make_humanoid_attack_clip(skeleton)};
}

AnimationClip make_humanoid_bend_clip(const Skeleton& skeleton) {
    AnimationClip clip;
    clip.name = "bend";
    clip.duration = 1.6f;
    clip.looping = false;

    const int elbow_left = require_bone(skeleton, "elbow_left");
    const int elbow_right = require_bone(skeleton, "elbow_right");
    const int knee_left = require_bone(skeleton, "knee_left");
    const int knee_right = require_bone(skeleton, "knee_right");
    const int shoulder_left = require_bone(skeleton, "shoulder_left");
    const int shoulder_right = require_bone(skeleton, "shoulder_right");
    const int hip_left = require_bone(skeleton, "hip_left");
    const int chest = require_bone(skeleton, "chest");

    add_rotation_keys(clip, elbow_left,
                      {{0.0f, bind_rotation(skeleton, elbow_left)},
                       {0.4f, rotated(skeleton, elbow_left, {1.0f, 0.0f, 0.0f}, 1.15f)},
                       {0.8f, rotated(skeleton, elbow_left, {1.0f, 0.0f, 0.0f}, 1.15f)},
                       {1.6f, bind_rotation(skeleton, elbow_left)}});
    add_rotation_keys(clip, elbow_right,
                      {{0.0f, bind_rotation(skeleton, elbow_right)},
                       {0.4f, rotated(skeleton, elbow_right, {1.0f, 0.0f, 0.0f}, 1.15f)},
                       {0.8f, rotated(skeleton, elbow_right, {1.0f, 0.0f, 0.0f}, 1.15f)},
                       {1.6f, bind_rotation(skeleton, elbow_right)}});
    add_rotation_keys(clip, knee_left,
                      {{0.0f, bind_rotation(skeleton, knee_left)},
                       {0.4f, bind_rotation(skeleton, knee_left)},
                       {0.8f, rotated(skeleton, knee_left, {1.0f, 0.0f, 0.0f}, 1.05f)},
                       {1.2f, rotated(skeleton, knee_left, {1.0f, 0.0f, 0.0f}, 1.05f)},
                       {1.6f, bind_rotation(skeleton, knee_left)}});
    add_rotation_keys(clip, knee_right,
                      {{0.0f, bind_rotation(skeleton, knee_right)},
                       {0.4f, bind_rotation(skeleton, knee_right)},
                       {0.8f, rotated(skeleton, knee_right, {1.0f, 0.0f, 0.0f}, 1.05f)},
                       {1.2f, rotated(skeleton, knee_right, {1.0f, 0.0f, 0.0f}, 1.05f)},
                       {1.6f, bind_rotation(skeleton, knee_right)}});
    add_rotation_keys(clip, shoulder_left,
                      {{0.0f, bind_rotation(skeleton, shoulder_left)},
                       {0.8f, bind_rotation(skeleton, shoulder_left)},
                       {1.2f, rotated(skeleton, shoulder_left, {0.0f, 0.0f, 1.0f}, 0.55f)},
                       {1.6f, bind_rotation(skeleton, shoulder_left)}});
    add_rotation_keys(clip, shoulder_right,
                      {{0.0f, bind_rotation(skeleton, shoulder_right)},
                       {0.8f, bind_rotation(skeleton, shoulder_right)},
                       {1.2f, rotated(skeleton, shoulder_right, {0.0f, 0.0f, 1.0f}, -0.55f)},
                       {1.6f, bind_rotation(skeleton, shoulder_right)}});
    add_rotation_keys(clip, hip_left,
                      {{0.0f, bind_rotation(skeleton, hip_left)},
                       {1.2f, rotated(skeleton, hip_left, {1.0f, 0.0f, 0.0f}, 0.55f)},
                       {1.6f, bind_rotation(skeleton, hip_left)}});
    add_rotation_keys(clip, chest,
                      {{0.0f, bind_rotation(skeleton, chest)},
                       {1.2f, rotated(skeleton, chest, {0.0f, 1.0f, 0.0f}, 0.28f)},
                       {1.6f, bind_rotation(skeleton, chest)}});
    return clip;
}

}  // namespace pcw

