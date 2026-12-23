#include "character/emblem.hpp"

#include "character/hard_surface.hpp"
#include "character/mesh_ops.hpp"
#include "geometry/conventions.hpp"
#include "geometry/primitives.hpp"
#include "skeleton/transform.hpp"

#include <stdexcept>

namespace pcw {
namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::invalid_argument(message);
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

std::vector<Vec2> cross_polygon(float width, float height, float arm_width) {
    const float hx = width * 0.5f;
    const float hy = height * 0.5f;
    const float ax = arm_width * 0.5f;
    return {
        {-ax, hy},  {ax, hy},  {ax, ax},  {hx, ax},  {hx, -ax}, {ax, -ax},
        {ax, -hy},  {-ax, -hy}, {-ax, -ax}, {-hx, -ax}, {-hx, ax}, {-ax, ax},
    };
}

}  // namespace

void validate_emblem_params(const EmblemParams& params) {
    require(params.width > 0.0f && params.height > 0.0f && params.depth > 0.0f,
            "emblem dimensions must be greater than zero");
    require(params.arm_width > 0.0f && params.arm_width < params.width && params.arm_width < params.height,
            "emblem arm_width is invalid");
    require(params.center_radius > params.arm_width * 0.5f && params.center_radius < params.width * 0.5f,
            "emblem center_radius is invalid");
    require(!params.material.empty() && !params.center_material.empty(), "emblem materials must be named");
}

std::vector<EquipmentPart> make_emblem_parts(const EmblemParams& params) {
    validate_emblem_params(params);

    ExtrusionParams cross;
    cross.name = "chest_emblem";
    cross.polygon = cross_polygon(params.width, params.height, params.arm_width);
    cross.depth = params.depth;
    Mesh emblem = make_extrusion(cross);

    if (params.rays) {
        for (int i = 0; i < 4; ++i) {
            CubeParams ray;
            ray.name = "emblem_ray";
            ray.size = {params.arm_width * 0.45f, params.width * 0.28f, params.depth * 0.7f};
            ray.center = {0.0f, params.width * 0.28f, 0.0f};
            Mesh mesh = make_cube(ray);
            rotate_mesh(mesh, quat_from_axis_angle({0.0f, 0.0f, 1.0f}, conventions::kPi * 0.25f +
                                                                          conventions::kPi * 0.5f * static_cast<float>(i)));
            append_mesh(emblem, mesh);
        }
    }

    UvSphereParams center;
    center.name = "chest_emblem_center";
    center.radius = params.center_radius;
    center.segments = 16;
    center.rings = 10;
    Mesh center_mesh = make_uv_sphere(center);
    scale_mesh(center_mesh, {1.0f, 1.0f, 0.45f});
    translate_mesh(center_mesh, {0.0f, 0.0f, params.depth * 0.35f});

    std::vector<EquipmentPart> parts;
    parts.push_back(make_part("chest_emblem", std::move(emblem), params.material));
    parts.push_back(make_part("chest_emblem_center", std::move(center_mesh), params.center_material));
    return parts;
}

EquipmentItem make_emblem_item(const std::string& attachment, const EmblemParams& params) {
    EquipmentItem item;
    item.name = "chest_emblem";
    item.attachment = attachment;
    item.material = params.material;
    item.parts = make_emblem_parts(params);
    if (!item.parts.empty()) {
        item.mesh = item.parts.front().mesh;
    }
    return item;
}

}  // namespace pcw
