#include "animation/animation.hpp"
#include "animation/humanoid_clips.hpp"
#include "character/assembly.hpp"
#include "character/grip.hpp"
#include "character/grips.hpp"
#include "character/justiciar.hpp"
#include "character/materials.hpp"
#include "export/glb.hpp"
#include "geometry/validate.hpp"
#include "ik/humanoid_ik.hpp"
#include "ik/ik.hpp"
#include "skeleton/humanoid_skeleton.hpp"
#include "skinning/skinning.hpp"

#include <cgltf.h>

#include <cmath>
#include <filesystem>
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

const pcw::Mesh* find_mesh(const pcw::Model& model, const char* name) {
    for (const pcw::Mesh& mesh : model.meshes) {
        if (mesh.name == name) {
            return &mesh;
        }
    }
    return nullptr;
}

const char* mesh_material(const pcw::Model& model, const char* name) {
    const pcw::Mesh* mesh = find_mesh(model, name);
    if (mesh == nullptr || mesh->material_index >= model.materials.size()) {
        return "";
    }
    return model.materials[mesh->material_index].name.c_str();
}

bool mesh_rigid_to_bone(const pcw::AssembledCharacter& assembled, const char* mesh_name, const char* bone_name) {
    const int bone = pcw::find_bone(assembled.skinned.skeleton, bone_name);
    for (std::size_t i = 0; i < assembled.skinned.model.meshes.size(); ++i) {
        if (assembled.skinned.model.meshes[i].name != mesh_name) {
            continue;
        }
        for (const pcw::SkinInfluence& influence : assembled.skinned.skins[i].vertices) {
            if (influence.joints[0] != bone || influence.weights[0] < 0.999f) {
                return false;
            }
        }
        return true;
    }
    return false;
}

bool meshes_match(const pcw::Mesh& a, const pcw::Mesh& b) {
    if (a.vertices.size() != b.vertices.size() || a.indices.size() != b.indices.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.vertices.size(); ++i) {
        if (pcw::length(a.vertices[i].position - b.vertices[i].position) > 1.0e-6f) {
            return false;
        }
    }
    return true;
}

pcw::Vec3 mesh_centre(const pcw::Mesh& mesh) {
    pcw::Vec3 value{};
    for (const pcw::Vertex& vertex : mesh.vertices) {
        value = value + vertex.position;
    }
    return value * (1.0f / static_cast<float>(mesh.vertices.size()));
}

bool export_skinned_valid(const pcw::SkinnedModel& skinned, const std::filesystem::path& path) {
    const pcw::ExportResult exported = pcw::export_skinned_glb(skinned, path.string());
    if (!exported.ok) {
        return false;
    }
    cgltf_options options{};
    cgltf_data* data = nullptr;
    if (cgltf_parse_file(&options, path.string().c_str(), &data) != cgltf_result_success) {
        return false;
    }
    const bool ok = cgltf_load_buffers(&options, data, path.string().c_str()) == cgltf_result_success &&
                    cgltf_validate(data) == cgltf_result_success;
    cgltf_free(data);
    return ok;
}

}  // namespace

int main() {
    const pcw::HumanoidParams body = pcw::make_justiciar_body_params();
    pcw::validate_humanoid_params(body);
    expect_true(body.height > 1.90f && body.shoulder_width > 0.46f && body.chest_width > 0.35f,
                "Justiciar body is taller and broader than the default humanoid");
    expect_true(std::fabs(pcw::humanoid_crown_height(body) - body.height) < 1.0e-5f,
                "Justiciar height matches the stacked body lengths");

    const pcw::CharacterSpec unhelmeted_spec = pcw::make_solace_justiciar_spec();
    expect_true(unhelmeted_spec.name == "solace_justiciar", "unhelmeted Justiciar spec is named");
    expect_true(unhelmeted_spec.underlayers.gambeson && unhelmeted_spec.underlayers.sleeves &&
                    unhelmeted_spec.plate_armour.breastplate && unhelmeted_spec.plate_armour.pauldrons &&
                    unhelmeted_spec.plate_armour.gauntlets && unhelmeted_spec.plate_armour.sabatons &&
                    unhelmeted_spec.plate_armour.trim && unhelmeted_spec.mantle.enabled && unhelmeted_spec.hair.enabled &&
                    unhelmeted_spec.beard.enabled,
                "unhelmeted Justiciar spec enables underlayers, plate, mantle, hair, and beard");
    expect_true(!unhelmeted_spec.clothing.tunic && !unhelmeted_spec.clothing.gloves && !unhelmeted_spec.armour.chest,
                "Justiciar spec does not use the primitive warrior clothing or armour path");
    expect_true(unhelmeted_spec.plate_armour.steel_material == "steel_blackened" &&
                    unhelmeted_spec.plate_armour.detail_material == "steel_weathered" &&
                    unhelmeted_spec.plate_armour.trim_material == "gold_worn" &&
                    unhelmeted_spec.mantle.cloth_material == "cloth_dark",
                "Justiciar materials stay on the worn reconstruction set");
    expect_true(unhelmeted_spec.equipment.size() == 3, "unhelmeted Justiciar carries shield, sword, and emblem");

    const pcw::CharacterSpec helmeted_spec = pcw::make_solace_justiciar_helmeted_spec();
    expect_true(helmeted_spec.name == "solace_justiciar_helmeted" && !helmeted_spec.hair.enabled &&
                    !helmeted_spec.beard.enabled && helmeted_spec.equipment.size() == 4,
                "helmeted Justiciar spec omits hair and beard and adds the helmet");
    expect_true(helmeted_spec.body.height == unhelmeted_spec.body.height &&
                    helmeted_spec.body.shoulder_width == unhelmeted_spec.body.shoulder_width &&
                    helmeted_spec.plate_armour.clearance == unhelmeted_spec.plate_armour.clearance &&
                    helmeted_spec.mantle.length == unhelmeted_spec.mantle.length,
                "helmeted and unhelmeted variants share the same underlying body and loadout");

    const pcw::AssembledCharacter unhelmeted = pcw::assemble_character(unhelmeted_spec);
    expect_true(pcw::validate_model(unhelmeted.skinned.model).ok(), "assembled unhelmeted Justiciar validates");
    expect_true(find_mesh(unhelmeted.skinned.model, "hair") != nullptr &&
                    find_mesh(unhelmeted.skinned.model, "beard") != nullptr &&
                    find_mesh(unhelmeted.skinned.model, "mantle") != nullptr &&
                    find_mesh(unhelmeted.skinned.model, "gambeson") != nullptr &&
                    find_mesh(unhelmeted.skinned.model, "breastplate") != nullptr &&
                    find_mesh(unhelmeted.skinned.model, "gorget") != nullptr &&
                    find_mesh(unhelmeted.skinned.model, "pauldron_left") != nullptr &&
                    find_mesh(unhelmeted.skinned.model, "gauntlet_right") != nullptr &&
                    find_mesh(unhelmeted.skinned.model, "sabaton_left") != nullptr &&
                    find_mesh(unhelmeted.skinned.model, "fauld_3") != nullptr &&
                    find_mesh(unhelmeted.skinned.model, "breastplate_trim") != nullptr,
                "unhelmeted Justiciar contains hair, beard, mantle, underlayers, and the plate kit");
    expect_true(find_mesh(unhelmeted.skinned.model, "helmet") == nullptr &&
                    find_mesh(unhelmeted.skinned.model, "shield") != nullptr &&
                    find_mesh(unhelmeted.skinned.model, "sword") != nullptr &&
                    find_mesh(unhelmeted.skinned.model, "chest_emblem") != nullptr,
                "unhelmeted Justiciar carries shield, sword, and emblem without a helmet");
    expect_true(std::string(mesh_material(unhelmeted.skinned.model, "breastplate")) == "steel_blackened" &&
                    std::string(mesh_material(unhelmeted.skinned.model, "couter_left")) == "steel_weathered" &&
                    std::string(mesh_material(unhelmeted.skinned.model, "breastplate_trim")) == "gold_worn" &&
                    std::string(mesh_material(unhelmeted.skinned.model, "mantle")) == "cloth_dark" &&
                    std::string(mesh_material(unhelmeted.skinned.model, "hair")) == "hair" &&
                    std::string(mesh_material(unhelmeted.skinned.model, "beard")) == "beard" &&
                    std::string(mesh_material(unhelmeted.skinned.model, "shield")) == "steel_blackened" &&
                    std::string(mesh_material(unhelmeted.skinned.model, "shield_rim")) == "gold_worn" &&
                    std::string(mesh_material(unhelmeted.skinned.model, "sword_guard")) == "gold_worn" &&
                    std::string(mesh_material(unhelmeted.skinned.model, "chest_emblem")) == "gold_worn",
                "Justiciar meshes keep explicit worn material assignments");
    expect_true(mesh_rigid_to_bone(unhelmeted, "breastplate", "chest") &&
                    mesh_rigid_to_bone(unhelmeted, "hair", "head") && mesh_rigid_to_bone(unhelmeted, "beard", "head") &&
                    mesh_rigid_to_bone(unhelmeted, "shield", "elbow_left") &&
                    mesh_rigid_to_bone(unhelmeted, "sword", "hand_right") &&
                    mesh_rigid_to_bone(unhelmeted, "chest_emblem", "chest"),
                "Justiciar plates, hair, shield, sword, and emblem bind to the intended bones");

    const pcw::AssembledCharacter helmeted = pcw::assemble_character(helmeted_spec);
    expect_true(pcw::validate_model(helmeted.skinned.model).ok(), "assembled helmeted Justiciar validates");
    expect_true(find_mesh(helmeted.skinned.model, "helmet") != nullptr &&
                    find_mesh(helmeted.skinned.model, "helmet_trim") != nullptr &&
                    find_mesh(helmeted.skinned.model, "hair") == nullptr &&
                    find_mesh(helmeted.skinned.model, "beard") == nullptr &&
                    find_mesh(helmeted.skinned.model, "mantle") != nullptr &&
                    find_mesh(helmeted.skinned.model, "shield") != nullptr &&
                    find_mesh(helmeted.skinned.model, "sword") != nullptr,
                "helmeted Justiciar adds the helmet and omits hair and beard");
    expect_true(meshes_match(*find_mesh(unhelmeted.skinned.model, "head"), *find_mesh(helmeted.skinned.model, "head")) &&
                    meshes_match(*find_mesh(unhelmeted.skinned.model, "breastplate"),
                                 *find_mesh(helmeted.skinned.model, "breastplate")),
                "helmeted variant keeps the same head and armour geometry");
    expect_true(mesh_rigid_to_bone(helmeted, "helmet", "head"), "helmet remains rigidly attached to the head bone");
    expect_true(std::string(mesh_material(helmeted.skinned.model, "helmet")) == "steel_blackened" &&
                    std::string(mesh_material(helmeted.skinned.model, "helmet_trim")) == "gold_worn",
                "helmet keeps blackened steel with restrained gold trim");

    const pcw::AssembledCharacter warrior = pcw::assemble_character(pcw::make_modular_warrior_spec());
    expect_true(find_mesh(warrior.skinned.model, "tunic") != nullptr &&
                    find_mesh(warrior.skinned.model, "sword") != nullptr &&
                    find_mesh(warrior.skinned.model, "breastplate") == nullptr &&
                    find_mesh(warrior.skinned.model, "mantle") == nullptr &&
                    find_mesh(warrior.skinned.model, "hair") == nullptr,
                "modular warrior assembly stays unchanged");

    const pcw::Skeleton& skeleton = unhelmeted.skinned.skeleton;
    const pcw::Pose bind = pcw::make_bind_pose(skeleton);
    const pcw::AnimationClip walk = pcw::make_humanoid_walk_clip(skeleton);
    const pcw::Pose walked = pcw::evaluate_clip(walk, skeleton, walk.duration * 0.35f);
    const pcw::Model bind_model = pcw::deform_skinned_model(unhelmeted.skinned, pcw::pose_global_matrices(skeleton, bind));
    const pcw::Model walk_model =
        pcw::deform_skinned_model(unhelmeted.skinned, pcw::pose_global_matrices(skeleton, walked));
    expect_true(find_mesh(walk_model, "mantle") != nullptr && find_mesh(walk_model, "shield") != nullptr &&
                    pcw::length(mesh_centre(*find_mesh(walk_model, "shield")) -
                                mesh_centre(*find_mesh(bind_model, "shield"))) > 0.001f,
                "Justiciar mantle and shield remain present and follow the walk clip");

    const pcw::IkChain arm = pcw::make_humanoid_arm_chain(skeleton, pcw::BodySide::Right);
    const pcw::IkApplyResult ik =
        pcw::apply_two_bone_ik(skeleton, bind, arm, {-0.22f, 1.20f, 0.18f}, {-0.40f, 1.10f, 0.0f});
    expect_true(ik.applied && ik.pose.local.size() == skeleton.bones.size(),
                "Justiciar right arm remains compatible with existing IK");

    const pcw::WeaponGripDefinition grip = pcw::make_one_handed_sword_grip_definition();
    pcw::GripSolveRequest request;
    request.attachment = "right_hand";
    request.grip = grip.primary;
    request.target = {-0.28f, 1.22f, 0.26f};
    request.weapon_axis = {0.0f, 0.18f, 1.0f};
    request.improve_contact = true;
    const pcw::GripSolveResult hold = pcw::solve_weapon_grip(unhelmeted, bind, request);
    expect_true(hold.reached && hold.pose.local.size() == skeleton.bones.size(),
                "existing one-handed grip solve seats the Justiciar sword");

    const std::filesystem::path temp = std::filesystem::temp_directory_path();
    expect_true(export_skinned_valid(unhelmeted.skinned, temp / "pcw_justiciar_unhelmeted.glb"),
                "unhelmeted Justiciar export is valid glTF");
    expect_true(export_skinned_valid(helmeted.skinned, temp / "pcw_justiciar_helmeted.glb"),
                "helmeted Justiciar export is valid glTF");

    std::vector<pcw::AnimationClip> clips = pcw::make_humanoid_demo_clips(skeleton);
    const pcw::ExportResult animated =
        pcw::export_animated_glb(unhelmeted.skinned, clips, (temp / "pcw_justiciar_unhelmeted_animated.glb").string());
    expect_true(animated.ok, "unhelmeted Justiciar animated export succeeds");

    if (g_failures != 0) {
        std::cerr << g_failures << " Justiciar test(s) failed\n";
        return 1;
    }
    std::cout << "All Justiciar tests passed\n";
    return 0;
}
