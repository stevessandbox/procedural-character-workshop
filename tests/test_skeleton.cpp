#include "export/glb.hpp"
#include "geometry/validate.hpp"
#include "humanoid/params.hpp"
#include "skeleton/humanoid_skeleton.hpp"
#include "skeleton/skeleton.hpp"
#include "skeleton/transform.hpp"

#include <cgltf.h>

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

bool nearly_equal(float a, float b, float tolerance = 1.0e-4f) {
    return std::fabs(a - b) <= tolerance;
}

bool nearly_equal(pcw::Vec3 a, pcw::Vec3 b, float tolerance = 1.0e-4f) {
    return nearly_equal(a.x, b.x, tolerance) && nearly_equal(a.y, b.y, tolerance) &&
           nearly_equal(a.z, b.z, tolerance);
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

pcw::Skeleton make_test_chain() {
    pcw::Skeleton skeleton;
    skeleton.name = "test_chain";

    pcw::Bone root;
    root.name = "root";
    root.local.translation = {0.0f, 1.0f, 0.0f};
    skeleton.bones.push_back(root);

    pcw::Bone child;
    child.name = "child";
    child.parent = 0;
    child.local.translation = {0.5f, 0.25f, 0.0f};
    child.local.rotation = pcw::quat_from_y_axis({1.0f, 0.0f, 0.0f});
    skeleton.bones.push_back(child);

    pcw::compute_bind_pose(skeleton);
    return skeleton;
}

void check_humanoid_joints(const pcw::HumanoidParams& params, const std::string& label) {
    const pcw::HumanoidLayout layout = pcw::layout_humanoid(params);
    const pcw::Skeleton skeleton = pcw::make_humanoid_skeleton(params);
    pcw::validate_skeleton(skeleton);

    expect_true(skeleton.bones.size() == pcw::humanoid_bone_names().size(),
                label + " has the expected bone count");
    for (const char* name : pcw::humanoid_bone_names()) {
        expect_true(pcw::find_bone(skeleton, name) >= 0, label + " contains bone " + name);
    }

    auto position = [&](const char* name) {
        return pcw::bone_bind_position(skeleton.bones[static_cast<std::size_t>(pcw::find_bone(skeleton, name))]);
    };

    expect_true(nearly_equal(position("root"), {0.0f, 0.0f, 0.0f}), label + " root is at the origin");
    expect_true(nearly_equal(position("pelvis"), layout.pelvis_center), label + " pelvis follows the layout");
    expect_true(nearly_equal(position("head"), layout.head_center), label + " head follows the layout");
    expect_true(nearly_equal(position("neck"), layout.neck_center), label + " neck follows the layout");
    expect_true(nearly_equal(position("shoulder_left"), layout.shoulder_left),
                label + " left shoulder follows the layout");
    expect_true(nearly_equal(position("shoulder_right"), layout.shoulder_right),
                label + " right shoulder follows the layout");
    expect_true(nearly_equal(position("elbow_left"), layout.elbow_left), label + " left elbow follows the layout");
    expect_true(nearly_equal(position("wrist_right"), layout.wrist_right),
                label + " right wrist follows the layout");
    expect_true(nearly_equal(position("hip_left"), layout.hip_left), label + " left hip follows the layout");
    expect_true(nearly_equal(position("knee_right"), layout.knee_right), label + " right knee follows the layout");
    expect_true(nearly_equal(position("ankle_left"), layout.ankle_left), label + " left ankle follows the layout");
    expect_true(nearly_equal(position("foot_right"), layout.foot_right), label + " right foot follows the layout");
    expect_true(nearly_equal(position("chest").y, layout.shoulder_left.y),
                label + " chest sits at shoulder height");
    expect_true(nearly_equal(position("spine").y, layout.torso_center.y - params.torso_length * 0.5f),
                label + " spine sits at the torso base");

    const pcw::Vec3 left_hand =
        layout.wrist_left + pcw::normalize(layout.wrist_left - layout.elbow_left) * (params.hand_length * 0.42f);
    expect_true(nearly_equal(position("hand_left"), left_hand), label + " left hand follows the generated hand");

    expect_true(skeleton.bones[static_cast<std::size_t>(pcw::find_bone(skeleton, "pelvis"))].parent ==
                    pcw::find_bone(skeleton, "root"),
                label + " pelvis is parented to root");
    expect_true(skeleton.bones[static_cast<std::size_t>(pcw::find_bone(skeleton, "elbow_left"))].parent ==
                    pcw::find_bone(skeleton, "shoulder_left"),
                label + " left elbow is parented to the left shoulder");
    expect_true(skeleton.bones[static_cast<std::size_t>(pcw::find_bone(skeleton, "knee_right"))].parent ==
                    pcw::find_bone(skeleton, "hip_right"),
                label + " right knee is parented to the right hip");
}

}  // namespace

int main() {
    const pcw::Skeleton chain = make_test_chain();
    expect_true(chain.bones.size() == 2, "creates named bones");
    expect_true(chain.bones[0].name == "root" && chain.bones[1].name == "child", "stores bone names");
    expect_true(chain.bones[0].parent == -1 && chain.bones[1].parent == 0, "stores parent-child indices");
    expect_true(pcw::find_bone(chain, "child") == 1, "finds a bone by name");

    const pcw::Vec3 child_world = pcw::bone_bind_position(chain.bones[1]);
    expect_true(nearly_equal(child_world, {0.5f, 1.25f, 0.0f}), "composes parent and child translations");

    const pcw::Mat4 restored = pcw::mat4_multiply(chain.bones[1].global_bind, chain.bones[1].inverse_bind);
    expect_true(nearly_equal(restored.m[0], 1.0f) && nearly_equal(restored.m[5], 1.0f) &&
                    nearly_equal(restored.m[10], 1.0f) && nearly_equal(restored.m[12], 0.0f) &&
                    nearly_equal(restored.m[13], 0.0f) && nearly_equal(restored.m[14], 0.0f),
                "inverse bind matrix restores the bind transform");

    pcw::validate_skeleton(chain);
    expect_true(true, "accepts a valid skeleton");

    bool rejected_duplicate = false;
    try {
        pcw::Skeleton bad = chain;
        bad.bones[1].name = "root";
        pcw::validate_skeleton(bad);
    } catch (const pcw::SkeletonError&) {
        rejected_duplicate = true;
    }
    expect_true(rejected_duplicate, "rejects duplicate bone names");

    bool rejected_parent = false;
    try {
        pcw::Skeleton bad = chain;
        bad.bones[1].parent = 4;
        pcw::validate_skeleton(bad);
    } catch (const pcw::SkeletonError&) {
        rejected_parent = true;
    }
    expect_true(rejected_parent, "rejects an invalid parent index");

    const pcw::HumanoidParams defaults;
    check_humanoid_joints(defaults, "default");

    const pcw::HumanoidParams alternate = alternate_params();
    check_humanoid_joints(alternate, "alternate");
    const pcw::Skeleton default_skeleton = pcw::make_humanoid_skeleton(defaults);
    const pcw::Skeleton alternate_skeleton = pcw::make_humanoid_skeleton(alternate);
    expect_true(pcw::bone_bind_position(alternate_skeleton.bones[static_cast<std::size_t>(
                                           pcw::find_bone(alternate_skeleton, "shoulder_left"))])
                        .x > pcw::bone_bind_position(default_skeleton.bones[static_cast<std::size_t>(
                                                         pcw::find_bone(default_skeleton, "shoulder_left"))])
                                     .x,
                "alternate proportions widen the shoulders");
    expect_true(pcw::bone_bind_position(alternate_skeleton.bones[static_cast<std::size_t>(
                                           pcw::find_bone(alternate_skeleton, "head"))])
                        .y > pcw::bone_bind_position(default_skeleton.bones[static_cast<std::size_t>(
                                                         pcw::find_bone(default_skeleton, "head"))])
                                     .y,
                "alternate proportions raise the head");

    const pcw::SkinnedModel skinned = pcw::make_skinned_humanoid(defaults);
    expect_true(pcw::validate_model(skinned.model).ok(), "skinned humanoid meshes still validate");
    expect_true(skinned.skins.size() == skinned.model.meshes.size(), "each mesh has a skin binding");
    for (std::size_t i = 0; i < skinned.model.meshes.size(); ++i) {
        const pcw::Mesh& mesh = skinned.model.meshes[i];
        const pcw::MeshSkin& skin = skinned.skins[i];
        const int expected = pcw::find_bone(skinned.skeleton, pcw::humanoid_bone_for_part(mesh.name));
        expect_true(skin.bone_index == expected, mesh.name + " is associated with its bone");
        expect_true(skin.vertices.size() == mesh.vertices.size(), mesh.name + " has one influence per vertex");
        if (!skin.vertices.empty()) {
            expect_true(skin.vertices[0].joints[0] == static_cast<std::uint16_t>(expected) &&
                            nearly_equal(skin.vertices[0].weights[0], 1.0f) &&
                            nearly_equal(skin.vertices[0].weights[1], 0.0f),
                        mesh.name + " uses a normalised rigid weight");
            const pcw::Vec3 reconstructed =
                pcw::skin_point(skinned.skeleton, mesh.vertices[0].position, skin.vertices[0]);
            expect_true(nearly_equal(reconstructed, mesh.vertices[0].position),
                        mesh.name + " bind pose reconstructs the original vertex");
        }
    }

    const std::filesystem::path static_path =
        std::filesystem::temp_directory_path() / "pcw_stage3_static_humanoid.glb";
    const pcw::ExportResult static_export = pcw::export_glb(skinned.model, static_path.string());
    expect_true(static_export.ok, "static humanoid export still succeeds");

    const std::filesystem::path skinned_path =
        std::filesystem::temp_directory_path() / "pcw_stage3_skinned_humanoid.glb";
    const pcw::ExportResult skinned_export = pcw::export_skinned_glb(skinned, skinned_path.string());
    expect_true(skinned_export.ok, std::string("exports the skinned humanoid") +
                                       (skinned_export.ok ? "" : " (" + skinned_export.error + ")"));

    std::ifstream in(skinned_path, std::ios::binary);
    char magic[4] = {};
    in.read(magic, 4);
    expect_true(in.good() && magic[0] == 'g' && magic[1] == 'l' && magic[2] == 'T' && magic[3] == 'F',
                "skinned export has GLB magic");

    cgltf_options options{};
    cgltf_data* data = nullptr;
    const cgltf_result parse_result = cgltf_parse_file(&options, skinned_path.string().c_str(), &data);
    expect_true(parse_result == cgltf_result_success, "skinned export parses as glTF");
    if (parse_result == cgltf_result_success) {
        expect_true(cgltf_load_buffers(&options, data, skinned_path.string().c_str()) == cgltf_result_success,
                    "skinned export loads buffers");
        expect_true(cgltf_validate(data) == cgltf_result_success, "skinned export passes cgltf_validate");
        expect_true(data->skins_count == 1, "skinned export contains one skin");
        expect_true(data->skins_count == 1 && data->skins[0].joints_count == skinned.skeleton.bones.size(),
                    "skin lists every bone as a joint");
        expect_true(data->skins_count == 1 && data->skins[0].inverse_bind_matrices != nullptr &&
                        data->skins[0].inverse_bind_matrices->count == skinned.skeleton.bones.size() &&
                        data->skins[0].inverse_bind_matrices->type == cgltf_type_mat4,
                    "skin stores inverse bind matrices");
        expect_true(data->meshes_count == 16, "skinned export keeps the 16 part meshes");

        int skinned_nodes = 0;
        int joint_nodes = 0;
        for (cgltf_size i = 0; i < data->nodes_count; ++i) {
            if (data->nodes[i].skin != nullptr) {
                ++skinned_nodes;
            }
            if (data->nodes[i].mesh == nullptr && data->nodes[i].name != nullptr) {
                ++joint_nodes;
            }
        }
        expect_true(skinned_nodes == 16, "each part mesh node references the skin");
        expect_true(joint_nodes == static_cast<int>(skinned.skeleton.bones.size()),
                    "export writes one node per bone");

        bool found_joints = false;
        bool found_weights = false;
        if (data->meshes_count > 0 && data->meshes[0].primitives_count > 0) {
            const cgltf_primitive& primitive = data->meshes[0].primitives[0];
            for (cgltf_size i = 0; i < primitive.attributes_count; ++i) {
                if (primitive.attributes[i].type == cgltf_attribute_type_joints) {
                    found_joints = true;
                }
                if (primitive.attributes[i].type == cgltf_attribute_type_weights) {
                    found_weights = true;
                }
            }
        }
        expect_true(found_joints && found_weights, "skinned meshes include JOINTS_0 and WEIGHTS_0");
        cgltf_free(data);
    }

    const pcw::SkinnedModel alternate_skinned = pcw::make_skinned_humanoid(alternate);
    const std::filesystem::path alternate_path =
        std::filesystem::temp_directory_path() / "pcw_stage3_skinned_alternate.glb";
    const pcw::ExportResult alternate_export =
        pcw::export_skinned_glb(alternate_skinned, alternate_path.string());
    expect_true(alternate_export.ok, "exports the alternate skinned humanoid");

    if (g_failures != 0) {
        std::cerr << g_failures << " skeleton test(s) failed\n";
        return 1;
    }
    std::cout << "All skeleton tests passed\n";
    return 0;
}
