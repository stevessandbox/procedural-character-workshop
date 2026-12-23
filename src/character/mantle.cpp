#include "character/mantle.hpp"

#include "character/hard_surface.hpp"
#include "character/mesh_ops.hpp"
#include "geometry/conventions.hpp"
#include "skeleton/transform.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>
#include <vector>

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

void add_piece(std::vector<ClothingPiece>& pieces, const std::string& name, Mesh mesh, const std::string& material,
               bool rigid, const std::string& bone) {
    mesh.name = name;
    validate_generated_mesh(mesh, name);
    ClothingPiece piece;
    piece.name = name;
    piece.mesh = std::move(mesh);
    piece.material = material;
    piece.rigid = rigid;
    piece.bone = bone;
    pieces.push_back(std::move(piece));
}

float side_sign(BodySide side) {
    return side == BodySide::Left ? 1.0f : -1.0f;
}

struct MantleSample {
    Vec3 position;
    Vec3 normal;
};

MantleSample sample_mantle(const HumanoidParams& body, const HumanoidLayout& layout, const MantleParams& params, int row,
                           int col, int rows, int cols, float inset) {
    const float t = static_cast<float>(row) / static_cast<float>(rows - 1);
    const float u = static_cast<float>(col) / static_cast<float>(cols);
    const float open = params.open_degrees * conventions::kPi / 180.0f;
    const float wrap = conventions::kPi * 2.0f - open;
    const float open_center = -side_sign(params.attachment_side) * 0.26f;
    const float start_angle = open_center + open * 0.5f;
    const float angle = start_angle + wrap * u;
    const float s = std::sin(angle);
    const float c = std::cos(angle);
    const float sign = side_sign(params.attachment_side);
    const float attach = std::max(0.0f, s * sign);
    const float opposite = std::max(0.0f, -s * sign);
    const float back = std::max(0.0f, -c);
    const float side = std::fabs(s);

    const float top_y = layout.shoulder_left.y + 0.038f;
    const float hem_y = top_y - params.length;
    const float shoulder_rx = body.shoulder_width * 0.66f + params.clearance;
    const float waist_rx = body.chest_width * 0.56f + params.clearance + 0.018f;
    const float hem_rx = params.width * 0.54f;
    float rx = shoulder_rx;
    if (t < 0.22f) {
        rx = shoulder_rx + (waist_rx - shoulder_rx) * (t / 0.22f);
    } else {
        rx = waist_rx + (hem_rx - waist_rx) * ((t - 0.22f) / 0.78f);
    }
    rx += 0.028f * attach * (1.0f - 0.25f * t) + 0.012f * opposite * (1.0f - t);
    rx += 0.010f * side * t;

    const float rz_top = body.chest_depth * 0.54f + params.clearance + 0.018f;
    const float rz_hem = body.pelvis_depth * 0.52f + params.clearance + 0.034f;
    float rz = rz_top + (rz_hem - rz_top) * t;
    rz += back * (0.036f + 0.086f * t);
    rz += 0.010f * std::sin(u * conventions::kPi * 4.0f) * back * t;

    const float yoke = t < 0.22f ? (1.0f - t / 0.22f) : 0.0f;
    const float edge = std::min(u, 1.0f - u);
    const float tab = (t < 0.30f && edge < 0.10f) ? (1.0f - t / 0.30f) * (1.0f - edge / 0.10f) : 0.0f;
    const float hang = params.drape_bias * t * (0.36f + 0.64f * attach) + 0.032f * attach * t + 0.018f * back * t;
    const float y = top_y + (hem_y - top_y) * t - hang + 0.018f * yoke - 0.012f * side * yoke;

    Vec3 position{rx * s, y, rz * c};
    position.z += 0.055f * tab;
    if (std::fabs(position.x) > 1.0e-4f) {
        position.x += (position.x > 0.0f ? 1.0f : -1.0f) * 0.010f * tab;
    }
    Vec3 normal{s / std::max(rx, 1.0e-4f), 0.0f, c / std::max(rz, 1.0e-4f)};
    normal = normalize(normal);
    position = position - normal * inset;
    return {position, normal};
}

Mesh make_mantle_cloth(const HumanoidParams& body, const HumanoidLayout& layout, const MantleParams& params) {
    const int rows = 12;
    const int cols = 24;
    Mesh mesh;
    mesh.name = "mantle";

    auto add_surface = [&](float inset, bool outward) {
        const std::uint32_t base = static_cast<std::uint32_t>(mesh.vertices.size());
        for (int row = 0; row < rows; ++row) {
            const float t = static_cast<float>(row) / static_cast<float>(rows - 1);
            for (int col = 0; col <= cols; ++col) {
                const MantleSample point = sample_mantle(body, layout, params, row, col, rows, cols, inset);
                Vec3 normal = point.normal;
                if (!outward) {
                    normal = normal * -1.0f;
                }
                mesh.vertices.push_back(
                    make_vertex(point.position, normal, {static_cast<float>(col) / static_cast<float>(cols), 1.0f - t}));
            }
        }
        const int columns = cols + 1;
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
        return base;
    };

    const std::uint32_t outer = add_surface(0.0f, true);
    const std::uint32_t inner = add_surface(params.thickness, false);
    const int columns = cols + 1;

    auto stitch_side = [&](int col, bool leading) {
        const float u = static_cast<float>(col) / static_cast<float>(cols);
        const float open = params.open_degrees * conventions::kPi / 180.0f;
        const float wrap = conventions::kPi * 2.0f - open;
        const float open_center = -side_sign(params.attachment_side) * 0.26f;
        const float angle = open_center + open * 0.5f + wrap * u;
        const Vec3 tangent{std::cos(angle), 0.0f, -std::sin(angle)};
        const Vec3 outward = leading ? tangent * -1.0f : tangent;
        for (int row = 0; row < rows - 1; ++row) {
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
    stitch_rim(0, {0.0f, 1.0f, 0.0f});
    stitch_rim(rows - 1, {0.0f, -1.0f, 0.0f});
    return mesh;
}

void add_trim_quad(Mesh& trim, const MantleSample& a, const MantleSample& b, const MantleSample& c, const MantleSample& d,
                   Vec3 outward) {
    const Vec3 offset = normalize(outward) * 0.0035f;
    add_oriented_quad(trim, a.position + offset, b.position + offset, c.position + offset, d.position + offset, outward,
                      {0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f});
}

Mesh make_mantle_trim_mesh(const HumanoidParams& body, const HumanoidLayout& layout, const MantleParams& params) {
    const int rows = 12;
    const int cols = 24;
    Mesh trim;
    trim.name = "mantle_trim";
    const int hem_row = rows - 2;
    for (int col = 0; col < cols; ++col) {
        const MantleSample a = sample_mantle(body, layout, params, hem_row, col, rows, cols, -0.002f);
        const MantleSample b = sample_mantle(body, layout, params, hem_row, col + 1, rows, cols, -0.002f);
        const MantleSample c = sample_mantle(body, layout, params, rows - 1, col + 1, rows, cols, -0.002f);
        const MantleSample d = sample_mantle(body, layout, params, rows - 1, col, rows, cols, -0.002f);
        add_trim_quad(trim, a, b, c, d, a.normal);
    }
    auto edge_inward = [&](int row, int col, float direction) {
        MantleSample edge = sample_mantle(body, layout, params, row, col, rows, cols, -0.002f);
        MantleSample neighbour = sample_mantle(body, layout, params, row, col + (direction > 0.0f ? 1 : -1), rows, cols,
                                               -0.002f);
        Vec3 along = neighbour.position - edge.position;
        const float span = length(along);
        if (span > 1.0e-5f) {
            edge.position = edge.position + along * (0.014f / span);
        }
        return edge;
    };
    for (int row = 0; row < rows - 1; ++row) {
        const MantleSample a0 = sample_mantle(body, layout, params, row, 0, rows, cols, -0.002f);
        const MantleSample a1 = sample_mantle(body, layout, params, row + 1, 0, rows, cols, -0.002f);
        const MantleSample a2 = edge_inward(row + 1, 0, 1.0f);
        const MantleSample a3 = edge_inward(row, 0, 1.0f);
        add_trim_quad(trim, a0, a1, a2, a3, a0.normal);
        const MantleSample b0 = sample_mantle(body, layout, params, row, cols, rows, cols, -0.002f);
        const MantleSample b1 = sample_mantle(body, layout, params, row + 1, cols, rows, cols, -0.002f);
        const MantleSample b2 = edge_inward(row + 1, cols, -1.0f);
        const MantleSample b3 = edge_inward(row, cols, -1.0f);
        add_trim_quad(trim, b0, b1, b2, b3, b0.normal);
    }
    if (trim.vertices.empty()) {
        throw std::runtime_error("mantle trim generation produced an empty mesh");
    }
    return trim;
}

}  // namespace

void validate_mantle_params(const MantleParams& params) {
    require(is_finite(params.length) && params.length > 0.30f && params.length < 1.10f,
            "mantle length must be between 0.30 and 1.10 metres");
    require(is_finite(params.width) && params.width > 0.28f && params.width < 0.90f,
            "mantle width must be between 0.28 and 0.90 metres");
    require(is_finite(params.thickness) && params.thickness > 0.006f && params.thickness < 0.05f,
            "mantle thickness must be between 0.006 and 0.05 metres");
    require(is_finite(params.drape_bias) && params.drape_bias >= 0.0f && params.drape_bias < 0.25f,
            "mantle drape bias must be between 0 and 0.25 metres");
    require(is_finite(params.clearance) && params.clearance >= 0.0f && params.clearance < 0.08f,
            "mantle clearance must be between 0 and 0.08 metres");
    require(is_finite(params.open_degrees) && params.open_degrees > 30.0f && params.open_degrees < 140.0f,
            "mantle opening must be between 30 and 140 degrees");
    require(!params.cloth_material.empty() && !params.trim_material.empty() && !params.clasp_material.empty(),
            "mantle material names must not be empty");
}

MantleParams make_default_mantle_params() {
    MantleParams params;
    params.enabled = true;
    return params;
}

std::vector<ClothingPiece> make_mantle(const HumanoidParams& body, const MantleParams& params) {
    validate_humanoid_params(body);
    validate_mantle_params(params);
    if (!params.enabled) {
        return {};
    }

    const HumanoidLayout layout = layout_humanoid(body);
    std::vector<ClothingPiece> pieces;
    add_piece(pieces, "mantle", make_mantle_cloth(body, layout, params), params.cloth_material, false, {});

    if (params.trim) {
        add_piece(pieces, "mantle_trim", make_mantle_trim_mesh(body, layout, params), params.trim_material, false, {});
    }

    if (params.clasps) {
        auto add_clasp = [&](const char* name, Vec3 shoulder, float sign) {
            Mesh clasp = make_convex_disc_mesh(name, 0.034f, 0.009f, 4, 16);
            rotate_mesh(clasp, quat_from_to({0.0f, 1.0f, 0.0f}, {sign * 0.10f, 0.10f, 1.0f}));
            translate_mesh(clasp, shoulder + Vec3{sign * 0.028f, 0.004f, body.chest_depth * 0.52f + params.clearance});
            add_piece(pieces, name, std::move(clasp), params.clasp_material, true,
                      std::string("shoulder_") + (sign > 0.0f ? "left" : "right"));
        };
        add_clasp("clasp_left", layout.shoulder_left, 1.0f);
        add_clasp("clasp_right", layout.shoulder_right, -1.0f);
    }
    return pieces;
}

}  // namespace pcw
