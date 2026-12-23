#pragma once

#include "character/attachments.hpp"
#include "geometry/mesh.hpp"

namespace pcw {

struct SwordParams {
    float blade_length = 0.72f;
    float blade_width = 0.035f;
    float blade_thickness = 0.008f;
    float grip_length = 0.12f;
    float grip_radius = 0.014f;
    float guard_width = 0.12f;
};

// Sword mesh in attachment local space. The grip centre is the origin and the
// blade extends along local +Y, matching the hand-bone axis.
Mesh make_sword_mesh(const SwordParams& params = {});

EquipmentItem make_sword_item(const std::string& attachment = "right_hand", const SwordParams& params = {});

}  // namespace pcw
