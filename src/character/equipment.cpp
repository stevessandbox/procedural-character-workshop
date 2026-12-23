#include "character/equipment.hpp"

#include "character/hard_surface.hpp"
#include "character/mesh_ops.hpp"
#include "geometry/primitives.hpp"

#include <stdexcept>

namespace pcw {
namespace {

void require_sword_params(const SwordParams& params) {
    if (params.blade_length <= 0.0f || params.grip_length <= 0.0f || params.grip_radius <= 0.0f ||
        params.pommel_radius <= 0.0f) {
        throw std::invalid_argument("sword dimensions must be greater than zero");
    }
}

Mesh make_grip_mesh(const SwordParams& params) {
    CylinderParams grip;
    grip.name = "sword_grip";
    grip.radius = params.grip_radius;
    grip.height = params.grip_length;
    grip.segments = 10;
    grip.center = {0.0f, 0.0f, 0.0f};
    return make_cylinder(grip);
}

Mesh make_guard_mesh(const SwordParams& params) {
    Mesh guard;
    guard.name = "sword_guard";
    CubeParams bar;
    bar.size = {params.guard_width, 0.016f, 0.028f};
    bar.center = {0.0f, params.grip_length * 0.5f + 0.01f, 0.0f};
    append_mesh(guard, make_cube(bar));
    CubeParams tip;
    tip.size = {0.018f, 0.028f, 0.022f};
    tip.center = {params.guard_width * 0.5f - 0.006f, params.grip_length * 0.5f + 0.004f, 0.0f};
    append_mesh(guard, make_cube(tip));
    tip.center.x = -tip.center.x;
    append_mesh(guard, make_cube(tip));
    return guard;
}

Mesh make_blade_mesh(const SwordParams& params) {
    Mesh blade;
    blade.name = "sword_blade";
    CubeParams body;
    body.size = {params.blade_width, params.blade_length, params.blade_thickness};
    body.center = {0.0f, params.grip_length * 0.5f + 0.02f + params.blade_length * 0.5f, 0.0f};
    append_mesh(blade, make_cube(body));
    if (params.fuller && params.fuller_width > 0.0f && params.fuller_width < params.blade_width) {
        CubeParams fuller;
        fuller.size = {params.fuller_width, params.blade_length * 0.72f, params.blade_thickness * 0.45f};
        fuller.center = {0.0f, body.center.y - params.blade_length * 0.04f, params.blade_thickness * 0.28f};
        append_mesh(blade, make_cube(fuller));
        fuller.center.z = -fuller.center.z;
        append_mesh(blade, make_cube(fuller));
    }
    CubeParams tip;
    tip.size = {params.blade_width * 0.45f, 0.028f, params.blade_thickness};
    tip.center = {0.0f, body.center.y + params.blade_length * 0.5f + 0.01f, 0.0f};
    append_mesh(blade, make_cube(tip));
    return blade;
}

Mesh make_pommel_mesh(const SwordParams& params) {
    UvSphereParams pommel;
    pommel.name = "sword_pommel";
    pommel.radius = params.pommel_radius;
    pommel.segments = 12;
    pommel.rings = 8;
    pommel.center = {0.0f, -params.grip_length * 0.5f - params.pommel_radius * 0.55f, 0.0f};
    return make_uv_sphere(pommel);
}

Mesh make_fitting_mesh(const SwordParams& params) {
    Mesh fittings;
    fittings.name = "sword_fitting";
    CylinderParams ring;
    ring.radius = params.grip_radius * 1.18f;
    ring.height = 0.008f;
    ring.segments = 10;
    ring.center = {0.0f, params.grip_length * 0.5f - 0.006f, 0.0f};
    append_mesh(fittings, make_cylinder(ring));
    ring.center.y = -params.grip_length * 0.5f + 0.006f;
    append_mesh(fittings, make_cylinder(ring));
    return fittings;
}

EquipmentPart make_part(const std::string& name, Mesh mesh, const std::string& material) {
    mesh.name = name;
    validate_generated_mesh(mesh, name);
    EquipmentPart part;
    part.name = name;
    part.mesh = std::move(mesh);
    part.material = material;
    return part;
}

}  // namespace

Mesh make_sword_mesh(const SwordParams& params) {
    require_sword_params(params);

    Mesh sword;
    sword.name = "sword";
    append_mesh(sword, make_grip_mesh(params));
    append_mesh(sword, make_guard_mesh(params));
    append_mesh(sword, make_blade_mesh(params));
    append_mesh(sword, make_pommel_mesh(params));
    append_mesh(sword, make_fitting_mesh(params));

    validate_generated_mesh(sword, "generated sword");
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
    params.pommel_radius = 0.024f;
    return params;
}

GripReference make_sword_secondary_grip(const SwordParams& params) {
    GripReference grip = make_sword_grip(params);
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

std::vector<EquipmentPart> make_refined_sword_parts(const SwordParams& params, const SwordMaterialParams& materials) {
    require_sword_params(params);
    if (materials.blade.empty() || materials.grip.empty() || materials.guard.empty() || materials.pommel.empty() ||
        materials.fitting.empty()) {
        throw std::invalid_argument("refined sword materials must be named");
    }

    std::vector<EquipmentPart> parts;
    parts.push_back(make_part("sword", make_blade_mesh(params), materials.blade));
    parts.push_back(make_part("sword_grip", make_grip_mesh(params), materials.grip));
    parts.push_back(make_part("sword_guard", make_guard_mesh(params), materials.guard));
    parts.push_back(make_part("sword_pommel", make_pommel_mesh(params), materials.pommel));
    parts.push_back(make_part("sword_fitting", make_fitting_mesh(params), materials.fitting));
    return parts;
}

EquipmentItem make_refined_sword_item(const std::string& attachment, const SwordParams& params,
                                      const SwordMaterialParams& materials) {
    EquipmentItem item;
    item.name = "sword";
    item.attachment = attachment;
    item.material = materials.blade;
    item.parts = make_refined_sword_parts(params, materials);
    if (!item.parts.empty()) {
        item.mesh = item.parts.front().mesh;
    }
    return item;
}

}  // namespace pcw
