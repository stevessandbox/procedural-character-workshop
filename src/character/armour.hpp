#pragma once

#include "geometry/mesh.hpp"
#include "humanoid/params.hpp"

namespace pcw {

struct ArmourParams {
    bool helmet = false;
    bool chest = false;
    bool shoulders = false;
    bool forearm_guards = false;
    bool leg_guards = false;
    float thickness = 0.018f;
    float helmet_scale = 1.08f;
    float pauldron_radius = 0.075f;
};

// Modular armour pieces are independent meshes generated from body proportions.
Model make_armour(const HumanoidParams& body, const ArmourParams& armour = {});

}  // namespace pcw
