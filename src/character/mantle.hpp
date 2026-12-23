#pragma once

#include "character/underlayers.hpp"
#include "humanoid/hands.hpp"
#include "humanoid/params.hpp"

#include <string>
#include <vector>

namespace pcw {

struct MantleParams {
    bool enabled = false;
    BodySide attachment_side = BodySide::Left;
    float length = 0.74f;
    float width = 0.60f;
    float thickness = 0.018f;
    float drape_bias = 0.12f;
    float clearance = 0.034f;
    float open_degrees = 126.0f;
    bool trim = true;
    bool clasps = true;
    std::string cloth_material = "cloth_dark";
    std::string trim_material = "gold_worn";
    std::string clasp_material = "gold_worn";
};

void validate_mantle_params(const MantleParams& params);
MantleParams make_default_mantle_params();

// Bind-pose mantle cloth, optional hem trim, and shoulder clasps. The cloth is
// one skinned mesh so later mantle bones or articulated folds can be added
// without changing this generator.
std::vector<ClothingPiece> make_mantle(const HumanoidParams& body, const MantleParams& params = {});

}  // namespace pcw
