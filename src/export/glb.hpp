#pragma once

#include "geometry/mesh.hpp"

#include <string>

namespace pcw {

struct ExportResult {
    bool ok = false;
    std::string error;
};

// Writes a glTF 2.0 binary (.glb) file.
// Geometry generation does not depend on this module.
// Mesh UVs are converted from the core lower-left convention to glTF's
// upper-left texture origin during export.
ExportResult export_glb(const Model& model, const std::string& path);

}  // namespace pcw
