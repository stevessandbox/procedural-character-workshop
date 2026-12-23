#pragma once

#include "geometry/mesh.hpp"
#include "humanoid/params.hpp"

#include <string>
#include <vector>

namespace pcw {

struct ClothingPiece {
    std::string name;
    Mesh mesh;
    std::string material;
    std::string bone;
    bool rigid = false;
};

// Fitted underlayers for use beneath plate. Flags default off so existing
// clothing loadouts stay unchanged.
struct UnderlayerParams {
    bool gambeson = false;
    bool collar = false;
    bool sleeves = false;
    bool hose = false;
    bool belt = false;
    float padding = 0.016f;
    float clearance = 0.008f;
    std::string cloth_material = "cloth_dark";
    std::string belt_material = "leather_dark";
};

void validate_underlayer_params(const UnderlayerParams& params);
UnderlayerParams make_full_underlayer_params();
bool underlayers_enabled(const UnderlayerParams& params);
std::vector<ClothingPiece> make_underlayers(const HumanoidParams& body, const UnderlayerParams& params = {});

}  // namespace pcw
