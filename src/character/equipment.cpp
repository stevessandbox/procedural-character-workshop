#include "character/equipment.hpp"

#include "character/mesh_ops.hpp"
#include "geometry/primitives.hpp"
#include "geometry/validate.hpp"

#include <stdexcept>

namespace pcw {

Mesh make_sword_mesh(const SwordParams& params) {
    if (params.blade_length <= 0.0f || params.grip_length <= 0.0f || params.grip_radius <= 0.0f) {
        throw std::invalid_argument("sword dimensions must be greater than zero");
    }

    Mesh sword;
    sword.name = "sword";

    CylinderParams grip;
    grip.radius = params.grip_radius;
    grip.height = params.grip_length;
    grip.segments = 10;
    grip.center = {0.0f, 0.0f, 0.0f};
    append_mesh(sword, make_cylinder(grip));

    CubeParams guard;
    guard.size = {params.guard_width, 0.016f, 0.028f};
    guard.center = {0.0f, params.grip_length * 0.5f + 0.01f, 0.0f};
    append_mesh(sword, make_cube(guard));

    CubeParams blade;
    blade.size = {params.blade_width, params.blade_length, params.blade_thickness};
    blade.center = {0.0f, params.grip_length * 0.5f + 0.02f + params.blade_length * 0.5f, 0.0f};
    append_mesh(sword, make_cube(blade));

    Mesh checked = sword;
    Model model;
    model.meshes.push_back(checked);
    model.materials.push_back(Material{});
    const ValidationReport report = validate_model(model);
    if (!report.ok()) {
        throw std::runtime_error("generated sword failed mesh validation: " + report.summary());
    }
    return sword;
}

GripReference make_sword_grip(const SwordParams& params) {
    GripReference grip;
    grip.local_position = {0.0f, 0.0f, 0.0f};
    grip.local_axis = {0.0f, 1.0f, 0.0f};
    grip.radius = params.grip_radius;
    grip.length = params.grip_length;
    return grip;
}

SwordParams make_two_handed_sword_params() {
    SwordParams params;
    params.blade_length = 0.80f;
    params.grip_length = 0.24f;
    params.grip_radius = 0.015f;
    params.guard_width = 0.14f;
    return params;
}

GripReference make_sword_secondary_grip(const SwordParams& params) {
    GripReference grip = make_sword_grip(params);
    // Place the off-hand toward the pommel, still on the handle.
    grip.local_position = {0.0f, -params.grip_length * 0.38f, 0.0f};
    return grip;
}

EquipmentItem make_sword_item(const std::string& attachment, const SwordParams& params) {
    EquipmentItem item;
    item.name = "sword";
    item.attachment = attachment;
    item.mesh = make_sword_mesh(params);
    item.material = "metal";
    return item;
}

}  // namespace pcw
