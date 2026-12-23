#pragma once

#include "character/underlayers.hpp"
#include "humanoid/params.hpp"

#include <string>
#include <vector>

namespace pcw {

struct HairParams {
    bool enabled = false;
    float length = 0.030f;
    float volume = 0.012f;
    float shape = 0.58f;
    float hairline = 0.56f;
    std::string material = "hair";
};

void validate_hair_params(const HairParams& params);
HairParams make_default_hair_params();
std::vector<ClothingPiece> make_hair(const HumanoidParams& body, const HairParams& params = {});

}  // namespace pcw
