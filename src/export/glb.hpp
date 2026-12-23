#pragma once

#include "animation/animation.hpp"
#include "geometry/mesh.hpp"
#include "skeleton/skeleton.hpp"

#include <string>
#include <vector>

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

// Writes a skinned glTF 2.0 binary file: joint nodes, one skin, inverse bind
// matrices, and JOINTS_0 / WEIGHTS_0 on each mesh. Static export_glb is unchanged.
ExportResult export_skinned_glb(const SkinnedModel& skinned, const std::string& path);

// Writes a skinned GLB that also contains the supplied animation clips.
// Static export_glb and unanimated skinned export remain unchanged.
ExportResult export_animated_glb(const SkinnedModel& skinned, const std::vector<AnimationClip>& clips,
                                 const std::string& path);

}  // namespace pcw
