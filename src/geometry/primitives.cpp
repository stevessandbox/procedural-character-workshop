#include "geometry/primitives.hpp"

#include "geometry/conventions.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace pcw {
namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw GeometryError(message);
    }
}

void require_finite_positive(float value, const char* name) {
    require(is_finite(value) && value > 0.0f, std::string(name) + " must be a finite value greater than zero");
}

Vertex make_vertex(Vec3 position, Vec3 normal, Vec2 uv) {
    return Vertex{position, normalize(normal), uv};
}

void add_triangle(Mesh& mesh, std::uint32_t i0, std::uint32_t i1, std::uint32_t i2) {
    mesh.indices.push_back(i0);
    mesh.indices.push_back(i1);
    mesh.indices.push_back(i2);
}

float polygon_signed_area(const std::vector<Vec2>& polygon) {
    float area = 0.0f;
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const Vec2& a = polygon[i];
        const Vec2& b = polygon[(i + 1) % polygon.size()];
        area += a.x * b.y - b.x * a.y;
    }
    return 0.5f * area;
}

bool point_in_triangle(Vec2 p, Vec2 a, Vec2 b, Vec2 c) {
    const float c1 = (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);
    const float c2 = (c.x - b.x) * (p.y - b.y) - (c.y - b.y) * (p.x - b.x);
    const float c3 = (a.x - c.x) * (p.y - c.y) - (a.y - c.y) * (p.x - c.x);
    const bool has_neg = (c1 < 0.0f) || (c2 < 0.0f) || (c3 < 0.0f);
    const bool has_pos = (c1 > 0.0f) || (c2 > 0.0f) || (c3 > 0.0f);
    return !(has_neg && has_pos);
}

bool is_convex_vertex(Vec2 prev, Vec2 current, Vec2 next) {
    const float cross_z = (current.x - prev.x) * (next.y - current.y) -
                          (current.y - prev.y) * (next.x - current.x);
    return cross_z > 0.0f;
}

std::vector<std::uint32_t> triangulate_polygon(const std::vector<Vec2>& polygon) {
    const std::size_t count = polygon.size();
    require(count >= 3, "extrusion polygon must contain at least 3 points");

    std::vector<std::uint32_t> remaining(count);
    for (std::size_t i = 0; i < count; ++i) {
        remaining[i] = static_cast<std::uint32_t>(i);
    }

    std::vector<std::uint32_t> triangles;
    triangles.reserve((count - 2) * 3);

    int guard = 0;
    const int guard_limit = static_cast<int>(count * count);
    while (remaining.size() > 3) {
        require(++guard <= guard_limit, "failed to triangulate extrusion polygon");
        bool clipped = false;
        for (std::size_t i = 0; i < remaining.size(); ++i) {
            const std::uint32_t i_prev = remaining[(i + remaining.size() - 1) % remaining.size()];
            const std::uint32_t i_curr = remaining[i];
            const std::uint32_t i_next = remaining[(i + 1) % remaining.size()];
            const Vec2 prev = polygon[i_prev];
            const Vec2 curr = polygon[i_curr];
            const Vec2 next = polygon[i_next];
            if (!is_convex_vertex(prev, curr, next)) {
                continue;
            }

            bool contains_other = false;
            for (std::uint32_t candidate : remaining) {
                if (candidate == i_prev || candidate == i_curr || candidate == i_next) {
                    continue;
                }
                if (point_in_triangle(polygon[candidate], prev, curr, next)) {
                    contains_other = true;
                    break;
                }
            }
            if (contains_other) {
                continue;
            }

            triangles.push_back(i_prev);
            triangles.push_back(i_curr);
            triangles.push_back(i_next);
            remaining.erase(remaining.begin() + static_cast<std::ptrdiff_t>(i));
            clipped = true;
            break;
        }
        require(clipped, "extrusion polygon is not a simple polygon that can be triangulated");
    }

    triangles.push_back(remaining[0]);
    triangles.push_back(remaining[1]);
    triangles.push_back(remaining[2]);
    return triangles;
}

std::vector<Vec2> cleaned_polygon(const std::vector<Vec2>& input) {
    std::vector<Vec2> polygon;
    polygon.reserve(input.size());
    for (const Vec2& point : input) {
        require(is_finite(point), "extrusion polygon contains a non-finite point");
        if (!polygon.empty()) {
            const Vec2& last = polygon.back();
            if (std::fabs(last.x - point.x) <= 1.0e-8f && std::fabs(last.y - point.y) <= 1.0e-8f) {
                continue;
            }
        }
        polygon.push_back(point);
    }
    if (polygon.size() >= 2) {
        const Vec2& first = polygon.front();
        const Vec2& last = polygon.back();
        if (std::fabs(first.x - last.x) <= 1.0e-8f && std::fabs(first.y - last.y) <= 1.0e-8f) {
            polygon.pop_back();
        }
    }
    require(polygon.size() >= 3, "extrusion polygon must contain at least 3 unique points");
    return polygon;
}

}  // namespace

Mesh make_cube(const CubeParams& params) {
    require_finite_positive(params.size.x, "cube size.x");
    require_finite_positive(params.size.y, "cube size.y");
    require_finite_positive(params.size.z, "cube size.z");
    require(is_finite(params.center), "cube center must be finite");

    const Vec3 half = params.size * 0.5f;
    const Vec3 c = params.center;

    struct Face {
        Vec3 normal;
        Vec3 corners[4];
    };

    const Face faces[6] = {
        {{0, 0, 1}, {{c.x - half.x, c.y - half.y, c.z + half.z},
                     {c.x + half.x, c.y - half.y, c.z + half.z},
                     {c.x + half.x, c.y + half.y, c.z + half.z},
                     {c.x - half.x, c.y + half.y, c.z + half.z}}},
        {{0, 0, -1}, {{c.x + half.x, c.y - half.y, c.z - half.z},
                      {c.x - half.x, c.y - half.y, c.z - half.z},
                      {c.x - half.x, c.y + half.y, c.z - half.z},
                      {c.x + half.x, c.y + half.y, c.z - half.z}}},
        {{0, 1, 0}, {{c.x - half.x, c.y + half.y, c.z + half.z},
                     {c.x + half.x, c.y + half.y, c.z + half.z},
                     {c.x + half.x, c.y + half.y, c.z - half.z},
                     {c.x - half.x, c.y + half.y, c.z - half.z}}},
        {{0, -1, 0}, {{c.x - half.x, c.y - half.y, c.z - half.z},
                      {c.x + half.x, c.y - half.y, c.z - half.z},
                      {c.x + half.x, c.y - half.y, c.z + half.z},
                      {c.x - half.x, c.y - half.y, c.z + half.z}}},
        {{1, 0, 0}, {{c.x + half.x, c.y - half.y, c.z + half.z},
                     {c.x + half.x, c.y - half.y, c.z - half.z},
                     {c.x + half.x, c.y + half.y, c.z - half.z},
                     {c.x + half.x, c.y + half.y, c.z + half.z}}},
        {{-1, 0, 0}, {{c.x - half.x, c.y - half.y, c.z - half.z},
                      {c.x - half.x, c.y - half.y, c.z + half.z},
                      {c.x - half.x, c.y + half.y, c.z + half.z},
                      {c.x - half.x, c.y + half.y, c.z - half.z}}},
    };

    const Vec2 uvs[4] = {{0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}};

    Mesh mesh;
    mesh.name = params.name;
    mesh.vertices.reserve(24);
    mesh.indices.reserve(36);

    for (const Face& face : faces) {
        const std::uint32_t base = static_cast<std::uint32_t>(mesh.vertices.size());
        for (int i = 0; i < 4; ++i) {
            mesh.vertices.push_back(make_vertex(face.corners[i], face.normal, uvs[i]));
        }
        add_triangle(mesh, base + 0, base + 1, base + 2);
        add_triangle(mesh, base + 0, base + 2, base + 3);
    }
    return mesh;
}

Mesh make_uv_sphere(const UvSphereParams& params) {
    require_finite_positive(params.radius, "sphere radius");
    require(params.segments >= 3, "sphere segments must be at least 3");
    require(params.rings >= 2, "sphere rings must be at least 2");
    require(is_finite(params.center), "sphere center must be finite");

    Mesh mesh;
    mesh.name = params.name;

    const int columns = params.segments + 1;
    const int rows = params.rings + 1;
    mesh.vertices.reserve(static_cast<std::size_t>(columns * rows));

    for (int ring = 0; ring < rows; ++ring) {
        const float v = static_cast<float>(ring) / static_cast<float>(params.rings);
        const float theta = v * conventions::kPi;
        const float sin_theta = std::sin(theta);
        const float cos_theta = std::cos(theta);
        for (int segment = 0; segment < columns; ++segment) {
            const float u = static_cast<float>(segment) / static_cast<float>(params.segments);
            const float phi = u * conventions::kPi * 2.0f;
            const Vec3 normal{sin_theta * std::cos(phi), cos_theta, sin_theta * std::sin(phi)};
            const Vec3 position = params.center + normal * params.radius;
            mesh.vertices.push_back(make_vertex(position, normal, {u, 1.0f - v}));
        }
    }

    for (int ring = 0; ring < params.rings; ++ring) {
        for (int segment = 0; segment < params.segments; ++segment) {
            const std::uint32_t i0 = static_cast<std::uint32_t>(ring * columns + segment);
            const std::uint32_t i1 = i0 + 1;
            const std::uint32_t i2 = static_cast<std::uint32_t>((ring + 1) * columns + segment);
            const std::uint32_t i3 = i2 + 1;
            if (ring != 0) {
                add_triangle(mesh, i0, i1, i2);
            }
            if (ring != params.rings - 1) {
                add_triangle(mesh, i1, i3, i2);
            }
        }
    }
    return mesh;
}

Mesh make_cylinder(const CylinderParams& params) {
    require_finite_positive(params.radius, "cylinder radius");
    require_finite_positive(params.height, "cylinder height");
    require(params.segments >= 3, "cylinder segments must be at least 3");
    require(is_finite(params.center), "cylinder center must be finite");

    Mesh mesh;
    mesh.name = params.name;

    const float half_height = params.height * 0.5f;
    const int columns = params.segments + 1;

    const std::uint32_t side_base = 0;
    for (int ring = 0; ring < 2; ++ring) {
        const float y = params.center.y + (ring == 0 ? half_height : -half_height);
        const float v = ring == 0 ? 1.0f : 0.0f;
        for (int segment = 0; segment < columns; ++segment) {
            const float u = static_cast<float>(segment) / static_cast<float>(params.segments);
            const float phi = u * conventions::kPi * 2.0f;
            const Vec3 normal{std::cos(phi), 0.0f, std::sin(phi)};
            const Vec3 position{params.center.x + normal.x * params.radius, y,
                                params.center.z + normal.z * params.radius};
            mesh.vertices.push_back(make_vertex(position, normal, {u, v}));
        }
    }

    for (int segment = 0; segment < params.segments; ++segment) {
        const std::uint32_t i0 = side_base + static_cast<std::uint32_t>(segment);
        const std::uint32_t i1 = i0 + 1;
        const std::uint32_t i2 = side_base + static_cast<std::uint32_t>(columns + segment);
        const std::uint32_t i3 = i2 + 1;
        add_triangle(mesh, i0, i1, i2);
        add_triangle(mesh, i1, i3, i2);
    }

    if (params.capped) {
        const std::uint32_t top_center = static_cast<std::uint32_t>(mesh.vertices.size());
        mesh.vertices.push_back(make_vertex(
            {params.center.x, params.center.y + half_height, params.center.z}, {0, 1, 0}, {0.5f, 0.5f}));
        const std::uint32_t top_ring = static_cast<std::uint32_t>(mesh.vertices.size());
        for (int segment = 0; segment < columns; ++segment) {
            const float u = static_cast<float>(segment) / static_cast<float>(params.segments);
            const float phi = u * conventions::kPi * 2.0f;
            const float x = std::cos(phi);
            const float z = std::sin(phi);
            mesh.vertices.push_back(make_vertex(
                {params.center.x + x * params.radius, params.center.y + half_height,
                 params.center.z + z * params.radius},
                {0, 1, 0}, {0.5f + 0.5f * x, 0.5f + 0.5f * z}));
        }
        for (int segment = 0; segment < params.segments; ++segment) {
            add_triangle(mesh, top_center, top_ring + static_cast<std::uint32_t>(segment + 1),
                         top_ring + static_cast<std::uint32_t>(segment));
        }

        const std::uint32_t bottom_center = static_cast<std::uint32_t>(mesh.vertices.size());
        mesh.vertices.push_back(make_vertex(
            {params.center.x, params.center.y - half_height, params.center.z}, {0, -1, 0}, {0.5f, 0.5f}));
        const std::uint32_t bottom_ring = static_cast<std::uint32_t>(mesh.vertices.size());
        for (int segment = 0; segment < columns; ++segment) {
            const float u = static_cast<float>(segment) / static_cast<float>(params.segments);
            const float phi = u * conventions::kPi * 2.0f;
            const float x = std::cos(phi);
            const float z = std::sin(phi);
            mesh.vertices.push_back(make_vertex(
                {params.center.x + x * params.radius, params.center.y - half_height,
                 params.center.z + z * params.radius},
                {0, -1, 0}, {0.5f + 0.5f * x, 0.5f - 0.5f * z}));
        }
        for (int segment = 0; segment < params.segments; ++segment) {
            add_triangle(mesh, bottom_center, bottom_ring + static_cast<std::uint32_t>(segment),
                         bottom_ring + static_cast<std::uint32_t>(segment + 1));
        }
    }

    return mesh;
}

Mesh make_extrusion(const ExtrusionParams& params) {
    require_finite_positive(params.depth, "extrusion depth");
    require(is_finite(params.center), "extrusion center must be finite");

    std::vector<Vec2> polygon = cleaned_polygon(params.polygon);
    float area = polygon_signed_area(polygon);
    require(std::fabs(area) > 1.0e-10f, "extrusion polygon has near-zero area");
    if (area < 0.0f) {
        std::reverse(polygon.begin(), polygon.end());
        area = -area;
    }

    const std::vector<std::uint32_t> cap_triangles = triangulate_polygon(polygon);
    const float half_depth = params.depth * 0.5f;
    const float z_front = params.center.z + half_depth;
    const float z_back = params.center.z - half_depth;

    float min_x = polygon[0].x;
    float max_x = polygon[0].x;
    float min_y = polygon[0].y;
    float max_y = polygon[0].y;
    for (const Vec2& point : polygon) {
        min_x = std::min(min_x, point.x);
        max_x = std::max(max_x, point.x);
        min_y = std::min(min_y, point.y);
        max_y = std::max(max_y, point.y);
    }
    const float span_x = std::max(max_x - min_x, 1.0e-8f);
    const float span_y = std::max(max_y - min_y, 1.0e-8f);

    auto cap_uv = [&](Vec2 point) {
        return Vec2{(point.x - min_x) / span_x, (point.y - min_y) / span_y};
    };

    Mesh mesh;
    mesh.name = params.name;

    const std::uint32_t front_base = 0;
    for (const Vec2& point : polygon) {
        mesh.vertices.push_back(make_vertex(
            {params.center.x + point.x, params.center.y + point.y, z_front}, {0, 0, 1}, cap_uv(point)));
    }
    for (std::size_t i = 0; i < cap_triangles.size(); i += 3) {
        add_triangle(mesh, front_base + cap_triangles[i], front_base + cap_triangles[i + 1],
                     front_base + cap_triangles[i + 2]);
    }

    const std::uint32_t back_base = static_cast<std::uint32_t>(mesh.vertices.size());
    for (const Vec2& point : polygon) {
        mesh.vertices.push_back(make_vertex(
            {params.center.x + point.x, params.center.y + point.y, z_back}, {0, 0, -1}, cap_uv(point)));
    }
    for (std::size_t i = 0; i < cap_triangles.size(); i += 3) {
        add_triangle(mesh, back_base + cap_triangles[i], back_base + cap_triangles[i + 2],
                     back_base + cap_triangles[i + 1]);
    }

    float perimeter = 0.0f;
    std::vector<float> edge_u(polygon.size() + 1, 0.0f);
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const Vec2& a = polygon[i];
        const Vec2& b = polygon[(i + 1) % polygon.size()];
        const float dx = b.x - a.x;
        const float dy = b.y - a.y;
        perimeter += std::sqrt(dx * dx + dy * dy);
        edge_u[i + 1] = perimeter;
    }
    require(perimeter > 1.0e-8f, "extrusion polygon perimeter is too small");

    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const Vec2& a = polygon[i];
        const Vec2& b = polygon[(i + 1) % polygon.size()];
        Vec3 normal{b.y - a.y, a.x - b.x, 0.0f};
        normal = normalize(normal);
        require(length(normal) > 0.0f, "extrusion polygon contains a zero-length edge");

        const float u0 = edge_u[i] / perimeter;
        const float u1 = edge_u[i + 1] / perimeter;
        const std::uint32_t base = static_cast<std::uint32_t>(mesh.vertices.size());
        mesh.vertices.push_back(make_vertex(
            {params.center.x + a.x, params.center.y + a.y, z_front}, normal, {u0, 1.0f}));
        mesh.vertices.push_back(make_vertex(
            {params.center.x + b.x, params.center.y + b.y, z_front}, normal, {u1, 1.0f}));
        mesh.vertices.push_back(make_vertex(
            {params.center.x + b.x, params.center.y + b.y, z_back}, normal, {u1, 0.0f}));
        mesh.vertices.push_back(make_vertex(
            {params.center.x + a.x, params.center.y + a.y, z_back}, normal, {u0, 0.0f}));
        add_triangle(mesh, base + 0, base + 2, base + 1);
        add_triangle(mesh, base + 0, base + 3, base + 2);
    }

    return mesh;
}

}  // namespace pcw
