#pragma once

#include "skeleton/skeleton.hpp"
#include "skeleton/transform.hpp"

#include <stdexcept>
#include <string>
#include <vector>

namespace pcw {

class AnimationError : public std::invalid_argument {
public:
    explicit AnimationError(const std::string& message) : std::invalid_argument(message) {}
};

enum class ChannelPath {
    Translation,
    Rotation,
    Scale,
};

struct Vec3Key {
    float time = 0.0f;
    Vec3 value;
};

struct QuatKey {
    float time = 0.0f;
    Quat value;
};

// One bone property over time. Bone indices match the skeleton and glTF joints.
struct AnimationChannel {
    int bone_index = -1;
    ChannelPath path = ChannelPath::Translation;
    std::vector<Vec3Key> vec3_keys;
    std::vector<QuatKey> rotation_keys;
};

struct AnimationClip {
    std::string name;
    float duration = 0.0f;
    bool looping = false;
    std::vector<AnimationChannel> channels;
};

struct PlaybackSettings {
    bool looping = false;
    float speed = 1.0f;
};

enum class PlaybackState {
    Stopped,
    Playing,
    Paused,
};

// Local transforms for every bone. Independent of the skeleton bind pose.
struct Pose {
    std::vector<Transform> local;
};

Pose make_bind_pose(const Skeleton& skeleton);

void validate_clip(const AnimationClip& clip, const Skeleton& skeleton);

// Evaluates a clip at `time`. Missing channels keep the bind-pose local transform.
// Time is clamped to [0, duration]; looping wrap is the player's responsibility.
Pose evaluate_clip(const AnimationClip& clip, const Skeleton& skeleton, float time);

Pose blend_poses(const Pose& from, const Pose& to, float weight);

// Computes posed global matrices from a pose without writing the skeleton.
std::vector<Mat4> pose_global_matrices(const Skeleton& skeleton, const Pose& pose);

Vec3 skin_posed_point(const Skeleton& skeleton, const std::vector<Mat4>& posed_globals, Vec3 point,
                      const SkinInfluence& influence);

class AnimationPlayer {
public:
    void set_skeleton(const Skeleton& skeleton);
    void set_clip(const AnimationClip& clip);
    void set_settings(const PlaybackSettings& settings);

    void play();
    void pause();
    void stop();
    void update(float delta_seconds);

    PlaybackState state() const { return state_; }
    float time() const { return time_; }
    bool completed() const { return completed_; }
    const PlaybackSettings& settings() const { return settings_; }
    Pose pose() const;

private:
    const Skeleton* skeleton_ = nullptr;
    const AnimationClip* clip_ = nullptr;
    PlaybackSettings settings_{};
    PlaybackState state_ = PlaybackState::Stopped;
    float time_ = 0.0f;
    bool completed_ = false;
};

}  // namespace pcw
