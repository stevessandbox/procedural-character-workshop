#include "character/import_mesh.hpp"

#include "geometry/validate.hpp"

#include <cgltf.h>

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

namespace pcw {
namespace {

[[noreturn]] void fail(const std::string& message) {
    throw std::runtime_error(message);
}

Vec3 transform_point(const cgltf_float m[16], Vec3 p) {
    return {m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12], m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13],
            m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14]};
}

Vec3 transform_normal(const cgltf_float m[16], Vec3 n) {
    // Inverse-transpose of the upper 3x3 keeps normals perpendicular under
    // non-uniform node scale. The proof assets use uniform or identity scale.
    const float a00 = m[0];
    const float a01 = m[4];
    const float a02 = m[8];
    const float a10 = m[1];
    const float a11 = m[5];
    const float a12 = m[9];
    const float a20 = m[2];
    const float a21 = m[6];
    const float a22 = m[10];
    const float c00 = a11 * a22 - a12 * a21;
    const float c01 = a12 * a20 - a10 * a22;
    const float c02 = a10 * a21 - a11 * a20;
    const float det = a00 * c00 + a01 * c01 + a02 * c02;
    if (std::fabs(det) <= 1.0e-12f) {
        return normalize(n);
    }
    const float i00 = c00 / det;
    const float i01 = (a02 * a21 - a01 * a22) / det;
    const float i02 = (a01 * a12 - a02 * a11) / det;
    const float i10 = c01 / det;
    const float i11 = (a00 * a22 - a02 * a20) / det;
    const float i12 = (a02 * a10 - a00 * a12) / det;
    const float i20 = c02 / det;
    const float i21 = (a01 * a20 - a00 * a21) / det;
    const float i22 = (a00 * a11 - a01 * a10) / det;
    return normalize({i00 * n.x + i10 * n.y + i20 * n.z, i01 * n.x + i11 * n.y + i21 * n.z,
                      i02 * n.x + i12 * n.y + i22 * n.z});
}

void recompute_normals(Mesh& mesh) {
    std::vector<Vec3> accumulated(mesh.vertices.size());
    for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
        const Vec3& a = mesh.vertices[mesh.indices[i]].position;
        const Vec3& b = mesh.vertices[mesh.indices[i + 1]].position;
        const Vec3& c = mesh.vertices[mesh.indices[i + 2]].position;
        const Vec3 face = cross(b - a, c - a);
        accumulated[mesh.indices[i]] = accumulated[mesh.indices[i]] + face;
        accumulated[mesh.indices[i + 1]] = accumulated[mesh.indices[i + 1]] + face;
        accumulated[mesh.indices[i + 2]] = accumulated[mesh.indices[i + 2]] + face;
    }
    for (std::size_t i = 0; i < mesh.vertices.size(); ++i) {
        mesh.vertices[i].normal = length(accumulated[i]) > 1.0e-8f ? normalize(accumulated[i]) : Vec3{0.0f, 1.0f, 0.0f};
    }
}

ImportedMesh import_primitive(const cgltf_primitive& primitive, const std::string& name, const cgltf_float world[16]) {
    if (primitive.type != cgltf_primitive_type_triangles) {
        fail("imported mesh '" + name + "' is not a triangle list");
    }
    const cgltf_accessor* positions = nullptr;
    const cgltf_accessor* normals = nullptr;
    const cgltf_accessor* uvs = nullptr;
    for (cgltf_size i = 0; i < primitive.attributes_count; ++i) {
        const cgltf_attribute& attribute = primitive.attributes[i];
        if (attribute.type == cgltf_attribute_type_position) {
            positions = attribute.data;
        } else if (attribute.type == cgltf_attribute_type_normal) {
            normals = attribute.data;
        } else if (attribute.type == cgltf_attribute_type_texcoord && attribute.index == 0) {
            uvs = attribute.data;
        }
    }
    if (positions == nullptr) {
        fail("imported mesh '" + name + "' has no POSITION attribute");
    }

    ImportedMesh imported;
    imported.mesh.name = name;
    imported.mesh.vertices.resize(positions->count);
    for (cgltf_size i = 0; i < positions->count; ++i) {
        float p[3] = {0.0f, 0.0f, 0.0f};
        float n[3] = {0.0f, 1.0f, 0.0f};
        float uv[2] = {0.0f, 0.0f};
        cgltf_accessor_read_float(positions, i, p, 3);
        if (normals != nullptr) {
            cgltf_accessor_read_float(normals, i, n, 3);
        }
        if (uvs != nullptr) {
            cgltf_accessor_read_float(uvs, i, uv, 2);
        }
        Vertex vertex;
        vertex.position = transform_point(world, {p[0], p[1], p[2]});
        vertex.normal = normals != nullptr ? transform_normal(world, {n[0], n[1], n[2]}) : Vec3{0.0f, 1.0f, 0.0f};
        // glTF stores V with an upper-left origin. PCW meshes use lower-left.
        vertex.uv = {uv[0], 1.0f - uv[1]};
        imported.mesh.vertices[i] = vertex;
    }

    if (primitive.indices != nullptr) {
        imported.mesh.indices.resize(primitive.indices->count);
        for (cgltf_size i = 0; i < primitive.indices->count; ++i) {
            imported.mesh.indices[i] = static_cast<std::uint32_t>(cgltf_accessor_read_index(primitive.indices, i));
        }
    } else {
        imported.mesh.indices.resize(positions->count);
        for (cgltf_size i = 0; i < positions->count; ++i) {
            imported.mesh.indices[i] = static_cast<std::uint32_t>(i);
        }
    }

    if (normals == nullptr) {
        recompute_normals(imported.mesh);
    }
    if (primitive.material != nullptr && primitive.material->name != nullptr) {
        imported.material_name = primitive.material->name;
    }

    const ValidationReport report = validate_mesh(imported.mesh);
    if (!report.ok()) {
        fail("imported mesh '" + name + "' failed validation: " + report.summary());
    }
    return imported;
}

void import_mesh_node(const cgltf_node& node, std::vector<ImportedMesh>& meshes) {
    if (node.mesh == nullptr) {
        return;
    }
    cgltf_float world[16];
    cgltf_node_transform_world(&node, world);
    const std::string base_name =
        node.name != nullptr && node.name[0] != '\0'
            ? node.name
            : (node.mesh->name != nullptr && node.mesh->name[0] != '\0' ? node.mesh->name : "imported_mesh");
    for (cgltf_size i = 0; i < node.mesh->primitives_count; ++i) {
        std::string name = base_name;
        if (node.mesh->primitives_count > 1) {
            name += "_" + std::to_string(i);
        }
        meshes.push_back(import_primitive(node.mesh->primitives[i], name, world));
    }
}

}  // namespace

std::string resolve_workshop_asset(const std::string& path) {
    namespace fs = std::filesystem;
    if (path.empty()) {
        fail("imported asset path is empty");
    }
    const fs::path requested(path);
    if (requested.is_absolute() && fs::exists(requested)) {
        return requested.string();
    }
    if (fs::exists(requested)) {
        return requested.string();
    }
    const fs::path parent = fs::path("..") / requested;
    if (fs::exists(parent)) {
        return parent.string();
    }
#ifdef PCW_SOURCE_DIR
    const fs::path rooted = fs::path(PCW_SOURCE_DIR) / requested;
    if (fs::exists(rooted)) {
        return rooted.string();
    }
#endif
    fail("imported asset '" + path + "' was not found");
}

std::vector<ImportedMesh> load_glb_meshes(const std::string& path) {
    const std::string resolved = resolve_workshop_asset(path);
    cgltf_options options{};
    cgltf_data* data = nullptr;
    if (cgltf_parse_file(&options, resolved.c_str(), &data) != cgltf_result_success) {
        fail("imported asset '" + path + "' could not be parsed");
    }
    if (cgltf_load_buffers(&options, data, resolved.c_str()) != cgltf_result_success) {
        cgltf_free(data);
        fail("imported asset '" + path + "' buffers could not be loaded");
    }
    if (cgltf_validate(data) != cgltf_result_success) {
        cgltf_free(data);
        fail("imported asset '" + path + "' failed glTF validation");
    }

    std::vector<ImportedMesh> meshes;
    try {
        if (data->nodes_count > 0) {
            for (cgltf_size i = 0; i < data->nodes_count; ++i) {
                import_mesh_node(data->nodes[i], meshes);
            }
        } else {
            cgltf_float identity[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
            for (cgltf_size m = 0; m < data->meshes_count; ++m) {
                const cgltf_mesh& mesh = data->meshes[m];
                const std::string base_name =
                    mesh.name != nullptr && mesh.name[0] != '\0' ? mesh.name : "imported_mesh";
                for (cgltf_size i = 0; i < mesh.primitives_count; ++i) {
                    std::string name = base_name;
                    if (mesh.primitives_count > 1) {
                        name += "_" + std::to_string(i);
                    }
                    meshes.push_back(import_primitive(mesh.primitives[i], name, identity));
                }
            }
        }
    } catch (...) {
        cgltf_free(data);
        throw;
    }
    cgltf_free(data);
    if (meshes.empty()) {
        fail("imported asset '" + path + "' contains no triangle meshes");
    }
    return meshes;
}

}  // namespace pcw
