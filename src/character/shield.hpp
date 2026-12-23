#pragma once

#include "character/attachments.hpp"
#include "geometry/mesh.hpp"

#include <string>
#include <vector>

namespace pcw {

struct ShieldParams {
    float diameter = 0.62f;
    float depth = 0.072f;
    float rim_thickness = 0.016f;
    float boss_radius = 0.058f;
    float boss_height = 0.030f;
    bool radial_details = false;
    bool concentric_details = false;
    int segments = 24;
    std::string face_material = "steel_blackened";
    std::string rim_material = "gold_worn";
    std::string boss_material = "gold_worn";
    std::string detail_material = "steel_weathered";
};

void validate_shield_params(const ShieldParams& params);
std::vector<EquipmentPart> make_shield_parts(const ShieldParams& params = {});
EquipmentItem make_shield_item(const std::string& attachment = "left_forearm", const ShieldParams& params = {});

}  // namespace pcw
