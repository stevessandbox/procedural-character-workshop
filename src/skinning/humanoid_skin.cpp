#include "skinning/humanoid_skin.hpp"

#include "humanoid/deformable.hpp"
#include "skeleton/humanoid_skeleton.hpp"
#include "skinning/skinning.hpp"

#include <utility>
#include <vector>

namespace pcw {
namespace {

int dominant_bone(const std::vector<SkinInfluence>& influences) {
    std::vector<float> scores;
    for (const SkinInfluence& influence : influences) {
        for (int i = 0; i < 4; ++i) {
            if (influence.weights[i] <= 0.0f) {
                continue;
            }
            if (influence.joints[i] >= scores.size()) {
                scores.resize(influence.joints[i] + 1, 0.0f);
            }
            scores[influence.joints[i]] += influence.weights[i];
        }
    }
    int best = 0;
    float best_score = -1.0f;
    for (std::size_t i = 0; i < scores.size(); ++i) {
        if (scores[i] > best_score) {
            best_score = scores[i];
            best = static_cast<int>(i);
        }
    }
    return best;
}

}  // namespace

SkinnedModel make_skinned_deformable_humanoid(const HumanoidParams& params) {
    SkinnedModel skinned;
    skinned.model = make_deformable_humanoid(params);
    skinned.skeleton = make_humanoid_skeleton(params);
    skinned.skins.reserve(skinned.model.meshes.size());
    for (const Mesh& mesh : skinned.model.meshes) {
        MeshSkin skin;
        skin.mesh_name = mesh.name;
        skin.vertices = assign_skin_weights(mesh, skinned.skeleton);
        skin.bone_index = dominant_bone(skin.vertices);
        skinned.skins.push_back(std::move(skin));
    }
    validate_skinned_model(skinned);
    return skinned;
}

}  // namespace pcw
