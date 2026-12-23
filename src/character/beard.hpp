#pragma once

#include "character/underlayers.hpp"
#include "humanoid/params.hpp"

#include <string>
#include <vector>

namespace pcw {

struct BeardParams {
    bool enabled = false;
    float length = 0.024f;
    float width = 0.80f;
    float fullness = 0.013f;
    float shape = 0.52f;
    std::string material = "beard";
};

void validate_beard_params(const BeardParams& params);
BeardParams make_default_beard_params();
std::vector<ClothingPiece> make_beard(const HumanoidParams& body, const BeardParams& params = {});

}  // namespace pcw
