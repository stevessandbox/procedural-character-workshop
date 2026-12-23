#include "animation/animation.hpp"
#include "animation/humanoid_clips.hpp"
#include "export/glb.hpp"
#include "geometry/validate.hpp"
#include "humanoid/deformable.hpp"
#include "humanoid/humanoid.hpp"
#include "humanoid/params.hpp"
#include "skeleton/humanoid_skeleton.hpp"
#include "skeleton/transform.hpp"
#include "skinning/humanoid_skin.hpp"
#include "skinning/skinning.hpp"

#include <cgltf.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {

int g_failures = 0;

void expect_true(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++g_failures;
    } else {
        std::cout << "PASS: " << message << '\n';
    }
}

pcw::HumanoidParams alternate_params() {
    pcw::HumanoidParams params;
    params.head_height = 0.26f;
    params.head_width = 0.20f;
    params.head_depth = 0.22f;
    params.neck_length = 0.10f;
    params.shoulder_width = 0.52f;
    params.chest_width = 0.42f;
    params.chest_depth = 0.26f;
    params.waist_width = 0.34f;
    params.waist_depth = 0.22f;
    params.torso_length = 0.56f;
    params.pelvis_width = 0.40f;
    params.pelvis_height = 0.22f;
    params.pelvis_depth = 0.24f;
    params.upper_arm_length = 0.34f;
    params.lower_arm_length = 0.30f;
    params.arm_radius = 0.055f;
    params.hand_length = 0.20f;
    params.hand_width = 0.10f;
    params.upper_leg_length = 0.52f;
    params.lower_leg_length = 0.48f;
    params.leg_radius = 0.085f;
    params.foot_length = 0.30f;
    params.foot_width = 0.12f;
    params.foot_height = 0.09f;
    params.arm_drop_degrees = 16.0f;
    params.height = pcw::humanoid_crown_height(params);
    return params;
}

const pcw::Mesh* find_mesh(const pcw::Model& model, const char* name) {
    for (const pcw::Mesh& mesh : model.meshes) {
        if (mesh.name == name) {
            return &mesh;
        }
    }
    return nullptr;
}

const pcw::MeshSkin* find_skin(const pcw::SkinnedModel& skinned, const char* name) {
    for (const pcw::MeshSkin& skin : skinned.skins) {
        if (skin.mesh_name == name) {
            return &skin;
        }
    }
    return nullptr;
}

bool mesh_has_vertex_near(const pcw::Mesh& mesh, pcw::Vec3 point, float radius) {
    for (const pcw::Vertex& vertex : mesh.vertices) {
        if (pcw::length(vertex.position - point) <= radius) {
            return true;
        }
    }
    return false;
}

float influence_weight(const pcw::SkinInfluence& influence, int bone) {
    float weight = 0.0f;
    for (int i = 0; i < 4; ++i) {
        if (influence.joints[i] == static_cast<std::uint16_t>(bone)) {
            weight += influence.weights[i];
        }
    }
    return weight;
}

int blended_vertex_count(const pcw::MeshSkin& skin) {
    int count = 0;
    for (const pcw::SkinInfluence& influence : skin.vertices) {
        int used = 0;
        for (int i = 0; i < 4; ++i) {
            if (influence.weights[i] > 0.02f) {
                ++used;
            }
        }
        if (used >= 2) {
            ++count;
        }
    }
    return count;
}

pcw::Pose rotated_bone(const pcw::Skeleton& skeleton, const char* name, pcw::Vec3 axis, float radians) {
    pcw::Pose pose = pcw::make_bind_pose(skeleton);
    const int bone = pcw::find_bone(skeleton, name);
    pose.local[static_cast<std::size_t>(bone)].rotation = pcw::quat_normalize(pcw::quat_multiply(
        pose.local[static_cast<std::size_t>(bone)].rotation, pcw::quat_from_axis_angle(axis, radians)));
    return pose;
}

bool model_is_finite(const pcw::Model& model) {
    for (const pcw::Mesh& mesh : model.meshes) {
        for (const pcw::Vertex& vertex : mesh.vertices) {
            if (!pcw::is_finite(vertex.position) || !pcw::is_finite(vertex.normal)) {
                return false;
            }
            if (std::fabs(pcw::length(vertex.normal) - 1.0f) > 1.0e-3f) {
                return false;
            }
        }
    }
    return true;
}

float max_bind_error(const pcw::SkinnedModel& skinned) {
    std::vector<pcw::Mat4> bind_globals;
    bind_globals.reserve(skinned.skeleton.bones.size());
    for (const pcw::Bone& bone : skinned.skeleton.bones) {
        bind_globals.push_back(bone.global_bind);
    }
    const pcw::Model deformed = pcw::deform_skinned_model(skinned, bind_globals);
    float worst = 0.0f;
    for (std::size_t mesh = 0; mesh < skinned.model.meshes.size(); ++mesh) {
        for (std::size_t i = 0; i < skinned.model.meshes[mesh].vertices.size(); ++i) {
            worst = std::max(worst, pcw::length(deformed.meshes[mesh].vertices[i].position -
                                                skinned.model.meshes[mesh].vertices[i].position));
            worst = std::max(worst, pcw::length(deformed.meshes[mesh].vertices[i].normal -
                                                skinned.model.meshes[mesh].vertices[i].normal));
        }
    }
    return worst;
}

float region_displacement(const pcw::Mesh& bind_mesh, const pcw::Mesh& posed_mesh, pcw::Vec3 center, float radius) {
    float total = 0.0f;
    int count = 0;
    for (std::size_t i = 0; i < bind_mesh.vertices.size(); ++i) {
        if (pcw::length(bind_mesh.vertices[i].position - center) <= radius) {
            total += pcw::length(posed_mesh.vertices[i].position - bind_mesh.vertices[i].position);
            ++count;
        }
    }
    return count == 0 ? 0.0f : total / static_cast<float>(count);
}

bool weights_are_valid(const pcw::SkinnedModel& skinned) {
    try {
        pcw::validate_skinned_model(skinned);
    } catch (const pcw::SkeletonError&) {
        return false;
    }
    for (const pcw::MeshSkin& skin : skinned.skins) {
        for (const pcw::SkinInfluence& influence : skin.vertices) {
            float sum = 0.0f;
            for (int i = 0; i < 4; ++i) {
                if (influence.weights[i] < 0.0f || !pcw::is_finite(influence.weights[i])) {
                    return false;
                }
                if (influence.weights[i] > 0.0f && influence.joints[i] >= skinned.skeleton.bones.size()) {
                    return false;
                }
                sum += influence.weights[i];
            }
            if (std::fabs(sum - 1.0f) > 1.0e-4f) {
                return false;
            }
        }
    }
    return true;
}

void check_joint_blend(const pcw::SkinnedModel& skinned, const char* mesh_name, pcw::Vec3 joint, int parent_bone,
                       int child_bone, const char* label) {
    const pcw::Mesh* mesh = find_mesh(skinned.model, mesh_name);
    const pcw::MeshSkin* skin = find_skin(skinned, mesh_name);
    expect_true(mesh != nullptr && skin != nullptr, std::string(label) + " mesh and skin exist");
    if (mesh == nullptr || skin == nullptr) {
        return;
    }

    bool found_parent = false;
    bool found_child = false;
    bool found_blend = false;
    for (std::size_t i = 0; i < mesh->vertices.size(); ++i) {
        if (pcw::length(mesh->vertices[i].position - joint) > 0.08f) {
            continue;
        }
        const float parent_weight = influence_weight(skin->vertices[i], parent_bone);
        const float child_weight = influence_weight(skin->vertices[i], child_bone);
        found_parent = found_parent || parent_weight > 0.05f;
        found_child = found_child || child_weight > 0.05f;
        found_blend = found_blend || (parent_weight > 0.08f && child_weight > 0.08f);
    }
    expect_true(found_parent && found_child && found_blend, std::string(label) + " has a blended parent/child influence");
}

}  // namespace

int main() {
    const pcw::Model rigid = pcw::make_humanoid();
    expect_true(rigid.meshes.size() == 16, "rigid mannequin generation remains available");

    const pcw::Model deformable = pcw::make_deformable_humanoid();
    expect_true(pcw::validate_model(deformable).ok(), "default deformable humanoid validates");
    expect_true(deformable.meshes.size() == pcw::deformable_humanoid_part_names().size(),
                "deformable humanoid keeps named body regions");
    expect_true(find_mesh(deformable, "arm_left") != nullptr && find_mesh(deformable, "upper_arm_left") == nullptr,
                "left arm is one connected mesh");
    expect_true(find_mesh(deformable, "leg_right") != nullptr && find_mesh(deformable, "thigh_right") == nullptr,
                "right leg is one connected mesh");

    const pcw::HumanoidLayout layout = pcw::layout_humanoid({});
    const pcw::Mesh* arm_left = find_mesh(deformable, "arm_left");
    const pcw::Mesh* leg_left = find_mesh(deformable, "leg_left");
    expect_true(arm_left != nullptr && mesh_has_vertex_near(*arm_left, layout.shoulder_left, 0.08f) &&
                    mesh_has_vertex_near(*arm_left, layout.elbow_left, 0.08f) &&
                    mesh_has_vertex_near(*arm_left, layout.wrist_left, 0.08f),
                "left arm geometry is continuous through shoulder, elbow, and wrist");
    expect_true(leg_left != nullptr && mesh_has_vertex_near(*leg_left, layout.hip_left, 0.10f) &&
                    mesh_has_vertex_near(*leg_left, layout.knee_left, 0.10f) &&
                    mesh_has_vertex_near(*leg_left, layout.ankle_left, 0.10f),
                "left leg geometry is continuous through hip, knee, and ankle");

    const pcw::SkinnedModel skinned = pcw::make_skinned_deformable_humanoid();
    expect_true(weights_are_valid(skinned), "default deformable weights are valid and normalised");
    expect_true(skinned.skeleton.bones.size() == 22, "deformable humanoid reuses the 22-bone skeleton");

    const int shoulder_left = pcw::find_bone(skinned.skeleton, "shoulder_left");
    const int elbow_left = pcw::find_bone(skinned.skeleton, "elbow_left");
    const int wrist_left = pcw::find_bone(skinned.skeleton, "wrist_left");
    const int hip_left = pcw::find_bone(skinned.skeleton, "hip_left");
    const int knee_left = pcw::find_bone(skinned.skeleton, "knee_left");
    const int ankle_left = pcw::find_bone(skinned.skeleton, "ankle_left");
    check_joint_blend(skinned, "arm_left", layout.elbow_left, shoulder_left, elbow_left, "left elbow");
    check_joint_blend(skinned, "arm_left", layout.wrist_left, elbow_left, wrist_left, "left wrist");
    check_joint_blend(skinned, "leg_left", layout.knee_left, hip_left, knee_left, "left knee");
    check_joint_blend(skinned, "leg_left", layout.ankle_left, knee_left, ankle_left, "left ankle");

    const pcw::MeshSkin* arm_skin = find_skin(skinned, "arm_left");
    expect_true(arm_skin != nullptr && blended_vertex_count(*arm_skin) > 8,
                "left arm contains vertices with multiple bone influences");

    expect_true(max_bind_error(skinned) < 2.0e-4f, "bind-pose deformation reconstructs the original mesh");

    const pcw::Pose elbow_pose = rotated_bone(skinned.skeleton, "elbow_left", {1.0f, 0.0f, 0.0f}, 1.15f);
    const pcw::Model elbow_bent =
        pcw::deform_skinned_model(skinned, pcw::pose_global_matrices(skinned.skeleton, elbow_pose));
    expect_true(model_is_finite(elbow_bent), "elbow bend produces finite vertices and unit normals");
    const pcw::Mesh* bent_arm = find_mesh(elbow_bent, "arm_left");
    expect_true(arm_left != nullptr && bent_arm != nullptr &&
                    region_displacement(*arm_left, *bent_arm, layout.wrist_left, 0.07f) >
                        region_displacement(*arm_left, *bent_arm, layout.shoulder_left, 0.07f) + 0.02f,
                "elbow bend moves the wrist region more than the shoulder region");

    const pcw::Pose knee_pose = rotated_bone(skinned.skeleton, "knee_left", {1.0f, 0.0f, 0.0f}, 1.05f);
    const pcw::Model knee_bent =
        pcw::deform_skinned_model(skinned, pcw::pose_global_matrices(skinned.skeleton, knee_pose));
    expect_true(model_is_finite(knee_bent), "knee bend produces finite vertices and unit normals");
    const pcw::Mesh* bent_leg = find_mesh(knee_bent, "leg_left");
    expect_true(leg_left != nullptr && bent_leg != nullptr &&
                    region_displacement(*leg_left, *bent_leg, layout.ankle_left, 0.08f) >
                        region_displacement(*leg_left, *bent_leg, layout.hip_left, 0.08f) + 0.02f,
                "knee bend moves the ankle region more than the hip region");

    const pcw::Pose shoulder_pose = rotated_bone(skinned.skeleton, "shoulder_left", {0.0f, 0.0f, 1.0f}, 0.7f);
    const pcw::Model shoulder_turned =
        pcw::deform_skinned_model(skinned, pcw::pose_global_matrices(skinned.skeleton, shoulder_pose));
    expect_true(model_is_finite(shoulder_turned), "shoulder rotation produces finite vertices and unit normals");
    const pcw::Mesh* turned_arm = find_mesh(shoulder_turned, "arm_left");
    expect_true(arm_left != nullptr && turned_arm != nullptr &&
                    region_displacement(*arm_left, *turned_arm, layout.elbow_left, 0.07f) > 0.03f,
                "shoulder rotation moves the elbow region");

    const pcw::Pose hip_pose = rotated_bone(skinned.skeleton, "hip_left", {1.0f, 0.0f, 0.0f}, 0.6f);
    const pcw::Model hip_turned =
        pcw::deform_skinned_model(skinned, pcw::pose_global_matrices(skinned.skeleton, hip_pose));
    expect_true(model_is_finite(hip_turned), "hip rotation produces finite vertices and unit normals");
    const pcw::Mesh* turned_leg = find_mesh(hip_turned, "leg_left");
    expect_true(leg_left != nullptr && turned_leg != nullptr &&
                    region_displacement(*leg_left, *turned_leg, layout.knee_left, 0.08f) > 0.03f,
                "hip rotation moves the knee region");

    pcw::Pose combined = rotated_bone(skinned.skeleton, "shoulder_right", {1.0f, 0.0f, 0.0f}, -0.55f);
    const int elbow_right = pcw::find_bone(skinned.skeleton, "elbow_right");
    combined.local[static_cast<std::size_t>(elbow_right)].rotation = pcw::quat_normalize(pcw::quat_multiply(
        combined.local[static_cast<std::size_t>(elbow_right)].rotation,
        pcw::quat_from_axis_angle({1.0f, 0.0f, 0.0f}, 0.9f)));
    const int chest = pcw::find_bone(skinned.skeleton, "chest");
    combined.local[static_cast<std::size_t>(chest)].rotation = pcw::quat_normalize(pcw::quat_multiply(
        combined.local[static_cast<std::size_t>(chest)].rotation, pcw::quat_from_axis_angle({0.0f, 1.0f, 0.0f}, 0.3f)));
    const pcw::Model combined_pose =
        pcw::deform_skinned_model(skinned, pcw::pose_global_matrices(skinned.skeleton, combined));
    expect_true(model_is_finite(combined_pose), "combined upper-body movement produces finite vertices");

    const pcw::SkinnedModel alternate = pcw::make_skinned_deformable_humanoid(alternate_params());
    expect_true(pcw::validate_model(alternate.model).ok(), "alternate deformable humanoid validates");
    expect_true(weights_are_valid(alternate), "alternate proportions keep normalised weights");
    expect_true(max_bind_error(alternate) < 2.0e-4f, "alternate bind pose reconstructs the original mesh");
    const pcw::HumanoidLayout alternate_layout = pcw::layout_humanoid(alternate_params());
    const pcw::Pose alternate_elbow = rotated_bone(alternate.skeleton, "elbow_left", {1.0f, 0.0f, 0.0f}, 1.15f);
    const pcw::Model alternate_bent =
        pcw::deform_skinned_model(alternate, pcw::pose_global_matrices(alternate.skeleton, alternate_elbow));
    expect_true(model_is_finite(alternate_bent), "alternate elbow bend stays finite");
    const pcw::Mesh* alternate_arm = find_mesh(alternate.model, "arm_left");
    const pcw::Mesh* alternate_bent_arm = find_mesh(alternate_bent, "arm_left");
    expect_true(alternate_arm != nullptr && alternate_bent_arm != nullptr &&
                    region_displacement(*alternate_arm, *alternate_bent_arm, alternate_layout.wrist_left, 0.08f) >
                        region_displacement(*alternate_arm, *alternate_bent_arm, alternate_layout.shoulder_left, 0.08f) +
                            0.02f,
                "alternate proportions keep elbow deformation stable");

    const std::vector<pcw::AnimationClip> clips = pcw::make_humanoid_demo_clips(skinned.skeleton);
    const pcw::AnimationClip bend = pcw::make_humanoid_bend_clip(skinned.skeleton);
    expect_true(clips.size() == 3 && bend.name == "bend", "existing clips remain available and a bend clip is added");
    for (const pcw::AnimationClip& clip : clips) {
        const pcw::Pose pose = pcw::evaluate_clip(clip, skinned.skeleton, clip.duration * 0.5f);
        const pcw::Model posed = pcw::deform_skinned_model(skinned, pcw::pose_global_matrices(skinned.skeleton, pose));
        expect_true(model_is_finite(posed), clip.name + " clip deforms the connected humanoid without invalid vertices");
    }
    const pcw::Pose bend_pose = pcw::evaluate_clip(bend, skinned.skeleton, 0.8f);
    const pcw::Model bend_model =
        pcw::deform_skinned_model(skinned, pcw::pose_global_matrices(skinned.skeleton, bend_pose));
    expect_true(model_is_finite(bend_model), "bend clip deforms elbows and knees without invalid vertices");

    std::vector<pcw::AnimationClip> export_clips = clips;
    export_clips.push_back(bend);
    const std::filesystem::path path = std::filesystem::temp_directory_path() / "pcw_stage5_deformable.glb";
    const pcw::ExportResult exported = pcw::export_animated_glb(skinned, export_clips, path.string());
    expect_true(exported.ok, std::string("exports the deformable animated humanoid") +
                                 (exported.ok ? "" : " (" + exported.error + ")"));

    cgltf_options options{};
    cgltf_data* data = nullptr;
    const cgltf_result parse_result = cgltf_parse_file(&options, path.string().c_str(), &data);
    expect_true(parse_result == cgltf_result_success, "deformable export parses as glTF");
    if (parse_result == cgltf_result_success) {
        expect_true(cgltf_load_buffers(&options, data, path.string().c_str()) == cgltf_result_success,
                    "deformable export loads buffers");
        expect_true(cgltf_validate(data) == cgltf_result_success, "deformable export passes cgltf_validate");
        expect_true(data->skins_count == 1, "deformable export keeps one skin");
        expect_true(data->animations_count == 4, "deformable export contains idle, walk, attack, and bend");
        bool has_joints = false;
        bool has_weights = false;
        bool multi_influence = false;
        for (cgltf_size mesh = 0; mesh < data->meshes_count; ++mesh) {
            if (data->meshes[mesh].primitives_count == 0) {
                continue;
            }
            const cgltf_primitive& primitive = data->meshes[mesh].primitives[0];
            const cgltf_accessor* joints = nullptr;
            const cgltf_accessor* weights = nullptr;
            for (cgltf_size attr = 0; attr < primitive.attributes_count; ++attr) {
                if (primitive.attributes[attr].type == cgltf_attribute_type_joints) {
                    joints = primitive.attributes[attr].data;
                    has_joints = true;
                }
                if (primitive.attributes[attr].type == cgltf_attribute_type_weights) {
                    weights = primitive.attributes[attr].data;
                    has_weights = true;
                }
            }
            if (weights != nullptr) {
                for (cgltf_size i = 0; i < weights->count; ++i) {
                    float values[4] = {};
                    cgltf_accessor_read_float(weights, i, values, 4);
                    int used = 0;
                    for (float value : values) {
                        if (value > 0.02f) {
                            ++used;
                        }
                    }
                    if (used >= 2) {
                        multi_influence = true;
                    }
                }
            }
            (void)joints;
        }
        expect_true(has_joints && has_weights, "deformable export writes JOINTS_0 and WEIGHTS_0");
        expect_true(multi_influence, "exported weights include blended multi-bone influences");
        cgltf_free(data);
    }

    const pcw::SkinnedModel rigid_skinned = pcw::make_skinned_humanoid();
    expect_true(rigid_skinned.model.meshes.size() == 16, "rigid skinned mannequin remains available");

    if (g_failures != 0) {
        std::cerr << g_failures << " skinning test(s) failed\n";
        return 1;
    }
    std::cout << "All skinning tests passed\n";
    return 0;
}
