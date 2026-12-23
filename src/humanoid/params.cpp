#include "humanoid/params.hpp"

#include "geometry/conventions.hpp"

#include <algorithm>
#include <cmath>

namespace pcw {
namespace {

void require_positive(float value, const char* name) {
    if (!is_finite(value) || value <= 0.0f) {
        throw HumanoidError(std::string(name) + " must be a finite value greater than zero");
    }
}

float ankle_y(const HumanoidParams& params) {
    return params.foot_height * 0.55f;
}

float hip_y(const HumanoidParams& params) {
    return ankle_y(params) + params.lower_leg_length + params.upper_leg_length;
}

float pelvis_top(const HumanoidParams& params) {
    const float pelvis_center_y = hip_y(params) + params.pelvis_height * 0.12f;
    return pelvis_center_y + params.pelvis_height * 0.5f;
}

float torso_top(const HumanoidParams& params) {
    const float overlap = std::min(params.pelvis_height * 0.18f, params.torso_length * 0.08f);
    return pelvis_top(params) - overlap + params.torso_length;
}

float neck_top(const HumanoidParams& params) {
    const float overlap = std::min(params.torso_length * 0.02f, params.neck_length * 0.10f);
    return torso_top(params) - overlap + params.neck_length;
}

float hip_half(const HumanoidParams& params) {
    return params.pelvis_width * 0.32f;
}

float ankle_half(const HumanoidParams& params) {
    return std::max(hip_half(params), params.shoulder_width * 0.42f);
}

Vec3 arm_direction(float side_sign, float drop_degrees) {
    const float drop = drop_degrees * conventions::kPi / 180.0f;
    return normalize({side_sign * std::cos(drop), -std::sin(drop), 0.0f});
}

}  // namespace

const std::vector<const char*>& humanoid_part_names() {
    static const std::vector<const char*> names = {
        "head",
        "neck",
        "torso",
        "pelvis",
        "upper_arm_right",
        "upper_arm_left",
        "forearm_right",
        "forearm_left",
        "hand_right",
        "hand_left",
        "thigh_right",
        "thigh_left",
        "shin_right",
        "shin_left",
        "foot_right",
        "foot_left",
    };
    return names;
}

void validate_humanoid_dimensions(const HumanoidParams& params) {
    require_positive(params.height, "height");
    require_positive(params.head_height, "head_height");
    require_positive(params.head_width, "head_width");
    require_positive(params.head_depth, "head_depth");
    require_positive(params.neck_length, "neck_length");
    require_positive(params.neck_radius, "neck_radius");
    require_positive(params.shoulder_width, "shoulder_width");
    require_positive(params.chest_width, "chest_width");
    require_positive(params.chest_depth, "chest_depth");
    require_positive(params.waist_width, "waist_width");
    require_positive(params.waist_depth, "waist_depth");
    require_positive(params.torso_length, "torso_length");
    require_positive(params.pelvis_width, "pelvis_width");
    require_positive(params.pelvis_height, "pelvis_height");
    require_positive(params.pelvis_depth, "pelvis_depth");
    require_positive(params.upper_arm_length, "upper_arm_length");
    require_positive(params.lower_arm_length, "lower_arm_length");
    require_positive(params.arm_radius, "arm_radius");
    require_positive(params.hand_length, "hand_length");
    require_positive(params.hand_width, "hand_width");
    require_positive(params.hand_thickness, "hand_thickness");
    require_positive(params.upper_leg_length, "upper_leg_length");
    require_positive(params.lower_leg_length, "lower_leg_length");
    require_positive(params.leg_radius, "leg_radius");
    require_positive(params.foot_length, "foot_length");
    require_positive(params.foot_width, "foot_width");
    require_positive(params.foot_height, "foot_height");

    if (!is_finite(params.arm_drop_degrees) || params.arm_drop_degrees < 8.0f ||
        params.arm_drop_degrees > 40.0f) {
        throw HumanoidError("arm_drop_degrees must be between 8 and 40 for the neutral A-pose");
    }
    if (params.shoulder_width < params.chest_width) {
        throw HumanoidError("shoulder_width must be at least chest_width so the arms attach outside the chest");
    }
    if (params.waist_width > params.shoulder_width * 1.35f) {
        throw HumanoidError("waist_width is too wide for the shoulders and would intersect the arms");
    }
    if (params.pelvis_width > params.shoulder_width * 1.25f) {
        throw HumanoidError("pelvis_width is too wide relative to shoulder_width");
    }
    if (params.neck_radius * 2.0f > params.head_width) {
        throw HumanoidError("neck is wider than the head");
    }
    if (params.neck_radius * 2.0f > params.chest_width) {
        throw HumanoidError("neck is wider than the chest");
    }
    if (params.head_height < params.head_width * 0.6f || params.head_height > params.head_width * 2.4f) {
        throw HumanoidError("head proportions are outside the supported stylised range");
    }
    if (params.upper_arm_length < params.arm_radius * 1.5f ||
        params.lower_arm_length < params.arm_radius * 1.5f) {
        throw HumanoidError("arm segments are too short for the arm thickness");
    }
    if (params.upper_leg_length < params.leg_radius * 1.5f ||
        params.lower_leg_length < params.leg_radius * 1.5f) {
        throw HumanoidError("leg segments are too short for the leg thickness");
    }
    if (params.arm_radius < params.chest_width * 0.06f) {
        throw HumanoidError("arm_radius is too small for the arms to read as joined to the torso");
    }
    if (params.leg_radius < params.pelvis_width * 0.08f) {
        throw HumanoidError("leg_radius is too small for the legs to read as joined to the pelvis");
    }
    if (params.leg_radius * 2.15f > hip_half(params) * 2.0f) {
        throw HumanoidError("leg thickness is too large for the pelvis and would intersect the opposite leg");
    }
    if (params.foot_width < params.leg_radius * 1.25f) {
        throw HumanoidError("foot_width is too narrow for the ankle");
    }
    if (params.foot_length < params.foot_width) {
        throw HumanoidError("foot_length must be at least foot_width so the foot can point forward");
    }
    if (params.hand_thickness >= params.hand_width) {
        throw HumanoidError("hand_thickness must be smaller than hand_width");
    }
    if (params.hand_length < params.hand_width * 0.8f) {
        throw HumanoidError("hand_length is too short for the hand width");
    }
}

float humanoid_crown_height(const HumanoidParams& params) {
    validate_humanoid_dimensions(params);
    const float head_overlap = std::min(params.head_height * 0.06f, params.neck_length * 0.12f);
    return neck_top(params) - head_overlap + params.head_height;
}

void validate_humanoid_params(const HumanoidParams& params) {
    const float crown = humanoid_crown_height(params);
    if (std::fabs(crown - params.height) > kHumanoidHeightTolerance) {
        throw HumanoidError("height does not match the stacked body lengths within the allowed tolerance");
    }
}

HumanoidLayout layout_humanoid(const HumanoidParams& params) {
    validate_humanoid_params(params);

    HumanoidLayout layout;
    layout.sole_y = 0.0f;
    layout.crown_y = humanoid_crown_height(params);

    const float hip = hip_y(params);
    const float knee = ankle_y(params) + params.lower_leg_length;
    const float ankle = ankle_y(params);
    const float pelvis_center_y = hip + params.pelvis_height * 0.12f;
    const float torso_overlap = std::min(params.pelvis_height * 0.18f, params.torso_length * 0.08f);
    const float torso_bottom = pelvis_top(params) - torso_overlap;
    const float torso_center_y = torso_bottom + params.torso_length * 0.5f;
    const float neck_overlap = std::min(params.torso_length * 0.02f, params.neck_length * 0.10f);
    const float neck_bottom = torso_top(params) - neck_overlap;
    const float neck_center_y = neck_bottom + params.neck_length * 0.5f;
    const float head_overlap = std::min(params.head_height * 0.06f, params.neck_length * 0.12f);
    const float head_center_y = neck_top(params) - head_overlap + params.head_height * 0.5f;
    const float shoulder_y = torso_top(params) - params.torso_length * 0.06f;
    const float hip_x = hip_half(params);
    const float ankle_x = ankle_half(params);

    layout.head_center = {0.0f, head_center_y, 0.0f};
    layout.neck_center = {0.0f, neck_center_y, 0.0f};
    layout.torso_center = {0.0f, torso_center_y, 0.0f};
    layout.pelvis_center = {0.0f, pelvis_center_y, 0.0f};

    layout.shoulder_right = {-params.shoulder_width * 0.5f, shoulder_y, 0.0f};
    layout.shoulder_left = {params.shoulder_width * 0.5f, shoulder_y, 0.0f};

    const Vec3 right_dir = arm_direction(-1.0f, params.arm_drop_degrees);
    const Vec3 left_dir = arm_direction(1.0f, params.arm_drop_degrees);
    layout.elbow_right = layout.shoulder_right + right_dir * params.upper_arm_length;
    layout.elbow_left = layout.shoulder_left + left_dir * params.upper_arm_length;
    layout.wrist_right = layout.elbow_right + right_dir * params.lower_arm_length;
    layout.wrist_left = layout.elbow_left + left_dir * params.lower_arm_length;

    layout.hip_right = {-hip_x, hip, 0.0f};
    layout.hip_left = {hip_x, hip, 0.0f};
    layout.knee_right = {-ankle_x * 0.5f - hip_x * 0.5f, knee, 0.0f};
    layout.knee_left = {ankle_x * 0.5f + hip_x * 0.5f, knee, 0.0f};
    layout.ankle_right = {-ankle_x, ankle, 0.0f};
    layout.ankle_left = {ankle_x, ankle, 0.0f};

    const float foot_z = params.foot_length * 0.18f;
    layout.foot_right = {-ankle_x, params.foot_height * 0.5f, foot_z};
    layout.foot_left = {ankle_x, params.foot_height * 0.5f, foot_z};
    return layout;
}

}  // namespace pcw
