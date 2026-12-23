#pragma once

#include "geometry/math.hpp"
#include "geometry/mesh.hpp"

#include <string>
#include <vector>

namespace pcw {

// One mesh loaded from an external GLB/glTF file. The mesh keeps its authored
// name, geometry, normals, and UVs. `material_name` is the source material name
// when the file provides one.
struct ImportedMesh {
    Mesh mesh;
    std::string material_name;
};

// Reusable reference to an authored asset. Assembly loads the file, places the
// meshes, assigns materials, and binds them without hardcoding a character.
struct ImportedAssetRef {
    std::string path;
    std::string material = "steel_blackened";
    std::string bone = "chest";
    bool rigid = true;
    Vec3 translation{};
    float uniform_scale = 1.0f;
};

// Resolves a workshop-relative asset path from the current directory, the
// parent directory, or the configured source root.
std::string resolve_workshop_asset(const std::string& path);

// Loads triangle meshes from a GLB or glTF file. Throws std::runtime_error if
// the file is missing, unreadable, or contains no usable mesh.
std::vector<ImportedMesh> load_glb_meshes(const std::string& path);

}  // namespace pcw
