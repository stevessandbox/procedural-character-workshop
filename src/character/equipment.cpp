#include "character/equipment.hpp"

#include "character/hard_surface.hpp"
#include "character/mesh_ops.hpp"
#include "geometry/conventions.hpp"
#include "geometry/primitives.hpp"
#include "skeleton/transform.hpp"

#include <cmath>
#include <stdexcept>
#include <utility>
#include <vector>

namespace pcw {
namespace {

void require_sword_params(const SwordParams& params) {
    if (params.blade_length <= 0.0f || params.grip_length <= 0.0f || params.grip_radius <= 0.0f ||
        params.pommel_radius <= 0.0f) {
        throw std::invalid_argument("sword dimensions must be greater than zero");
    }
}

void add_oriented_triangle(Mesh& mesh, Vec3 a, Vec3 b, Vec3 c, Vec3 outward, Vec2 uv_a, Vec2 uv_b, Vec2 uv_c) {
    Vec3 normal = cross(b - a, c - a);
    if (dot(normal, outward) < 0.0f) {
        std::swap(b, c);
        std::swap(uv_b, uv_c);
        normal = normal * -1.0f;
    }
    if (length(normal) <= 1.0e-10f) {
        return;
    }
    normal = normalize(normal);
    const std::uint32_t base = static_cast<std::uint32_t>(mesh.vertices.size());
    mesh.vertices.push_back(Vertex{a, normal, uv_a});
    mesh.vertices.push_back(Vertex{b, normal, uv_b});
    mesh.vertices.push_back(Vertex{c, normal, uv_c});
    mesh.indices.push_back(base);
    mesh.indices.push_back(base + 1);
    mesh.indices.push_back(base + 2);
}

void add_oriented_quad(Mesh& mesh, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 outward) {
    add_oriented_triangle(mesh, a, b, c, outward, {0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f});
    add_oriented_triangle(mesh, a, c, d, outward, {0.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f});
}

Mesh make_grip_mesh(const SwordParams& params) {
    CylinderParams grip;
    grip.name = "sword_grip";
    grip.radius = params.grip_radius;
    grip.height = params.grip_length;
    grip.segments = 12;
    grip.center = {0.0f, 0.0f, 0.0f};
    return make_cylinder(grip);
}

Mesh make_guard_mesh(const SwordParams& params) {
    Mesh guard;
    guard.name = "sword_guard";
    CubeParams bar;
    bar.size = {params.guard_width * 0.92f, 0.014f, 0.022f};
    bar.center = {0.0f, params.grip_length * 0.5f + 0.010f, 0.0f};
    append_mesh(guard, make_cube(bar));
    CylinderParams tip;
    tip.radius = 0.011f;
    tip.height = 0.018f;
    tip.segments = 10;
    tip.center = {params.guard_width * 0.5f - 0.008f, params.grip_length * 0.5f + 0.008f, 0.0f};
    Mesh right = make_cylinder(tip);
    rotate_mesh(right, quat_from_axis_angle({0.0f, 0.0f, 1.0f}, conventions::kPi * 0.5f));
    append_mesh(guard, right);
    tip.center.x = -tip.center.x;
    Mesh left = make_cylinder(tip);
    rotate_mesh(left, quat_from_axis_angle({0.0f, 0.0f, 1.0f}, conventions::kPi * 0.5f));
    append_mesh(guard, left);
    return guard;
}

Mesh make_blade_mesh(const SwordParams& params) {
    Mesh blade;
    blade.name = "sword_blade";
    const float y0 = params.grip_length * 0.5f + 0.018f;
    struct Station {
        float y;
        float half_width;
        float half_thickness;
    };
    const Station stations[] = {
        {y0, params.blade_width * 0.50f, params.blade_thickness * 0.50f},
        {y0 + params.blade_length * 0.28f, params.blade_width * 0.48f, params.blade_thickness * 0.48f},
        {y0 + params.blade_length * 0.62f, params.blade_width * 0.40f, params.blade_thickness * 0.42f},
        {y0 + params.blade_length * 0.88f, params.blade_width * 0.22f, params.blade_thickness * 0.30f},
    };
    const int count = 4;
    auto point = [&](const Station& station, int corner) {
        switch (corner) {
            case 0:
                return Vec3{station.half_width, station.y, 0.0f};
            case 1:
                return Vec3{0.0f, station.y, station.half_thickness};
            case 2:
                return Vec3{-station.half_width, station.y, 0.0f};
            default:
                return Vec3{0.0f, station.y, -station.half_thickness};
        }
    };
    for (int i = 0; i < count - 1; ++i) {
        for (int corner = 0; corner < 4; ++corner) {
            const int next = (corner + 1) % 4;
            const Vec3 a = point(stations[i], corner);
            const Vec3 b = point(stations[i], next);
            const Vec3 c = point(stations[i + 1], next);
            const Vec3 d = point(stations[i + 1], corner);
            const Vec3 mid = (a + b + c + d) * 0.25f;
            add_oriented_quad(blade, a, b, c, d, {mid.x, 0.0f, mid.z});
        }
    }
    const Vec3 tip{0.0f, y0 + params.blade_length, 0.0f};
    for (int corner = 0; corner < 4; ++corner) {
        const int next = (corner + 1) % 4;
        const Vec3 a = point(stations[count - 1], corner);
        const Vec3 b = point(stations[count - 1], next);
        add_oriented_triangle(blade, a, b, tip, {(a.x + b.x) * 0.5f, 0.2f, (a.z + b.z) * 0.5f}, {0.0f, 0.0f},
                              {1.0f, 0.0f}, {0.5f, 1.0f});
    }
    const Station& base = stations[0];
    add_oriented_quad(blade, point(base, 0), point(base, 3), point(base, 2), point(base, 1), {0.0f, -1.0f, 0.0f});
    if (params.fuller && params.fuller_width > 0.0f && params.fuller_width < params.blade_width) {
        CubeParams fuller;
        fuller.size = {params.fuller_width * 0.72f, params.blade_length * 0.62f, params.blade_thickness * 0.22f};
        fuller.center = {0.0f, y0 + params.blade_length * 0.40f, params.blade_thickness * 0.42f};
        append_mesh(blade, make_cube(fuller));
        fuller.center.z = -fuller.center.z;
        append_mesh(blade, make_cube(fuller));
    }
    return blade;
}

Mesh make_pommel_mesh(const SwordParams& params) {
    CylinderParams pommel;
    pommel.name = "sword_pommel";
    pommel.radius = params.pommel_radius;
    pommel.height = params.pommel_radius * 0.62f;
    pommel.segments = 14;
    pommel.center = {0.0f, -params.grip_length * 0.5f - params.pommel_radius * 0.42f, 0.0f};
    return make_cylinder(pommel);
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
