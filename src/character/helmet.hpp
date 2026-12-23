#pragma once

#include "character/attachments.hpp"
#include "geometry/mesh.hpp"
#include "humanoid/params.hpp"

#include <string>
#include <vector>

namespace pcw {

struct HelmetParams {
    float width = 0.22f;
    float height = 0.30f;
    float depth = 0.24f;
    float crown_roundness = 0.72f;
    float visor_width = 0.13f;
    float visor_height = 0.012f;
    float visor_y = -0.01f;
    float slit_stem = 0.028f;
    bool ridges = true;
    bool trim = true;
    int segments = 18;
    Vec3 seat_offset{0.0f, -0.08f, 0.0f};
    std::string shell_material = "steel_blackened";
    std::string ridge_material = "steel_weathered";
    std::string trim_material = "gold_worn";
};

void validate_helmet_params(const HelmetParams& params);
HelmetParams helmet_params_from_humanoid(const HumanoidParams& body);
std::vector<EquipmentPart> make_helmet_parts(const HelmetParams& params = {});
EquipmentItem make_helmet_item(const std::string& attachment = "head", const HelmetParams& params = {});

}  // namespace pcw
