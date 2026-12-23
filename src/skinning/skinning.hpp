#pragma once

#include "skeleton/skeleton.hpp"

#include <vector>

namespace pcw {

struct SkinWeightOptions {
    // A bone may influence a vertex only when it is within this extra
    // distance of the nearest bone. The window is max(minimum_radius,
    // nearest_distance * radius_scale). Larger values blend farther.
    float radius_scale = 0.85f;
    float minimum_radius = 0.045f;
    float falloff_power = 2.0f;
};

struct BoneSegment {
    int bone_index = -1;
    Vec3 start;
    Vec3 end;
    float radius = 0.05f;
};

// Builds bind-pose bone segments from parent/child joint positions.
// A root bone that has children is treated as a locator and is omitted.
std::vector<BoneSegment> make_bone_segments(const Skeleton& skeleton);

// Assigns up to four normalised influences from vertex positions and bone
// segments. Each bone uses its nearest segment distance. Only bones within
// a local window of the nearest bone are kept, so distant joints cannot
// pull a limb. Scores use (1 - (distance - nearest) / window) ^ falloff_power.
// The strongest four bones are kept and the weights are normalised. The
// result is deterministic for a given mesh and skeleton.
std::vector<SkinInfluence> assign_skin_weights(const Mesh& mesh, const Skeleton& skeleton,
                                               const SkinWeightOptions& options = {});

void normalize_influence(SkinInfluence& influence);

// Linear blend skinning of one mesh. Bind-pose geometry is left unchanged.
// Normals are transformed by the inverse transpose of the blended skin matrix.
Mesh deform_mesh(const Mesh& mesh, const MeshSkin& skin, const Skeleton& skeleton,
                 const std::vector<Mat4>& posed_globals);

Model deform_skinned_model(const SkinnedModel& skinned, const std::vector<Mat4>& posed_globals);

}  // namespace pcw
