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

// Grip centre and handle axis in equipment local space. Two-handed weapons can
// add a second reference later without changing this primary grip.
struct GripReference {
    Vec3 local_position;
    Vec3 local_axis{0.0f, 1.0f, 0.0f};
    float radius = 0.014f;
    float length = 0.12f;
};

// Sword mesh in attachment local space. The grip centre is the origin and the
// blade extends along local +Y, matching the hand-bone axis.
Mesh make_sword_mesh(const SwordParams& params = {});

GripReference make_sword_grip(const SwordParams& params = {});

EquipmentItem make_sword_item(const std::string& attachment = "right_hand", const SwordParams& params = {});

}  // namespace pcw
