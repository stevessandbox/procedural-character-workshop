#pragma once

#include "geometry/mesh.hpp"
#include "humanoid/hands.hpp"
#include "humanoid/params.hpp"

#include <string>
#include <vector>

namespace pcw {

struct PlateSideAdjust {
    float scale = 1.0f;
    Vec3 offset{};
};

// Reusable layered plate kit. Flags default off so existing loadouts stay unchanged.
struct PlateArmourParams {
    bool gorget = false;
    bool breastplate = false;
    bool backplate = false;
    bool faulds = false;
    bool pauldrons = false;
    bool rerebraces = false;
    bool couters = false;
    bool vambraces = false;
    bool gauntlets = false;
    bool cuisses = false;
    bool poleyns = false;
    bool greaves = false;
    bool sabatons = false;
    bool trim = false;
    float thickness = 0.012f;
    float clearance = 0.010f;
    float curvature = 1.0f;
    int fauld_count = 3;
    int pauldron_lames = 3;
    int sabaton_lames = 3;
    PlateSideAdjust left;
    PlateSideAdjust right;
    std::string steel_material = "steel_blackened";
    std::string detail_material = "steel_weathered";
    std::string trim_material = "gold_worn";
};

struct PlateArmourPiece {
    std::string name;
    Mesh mesh;
    std::string material;
    std::string bone;
    bool rigid = true;
};

void validate_plate_armour_params(const PlateArmourParams& params);
PlateArmourParams make_full_plate_armour_params();
bool plate_armour_enabled(const PlateArmourParams& params);
std::vector<PlateArmourPiece> make_plate_armour(const HumanoidParams& body, const HandParams& hands,
                                                const PlateArmourParams& params = {});

}  // namespace pcw
