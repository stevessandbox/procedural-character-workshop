#pragma once

#include "geometry/material.hpp"
#include "geometry/math.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace pcw {

struct Vertex {
    Vec3 position;
    Vec3 normal;
    Vec2 uv;
};

// Indexed triangle mesh. Indices address `vertices` and must form triangles.
struct Mesh {
    std::string name;
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    std::uint32_t material_index = 0;
};

// A model is the exportable assembly of meshes and materials.
// Geometry generation fills Mesh values; export consumes a Model.
struct Model {
    std::string name;
    std::vector<Mesh> meshes;
    std::vector<Material> materials;
};

inline std::size_t triangle_count(const Mesh& mesh) {
    return mesh.indices.size() / 3;
}

}  // namespace pcw
