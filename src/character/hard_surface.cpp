#include "character/hard_surface.hpp"

#include "geometry/conventions.hpp"
#include "geometry/validate.hpp"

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

namespace {

struct PlateFrame {
    Vec3 x;
    Vec3 y;
    Vec3 z;
};

PlateFrame frame_along(Vec3 start, Vec3 end) {
    const Vec3 delta = end - start;
    require(length(delta) > 1.0e-4f, "plate axis is too short");
    PlateFrame frame;
    frame.y = normalize(delta);
    const Vec3 reference = std::fabs(frame.y.z) < 0.9f ? Vec3{0.0f, 0.0f, 1.0f} : Vec3{0.0f, 1.0f, 0.0f};
    frame.x = normalize(cross(frame.y, reference));
    frame.z = cross(frame.x, frame.y);
    return frame;
}

Vec3 place_point(Vec3 origin, const PlateFrame& frame, Vec3 local) {
    return origin + frame.x * local.x + frame.y * local.y + frame.z * local.z;
}

Vec3 place_normal(const PlateFrame& frame, Vec3 local) {
    return normalize(frame.x * local.x + frame.y * local.y + frame.z * local.z);
}

}  // namespace

Mesh make_shaped_wrap_mesh(const std::string& name, Vec3 start, Vec3 end, const std::vector<float>& radii, float thickness,
                           float wrap_degrees, int segments, float wrap_offset_degrees, float oval_x, float oval_z,
                           float keel) {
    require(radii.size() >= 2, name + " shaped wrap needs at least two radius samples");
    require(thickness > 0.0f, name + " plate thickness is invalid");
    require(wrap_degrees > 40.0f && wrap_degrees <= 360.0f, name + " plate wrap is invalid");
    require(segments >= 4, name + " plate tessellation is invalid");
    require(oval_x > 0.2f && oval_z > 0.2f, name + " plate oval scales are invalid");
    require(keel >= 0.0f && is_finite(keel), name + " plate keel is invalid");
    float min_radius = radii.front();
    for (float radius : radii) {
        require(radius > 0.0f, name + " plate radii must be greater than zero");
        min_radius = std::min(min_radius, radius);
    }
    require(thickness < min_radius * std::min(oval_x, oval_z), name + " plate thickness is invalid");

    const int rings = static_cast<int>(radii.size()) - 1;
    const PlateFrame frame = frame_along(start, end);
    const float height = length(end - start);
    const float wrap = wrap_degrees * conventions::kPi / 180.0f;
    const float start_angle = -wrap * 0.5f + wrap_offset_degrees * conventions::kPi / 180.0f;
    const int columns = segments + 1;
    const int rows = rings + 1;

    Mesh mesh;
    mesh.name = name;

    auto add_surface = [&](float radius_bias, bool outward) {
        const std::uint32_t base = static_cast<std::uint32_t>(mesh.vertices.size());
        for (int ring = 0; ring < rows; ++ring) {
            const float t = static_cast<float>(ring) / static_cast<float>(rings);
            const float radius = radii[static_cast<std::size_t>(ring)] + radius_bias;
            const float y = height * t;
            for (int segment = 0; segment < columns; ++segment) {
                const float u = static_cast<float>(segment) / static_cast<float>(segments);
                const float angle = start_angle + wrap * u;
                const float c = std::cos(angle);
                const float s = std::sin(angle);
                const float ridge = keel * std::max(0.0f, std::cos(angle - (start_angle + wrap * 0.5f)));
                const float shaped = radius + ridge;
                const Vec3 local_pos{shaped * oval_x * c, y, shaped * oval_z * s};
                Vec3 local_n{c / oval_x, 0.0f, s / oval_z};
                if (!outward) {
                    local_n = local_n * -1.0f;
                }
                mesh.vertices.push_back(make_vertex(place_point(start, frame, local_pos), place_normal(frame, local_n), {u, t}));
            }
        }
        for (int ring = 0; ring < rings; ++ring) {
            for (int segment = 0; segment < segments; ++segment) {
                const std::uint32_t i0 = base + static_cast<std::uint32_t>(ring * columns + segment);
                const std::uint32_t i1 = i0 + 1;
                const std::uint32_t i2 = base + static_cast<std::uint32_t>((ring + 1) * columns + segment);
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
    const std::uint32_t inner = add_surface(-thickness, false);

    auto stitch_edge = [&](int segment, float angle, bool leading) {
        const float c = std::cos(angle);
        const float s = std::sin(angle);
        const Vec3 tangent = place_normal(frame, {-s, 0.0f, c});
        const Vec3 outward = leading ? tangent * -1.0f : tangent;
        for (int ring = 0; ring < rings; ++ring) {
            const std::uint32_t o0 = outer + static_cast<std::uint32_t>(ring * columns + segment);
            const std::uint32_t o1 = outer + static_cast<std::uint32_t>((ring + 1) * columns + segment);
            const std::uint32_t i0 = inner + static_cast<std::uint32_t>(ring * columns + segment);
            const std::uint32_t i1 = inner + static_cast<std::uint32_t>((ring + 1) * columns + segment);
            const float t0 = static_cast<float>(ring) / static_cast<float>(rings);
            const float t1 = static_cast<float>(ring + 1) / static_cast<float>(rings);
            add_oriented_quad(mesh, mesh.vertices[o0].position, mesh.vertices[o1].position, mesh.vertices[i1].position,
                              mesh.vertices[i0].position, outward, {0.0f, t0}, {0.0f, t1}, {1.0f, t1}, {1.0f, t0});
        }
    };
    stitch_edge(0, start_angle, true);
    stitch_edge(segments, start_angle + wrap, false);

    auto stitch_rim = [&](int ring, Vec3 outward) {
        for (int segment = 0; segment < segments; ++segment) {
            const std::uint32_t o0 = outer + static_cast<std::uint32_t>(ring * columns + segment);
            const std::uint32_t o1 = o0 + 1;
            const std::uint32_t i0 = inner + static_cast<std::uint32_t>(ring * columns + segment);
            const std::uint32_t i1 = i0 + 1;
            const float u0 = static_cast<float>(segment) / static_cast<float>(segments);
            const float u1 = static_cast<float>(segment + 1) / static_cast<float>(segments);
            add_oriented_quad(mesh, mesh.vertices[o0].position, mesh.vertices[o1].position, mesh.vertices[i1].position,
                              mesh.vertices[i0].position, outward, {u0, 0.0f}, {u1, 0.0f}, {u1, 1.0f}, {u0, 1.0f});
        }
    };
    stitch_rim(0, frame.y * -1.0f);
    stitch_rim(rings, frame.y);
    return mesh;
}

Mesh make_wrapped_plate_mesh(const std::string& name, Vec3 start, Vec3 end, float radius_start, float radius_end,
                             float thickness, float wrap_degrees, int segments, int rings, float wrap_offset_degrees) {
    require(radius_start > 0.0f && radius_end > 0.0f, name + " plate radii must be greater than zero");
    require(thickness > 0.0f && thickness < radius_start && thickness < radius_end, name + " plate thickness is invalid");
    require(rings >= 1, name + " plate tessellation is invalid");
    std::vector<float> radii(static_cast<std::size_t>(rings) + 1);
    for (int ring = 0; ring <= rings; ++ring) {
        const float t = static_cast<float>(ring) / static_cast<float>(rings);
        radii[static_cast<std::size_t>(ring)] = radius_start + (radius_end - radius_start) * t;
    }
    return make_shaped_wrap_mesh(name, start, end, radii, thickness, wrap_degrees, segments, wrap_offset_degrees);
}

Mesh make_elliptical_shell_mesh(const std::string& name, Vec3 center, float radius_x_top, float radius_z_top,
                                float radius_x_bottom, float radius_z_bottom, float height, float thickness,
                                float arc_degrees, bool front, int segments, int rings) {
    require(radius_x_top > 0.0f && radius_z_top > 0.0f && radius_x_bottom > 0.0f && radius_z_bottom > 0.0f,
            name + " shell radii must be greater than zero");
    require(height > 0.0f && thickness > 0.0f, name + " shell height and thickness must be greater than zero");
    require(arc_degrees > 40.0f && arc_degrees <= 360.0f, name + " shell arc is invalid");
    require(segments >= 4 && rings >= 1, name + " shell tessellation is invalid");

    const float wrap = arc_degrees * conventions::kPi / 180.0f;
    const float facing = front ? 1.0f : -1.0f;
    const float start_angle = -wrap * 0.5f;
    const int columns = segments + 1;
    const int rows = rings + 1;
    const float y0 = center.y + height * 0.5f;

    Mesh mesh;
    mesh.name = name;

    auto add_surface = [&](float bias, bool outward) {
        const std::uint32_t base = static_cast<std::uint32_t>(mesh.vertices.size());
        for (int ring = 0; ring < rows; ++ring) {
            const float t = static_cast<float>(ring) / static_cast<float>(rings);
            const float rx = radius_x_top + (radius_x_bottom - radius_x_top) * t + bias;
            const float rz = radius_z_top + (radius_z_bottom - radius_z_top) * t + bias;
            const float y = y0 - height * t;
            for (int segment = 0; segment < columns; ++segment) {
                const float u = static_cast<float>(segment) / static_cast<float>(segments);
                const float angle = start_angle + wrap * u;
                const float x = center.x + rx * std::sin(angle);
                const float z = center.z + facing * rz * std::cos(angle);
                Vec3 normal{std::sin(angle) / std::max(rx, 1.0e-4f), 0.0f, facing * std::cos(angle) / std::max(rz, 1.0e-4f)};
                if (!outward) {
                    normal = normal * -1.0f;
                }
                mesh.vertices.push_back(make_vertex({x, y, z}, normal, {u, 1.0f - t}));
            }
        }
        for (int ring = 0; ring < rings; ++ring) {
            for (int segment = 0; segment < segments; ++segment) {
                const std::uint32_t i0 = base + static_cast<std::uint32_t>(ring * columns + segment);
                const std::uint32_t i1 = i0 + 1;
                const std::uint32_t i2 = base + static_cast<std::uint32_t>((ring + 1) * columns + segment);
                const std::uint32_t i3 = i2 + 1;
                if (front == outward) {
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
    const std::uint32_t inner = add_surface(-thickness, false);

    auto stitch_edge = [&](int segment, float angle, bool leading) {
        const float c = std::cos(angle);
        const float s = std::sin(angle);
        const Vec3 tangent{c, 0.0f, -facing * s};
        const Vec3 outward = leading ? tangent * -1.0f : tangent;
        for (int ring = 0; ring < rings; ++ring) {
            const std::uint32_t o0 = outer + static_cast<std::uint32_t>(ring * columns + segment);
            const std::uint32_t o1 = outer + static_cast<std::uint32_t>((ring + 1) * columns + segment);
            const std::uint32_t i0 = inner + static_cast<std::uint32_t>(ring * columns + segment);
            const std::uint32_t i1 = inner + static_cast<std::uint32_t>((ring + 1) * columns + segment);
            const float t0 = static_cast<float>(ring) / static_cast<float>(rings);
            const float t1 = static_cast<float>(ring + 1) / static_cast<float>(rings);
            add_oriented_quad(mesh, mesh.vertices[o0].position, mesh.vertices[o1].position, mesh.vertices[i1].position,
                              mesh.vertices[i0].position, outward, {0.0f, t0}, {0.0f, t1}, {1.0f, t1}, {1.0f, t0});
        }
    };
    stitch_edge(0, start_angle, true);
    stitch_edge(segments, start_angle + wrap, false);

    auto stitch_rim = [&](int ring, Vec3 outward) {
        for (int segment = 0; segment < segments; ++segment) {
            const std::uint32_t o0 = outer + static_cast<std::uint32_t>(ring * columns + segment);
            const std::uint32_t o1 = o0 + 1;
            const std::uint32_t i0 = inner + static_cast<std::uint32_t>(ring * columns + segment);
            const std::uint32_t i1 = i0 + 1;
            const float u0 = static_cast<float>(segment) / static_cast<float>(segments);
            const float u1 = static_cast<float>(segment + 1) / static_cast<float>(segments);
            add_oriented_quad(mesh, mesh.vertices[o0].position, mesh.vertices[o1].position, mesh.vertices[i1].position,
                              mesh.vertices[i0].position, outward, {u0, 0.0f}, {u1, 0.0f}, {u1, 1.0f}, {u0, 1.0f});
        }
    };
    stitch_rim(0, {0.0f, 1.0f, 0.0f});
    stitch_rim(rings, {0.0f, -1.0f, 0.0f});
    return mesh;
}

Mesh make_torso_plate_mesh(const std::string& name, float center_x, float center_z,
                           const std::vector<TorsoPlateSample>& samples, float thickness, float arc_degrees, bool front,
                           int segments, float hem_drop) {
    require(samples.size() >= 2, name + " torso plate needs at least two samples");
    require(thickness > 0.0f, name + " torso plate thickness must be greater than zero");
    require(arc_degrees > 40.0f && arc_degrees <= 360.0f, name + " torso plate arc is invalid");
    require(segments >= 4, name + " torso plate tessellation is invalid");
    require(hem_drop >= 0.0f && is_finite(hem_drop), name + " torso plate hem drop is invalid");
    for (const TorsoPlateSample& sample : samples) {
        require(is_finite(sample.y) && sample.radius_x > thickness && sample.radius_z > thickness && sample.keel >= 0.0f,
                name + " torso plate samples are invalid");
    }

    const int rings = static_cast<int>(samples.size()) - 1;
    const float wrap = arc_degrees * conventions::kPi / 180.0f;
    const float facing = front ? 1.0f : -1.0f;
    const float start_angle = -wrap * 0.5f;
    const int columns = segments + 1;
    const int rows = rings + 1;

    Mesh mesh;
    mesh.name = name;

    auto add_surface = [&](float bias, bool outward) {
        const std::uint32_t base = static_cast<std::uint32_t>(mesh.vertices.size());
        for (int ring = 0; ring < rows; ++ring) {
            const TorsoPlateSample& sample = samples[static_cast<std::size_t>(ring)];
            const float t = static_cast<float>(ring) / static_cast<float>(rings);
            const float rx = sample.radius_x + bias;
            const float rz = sample.radius_z + bias;
            for (int segment = 0; segment < columns; ++segment) {
                const float u = static_cast<float>(segment) / static_cast<float>(segments);
                const float angle = start_angle + wrap * u;
                const float centre = std::max(0.0f, std::cos(angle));
                float y = sample.y;
                if (ring == rings) {
                    y -= hem_drop * centre;
                }
                const float x = center_x + rx * std::sin(angle);
                const float z = center_z + facing * (rz * std::cos(angle) + sample.keel * centre * centre);
                Vec3 normal{std::sin(angle) / std::max(rx, 1.0e-4f), 0.0f,
                            facing * std::cos(angle) / std::max(rz, 1.0e-4f)};
                if (!outward) {
                    normal = normal * -1.0f;
                }
                mesh.vertices.push_back(make_vertex({x, y, z}, normal, {u, 1.0f - t}));
            }
        }
        for (int ring = 0; ring < rings; ++ring) {
            for (int segment = 0; segment < segments; ++segment) {
                const std::uint32_t i0 = base + static_cast<std::uint32_t>(ring * columns + segment);
                const std::uint32_t i1 = i0 + 1;
                const std::uint32_t i2 = base + static_cast<std::uint32_t>((ring + 1) * columns + segment);
                const std::uint32_t i3 = i2 + 1;
                if (front == outward) {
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
    const std::uint32_t inner = add_surface(-thickness, false);

    auto stitch_edge = [&](int segment, float angle, bool leading) {
        const float c = std::cos(angle);
        const float s = std::sin(angle);
        const Vec3 tangent{c, 0.0f, -facing * s};
        const Vec3 outward = leading ? tangent * -1.0f : tangent;
        for (int ring = 0; ring < rings; ++ring) {
            const std::uint32_t o0 = outer + static_cast<std::uint32_t>(ring * columns + segment);
            const std::uint32_t o1 = outer + static_cast<std::uint32_t>((ring + 1) * columns + segment);
            const std::uint32_t i0 = inner + static_cast<std::uint32_t>(ring * columns + segment);
            const std::uint32_t i1 = inner + static_cast<std::uint32_t>((ring + 1) * columns + segment);
            const float t0 = static_cast<float>(ring) / static_cast<float>(rings);
            const float t1 = static_cast<float>(ring + 1) / static_cast<float>(rings);
            add_oriented_quad(mesh, mesh.vertices[o0].position, mesh.vertices[o1].position, mesh.vertices[i1].position,
                              mesh.vertices[i0].position, outward, {0.0f, t0}, {0.0f, t1}, {1.0f, t1}, {1.0f, t0});
        }
    };
    stitch_edge(0, start_angle, true);
    stitch_edge(segments, start_angle + wrap, false);

    auto stitch_rim = [&](int ring, Vec3 outward) {
        for (int segment = 0; segment < segments; ++segment) {
            const std::uint32_t o0 = outer + static_cast<std::uint32_t>(ring * columns + segment);
            const std::uint32_t o1 = o0 + 1;
            const std::uint32_t i0 = inner + static_cast<std::uint32_t>(ring * columns + segment);
            const std::uint32_t i1 = i0 + 1;
            const float u0 = static_cast<float>(segment) / static_cast<float>(segments);
            const float u1 = static_cast<float>(segment + 1) / static_cast<float>(segments);
            add_oriented_quad(mesh, mesh.vertices[o0].position, mesh.vertices[o1].position, mesh.vertices[i1].position,
                              mesh.vertices[i0].position, outward, {u0, 0.0f}, {u1, 0.0f}, {u1, 1.0f}, {u0, 1.0f});
        }
    };
    stitch_rim(0, {0.0f, 1.0f, 0.0f});
    stitch_rim(rings, {0.0f, -1.0f, 0.0f});
    return mesh;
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
