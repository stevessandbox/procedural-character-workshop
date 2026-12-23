#pragma once

#include "geometry/mesh.hpp"
#include "humanoid/params.hpp"
#include "skeleton/transform.hpp"

#include <string>
#include <vector>

namespace pcw {

enum class BodySide {
    Left,
    Right,
};

struct HandParams {
    float width = 0.09f;
    float palm_length = 0.086f;
    float finger_length = 0.094f;
    float thickness = 0.04f;
    float finger_thickness = 0.016f;
};

struct FingerLayout {
    std::string name;
    Vec3 joints[4];
    float radius = 0.008f;
};

struct HandLayout {
    BodySide side = BodySide::Left;
    Vec3 wrist;
    Vec3 along;
    Vec3 across;
    Vec3 palm_normal;
    Vec3 palm_center;
    FingerLayout fingers[5];
};

HandParams hand_params_from_humanoid(const HumanoidParams& params);
void validate_hand_params(const HandParams& params);

HandLayout layout_hand(const HumanoidParams& body, const HandParams& hands, BodySide side);

// Combined palm, thumb, and four fingers. Left and right hands are mirrored.
Mesh make_hand_mesh(const HandLayout& layout, const HandParams& params, const std::string& name);

std::string finger_bone_name(BodySide side, int finger, int joint);
const std::vector<const char*>& hand_finger_names();

}  // namespace pcw
