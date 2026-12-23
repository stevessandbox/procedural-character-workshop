#include "humanoid/head.hpp"

#include "geometry/conventions.hpp"
#include "geometry/primitives.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace pcw {
namespace {

float saturate(float value) {
    return std::clamp(value, 0.0f, 1.0f);
}

float gauss(float value, float width) {
    const float scaled = value / std::max(width, 1.0e-4f);
    return std::exp(-scaled * scaled);
}

Vec3 ellipsoid_local(const HumanoidParams& body, float phi, float theta) {
    const float rx = body.head_width * 0.50f;
    const float ry = body.head_height * 0.50f;
    const float rz = body.head_depth * 0.50f;
    const float sp = std::sin(phi);
    return {rx * sp * std::sin(theta), ry * std::cos(phi), rz * sp * std::cos(theta)};
}

Vec3 deform_head_local(Vec3 local, const HumanoidParams& body) {
    const float rx = std::max(body.head_width * 0.50f, 1.0e-4f);
    const float ry = std::max(body.head_height * 0.50f, 1.0e-4f);
    const float rz = std::max(body.head_depth * 0.50f, 1.0e-4f);
    const float nx = local.x / rx;
    const float ny = local.y / ry;
    const float nz = local.z / rz;
    const float front = saturate(nz);
    const float side = std::fabs(nx);

    if (ny < -0.10f) {
        const float jaw = saturate((-ny - 0.10f) / 0.90f);
        local.x *= 1.0f - 0.22f * jaw;
        local.z *= 1.0f - 0.05f * jaw * (1.0f - front);
    }

    const float chin = front * saturate((-ny - 0.36f) / 0.50f);
    local.z += body.head_depth * 0.052f * chin;
    local.y -= body.head_height * 0.022f * chin;

    const float nose_bridge = front * gauss(nx, 0.16f) * gauss(ny - 0.10f, 0.20f);
    const float nose = front * gauss(nx, 0.18f) * gauss(ny + 0.02f, 0.22f);
    local.z += body.head_depth * (0.042f * nose_bridge + 0.128f * nose);
    local.y -= body.head_height * 0.016f * nose;

    const float brow = front * gauss(ny - 0.26f, 0.14f) * gauss(nx, 0.58f);
    local.z += body.head_depth * 0.050f * brow;
    local.y += body.head_height * 0.010f * brow;

    const float eye_l = front * gauss(nx + 0.30f, 0.17f) * gauss(ny - 0.13f, 0.14f);
    const float eye_r = front * gauss(nx - 0.30f, 0.17f) * gauss(ny - 0.13f, 0.14f);
    local.z -= body.head_depth * 0.038f * (eye_l + eye_r);

    const float cheek = front * gauss(side - 0.45f, 0.18f) * gauss(ny + 0.03f, 0.20f);
    local.z += body.head_depth * 0.038f * cheek;
    local.x += (nx >= 0.0f ? 1.0f : -1.0f) * body.head_width * 0.016f * cheek;

    const float forehead = front * saturate((ny - 0.17f) / 0.54f);
    local.z += body.head_depth * 0.018f * forehead;
    return local;
}

Vec3 deformed_point(const HumanoidParams& body, const HumanoidLayout& layout, float phi, float theta) {
    return layout.head_center + deform_head_local(ellipsoid_local(body, phi, theta), body);
}

Vec3 surface_normal(const HumanoidParams& body, const HumanoidLayout& layout, float phi, float theta) {
    const float d = 0.035f;
    const Vec3 p = deformed_point(body, layout, phi, theta);
    const Vec3 d_phi = deformed_point(body, layout, std::clamp(phi + d, 0.02f, conventions::kPi - 0.02f), theta) - p;
    const Vec3 d_theta = deformed_point(body, layout, phi, theta + d) - p;
    Vec3 normal = cross(d_theta, d_phi);
    if (length(normal) <= 1.0e-8f) {
        normal = p - layout.head_center;
    }
    if (dot(normal, p - layout.head_center) < 0.0f) {
        normal = normal * -1.0f;
    }
    return normalize(normal);
}

void recompute_normals(Mesh& mesh) {
    std::vector<Vec3> accumulated(mesh.vertices.size(), Vec3{});
    for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
        const Vec3& a = mesh.vertices[mesh.indices[i]].position;
        const Vec3& b = mesh.vertices[mesh.indices[i + 1]].position;
        const Vec3& c = mesh.vertices[mesh.indices[i + 2]].position;
        const Vec3 face = cross(b - a, c - a);
        accumulated[mesh.indices[i]] = accumulated[mesh.indices[i]] + face;
        accumulated[mesh.indices[i + 1]] = accumulated[mesh.indices[i + 1]] + face;
        accumulated[mesh.indices[i + 2]] = accumulated[mesh.indices[i + 2]] + face;
    }
    for (std::size_t i = 0; i < mesh.vertices.size(); ++i) {
        if (length(accumulated[i]) > 1.0e-8f) {
            mesh.vertices[i].normal = normalize(accumulated[i]);
        }
    }
}

}  // namespace

HeadSurfaceSample sample_head_surface(const HumanoidParams& body, const HumanoidLayout& layout, float phi, float theta,
                                      float offset) {
    HeadSurfaceSample sample;
    sample.normal = surface_normal(body, layout, phi, theta);
    sample.position = deformed_point(body, layout, phi, theta) + sample.normal * offset;
    return sample;
}

Mesh make_head_mesh(const HumanoidParams& body, const HumanoidLayout& layout) {
    UvSphereParams params;
    params.radius = 0.5f;
    params.segments = 24;
    params.rings = 16;
    params.center = layout.head_center;
    params.name = "head";
    Mesh head = make_uv_sphere(params);
    for (Vertex& vertex : head.vertices) {
        const Vec3 local{(vertex.position.x - layout.head_center.x) * body.head_width,
                         (vertex.position.y - layout.head_center.y) * body.head_height,
                         (vertex.position.z - layout.head_center.z) * body.head_depth};
        vertex.position = layout.head_center + deform_head_local(local, body);
    }
    recompute_normals(head);
    return head;
}

}  // namespace pcw
