#include "animation/animation.hpp"

#include "geometry/math.hpp"

#include <algorithm>
#include <cmath>

namespace pcw {
namespace {

void require_skeleton(const Skeleton* skeleton) {
    if (skeleton == nullptr || skeleton->bones.empty()) {
        throw AnimationError("animation player has no skeleton");
    }
}

float clamp_time(float time, float duration) {
    if (time < 0.0f) {
        return 0.0f;
    }
    if (time > duration) {
        return duration;
    }
    return time;
}

float wrap_time(float time, float duration) {
    if (duration <= 0.0f) {
        return 0.0f;
    }
    float wrapped = std::fmod(time, duration);
    if (wrapped < 0.0f) {
        wrapped += duration;
    }
    return wrapped;
}

template <typename Key>
void validate_key_times(const std::vector<Key>& keys, float duration, const char* label) {
    if (keys.empty()) {
        throw AnimationError(std::string(label) + " channel has no keyframes");
    }
    float previous = -1.0f;
    for (const Key& key : keys) {
        if (!is_finite(key.time) || key.time < 0.0f || key.time > duration + 1.0e-5f) {
            throw AnimationError(std::string(label) + " keyframe time is outside the clip duration");
        }
        if (key.time < previous) {
            throw AnimationError(std::string(label) + " keyframe times must be non-decreasing");
        }
        previous = key.time;
    }
}

Vec3 sample_vec3(const std::vector<Vec3Key>& keys, float time) {
    if (time <= keys.front().time) {
        return keys.front().value;
    }
    if (time >= keys.back().time) {
        return keys.back().value;
    }
    for (std::size_t i = 1; i < keys.size(); ++i) {
        if (time <= keys[i].time) {
            const float span = keys[i].time - keys[i - 1].time;
            const float t = span <= 0.0f ? 1.0f : (time - keys[i - 1].time) / span;
            return lerp(keys[i - 1].value, keys[i].value, t);
        }
    }
    return keys.back().value;
}

Quat sample_quat(const std::vector<QuatKey>& keys, float time) {
    if (time <= keys.front().time) {
        return quat_normalize(keys.front().value);
    }
    if (time >= keys.back().time) {
        return quat_normalize(keys.back().value);
    }
    for (std::size_t i = 1; i < keys.size(); ++i) {
        if (time <= keys[i].time) {
            const float span = keys[i].time - keys[i - 1].time;
            const float t = span <= 0.0f ? 1.0f : (time - keys[i - 1].time) / span;
            return quat_slerp(keys[i - 1].value, keys[i].value, t);
        }
    }
    return quat_normalize(keys.back().value);
}

}  // namespace

Pose make_bind_pose(const Skeleton& skeleton) {
    Pose pose;
    pose.local.reserve(skeleton.bones.size());
    for (const Bone& bone : skeleton.bones) {
        pose.local.push_back(bone.local);
    }
    return pose;
}

void validate_clip(const AnimationClip& clip, const Skeleton& skeleton) {
    if (clip.name.empty()) {
        throw AnimationError("animation clip has an empty name");
    }
    if (!is_finite(clip.duration) || clip.duration <= 0.0f) {
        throw AnimationError("animation clip duration must be greater than zero");
    }
    if (skeleton.bones.empty()) {
        throw AnimationError("cannot validate a clip against an empty skeleton");
    }
    for (const AnimationChannel& channel : clip.channels) {
        if (channel.bone_index < 0 || channel.bone_index >= static_cast<int>(skeleton.bones.size())) {
            throw AnimationError("animation channel targets a missing bone");
        }
        if (channel.path == ChannelPath::Rotation) {
            validate_key_times(channel.rotation_keys, clip.duration, "rotation");
            for (const QuatKey& key : channel.rotation_keys) {
                if (!is_finite(key.value.x) || !is_finite(key.value.y) || !is_finite(key.value.z) ||
                    !is_finite(key.value.w)) {
                    throw AnimationError("rotation keyframe is non-finite");
                }
            }
        } else {
            validate_key_times(channel.vec3_keys, clip.duration, "vector");
            for (const Vec3Key& key : channel.vec3_keys) {
                if (!is_finite(key.value)) {
                    throw AnimationError("vector keyframe is non-finite");
                }
            }
        }
    }
}

Pose evaluate_clip(const AnimationClip& clip, const Skeleton& skeleton, float time) {
    validate_clip(clip, skeleton);
    Pose pose = make_bind_pose(skeleton);
    const float sample_time = clamp_time(time, clip.duration);
    for (const AnimationChannel& channel : clip.channels) {
        Transform& local = pose.local[static_cast<std::size_t>(channel.bone_index)];
        if (channel.path == ChannelPath::Translation) {
            local.translation = sample_vec3(channel.vec3_keys, sample_time);
        } else if (channel.path == ChannelPath::Scale) {
            local.scale = sample_vec3(channel.vec3_keys, sample_time);
        } else {
            local.rotation = sample_quat(channel.rotation_keys, sample_time);
        }
    }
    return pose;
}

Pose blend_poses(const Pose& from, const Pose& to, float weight) {
    if (from.local.size() != to.local.size()) {
        throw AnimationError("cannot blend poses with different bone counts");
    }
    const float t = weight < 0.0f ? 0.0f : (weight > 1.0f ? 1.0f : weight);
    Pose pose;
    pose.local.resize(from.local.size());
    for (std::size_t i = 0; i < from.local.size(); ++i) {
        pose.local[i].translation = lerp(from.local[i].translation, to.local[i].translation, t);
        pose.local[i].rotation = quat_slerp(from.local[i].rotation, to.local[i].rotation, t);
        pose.local[i].scale = lerp(from.local[i].scale, to.local[i].scale, t);
    }
    return pose;
}

std::vector<Mat4> pose_global_matrices(const Skeleton& skeleton, const Pose& pose) {
    if (pose.local.size() != skeleton.bones.size()) {
        throw AnimationError("pose bone count does not match the skeleton");
    }
    std::vector<Mat4> globals(skeleton.bones.size());
    for (std::size_t i = 0; i < skeleton.bones.size(); ++i) {
        const Bone& bone = skeleton.bones[i];
        if (bone.parent >= static_cast<int>(i)) {
            throw AnimationError("skeleton parents must appear before children");
        }
        const Mat4 local = mat4_from_trs(pose.local[i]);
        globals[i] = bone.parent < 0 ? local : mat4_multiply(globals[static_cast<std::size_t>(bone.parent)], local);
    }
    return globals;
}

Vec3 skin_posed_point(const Skeleton& skeleton, const std::vector<Mat4>& posed_globals, Vec3 point,
                      const SkinInfluence& influence) {
    if (posed_globals.size() != skeleton.bones.size()) {
        throw AnimationError("posed globals do not match the skeleton");
    }
    Vec3 result{};
    float weight_sum = 0.0f;
    for (int i = 0; i < 4; ++i) {
        const float weight = influence.weights[i];
        if (weight == 0.0f) {
            continue;
        }
        if (influence.joints[i] >= skeleton.bones.size()) {
            throw AnimationError("skin influence refers to a missing bone");
        }
        const Mat4 joint =
            mat4_multiply(posed_globals[influence.joints[i]], skeleton.bones[influence.joints[i]].inverse_bind);
        result = result + mat4_transform_point(joint, point) * weight;
        weight_sum += weight;
    }
    if (weight_sum <= 0.0f) {
        throw AnimationError("skin influence has no positive weight");
    }
    return result * (1.0f / weight_sum);
}

void AnimationPlayer::set_skeleton(const Skeleton& skeleton) {
    skeleton_ = &skeleton;
}

void AnimationPlayer::set_clip(const AnimationClip& clip) {
    clip_ = &clip;
    settings_.looping = clip.looping;
    time_ = 0.0f;
    completed_ = false;
    state_ = PlaybackState::Stopped;
}

void AnimationPlayer::set_settings(const PlaybackSettings& settings) {
    if (!is_finite(settings.speed)) {
        throw AnimationError("playback speed must be finite");
    }
    settings_ = settings;
}

void AnimationPlayer::play() {
    require_skeleton(skeleton_);
    if (clip_ == nullptr) {
        throw AnimationError("animation player has no clip");
    }
    validate_clip(*clip_, *skeleton_);
    if (completed_ && !settings_.looping) {
        time_ = 0.0f;
        completed_ = false;
    }
    state_ = PlaybackState::Playing;
}

void AnimationPlayer::pause() {
    if (state_ == PlaybackState::Playing) {
        state_ = PlaybackState::Paused;
    }
}

void AnimationPlayer::stop() {
    state_ = PlaybackState::Stopped;
    time_ = 0.0f;
    completed_ = false;
}

void AnimationPlayer::update(float delta_seconds) {
    if (state_ != PlaybackState::Playing || clip_ == nullptr) {
        return;
    }
    if (!is_finite(delta_seconds)) {
        throw AnimationError("playback delta must be finite");
    }
    time_ += delta_seconds * settings_.speed;
    if (settings_.looping) {
        time_ = wrap_time(time_, clip_->duration);
        completed_ = false;
        return;
    }
    if (settings_.speed >= 0.0f && time_ >= clip_->duration) {
        time_ = clip_->duration;
        completed_ = true;
        state_ = PlaybackState::Stopped;
    } else if (settings_.speed < 0.0f && time_ <= 0.0f) {
        time_ = 0.0f;
        completed_ = true;
        state_ = PlaybackState::Stopped;
    }
}

Pose AnimationPlayer::pose() const {
    require_skeleton(skeleton_);
    if (clip_ == nullptr) {
        return make_bind_pose(*skeleton_);
    }
    if (state_ == PlaybackState::Stopped && !completed_) {
        return make_bind_pose(*skeleton_);
    }
    return evaluate_clip(*clip_, *skeleton_, time_);
}

}  // namespace pcw
