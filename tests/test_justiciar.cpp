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

#include <algorithm>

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
                    !unhelmeted_spec.plate_armour.breastplate && unhelmeted_spec.imported_assets.size() == 1 &&
                    unhelmeted_spec.plate_armour.pauldrons && unhelmeted_spec.plate_armour.gauntlets &&
                    unhelmeted_spec.plate_armour.sabatons && unhelmeted_spec.plate_armour.trim &&
                    unhelmeted_spec.mantle.enabled && unhelmeted_spec.hair.enabled && unhelmeted_spec.beard.enabled,
                "unhelmeted Justiciar spec enables underlayers, hybrid plate, mantle, hair, and beard");
    const pcw::CharacterSpec procedural_spec = pcw::make_solace_justiciar_procedural_spec();
    expect_true(procedural_spec.plate_armour.breastplate && procedural_spec.imported_assets.empty(),
                "procedural Justiciar spec keeps the original breastplate generator");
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
                    find_mesh(unhelmeted.skinned.model, "sleeve_shoulder_left") != nullptr &&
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
    const pcw::Mesh* assembled_breast = find_mesh(unhelmeted.skinned.model, "breastplate");
    const pcw::Mesh* assembled_shield = find_mesh(unhelmeted.skinned.model, "shield");
    if (assembled_breast != nullptr) {
        float chest_front = -1.0e9f;
        float waist_front = -1.0e9f;
        for (const pcw::Vertex& vertex : assembled_breast->vertices) {
            if (std::fabs(vertex.position.x) < 0.03f && vertex.position.y > 1.34f && vertex.position.y < 1.46f) {
                chest_front = std::max(chest_front, vertex.position.z);
            }
            if (std::fabs(vertex.position.x) < 0.03f && vertex.position.y < 1.22f) {
                waist_front = std::max(waist_front, vertex.position.z);
            }
        }
        expect_true(chest_front > waist_front + 0.012f, "Justiciar breastplate keeps a convex chest and tapered waist");
    } else {
        expect_true(false, "Justiciar breastplate keeps a convex chest and tapered waist");
    }
    if (assembled_shield != nullptr) {
        pcw::Vec3 shield_min = assembled_shield->vertices.front().position;
        pcw::Vec3 shield_max = shield_min;
        for (const pcw::Vertex& vertex : assembled_shield->vertices) {
            shield_min.x = std::min(shield_min.x, vertex.position.x);
            shield_min.y = std::min(shield_min.y, vertex.position.y);
            shield_min.z = std::min(shield_min.z, vertex.position.z);
            shield_max.x = std::max(shield_max.x, vertex.position.x);
            shield_max.y = std::max(shield_max.y, vertex.position.y);
            shield_max.z = std::max(shield_max.z, vertex.position.z);
        }
        expect_true(shield_max.x - shield_min.x > 0.54f && shield_max.y - shield_min.y > 0.54f &&
                        shield_max.z - shield_min.z > 0.04f,
                    "Justiciar shield reads as a solid round body on the left forearm");
        expect_true(find_mesh(unhelmeted.skinned.model, "shield_detail") == nullptr,
                    "Justiciar shield omits oversized radial decoration");
    } else {
        expect_true(false, "Justiciar shield reads as a solid round body on the left forearm");
        expect_true(false, "Justiciar shield omits oversized radial decoration");
    }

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
    if (find_mesh(helmeted.skinned.model, "helmet") != nullptr && find_mesh(helmeted.skinned.model, "head") != nullptr) {
        const pcw::Mesh* helm = find_mesh(helmeted.skinned.model, "helmet");
        const pcw::Mesh* face = find_mesh(helmeted.skinned.model, "head");
        float helm_front = helm->vertices.front().position.z;
        float face_front = face->vertices.front().position.z;
        float helm_top = helm->vertices.front().position.y;
        float face_top = face->vertices.front().position.y;
        for (const pcw::Vertex& vertex : helm->vertices) {
            helm_front = std::max(helm_front, vertex.position.z);
            helm_top = std::max(helm_top, vertex.position.y);
        }
        for (const pcw::Vertex& vertex : face->vertices) {
            face_front = std::max(face_front, vertex.position.z);
            face_top = std::max(face_top, vertex.position.y);
        }
        expect_true(helm_front > face_front && helm_top > face_top, "helmet encloses the refined Justiciar head");
    }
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

    const pcw::Mesh* head = find_mesh(unhelmeted.skinned.model, "head");
    expect_true(head != nullptr && pcw::validate_mesh(*head).ok(), "Justiciar head geometry validates");
    if (head != nullptr) {
        float head_front = head->vertices.front().position.z;
        for (const pcw::Vertex& vertex : head->vertices) {
            head_front = std::max(head_front, vertex.position.z);
        }
        expect_true(head_front > body.head_depth * 0.50f + 0.008f, "Justiciar head includes readable facial projection");
    }

    const pcw::Mesh* yoke = find_mesh(unhelmeted.skinned.model, "sleeve_shoulder_left");
    const pcw::Mesh* gambeson = find_mesh(unhelmeted.skinned.model, "gambeson");
    expect_true(yoke != nullptr && gambeson != nullptr, "Justiciar underlayers include an inner-shoulder yoke");
    if (yoke != nullptr && gambeson != nullptr) {
        float nearest = 1.0e9f;
        for (const pcw::Vertex& a : yoke->vertices) {
            if (a.position.x > 0.30f || a.position.y < 1.48f || a.position.y > 1.66f) {
                continue;
            }
            for (const pcw::Vertex& b : gambeson->vertices) {
                nearest = std::min(nearest, pcw::length(a.position - b.position));
            }
        }
        expect_true(nearest < 0.045f, "inner-shoulder yoke meets the gambeson without a large opening");
        const pcw::Mesh* walked_yoke = find_mesh(walk_model, "sleeve_shoulder_left");
        const pcw::Mesh* walked_gambeson = find_mesh(walk_model, "gambeson");
        expect_true(walked_yoke != nullptr && walked_gambeson != nullptr && pcw::validate_mesh(*walked_yoke).ok(),
                    "inner-shoulder yoke remains valid after the walk clip");
        if (walked_yoke != nullptr && walked_gambeson != nullptr) {
            float walked_nearest = 1.0e9f;
            for (const pcw::Vertex& a : walked_yoke->vertices) {
                if (a.position.x > 0.34f || a.position.y < 1.42f || a.position.y > 1.70f) {
                    continue;
                }
                for (const pcw::Vertex& b : walked_gambeson->vertices) {
                    walked_nearest = std::min(walked_nearest, pcw::length(a.position - b.position));
                }
            }
            expect_true(walked_nearest < 0.060f, "inner-shoulder yoke stays connected through the walk clip");
        }
    }

    const pcw::Mesh* pauldron = find_mesh(unhelmeted.skinned.model, "pauldron_left");
    const pcw::Mesh* mantle = find_mesh(unhelmeted.skinned.model, "mantle");
    expect_true(pauldron != nullptr && mantle != nullptr, "Justiciar keeps pauldrons and mantle");
    if (pauldron != nullptr && mantle != nullptr) {
        float pauldron_outer = 0.0f;
        float mantle_outer = 0.0f;
        for (const pcw::Vertex& vertex : pauldron->vertices) {
            pauldron_outer = std::max(pauldron_outer, vertex.position.x);
        }
        for (const pcw::Vertex& vertex : mantle->vertices) {
            mantle_outer = std::max(mantle_outer, vertex.position.x);
        }
        expect_true(pauldron_outer > mantle_outer + 0.02f, "mantle leaves the outer pauldron silhouette readable");
    }

    const pcw::Pose armed = pcw::make_solace_justiciar_armed_pose(unhelmeted);
    expect_true(armed.local.size() == skeleton.bones.size(), "armed presentation pose keeps the existing skeleton");
    bool bind_unchanged = true;
    const pcw::Pose bind_again = pcw::make_bind_pose(skeleton);
    for (std::size_t i = 0; i < bind.local.size(); ++i) {
        if (pcw::length(bind.local[i].translation - bind_again.local[i].translation) > 1.0e-6f) {
            bind_unchanged = false;
        }
    }
    expect_true(bind_unchanged, "armed presentation does not change the skeleton bind pose");
    const pcw::Model armed_model =
        pcw::deform_skinned_model(unhelmeted.skinned, pcw::pose_global_matrices(skeleton, armed));
    const pcw::Mesh* armed_sword = find_mesh(armed_model, "sword");
    const pcw::Mesh* armed_shield = find_mesh(armed_model, "shield");
    expect_true(armed_sword != nullptr && armed_shield != nullptr, "armed presentation keeps the sword and shield");
    if (armed_sword != nullptr && armed_shield != nullptr) {
        pcw::Vec3 sword_min = armed_sword->vertices.front().position;
        pcw::Vec3 sword_max = sword_min;
        for (const pcw::Vertex& vertex : armed_sword->vertices) {
            sword_min.x = std::min(sword_min.x, vertex.position.x);
            sword_min.y = std::min(sword_min.y, vertex.position.y);
            sword_min.z = std::min(sword_min.z, vertex.position.z);
            sword_max.x = std::max(sword_max.x, vertex.position.x);
            sword_max.y = std::max(sword_max.y, vertex.position.y);
            sword_max.z = std::max(sword_max.z, vertex.position.z);
        }
        expect_true(sword_max.y - sword_min.y > 0.45f && sword_min.y < 0.70f,
                    "armed presentation places the sword in a lowered ready position");
        float shield_outer = armed_shield->vertices.front().position.x;
        for (const pcw::Vertex& vertex : armed_shield->vertices) {
            shield_outer = std::max(shield_outer, vertex.position.x);
        }
        expect_true(mesh_centre(*armed_shield).x > 0.10f && shield_outer > 0.30f,
                    "armed presentation keeps the shield on the left forearm");
        expect_true(mesh_centre(*armed_sword).x < -0.12f, "armed presentation keeps the sword in the right hand");
        const pcw::Mesh* armed_hand = find_mesh(armed_model, "hand_right");
        expect_true(armed_hand != nullptr &&
                        pcw::length(mesh_centre(*armed_sword) - mesh_centre(*armed_hand)) < 0.55f,
                    "armed presentation keeps the sword seated in the right-hand grip");
    }

    const pcw::AssembledCharacter helmeted_armed_source = helmeted;
    const pcw::Pose helmeted_armed = pcw::make_solace_justiciar_armed_pose(helmeted_armed_source);
    expect_true(helmeted_armed.local.size() == helmeted.skinned.skeleton.bones.size(),
                "helmeted Justiciar accepts the same armed presentation pose");

    const std::filesystem::path temp = std::filesystem::temp_directory_path();
    expect_true(export_skinned_valid(unhelmeted.skinned, temp / "pcw_justiciar_unhelmeted.glb"),
                "unhelmeted Justiciar export is valid glTF");
    expect_true(export_skinned_valid(helmeted.skinned, temp / "pcw_justiciar_helmeted.glb"),
                "helmeted Justiciar export is valid glTF");
    pcw::AnimationClip armed_clip;
    armed_clip.name = "armed";
    armed_clip.duration = 1.0f;
    for (std::size_t i = 0; i < skeleton.bones.size(); ++i) {
        pcw::AnimationChannel channel;
        channel.bone_index = static_cast<int>(i);
        channel.path = pcw::ChannelPath::Rotation;
        channel.rotation_keys = {{0.0f, armed.local[i].rotation}, {1.0f, armed.local[i].rotation}};
        armed_clip.channels.push_back(channel);
    }
    const pcw::ExportResult armed_glb =
        pcw::export_animated_glb(unhelmeted.skinned, {armed_clip}, (temp / "pcw_justiciar_armed.glb").string());
    expect_true(armed_glb.ok, "armed presentation export succeeds");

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
