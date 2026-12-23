#include "skeleton/skeleton.hpp"

#include "geometry/math.hpp"

#include <cmath>
#include <unordered_set>

namespace pcw {
namespace {

constexpr float kBindTolerance = 1.0e-4f;

bool nearly_identity(const Mat4& matrix) {
    const Mat4 identity = mat4_identity();
    for (int i = 0; i < 16; ++i) {
        if (std::fabs(matrix.m[i] - identity.m[i]) > kBindTolerance) {
            return false;
        }
    }
    return true;
}

bool finite_transform(const Transform& transform) {
    return is_finite(transform.translation) && is_finite(transform.scale) && is_finite(transform.rotation.x) &&
           is_finite(transform.rotation.y) && is_finite(transform.rotation.z) && is_finite(transform.rotation.w);
}

}  // namespace

int find_bone(const Skeleton& skeleton, const std::string& name) {
    for (std::size_t i = 0; i < skeleton.bones.size(); ++i) {
        if (skeleton.bones[i].name == name) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

Vec3 bone_bind_position(const Bone& bone) {
    return {bone.global_bind.m[12], bone.global_bind.m[13], bone.global_bind.m[14]};
}

void compute_bind_pose(Skeleton& skeleton) {
    for (std::size_t i = 0; i < skeleton.bones.size(); ++i) {
        Bone& bone = skeleton.bones[i];
        if (bone.parent >= static_cast<int>(i)) {
            throw SkeletonError("bone '" + bone.name + "' must list its parent before itself");
        }
        const Mat4 local = mat4_from_trs(bone.local);
        if (bone.parent < 0) {
            bone.global_bind = local;
        } else {
            bone.global_bind = mat4_multiply(skeleton.bones[static_cast<std::size_t>(bone.parent)].global_bind, local);
        }
        bone.inverse_bind = mat4_inverse_affine(bone.global_bind);
    }
}

void validate_skeleton(const Skeleton& skeleton) {
    if (skeleton.bones.empty()) {
        throw SkeletonError("skeleton has no bones");
    }

    std::unordered_set<std::string> names;
    int roots = 0;
    for (std::size_t i = 0; i < skeleton.bones.size(); ++i) {
        const Bone& bone = skeleton.bones[i];
        if (bone.name.empty()) {
            throw SkeletonError("bone " + std::to_string(i) + " has an empty name");
        }
        if (!names.insert(bone.name).second) {
            throw SkeletonError("duplicate bone name '" + bone.name + "'");
        }
        if (bone.parent < -1 || bone.parent >= static_cast<int>(skeleton.bones.size())) {
            throw SkeletonError("bone '" + bone.name + "' has an invalid parent index");
        }
        if (bone.parent == static_cast<int>(i)) {
            throw SkeletonError("bone '" + bone.name + "' cannot parent itself");
        }
        if (bone.parent >= static_cast<int>(i)) {
            throw SkeletonError("bone '" + bone.name + "' must appear after its parent");
        }
        if (bone.parent < 0) {
            ++roots;
        }
        if (!finite_transform(bone.local)) {
            throw SkeletonError("bone '" + bone.name + "' has a non-finite local transform");
        }
        if (bone.local.scale.x <= 0.0f || bone.local.scale.y <= 0.0f || bone.local.scale.z <= 0.0f) {
            throw SkeletonError("bone '" + bone.name + "' has a non-positive scale");
        }

        const Mat4 expected_local = mat4_from_trs(bone.local);
        const Mat4 expected_global =
            bone.parent < 0 ? expected_local
                            : mat4_multiply(skeleton.bones[static_cast<std::size_t>(bone.parent)].global_bind,
                                            expected_local);
        for (int k = 0; k < 16; ++k) {
            if (std::fabs(expected_global.m[k] - bone.global_bind.m[k]) > kBindTolerance) {
                throw SkeletonError("bone '" + bone.name + "' global bind matrix does not match its local chain");
            }
        }
        if (!nearly_identity(mat4_multiply(bone.global_bind, bone.inverse_bind)) ||
            !nearly_identity(mat4_multiply(bone.inverse_bind, bone.global_bind))) {
            throw SkeletonError("bone '" + bone.name + "' inverse bind matrix does not restore the bind pose");
        }
    }
    if (roots == 0) {
        throw SkeletonError("skeleton has no root bone");
    }
}

Vec3 skin_point(const Skeleton& skeleton, Vec3 point, const SkinInfluence& influence) {
    Vec3 result{};
    float weight_sum = 0.0f;
    for (int i = 0; i < 4; ++i) {
        const float weight = influence.weights[i];
        if (weight == 0.0f) {
            continue;
        }
        if (influence.joints[i] >= skeleton.bones.size()) {
            throw SkeletonError("skin influence refers to a missing bone");
        }
        const Bone& bone = skeleton.bones[influence.joints[i]];
        const Mat4 joint = mat4_multiply(bone.global_bind, bone.inverse_bind);
        result = result + mat4_transform_point(joint, point) * weight;
        weight_sum += weight;
    }
    if (weight_sum <= 0.0f) {
        throw SkeletonError("skin influence has no positive weight");
    }
    return result * (1.0f / weight_sum);
}

void validate_skin_influences(const Skeleton& skeleton, const std::vector<SkinInfluence>& influences,
                              std::size_t expected_count) {
    if (influences.size() != expected_count) {
        throw SkeletonError("skin influence count does not match the vertex count");
    }
    for (const SkinInfluence& influence : influences) {
        float sum = 0.0f;
        int used = 0;
        for (int i = 0; i < 4; ++i) {
            if (!is_finite(influence.weights[i]) || influence.weights[i] < 0.0f) {
                throw SkeletonError("skin weight is negative or non-finite");
            }
            if (influence.weights[i] > 0.0f) {
                if (influence.joints[i] >= skeleton.bones.size()) {
                    throw SkeletonError("skin influence refers to a missing bone");
                }
                ++used;
            }
            sum += influence.weights[i];
        }
        if (used == 0 || std::fabs(sum - 1.0f) > 1.0e-4f) {
            throw SkeletonError("skin weights must be normalised and use at least one joint");
        }
    }
}

void validate_skinned_model(const SkinnedModel& skinned) {
    validate_skeleton(skinned.skeleton);
    if (skinned.skins.size() != skinned.model.meshes.size()) {
        throw SkeletonError("each mesh must have a matching skin binding");
    }
    for (std::size_t i = 0; i < skinned.model.meshes.size(); ++i) {
        const Mesh& mesh = skinned.model.meshes[i];
        const MeshSkin& skin = skinned.skins[i];
        if (skin.mesh_name != mesh.name) {
            throw SkeletonError("skin binding name does not match mesh '" + mesh.name + "'");
        }
        if (skin.bone_index < 0 || skin.bone_index >= static_cast<int>(skinned.skeleton.bones.size())) {
            throw SkeletonError("mesh '" + mesh.name + "' is bound to a missing bone");
        }
        validate_skin_influences(skinned.skeleton, skin.vertices, mesh.vertices.size());
    }
}

}  // namespace pcw
