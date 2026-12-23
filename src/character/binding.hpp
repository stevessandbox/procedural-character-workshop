#pragma once

#include <string>

namespace pcw {

enum class MeshBindMode {
    SkinnedAuto,
    RigidToBone,
};

struct MeshBindTarget {
    MeshBindMode mode = MeshBindMode::SkinnedAuto;
    std::string bone;
};

// Default material name for an assembled mesh. Unknown names fall back to skin.
std::string material_name_for_mesh(const std::string& mesh_name);

// Default binding for an assembled mesh. Body, clothing, and gauntlets stay
// skinned. Plate pieces bind rigidly to one bone.
MeshBindTarget bind_target_for_mesh(const std::string& mesh_name);

}  // namespace pcw
