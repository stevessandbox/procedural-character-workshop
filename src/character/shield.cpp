#include "character/shield.hpp"

#include "character/hard_surface.hpp"
#include "character/mesh_ops.hpp"
#include "geometry/conventions.hpp"
#include "geometry/primitives.hpp"
#include "skeleton/transform.hpp"

#include <cmath>
#include <stdexcept>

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
    const float inner_rim = std::max(radius - params.rim_thickness, radius * 0.7f);

    Mesh face = make_convex_disc_mesh("shield", inner_rim, params.depth * 0.55f, 7, params.segments);
    CylinderParams back;
    back.name = "shield_back";
    back.radius = inner_rim;
    back.height = params.depth * 0.22f;
    back.segments = params.segments;
    back.center = {0.0f, -params.depth * 0.08f, 0.0f};
    append_mesh(face, make_cylinder(back));
    face_forward(face);
    translate_mesh(face, {0.0f, 0.0f, params.depth * 0.18f});

    Mesh rim = make_ring_mesh("shield_rim", radius, inner_rim, params.depth * 0.42f, params.segments);
    face_forward(rim);
    translate_mesh(rim, {0.0f, 0.0f, params.depth * 0.22f});

    UvSphereParams boss;
    boss.name = "shield_boss";
    boss.radius = params.boss_radius;
    boss.segments = 14;
    boss.rings = 8;
    Mesh boss_mesh = make_uv_sphere(boss);
    scale_mesh(boss_mesh, {1.0f, params.boss_height / params.boss_radius, 1.0f});
    face_forward(boss_mesh);
    translate_mesh(boss_mesh, {0.0f, 0.0f, params.depth * 0.55f + params.boss_height * 0.35f});

    std::vector<EquipmentPart> parts;
    parts.push_back(make_part("shield", std::move(face), params.face_material));
    parts.push_back(make_part("shield_rim", std::move(rim), params.rim_material));
    parts.push_back(make_part("shield_boss", std::move(boss_mesh), params.boss_material));

    if (params.radial_details || params.concentric_details) {
        Mesh details;
        details.name = "shield_detail";
        if (params.concentric_details) {
            Mesh ring = make_ring_mesh("shield_ring", inner_rim * 0.62f, inner_rim * 0.56f, 0.006f, params.segments);
            face_forward(ring);
            translate_mesh(ring, {0.0f, 0.0f, params.depth * 0.48f});
            append_mesh(details, ring);
        }
        if (params.radial_details) {
            for (int i = 0; i < 8; ++i) {
                const float angle = conventions::kPi * 0.25f * static_cast<float>(i);
                CubeParams bar;
                bar.name = "shield_bar";
                bar.size = {0.008f, inner_rim * 0.42f, 0.006f};
                bar.center = {0.0f, inner_rim * 0.38f, 0.0f};
                Mesh mesh = make_cube(bar);
                rotate_mesh(mesh, quat_from_axis_angle({0.0f, 0.0f, 1.0f}, angle));
                translate_mesh(mesh, {0.0f, 0.0f, params.depth * 0.46f});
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
