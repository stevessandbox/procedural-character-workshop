#include "character/shield.hpp"

#include "character/hard_surface.hpp"
#include "character/mesh_ops.hpp"
#include "geometry/conventions.hpp"
#include "geometry/primitives.hpp"
#include "skeleton/transform.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace pcw {
namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::invalid_argument(message);
    }
}

void face_forward(Mesh& mesh) {
    rotate_mesh(mesh, quat_from_axis_angle({1.0f, 0.0f, 0.0f}, conventions::kPi * 0.5f));
}

void reverse_winding(Mesh& mesh) {
    for (Vertex& vertex : mesh.vertices) {
        vertex.normal = vertex.normal * -1.0f;
    }
    for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
        std::swap(mesh.indices[i + 1], mesh.indices[i + 2]);
    }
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

void validate_shield_params(const ShieldParams& params) {
    require(params.diameter > 0.0f && params.depth > 0.0f, "shield diameter and depth must be greater than zero");
    require(params.rim_thickness > 0.0f && params.rim_thickness < params.diameter * 0.25f, "shield rim_thickness is invalid");
    require(params.boss_radius > 0.0f && params.boss_radius < params.diameter * 0.35f, "shield boss_radius is invalid");
    require(params.boss_height > 0.0f, "shield boss_height must be greater than zero");
    require(params.segments >= 8, "shield segments must be at least 8");
    require(!params.face_material.empty() && !params.rim_material.empty() && !params.boss_material.empty(),
            "shield materials must be named");
}

std::vector<EquipmentPart> make_shield_parts(const ShieldParams& params) {
    validate_shield_params(params);

    const float radius = params.diameter * 0.5f;
    const float face_radius = std::max(radius - params.rim_thickness * 0.28f, radius * 0.88f);
    const float wall_height = params.depth * 0.62f;

    Mesh face = make_convex_disc_mesh("shield", face_radius, params.depth * 0.48f, 8, params.segments);
    reverse_winding(face);
    Mesh back = make_convex_disc_mesh("shield_back", face_radius * 0.98f, 0.0f, 4, params.segments);
    rotate_mesh(back, quat_from_axis_angle({1.0f, 0.0f, 0.0f}, conventions::kPi));
    translate_mesh(back, {0.0f, -wall_height, 0.0f});
    append_mesh(face, back);

    CylinderParams wall;
    wall.name = "shield_wall";
    wall.radius = face_radius;
    wall.height = wall_height;
    wall.segments = params.segments;
    wall.center = {0.0f, -wall_height * 0.5f, 0.0f};
    append_mesh(face, make_cylinder(wall));
    face_forward(face);
    translate_mesh(face, {0.0f, 0.0f, params.depth * 0.10f});

    Mesh rim = make_ring_mesh("shield_rim", radius, face_radius * 0.985f, params.depth * 0.38f, params.segments);
    face_forward(rim);
    translate_mesh(rim, {0.0f, 0.0f, params.depth * 0.16f});

    Mesh boss_mesh = make_convex_disc_mesh("shield_boss", params.boss_radius, params.boss_height, 6, 16);
    reverse_winding(boss_mesh);
    face_forward(boss_mesh);
    translate_mesh(boss_mesh, {0.0f, 0.0f, params.depth * 0.52f});

    std::vector<EquipmentPart> parts;
    parts.push_back(make_part("shield", std::move(face), params.face_material));
    parts.push_back(make_part("shield_rim", std::move(rim), params.rim_material));
    parts.push_back(make_part("shield_boss", std::move(boss_mesh), params.boss_material));

    if (params.radial_details || params.concentric_details) {
        Mesh details;
        details.name = "shield_detail";
        if (params.concentric_details) {
            Mesh ring = make_ring_mesh("shield_ring", face_radius * 0.58f, face_radius * 0.54f, 0.005f, params.segments);
            face_forward(ring);
            translate_mesh(ring, {0.0f, 0.0f, params.depth * 0.50f});
            append_mesh(details, ring);
        }
        if (params.radial_details) {
            for (int i = 0; i < 8; ++i) {
                const float angle = conventions::kPi * 0.25f * static_cast<float>(i);
                CubeParams bar;
                bar.name = "shield_bar";
                bar.size = {0.006f, face_radius * 0.36f, 0.004f};
                bar.center = {0.0f, face_radius * 0.34f, 0.0f};
                Mesh mesh = make_cube(bar);
                rotate_mesh(mesh, quat_from_axis_angle({0.0f, 0.0f, 1.0f}, angle));
                translate_mesh(mesh, {0.0f, 0.0f, params.depth * 0.48f});
                append_mesh(details, mesh);
            }
        }
        parts.push_back(make_part("shield_detail", std::move(details), params.detail_material));
    }

    return parts;
}

EquipmentItem make_shield_item(const std::string& attachment, const ShieldParams& params) {
    EquipmentItem item;
    item.name = "shield";
    item.attachment = attachment;
    item.material = params.face_material;
    item.parts = make_shield_parts(params);
    if (!item.parts.empty()) {
        item.mesh = item.parts.front().mesh;
    }
    return item;
}

}  // namespace pcw
