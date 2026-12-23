#include "character/hard_surface.hpp"

#include "geometry/conventions.hpp"
#include "geometry/validate.hpp"

#include <cmath>
#include <stdexcept>

namespace pcw {
namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::invalid_argument(message);
    }
}

Vertex make_vertex(Vec3 position, Vec3 normal, Vec2 uv) {
    return Vertex{position, normalize(normal), uv};
}

void add_triangle(Mesh& mesh, std::uint32_t i0, std::uint32_t i1, std::uint32_t i2) {
    mesh.indices.push_back(i0);
    mesh.indices.push_back(i1);
    mesh.indices.push_back(i2);
}

Vec2 profile_normal(const std::vector<Vec2>& profile, std::size_t index) {
    const Vec2 prev = profile[index == 0 ? 0 : index - 1];
    const Vec2 next = profile[index + 1 < profile.size() ? index + 1 : index];
    const Vec2 tangent{next.x - prev.x, next.y - prev.y};
    Vec2 outward{tangent.y, -tangent.x};
    const float len = std::sqrt(outward.x * outward.x + outward.y * outward.y);
    if (len <= 1.0e-8f) {
        return {1.0f, 0.0f};
    }
    return {outward.x / len, outward.y / len};
}

}  // namespace

Mesh make_lathe_mesh(const std::string& name, const std::vector<Vec2>& profile, int segments) {
    require(profile.size() >= 2, name + " lathe profile needs at least two points");
    require(segments >= 3, name + " lathe segments must be at least 3");
    for (const Vec2& point : profile) {
        require(is_finite(point) && point.x >= 0.0f, name + " lathe profile must use finite non-negative radii");
    }

    Mesh mesh;
    mesh.name = name;
    const int columns = segments + 1;
    mesh.vertices.reserve(static_cast<std::size_t>(columns) * profile.size());

    for (std::size_t ring = 0; ring < profile.size(); ++ring) {
        const Vec2 sample = profile[ring];
        const Vec2 outward = profile_normal(profile, ring);
        const float v = profile.size() == 1 ? 0.0f : static_cast<float>(ring) / static_cast<float>(profile.size() - 1);
        for (int segment = 0; segment < columns; ++segment) {
            const float u = static_cast<float>(segment) / static_cast<float>(segments);
            const float phi = u * conventions::kPi * 2.0f;
            const float c = std::cos(phi);
            const float s = std::sin(phi);
            const Vec3 position{sample.x * c, sample.y, sample.x * s};
            Vec3 normal{outward.x * c, outward.y, outward.x * s};
            if (sample.x <= 1.0e-6f) {
                normal = {0.0f, outward.y >= 0.0f ? 1.0f : -1.0f, 0.0f};
            }
            mesh.vertices.push_back(make_vertex(position, normal, {u, v}));
        }
    }

    for (std::size_t ring = 0; ring + 1 < profile.size(); ++ring) {
        for (int segment = 0; segment < segments; ++segment) {
            const std::uint32_t i0 = static_cast<std::uint32_t>(ring * static_cast<std::size_t>(columns) + segment);
            const std::uint32_t i1 = i0 + 1;
            const std::uint32_t i2 = static_cast<std::uint32_t>((ring + 1) * static_cast<std::size_t>(columns) + segment);
            const std::uint32_t i3 = i2 + 1;
            const bool bottom_pole = profile[ring].x <= 1.0e-6f;
            const bool top_pole = profile[ring + 1].x <= 1.0e-6f;
            if (!bottom_pole) {
                add_triangle(mesh, i0, i2, i1);
            }
            if (!top_pole) {
                add_triangle(mesh, i1, i2, i3);
            }
        }
    }
    return mesh;
}

Mesh make_convex_disc_mesh(const std::string& name, float radius, float convexity, int rings, int segments) {
    require(radius > 0.0f && is_finite(radius), name + " disc radius must be greater than zero");
    require(convexity >= 0.0f && is_finite(convexity), name + " disc convexity must be finite and non-negative");
    require(rings >= 1, name + " disc rings must be at least 1");
    require(segments >= 3, name + " disc segments must be at least 3");

    std::vector<Vec2> profile;
    profile.push_back({0.0f, convexity});
    for (int ring = 1; ring <= rings; ++ring) {
        const float t = static_cast<float>(ring) / static_cast<float>(rings);
        const float r = radius * t;
        const float y = convexity * (1.0f - t * t);
        profile.push_back({r, y});
    }
    Mesh mesh = make_lathe_mesh(name, profile, segments);
    mesh.name = name;
    return mesh;
}

Mesh make_ring_mesh(const std::string& name, float outer_radius, float inner_radius, float thickness, int segments) {
    require(outer_radius > inner_radius && inner_radius > 0.0f, name + " ring radii are invalid");
    require(thickness > 0.0f, name + " ring thickness must be greater than zero");
    const float half = thickness * 0.5f;
    const std::vector<Vec2> profile = {
        {inner_radius, -half},
        {outer_radius, -half},
        {outer_radius, half},
        {inner_radius, half},
        {inner_radius, -half},
    };
    return make_lathe_mesh(name, profile, segments);
}

void validate_generated_mesh(const Mesh& mesh, const std::string& label) {
    Model model;
    model.meshes.push_back(mesh);
    model.materials.push_back(Material{});
    const ValidationReport report = validate_model(model);
    if (!report.ok()) {
        throw std::runtime_error(label + " failed mesh validation: " + report.summary());
    }
}

}  // namespace pcw
