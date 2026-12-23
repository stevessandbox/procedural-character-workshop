#pragma once

#include "geometry/math.hpp"

#include <stdexcept>
#include <string>
#include <vector>

namespace pcw {

// Absolute dimensions are metres. `height` is the standing crown height above
// the ground plane. It must agree with the stacked body lengths; see
// docs/ARCHITECTURE.md for the layout formula and the accepted tolerance.
struct HumanoidParams {
    float height = 1.838f;

    float head_height = 0.23f;
    float head_width = 0.18f;
    float head_depth = 0.20f;

    float neck_length = 0.09f;
    float neck_radius = 0.055f;

    float shoulder_width = 0.44f;
    float chest_width = 0.34f;
    float chest_depth = 0.22f;
    float waist_width = 0.28f;
    float waist_depth = 0.18f;
    float torso_length = 0.50f;

    float pelvis_width = 0.34f;
    float pelvis_height = 0.20f;
    float pelvis_depth = 0.20f;

    float upper_arm_length = 0.30f;
    float lower_arm_length = 0.26f;
    float arm_radius = 0.045f;

    float hand_length = 0.18f;
    float hand_width = 0.09f;
    float hand_thickness = 0.04f;

    float upper_leg_length = 0.476f;
    float lower_leg_length = 0.43f;
    float leg_radius = 0.07f;

    float foot_length = 0.26f;
    float foot_width = 0.10f;
    float foot_height = 0.08f;

    // Degrees below the horizontal. The neutral A-pose uses 20 degrees.
    float arm_drop_degrees = 20.0f;
};

inline constexpr float kHumanoidHeightTolerance = 0.03f;

class HumanoidError : public std::invalid_argument {
public:
    explicit HumanoidError(const std::string& message) : std::invalid_argument(message) {}
};

// Joint positions produced by the layout pass. The character faces +Z.
// The character's right side is -X.
struct HumanoidLayout {
    float sole_y = 0.0f;
    float crown_y = 0.0f;

    Vec3 head_center;
    Vec3 neck_center;
    Vec3 torso_center;
    Vec3 pelvis_center;

    Vec3 shoulder_right;
    Vec3 shoulder_left;
    Vec3 elbow_right;
    Vec3 elbow_left;
    Vec3 wrist_right;
    Vec3 wrist_left;

    Vec3 hip_right;
    Vec3 hip_left;
    Vec3 knee_right;
    Vec3 knee_left;
    Vec3 ankle_right;
    Vec3 ankle_left;
    Vec3 foot_right;
    Vec3 foot_left;
};

const std::vector<const char*>& humanoid_part_names();

// Checks dimensions and fit rules, but not the height agreement.
void validate_humanoid_dimensions(const HumanoidParams& params);

// Requires dimension checks and a crown height within kHumanoidHeightTolerance.
void validate_humanoid_params(const HumanoidParams& params);

HumanoidLayout layout_humanoid(const HumanoidParams& params);
float humanoid_crown_height(const HumanoidParams& params);

}  // namespace pcw
