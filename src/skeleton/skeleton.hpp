#pragma once

#include "geometry/mesh.hpp"
#include "skeleton/transform.hpp"

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace pcw {

class SkeletonError : public std::invalid_argument {
public:
    explicit SkeletonError(const std::string& message) : std::invalid_argument(message) {}
};

struct Bone {
    std::string name;
    int parent = -1;
    Transform local;
    Mat4 global_bind;
    Mat4 inverse_bind;
};

struct Skeleton {
    std::string name = "skeleton";
    std::vector<Bone> bones;
};

// Up to four joint influences, matching glTF JOINTS_0 / WEIGHTS_0.
struct SkinInfluence {
    std::uint16_t joints[4] = {0, 0, 0, 0};
    float weights[4] = {1.0f, 0.0f, 0.0f, 0.0f};
};

struct MeshSkin {
    std::string mesh_name;
    int bone_index = -1;
    std::vector<SkinInfluence> vertices;
};

// A generated model plus the skeleton and per-mesh skin data used to export it.
// The geometry Model itself stays independent of the skeleton.
struct SkinnedModel {
    Model model;
    Skeleton skeleton;
    std::vector<MeshSkin> skins;
};

int find_bone(const Skeleton& skeleton, const std::string& name);

Vec3 bone_bind_position(const Bone& bone);

// Recomputes global bind matrices from local transforms, then inverse bind
// matrices as the inverse of those globals. Parents must appear before children.
void compute_bind_pose(Skeleton& skeleton);

void validate_skeleton(const Skeleton& skeleton);

// Applies bind-pose skinning to one point. At the bind pose this must return
// the original point when the inverse bind matrices are correct.
Vec3 skin_point(const Skeleton& skeleton, Vec3 point, const SkinInfluence& influence);

void validate_skin_influences(const Skeleton& skeleton, const std::vector<SkinInfluence>& influences,
                              std::size_t expected_count);

void validate_skinned_model(const SkinnedModel& skinned);

}  // namespace pcw
