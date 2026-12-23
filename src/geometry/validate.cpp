#include "geometry/validate.hpp"

#include <cmath>
#include <sstream>

namespace pcw {
namespace {

void add_error(ValidationReport& report, const char* code, const std::string& message) {
    report.issues.push_back({ValidationSeverity::Error, code, message});
}

void add_warning(ValidationReport& report, const char* code, const std::string& message) {
    report.issues.push_back({ValidationSeverity::Warning, code, message});
}

Vec3 triangle_normal(const Vertex& a, const Vertex& b, const Vertex& c) {
    return cross(b.position - a.position, c.position - a.position);
}

}  // namespace

bool ValidationReport::ok() const {
    for (const ValidationIssue& issue : issues) {
        if (issue.severity == ValidationSeverity::Error) {
            return false;
        }
    }
    return true;
}

std::string ValidationReport::summary() const {
    if (issues.empty()) {
        return "mesh is valid";
    }

    std::ostringstream out;
    out << issues.size() << " issue(s)";
    for (const ValidationIssue& issue : issues) {
        out << "; " << issue.code << ": " << issue.message;
    }
    return out.str();
}

ValidationReport validate_mesh(const Mesh& mesh, const ValidationOptions& options) {
    ValidationReport report;
    const std::string mesh_name = mesh.name.empty() ? "<unnamed>" : mesh.name;

    if (mesh.vertices.empty()) {
        add_error(report, "empty_vertices", mesh_name + " has no vertices");
    }
    if (mesh.indices.empty()) {
        add_error(report, "empty_indices", mesh_name + " has no indices");
    }
    if (!mesh.indices.empty() && mesh.indices.size() % 3 != 0) {
        add_error(report, "incomplete_triangles",
                  mesh_name + " index count is not a multiple of 3");
    }

    for (std::size_t i = 0; i < mesh.vertices.size(); ++i) {
        const Vertex& vertex = mesh.vertices[i];
        if (!is_finite(vertex.position)) {
            add_error(report, "non_finite_position",
                      mesh_name + " vertex " + std::to_string(i) + " has a non-finite position");
        }
        if (options.require_uvs && !is_finite(vertex.uv)) {
            add_error(report, "non_finite_uv",
                      mesh_name + " vertex " + std::to_string(i) + " has a non-finite UV");
        }
        if (options.require_normals) {
            if (!is_finite(vertex.normal)) {
                add_error(report, "non_finite_normal",
                          mesh_name + " vertex " + std::to_string(i) + " has a non-finite normal");
            } else {
                const float normal_length = length(vertex.normal);
                if (normal_length <= 0.0f) {
                    add_error(report, "zero_normal",
                              mesh_name + " vertex " + std::to_string(i) + " has a zero-length normal");
                } else if (options.require_unit_normals &&
                           std::fabs(normal_length - 1.0f) > options.normal_length_tolerance) {
                    add_error(report, "non_unit_normal",
                              mesh_name + " vertex " + std::to_string(i) +
                                  " normal length is " + std::to_string(normal_length));
                }
            }
        }
    }

    const std::uint32_t vertex_count = static_cast<std::uint32_t>(mesh.vertices.size());
    const std::size_t usable_index_count = mesh.indices.size() - (mesh.indices.size() % 3);
    for (std::size_t i = 0; i < mesh.indices.size(); ++i) {
        if (mesh.indices[i] >= vertex_count) {
            add_error(report, "invalid_index",
                      mesh_name + " index " + std::to_string(i) + " refers to vertex " +
                          std::to_string(mesh.indices[i]) + ", but the mesh has " +
                          std::to_string(vertex_count) + " vertices");
        }
    }

    for (std::size_t tri = 0; tri < usable_index_count / 3; ++tri) {
        const std::uint32_t i0 = mesh.indices[tri * 3 + 0];
        const std::uint32_t i1 = mesh.indices[tri * 3 + 1];
        const std::uint32_t i2 = mesh.indices[tri * 3 + 2];
        if (i0 >= vertex_count || i1 >= vertex_count || i2 >= vertex_count) {
            continue;
        }
        if (i0 == i1 || i1 == i2 || i2 == i0) {
            add_error(report, "degenerate_triangle",
                      mesh_name + " triangle " + std::to_string(tri) + " repeats a vertex index");
            continue;
        }

        const Vertex& a = mesh.vertices[i0];
        const Vertex& b = mesh.vertices[i1];
        const Vertex& c = mesh.vertices[i2];
        if (!is_finite(a.position) || !is_finite(b.position) || !is_finite(c.position)) {
            continue;
        }

        const Vec3 face_cross = triangle_normal(a, b, c);
        const float area2 = length(face_cross);
        if (area2 <= options.degenerate_area_epsilon) {
            add_error(report, "degenerate_triangle",
                      mesh_name + " triangle " + std::to_string(tri) + " has near-zero area");
            continue;
        }

        if (options.check_winding_against_normals && options.require_normals) {
            const Vec3 face_normal = face_cross * (1.0f / area2);
            const Vec3 average_normal = normalize(a.normal + b.normal + c.normal);
            if (length(average_normal) > 0.0f && dot(face_normal, average_normal) <= 0.0f) {
                add_error(report, "winding_mismatch",
                          mesh_name + " triangle " + std::to_string(tri) +
                              " winding disagrees with its vertex normals");
            }
        }
    }

    if (mesh.material_index > 0 && mesh_name == "<unnamed>") {
        add_warning(report, "unnamed_mesh", "unnamed mesh uses a non-default material index");
    }

    return report;
}

ValidationReport validate_model(const Model& model, const ValidationOptions& options) {
    ValidationReport report;
    if (model.meshes.empty()) {
        add_error(report, "empty_model", "model has no meshes");
    }
    if (model.materials.empty()) {
        add_error(report, "missing_materials", "model has no materials");
    }

    for (std::size_t i = 0; i < model.materials.size(); ++i) {
        const Material& material = model.materials[i];
        if (!is_finite(material.base_color) || !is_finite(material.metallic) ||
            !is_finite(material.roughness) || !is_finite(material.alpha)) {
            add_error(report, "invalid_material",
                      "material " + std::to_string(i) + " has a non-finite value");
        }
    }

    for (const Mesh& mesh : model.meshes) {
        if (!model.materials.empty() && mesh.material_index >= model.materials.size()) {
            add_error(report, "invalid_material_index",
                      (mesh.name.empty() ? "<unnamed>" : mesh.name) +
                          " references material " + std::to_string(mesh.material_index));
        }
        ValidationReport mesh_report = validate_mesh(mesh, options);
        report.issues.insert(report.issues.end(), mesh_report.issues.begin(), mesh_report.issues.end());
    }

    return report;
}

}  // namespace pcw
