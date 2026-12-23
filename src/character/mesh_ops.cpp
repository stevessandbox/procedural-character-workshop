#include "character/mesh_ops.hpp"

#include "geometry/primitives.hpp"
#include "humanoid/params.hpp"

#include <cmath>

namespace pcw {
namespace {

struct Frame {
    Vec3 x;
    Vec3 y;
    Vec3 z;
};

void place_mesh(Mesh& mesh, Vec3 center, const Frame& frame) {
    for (Vertex& vertex : mesh.vertices) {
        vertex.position = frame.x * vertex.position.x + frame.y * vertex.position.y + frame.z * vertex.position.z + center;
        vertex.normal = normalize(frame.x * vertex.normal.x + frame.y * vertex.normal.y + frame.z * vertex.normal.z);
    }
}

}  // namespace

void append_mesh(Mesh& destination, const Mesh& source) {
    const std::uint32_t base = static_cast<std::uint32_t>(destination.vertices.size());
    destination.vertices.insert(destination.vertices.end(), source.vertices.begin(), source.vertices.end());
    for (std::uint32_t index : source.indices) {
        destination.indices.push_back(base + index);
    }
}

void transform_mesh(Mesh& mesh, const Mat4& transform) {
    const Mat4 inverse = mat4_inverse_affine(transform);
    for (Vertex& vertex : mesh.vertices) {
        vertex.position = mat4_transform_point(transform, vertex.position);
        const Vec3 normal{
            inverse.m[0] * vertex.normal.x + inverse.m[1] * vertex.normal.y + inverse.m[2] * vertex.normal.z,
            inverse.m[4] * vertex.normal.x + inverse.m[5] * vertex.normal.y + inverse.m[6] * vertex.normal.z,
            inverse.m[8] * vertex.normal.x + inverse.m[9] * vertex.normal.y + inverse.m[10] * vertex.normal.z,
        };
        vertex.normal = normalize(normal);
    }
}

void translate_mesh(Mesh& mesh, Vec3 offset) {
    for (Vertex& vertex : mesh.vertices) {
        vertex.position = vertex.position + offset;
    }
}

void scale_mesh(Mesh& mesh, Vec3 scale) {
    for (Vertex& vertex : mesh.vertices) {
        vertex.position = {vertex.position.x * scale.x, vertex.position.y * scale.y, vertex.position.z * scale.z};
        vertex.normal = normalize({vertex.normal.x / scale.x, vertex.normal.y / scale.y, vertex.normal.z / scale.z});
    }
}

void rotate_mesh(Mesh& mesh, Quat rotation) {
    for (Vertex& vertex : mesh.vertices) {
        vertex.position = quat_rotate(rotation, vertex.position);
        vertex.normal = normalize(quat_rotate(rotation, vertex.normal));
    }
}

Mesh make_oriented_cylinder_mesh(const std::string& name, Vec3 start, Vec3 end, float radius, int segments) {
    const Vec3 delta = end - start;
    const float height = length(delta);
    if (height <= 1.0e-4f) {
        throw HumanoidError(name + " cylinder length is too small");
    }
    CylinderParams params;
    params.radius = radius;
    params.height = height;
    params.segments = segments;
    params.capped = true;
    params.name = name;
    Mesh mesh = make_cylinder(params);
    const Vec3 y = normalize(delta);
    const Vec3 reference = std::fabs(y.z) < 0.9f ? Vec3{0.0f, 0.0f, 1.0f} : Vec3{0.0f, 1.0f, 0.0f};
    Frame frame;
    frame.y = y;
    frame.x = normalize(cross(y, reference));
    frame.z = cross(frame.x, frame.y);
    place_mesh(mesh, (start + end) * 0.5f, frame);
    mesh.name = name;
    return mesh;
}

Mesh inflate_mesh(const Mesh& mesh, float amount) {
    Mesh inflated = mesh;
    for (Vertex& vertex : inflated.vertices) {
        vertex.position = vertex.position + vertex.normal * amount;
    }
    return inflated;
}

}  // namespace pcw
