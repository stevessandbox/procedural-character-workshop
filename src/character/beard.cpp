#include "character/beard.hpp"

#include "character/hard_surface.hpp"
#include "character/mesh_ops.hpp"
#include "geometry/conventions.hpp"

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

Vertex make_vertex(Vec3 position, Vec3 normal, Vec2 uv) {
    return Vertex{position, normalize(normal), uv};
}

void add_triangle(Mesh& mesh, std::uint32_t i0, std::uint32_t i1, std::uint32_t i2) {
    mesh.indices.push_back(i0);
    mesh.indices.push_back(i1);
    mesh.indices.push_back(i2);
}

void add_oriented_quad(Mesh& mesh, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 outward, Vec2 uv_a, Vec2 uv_b, Vec2 uv_c,
                       Vec2 uv_d) {
    Vec3 normal = cross(b - a, c - a);
    if (length(normal) <= 1.0e-10f) {
        normal = cross(c - a, d - a);
    }
    if (dot(normal, outward) < 0.0f) {
        std::swap(b, d);
        std::swap(uv_b, uv_d);
        normal = normal * -1.0f;
    }
    normal = normalize(normal);
    const std::uint32_t base = static_cast<std::uint32_t>(mesh.vertices.size());
    mesh.vertices.push_back(make_vertex(a, normal, uv_a));
    mesh.vertices.push_back(make_vertex(b, normal, uv_b));
    mesh.vertices.push_back(make_vertex(c, normal, uv_c));
    mesh.vertices.push_back(make_vertex(d, normal, uv_d));
    add_triangle(mesh, base, base + 1, base + 2);
    add_triangle(mesh, base, base + 2, base + 3);
}

struct HeadSample {
    Vec3 position;
    Vec3 normal;
};

HeadSample sample_skull(const HumanoidParams& body, const HumanoidLayout& layout, float phi, float theta, float offset) {
    const float rx = body.head_width * 0.50f;
    const float ry = body.head_height * 0.50f;
    const float rz = body.head_depth * 0.50f;
    const float sp = std::sin(phi);
    const float cp = std::cos(phi);
    const float st = std::sin(theta);
    const float ct = std::cos(theta);
    const Vec3 local{rx * sp * st, ry * cp, rz * sp * ct};
    Vec3 normal{local.x / std::max(rx * rx, 1.0e-6f), local.y / std::max(ry * ry, 1.0e-6f),
                local.z / std::max(rz * rz, 1.0e-6f)};
    normal = normalize(normal);
    return {layout.head_center + local + normal * offset, normal};
}

template <typename HalfWrap, typename PhiStart, typename PhiEnd, typename OffsetFn>
Mesh make_shell_patch(const std::string& name, const HumanoidParams& body, const HumanoidLayout& layout, int rows,
                      int cols, HalfWrap half_wrap, PhiStart phi_start, PhiEnd phi_end, OffsetFn offset_fn,
                      float thickness) {
    Mesh mesh;
    mesh.name = name;

    auto theta_at = [&](float t, float u) {
        const float half = half_wrap(t);
        return -half + 2.0f * half * u;
    };

    auto add_surface = [&](float inset, bool outward) {
        const std::uint32_t base = static_cast<std::uint32_t>(mesh.vertices.size());
        for (int row = 0; row <= rows; ++row) {
            const float t = static_cast<float>(row) / static_cast<float>(rows);
            for (int col = 0; col <= cols; ++col) {
                const float u = static_cast<float>(col) / static_cast<float>(cols);
                const float theta = theta_at(t, u);
                const float phi = phi_start(theta) + (phi_end(theta) - phi_start(theta)) * t;
                const HeadSample point = sample_skull(body, layout, phi, theta, offset_fn(phi, theta) - inset);
                Vec3 normal = point.normal;
                if (!outward) {
                    normal = normal * -1.0f;
                }
                mesh.vertices.push_back(make_vertex(point.position, normal, {u, 1.0f - t}));
            }
        }
        const int columns = cols + 1;
        for (int row = 0; row < rows; ++row) {
            for (int col = 0; col < cols; ++col) {
                const std::uint32_t i0 = base + static_cast<std::uint32_t>(row * columns + col);
                const std::uint32_t i1 = i0 + 1;
                const std::uint32_t i2 = base + static_cast<std::uint32_t>((row + 1) * columns + col);
                const std::uint32_t i3 = i2 + 1;
                if (outward) {
                    add_triangle(mesh, i0, i2, i1);
                    add_triangle(mesh, i1, i2, i3);
                } else {
                    add_triangle(mesh, i0, i1, i2);
                    add_triangle(mesh, i1, i3, i2);
                }
            }
        }
        return base;
    };

    const std::uint32_t outer = add_surface(0.0f, true);
    const std::uint32_t inner = add_surface(thickness, false);
    const int columns = cols + 1;

    auto stitch_side = [&](int col, bool leading) {
        for (int row = 0; row < rows; ++row) {
            const float t = (static_cast<float>(row) + 0.5f) / static_cast<float>(rows);
            const float u = static_cast<float>(col) / static_cast<float>(cols);
            const float theta = theta_at(t, u);
            const Vec3 tangent{std::cos(theta), 0.0f, -std::sin(theta)};
            const Vec3 outward = leading ? tangent * -1.0f : tangent;
            const std::uint32_t o0 = outer + static_cast<std::uint32_t>(row * columns + col);
            const std::uint32_t o1 = outer + static_cast<std::uint32_t>((row + 1) * columns + col);
            const std::uint32_t i0 = inner + static_cast<std::uint32_t>(row * columns + col);
            const std::uint32_t i1 = inner + static_cast<std::uint32_t>((row + 1) * columns + col);
            add_oriented_quad(mesh, mesh.vertices[o0].position, mesh.vertices[o1].position, mesh.vertices[i1].position,
                              mesh.vertices[i0].position, outward, {0.0f, 0.0f}, {0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f});
        }
    };
    stitch_side(0, true);
    stitch_side(cols, false);

    auto stitch_rim = [&](int row, Vec3 outward) {
        for (int col = 0; col < cols; ++col) {
            const std::uint32_t o0 = outer + static_cast<std::uint32_t>(row * columns + col);
            const std::uint32_t o1 = o0 + 1;
            const std::uint32_t i0 = inner + static_cast<std::uint32_t>(row * columns + col);
            const std::uint32_t i1 = i0 + 1;
            add_oriented_quad(mesh, mesh.vertices[o0].position, mesh.vertices[o1].position, mesh.vertices[i1].position,
                              mesh.vertices[i0].position, outward, {0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f});
        }
    };
    stitch_rim(0, {0.0f, 1.0f, 0.15f});
    stitch_rim(rows, {0.0f, -1.0f, 0.10f});
    return mesh;
}

Mesh make_beard_mesh(const HumanoidParams& body, const BeardParams& params) {
    const HumanoidLayout layout = layout_humanoid(body);
    const float thickness = std::max(params.fullness * 0.55f, 0.005f);

    auto jaw_wrap = [&](float t) {
        const float top = 1.18f + params.width * 0.38f;
        const float bottom = 0.78f + params.width * 0.28f;
        return top + (bottom - top) * std::pow(t, 0.85f);
    };
    auto jaw_start = [&](float theta) {
        const float side = std::fabs(std::sin(theta));
        return 1.74f - side * (0.22f + params.width * 0.04f) - params.shape * 0.02f;
    };
    auto jaw_end = [&](float theta) {
        const float front = std::max(0.0f, std::cos(theta));
        const float side = std::fabs(std::sin(theta));
        return 2.22f + params.length * 4.0f + front * (0.14f + params.shape * 0.08f) - side * 0.08f;
    };
    auto jaw_offset = [&](float phi, float theta) {
        const float front = std::max(0.0f, std::cos(theta));
        const float chin = std::max(0.0f, (phi - 2.05f) / 0.40f);
        return params.fullness * (0.70f + 0.16f * params.shape + 0.18f * front + 0.32f * chin);
    };

    Mesh mesh = make_shell_patch("beard", body, layout, 9, 22, jaw_wrap, jaw_start, jaw_end, jaw_offset, thickness);

    auto lip_wrap = [&](float t) { return 0.58f - 0.10f * t; };
    auto lip_start = [&](float theta) {
        const float front = std::max(0.0f, std::cos(theta));
        return 1.46f + (1.0f - front) * 0.05f;
    };
    auto lip_end = [&](float theta) {
        const float front = std::max(0.0f, std::cos(theta));
        return 1.68f + front * 0.04f + params.fullness * 0.4f;
    };
    auto lip_offset = [&](float, float theta) {
        const float front = std::max(0.0f, std::cos(theta));
        return params.fullness * (0.72f + 0.16f * front);
    };
    Mesh moustache = make_shell_patch("beard", body, layout, 4, 16, lip_wrap, lip_start, lip_end, lip_offset,
                                      thickness * 0.90f);
    append_mesh(mesh, moustache);
    mesh.name = "beard";
    return mesh;
}

}  // namespace

void validate_beard_params(const BeardParams& params) {
    require(is_finite(params.length) && params.length > 0.006f && params.length < 0.08f,
            "beard length must be between 0.006 and 0.08 metres");
    require(is_finite(params.width) && params.width > 0.35f && params.width <= 1.0f,
            "beard width must be between 0.35 and 1");
    require(is_finite(params.fullness) && params.fullness > 0.004f && params.fullness < 0.035f,
            "beard fullness must be between 0.004 and 0.035 metres");
    require(is_finite(params.shape) && params.shape >= 0.0f && params.shape <= 1.0f,
            "beard shape must be between 0 and 1");
    require(!params.material.empty(), "beard material name must not be empty");
}

BeardParams make_default_beard_params() {
    BeardParams params;
    params.enabled = true;
    return params;
}

std::vector<ClothingPiece> make_beard(const HumanoidParams& body, const BeardParams& params) {
    validate_humanoid_params(body);
    validate_beard_params(params);
    if (!params.enabled) {
        return {};
    }

    Mesh mesh = make_beard_mesh(body, params);
    mesh.name = "beard";
    validate_generated_mesh(mesh, "beard");
    ClothingPiece piece;
    piece.name = "beard";
    piece.mesh = std::move(mesh);
    piece.material = params.material;
    piece.bone = "head";
    piece.rigid = true;
    return {std::move(piece)};
}

}  // namespace pcw
