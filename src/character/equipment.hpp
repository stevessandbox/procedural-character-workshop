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
    float pommel_radius = 0.022f;
    float fuller_width = 0.010f;
    bool fuller = true;
};

struct SwordMaterialParams {
    std::string blade = "steel_weathered";
    std::string grip = "leather_dark";
    std::string guard = "gold_worn";
    std::string pommel = "gold_worn";
    std::string fitting = "gold_worn";
};

// Grip centre and handle axis in equipment local space. A weapon can carry more
// than one reference; the primary grip remains the attachment origin.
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

// Longer handle used by the two-handed sword definition. The one-handed sword
// keeps its original dimensions.
SwordParams make_two_handed_sword_params();

// Secondary handle reference toward the pommel, still on the same grip axis.
GripReference make_sword_secondary_grip(const SwordParams& params = {});

EquipmentItem make_sword_item(const std::string& attachment = "right_hand", const SwordParams& params = {});

// Multi-part arming sword with explicit blade, grip, guard, and pommel materials.
// Grip origin and axis stay the same as make_sword_grip.
std::vector<EquipmentPart> make_refined_sword_parts(const SwordParams& params = {},
                                                    const SwordMaterialParams& materials = {});
EquipmentItem make_refined_sword_item(const std::string& attachment = "right_hand", const SwordParams& params = {},
                                      const SwordMaterialParams& materials = {});

}  // namespace pcw
