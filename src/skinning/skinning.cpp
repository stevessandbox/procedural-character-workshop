#include "skinning/skinning.hpp"

#include "geometry/math.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace pcw {
namespace {

float distance_to_segment(Vec3 point, Vec3 start, Vec3 end) {
    const Vec3 span = end - start;
    const float span2 = length_squared(span);
    if (span2 <= 1.0e-12f) {
        return length(point - start);
    }
    float t = dot(point - start, span) / span2;
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    return length(point - (start + span * t));
}

Vec3 bone_leaf_end(const Skeleton& skeleton, std::size_t index) {
    const Bone& bone = skeleton.bones[index];
    const Vec3 origin = bone_bind_position(bone);
    Vec3 axis{bone.global_bind.m[4], bone.global_bind.m[5], bone.global_bind.m[6]};
    if (length(axis) <= 1.0e-6f) {
        axis = {0.0f, 1.0f, 0.0f};
    }
    float leaf = 0.06f;
    if (bone.parent >= 0) {
        leaf = std::max(0.04f, length(origin - bone_bind_position(skeleton.bones[static_cast<std::size_t>(bone.parent)])) *
                                   0.35f);
    }
    return origin + normalize(axis) * leaf;
}

struct ScoredBone {
    int bone = 0;
    float score = 0.0f;
};

bool invert_upper3x3(const Mat4& m, float out[9]) {
    const float a00 = m.m[0];
    const float a10 = m.m[1];
    const float a20 = m.m[2];
    const float a01 = m.m[4];
    const float a11 = m.m[5];
    const float a21 = m.m[6];
    const float a02 = m.m[8];
    const float a12 = m.m[9];
    const float a22 = m.m[10];
    const float c00 = a11 * a22 - a12 * a21;
    const float c01 = a12 * a20 - a10 * a22;
    const float c02 = a10 * a21 - a11 * a20;
    const float det = a00 * c00 + a01 * c01 + a02 * c02;
    if (std::fabs(det) <= 1.0e-12f) {
        return false;
    }
    const float inv = 1.0f / det;
    out[0] = c00 * inv;
    out[1] = (a02 * a21 - a01 * a22) * inv;
    out[2] = (a01 * a12 - a02 * a11) * inv;
    out[3] = c01 * inv;
    out[4] = (a00 * a22 - a02 * a20) * inv;
    out[5] = (a02 * a10 - a00 * a12) * inv;
    out[6] = c02 * inv;
    out[7] = (a01 * a20 - a00 * a21) * inv;
    out[8] = (a00 * a11 - a01 * a10) * inv;
    return true;
}

Vec3 transform_normal(const Mat4& blended, Vec3 normal) {
    float inverse[9];
    if (!invert_upper3x3(blended, inverse)) {
        return normalize(normal);
    }
    // Inverse transpose of the linear part. `inverse` is stored row-major, so
    // multiplying by the transpose uses columns of the inverse.
    const Vec3 transformed{
        inverse[0] * normal.x + inverse[3] * normal.y + inverse[6] * normal.z,
        inverse[1] * normal.x + inverse[4] * normal.y + inverse[7] * normal.z,
        inverse[2] * normal.x + inverse[5] * normal.y + inverse[8] * normal.z,
    };
    const Vec3 unit = normalize(transformed);
    return length(unit) > 0.0f ? unit : normalize(normal);
}

}  // namespace

std::vector<BoneSegment> make_bone_segments(const Skeleton& skeleton) {
    std::vector<BoneSegment> segments;
    std::vector<int> child_counts(skeleton.bones.size(), 0);
    for (const Bone& bone : skeleton.bones) {
        if (bone.parent >= 0) {
            ++child_counts[static_cast<std::size_t>(bone.parent)];
        }
    }

    for (std::size_t i = 0; i < skeleton.bones.size(); ++i) {
        // A root locator that only parents the deforming hierarchy does not
        // receive skin segments. Otherwise a ground-level root can pull limb
        // vertices toward the origin.
        if (skeleton.bones[i].parent < 0 && child_counts[i] > 0) {
            continue;
        }
        const Vec3 start = bone_bind_position(skeleton.bones[i]);
        bool added = false;
        for (std::size_t child = 0; child < skeleton.bones.size(); ++child) {
            if (skeleton.bones[child].parent != static_cast<int>(i)) {
                continue;
            }
            BoneSegment segment;
            segment.bone_index = static_cast<int>(i);
            segment.start = start;
            segment.end = bone_bind_position(skeleton.bones[child]);
            segment.radius = std::max(0.03f, length(segment.end - segment.start) * 0.22f);
            segments.push_back(segment);
            added = true;
        }
        if (!added || child_counts[i] == 0) {
            BoneSegment leaf;
            leaf.bone_index = static_cast<int>(i);
            leaf.start = start;
            leaf.end = bone_leaf_end(skeleton, i);
            leaf.radius = 0.04f;
            segments.push_back(leaf);
        }
    }
    return segments;
}

void normalize_influence(SkinInfluence& influence) {
    float sum = 0.0f;
    for (int i = 0; i < 4; ++i) {
        if (influence.weights[i] < 0.0f) {
            influence.weights[i] = 0.0f;
        }
        sum += influence.weights[i];
    }
    if (sum <= 0.0f) {
        influence.joints[0] = 0;
        influence.weights[0] = 1.0f;
        influence.joints[1] = influence.joints[2] = influence.joints[3] = 0;
        influence.weights[1] = influence.weights[2] = influence.weights[3] = 0.0f;
        return;
    }
    for (int i = 0; i < 4; ++i) {
        influence.weights[i] /= sum;
    }
}

std::vector<SkinInfluence> assign_skin_weights(const Mesh& mesh, const Skeleton& skeleton,
                                               const SkinWeightOptions& options) {
    if (skeleton.bones.empty()) {
        throw SkeletonError("cannot assign skin weights without bones");
    }
    if (options.radius_scale <= 0.0f || options.minimum_radius <= 0.0f || options.falloff_power <= 0.0f) {
        throw SkeletonError("skin weight options must be positive");
    }

    const std::vector<BoneSegment> segments = make_bone_segments(skeleton);
    std::vector<SkinInfluence> influences(mesh.vertices.size());

    for (std::size_t vertex_index = 0; vertex_index < mesh.vertices.size(); ++vertex_index) {
        const Vec3 point = mesh.vertices[vertex_index].position;
        std::vector<float> bone_distance(skeleton.bones.size(), std::numeric_limits<float>::max());
        for (const BoneSegment& segment : segments) {
            const float distance = distance_to_segment(point, segment.start, segment.end);
            float& nearest = bone_distance[static_cast<std::size_t>(segment.bone_index)];
            nearest = std::min(nearest, distance);
        }

        float nearest_distance = std::numeric_limits<float>::max();
        int nearest_bone = 0;
        for (std::size_t bone = 0; bone < bone_distance.size(); ++bone) {
            if (bone_distance[bone] < nearest_distance) {
                nearest_distance = bone_distance[bone];
                nearest_bone = static_cast<int>(bone);
            }
        }

        const float blend_width =
            std::max(options.minimum_radius, nearest_distance * options.radius_scale);
        std::vector<ScoredBone> ranked;
        ranked.reserve(bone_distance.size());
        for (std::size_t bone = 0; bone < bone_distance.size(); ++bone) {
            if (bone_distance[bone] > nearest_distance + blend_width) {
                continue;
            }
            const float t = 1.0f - (bone_distance[bone] - nearest_distance) / blend_width;
            ranked.push_back({static_cast<int>(bone), std::pow(std::max(t, 0.0f), options.falloff_power)});
        }
        if (ranked.empty()) {
            ranked.push_back({nearest_bone, 1.0f});
        }

        std::sort(ranked.begin(), ranked.end(),
                  [](const ScoredBone& a, const ScoredBone& b) { return a.score > b.score; });

        SkinInfluence influence;
        influence.weights[0] = influence.weights[1] = influence.weights[2] = influence.weights[3] = 0.0f;
        const std::size_t count = std::min<std::size_t>(4, ranked.size());
        for (std::size_t i = 0; i < count; ++i) {
            influence.joints[i] = static_cast<std::uint16_t>(ranked[i].bone);
            influence.weights[i] = ranked[i].score;
        }
        normalize_influence(influence);
        influences[vertex_index] = influence;
    }
    return influences;
}

Mesh deform_mesh(const Mesh& mesh, const MeshSkin& skin, const Skeleton& skeleton,
                 const std::vector<Mat4>& posed_globals) {
    if (skin.vertices.size() != mesh.vertices.size()) {
        throw SkeletonError("skin influence count does not match the vertex count");
    }
    if (posed_globals.size() != skeleton.bones.size()) {
        throw SkeletonError("posed globals do not match the skeleton");
    }

    Mesh deformed = mesh;
    for (std::size_t i = 0; i < mesh.vertices.size(); ++i) {
        const SkinInfluence& influence = skin.vertices[i];
        Mat4 blended{};
        for (int k = 0; k < 16; ++k) {
            blended.m[k] = 0.0f;
        }
        float weight_sum = 0.0f;
        for (int slot = 0; slot < 4; ++slot) {
            const float weight = influence.weights[slot];
            if (weight <= 0.0f) {
                continue;
            }
            if (influence.joints[slot] >= skeleton.bones.size()) {
                throw SkeletonError("skin influence refers to a missing bone");
            }
            const Mat4 joint = mat4_multiply(posed_globals[influence.joints[slot]],
                                             skeleton.bones[influence.joints[slot]].inverse_bind);
            for (int k = 0; k < 16; ++k) {
                blended.m[k] += joint.m[k] * weight;
            }
            weight_sum += weight;
        }
        if (weight_sum <= 0.0f) {
            throw SkeletonError("skin influence has no positive weight");
        }
        if (std::fabs(weight_sum - 1.0f) > 1.0e-4f) {
            for (int k = 0; k < 16; ++k) {
                blended.m[k] /= weight_sum;
            }
        }
        deformed.vertices[i].position = mat4_transform_point(blended, mesh.vertices[i].position);
        deformed.vertices[i].normal = transform_normal(blended, mesh.vertices[i].normal);
    }
    return deformed;
}

Model deform_skinned_model(const SkinnedModel& skinned, const std::vector<Mat4>& posed_globals) {
    Model deformed = skinned.model;
    if (skinned.skins.size() != skinned.model.meshes.size()) {
        throw SkeletonError("each mesh must have a matching skin binding");
    }
    for (std::size_t i = 0; i < deformed.meshes.size(); ++i) {
        deformed.meshes[i] =
            deform_mesh(skinned.model.meshes[i], skinned.skins[i], skinned.skeleton, posed_globals);
    }
    return deformed;
}

}  // namespace pcw
