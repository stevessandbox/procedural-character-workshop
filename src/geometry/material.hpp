#pragma once

#include "geometry/math.hpp"

#include <string>

namespace pcw {

// Minimal physically based material used by Stage 1 export.
// Colours are linear RGB in the range [0, 1].
struct Material {
    std::string name = "default";
    Vec3 base_color{0.8f, 0.8f, 0.8f};
    float metallic = 0.0f;
    float roughness = 0.6f;
    float alpha = 1.0f;
};

}  // namespace pcw
