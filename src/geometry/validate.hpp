#pragma once

#include "geometry/mesh.hpp"

#include <string>
#include <vector>

namespace pcw {

enum class ValidationSeverity {
    Error,
    Warning,
};

struct ValidationIssue {
    ValidationSeverity severity = ValidationSeverity::Error;
    std::string code;
    std::string message;
};

struct ValidationReport {
    std::vector<ValidationIssue> issues;

    bool ok() const;
    std::string summary() const;
};

struct ValidationOptions {
    bool require_normals = true;
    bool require_uvs = true;
    bool require_unit_normals = true;
    bool check_winding_against_normals = true;
    float normal_length_tolerance = 1.0e-3f;
    float degenerate_area_epsilon = 1.0e-12f;
};

ValidationReport validate_mesh(const Mesh& mesh, const ValidationOptions& options = {});
ValidationReport validate_model(const Model& model, const ValidationOptions& options = {});

}  // namespace pcw
