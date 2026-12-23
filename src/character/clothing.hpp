#pragma once

#include "geometry/mesh.hpp"
#include "humanoid/hands.hpp"
#include "humanoid/params.hpp"

namespace pcw {

struct ClothingParams {
    bool tunic = true;
    bool trousers = true;
    bool boots = true;
    bool gloves = true;
    bool belt = true;
    float cloth_offset = 0.012f;
    float boot_height = 0.16f;
};

// Garments are generated from body proportions and remain separate meshes.
// They follow the character through the same skeleton skinning as the body.
Model make_clothing(const HumanoidParams& body, const HandParams& hands, const ClothingParams& clothing = {});

}  // namespace pcw
