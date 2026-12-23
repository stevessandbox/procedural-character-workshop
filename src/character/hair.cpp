#include "character/hair.hpp"

#include "character/hard_surface.hpp"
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

float hairline_phi(const HairParams& params, float theta) {
    const float front = std::max(0.0f, std::cos(theta));
    const float back = std::max(0.0f, -std::cos(theta));
    const float side = std::fabs(std::sin(theta));
    const float temple = front * side;
    const float front_phi = 1.18f + params.hairline * 0.18f + (1.0f - params.shape) * 0.03f;
    const float side_phi = front_phi + 0.46f + params.length * 3.0f + params.shape * 0.05f;
    const float back_phi = front_phi + 0.64f + params.length * 6.0f;
    const float rear = (1.0f - std::cos(theta)) * 0.5f;
    float phi = front_phi * (1.0f - rear) + back_phi * rear;
    const float side_drop = std::pow(side, 2.3f) * (side_phi - front_phi) * std::max(0.0f, 1.0f - rear * 1.20f);
    phi += side_drop;
    phi += temple * 0.04f;
    const float ear = side * (1.0f - front * 0.55f) * (1.0f - back * 0.30f);
    phi -= ear * 0.07f;
    return std::clamp(phi, 0.94f, 2.38f);
}

float hair_offset(const HairParams& params, float phi, float theta) {
    const float back = std::max(0.0f, -std::cos(theta));
    const float side = std::fabs(std::sin(theta));
    const float crown = std::max(0.0f, 1.0f - phi / 1.15f);
    return params.volume * (0.82f + 0.28f * params.shape + 0.22f * side + 0.30f * back + 0.10f * crown);
}

Mesh make_hair_mesh(const HumanoidParams& body, const HairParams& params) {
    const HumanoidLayout layout = layout_humanoid(body);
    const int cols = 32;
    const int rows = 11;
    const float thickness = std::max(params.volume * 0.55f, 0.005f);
    Mesh mesh;
    mesh.name = "hair";

    auto add_surface = [&](float inset, bool outward) {
        const std::uint32_t pole = static_cast<std::uint32_t>(mesh.vertices.size());
        const HeadSample crown = sample_skull(body, layout, 0.04f, 0.0f, hair_offset(params, 0.04f, 0.0f) - inset);
        Vec3 pole_normal = crown.normal;
        if (!outward) {
            pole_normal = pole_normal * -1.0f;
        }
        mesh.vertices.push_back(make_vertex(crown.position, pole_normal, {0.5f, 1.0f}));

        const std::uint32_t base = static_cast<std::uint32_t>(mesh.vertices.size());
        for (int row = 1; row <= rows; ++row) {
            const float t = static_cast<float>(row) / static_cast<float>(rows);
            for (int col = 0; col <= cols; ++col) {
                const float u = static_cast<float>(col) / static_cast<float>(cols);
                const float theta = u * conventions::kPi * 2.0f;
                const float phi = 0.10f + (hairline_phi(params, theta) - 0.10f) * t;
                const HeadSample point = sample_skull(body, layout, phi, theta, hair_offset(params, phi, theta) - inset);
                Vec3 normal = point.normal;
                if (!outward) {
                    normal = normal * -1.0f;
                }
                mesh.vertices.push_back(make_vertex(point.position, normal, {u, 1.0f - t}));
            }
        }

        const int columns = cols + 1;
        for (int col = 0; col < cols; ++col) {
            const std::uint32_t i0 = base + static_cast<std::uint32_t>(col);
            const std::uint32_t i1 = i0 + 1;
            if (outward) {
                add_triangle(mesh, pole, i0, i1);
            } else {
                add_triangle(mesh, pole, i1, i0);
            }
        }
        for (int row = 0; row < rows - 1; ++row) {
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
        return std::pair<std::uint32_t, std::uint32_t>{pole, base};
    };

    const auto outer = add_surface(0.0f, true);
    const auto inner = add_surface(thickness, false);
    const int columns = cols + 1;
    const int hairline_row = rows - 1;
    for (int col = 0; col < cols; ++col) {
        const std::uint32_t o0 = outer.second + static_cast<std::uint32_t>(hairline_row * columns + col);
        const std::uint32_t o1 = o0 + 1;
        const std::uint32_t i0 = inner.second + static_cast<std::uint32_t>(hairline_row * columns + col);
        const std::uint32_t i1 = i0 + 1;
        const float theta = (static_cast<float>(col) + 0.5f) / static_cast<float>(cols) * conventions::kPi * 2.0f;
        const Vec3 outward{std::sin(theta), -0.35f, std::cos(theta)};
        add_oriented_quad(mesh, mesh.vertices[o0].position, mesh.vertices[o1].position, mesh.vertices[i1].position,
                          mesh.vertices[i0].position, outward, {0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f});
    }
    return mesh;
}

}  // namespace

void validate_hair_params(const HairParams& params) {
    require(is_finite(params.length) && params.length > 0.008f && params.length < 0.12f,
            "hair length must be between 0.008 and 0.12 metres");
    require(is_finite(params.volume) && params.volume > 0.004f && params.volume < 0.04f,
            "hair volume must be between 0.004 and 0.04 metres");
    require(is_finite(params.shape) && params.shape >= 0.0f && params.shape <= 1.0f,
            "hair shape must be between 0 and 1");
    require(is_finite(params.hairline) && params.hairline > 0.20f && params.hairline < 0.90f,
            "hair hairline must be between 0.20 and 0.90");
    require(!params.material.empty(), "hair material name must not be empty");
}

HairParams make_default_hair_params() {
    HairParams params;
    params.enabled = true;
    return params;
}

std::vector<ClothingPiece> make_hair(const HumanoidParams& body, const HairParams& params) {
    validate_humanoid_params(body);
    validate_hair_params(params);
    if (!params.enabled) {
        return {};
    }

    Mesh mesh = make_hair_mesh(body, params);
    mesh.name = "hair";
    validate_generated_mesh(mesh, "hair");
    ClothingPiece piece;
    piece.name = "hair";
    piece.mesh = std::move(mesh);
    piece.material = params.material;
    piece.bone = "head";
    piece.rigid = true;
    return {std::move(piece)};
}

}  // namespace pcw
