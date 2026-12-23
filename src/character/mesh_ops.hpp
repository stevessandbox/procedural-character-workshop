#pragma once

#include "geometry/mesh.hpp"
#include "skeleton/transform.hpp"

namespace pcw {

void append_mesh(Mesh& destination, const Mesh& source);
void transform_mesh(Mesh& mesh, const Mat4& transform);
void translate_mesh(Mesh& mesh, Vec3 offset);
void scale_mesh(Mesh& mesh, Vec3 scale);
void rotate_mesh(Mesh& mesh, Quat rotation);
Mesh make_oriented_cylinder_mesh(const std::string& name, Vec3 start, Vec3 end, float radius, int segments = 12);
Mesh inflate_mesh(const Mesh& mesh, float amount);

}  // namespace pcw
