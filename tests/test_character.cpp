#include "animation/animation.hpp"
#include "character/armour.hpp"
#include "character/assembly.hpp"
#include "character/attachments.hpp"
#include "character/binding.hpp"
#include "character/clothing.hpp"
#include "character/equipment.hpp"
#include "character/materials.hpp"
#include "character/poses.hpp"
#include "geometry/primitives.hpp"
#include "export/glb.hpp"
#include "geometry/validate.hpp"
#include "humanoid/hands.hpp"
#include "skeleton/humanoid_skeleton.hpp"
#include "skeleton/transform.hpp"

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

bool nearly_equal(float a, float b, float tolerance = 1.0e-4f) {
    return std::fabs(a - b) <= tolerance;
}

bool nearly_equal(pcw::Vec3 a, pcw::Vec3 b, float tolerance = 1.0e-4f) {
    return nearly_equal(a.x, b.x, tolerance) && nearly_equal(a.y, b.y, tolerance) &&
           nearly_equal(a.z, b.z, tolerance);
}

const pcw::Mesh* find_mesh(const pcw::Model& model, const char* name) {
    for (const pcw::Mesh& mesh : model.meshes) {
        if (mesh.name == name) {
            return &mesh;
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

}  // namespace

int main() {
    const pcw::HumanoidParams body;
    const pcw::HandParams hands = pcw::hand_params_from_humanoid(body);
    pcw::validate_hand_params(hands);

    const pcw::HandLayout left = pcw::layout_hand(body, hands, pcw::BodySide::Left);
    const pcw::HandLayout right = pcw::layout_hand(body, hands, pcw::BodySide::Right);
    expect_true(left.wrist.x > 0.0f && right.wrist.x < 0.0f, "left and right hands use mirrored wrist positions");
    expect_true(left.fingers[0].joints[0].z > left.palm_center.z - 0.05f, "left thumb is laid out beside the palm");

    const pcw::Mesh left_hand = pcw::make_hand_mesh(left, hands, "hand_left");
    const pcw::Mesh right_hand = pcw::make_hand_mesh(right, hands, "hand_right");
    expect_true(pcw::validate_mesh(left_hand).ok() && pcw::validate_mesh(right_hand).ok(),
                "generated hands validate");
    expect_true(left_hand.vertices.size() > 24 && right_hand.vertices.size() > 24,
                "hands contain palm and finger geometry");
    expect_true(mesh_has_vertex_near(left_hand, left.fingers[2].joints[3], 0.03f),
                "left middle fingertip is present");
    expect_true(mesh_has_vertex_near(right_hand, right.fingers[0].joints[3], 0.03f),
                "right thumb tip is present");

    const pcw::Skeleton articulated = pcw::make_articulated_humanoid_skeleton(body);
    expect_true(articulated.bones.size() == pcw::articulated_humanoid_bone_names().size(),
                "articulated skeleton has the expected bone count");
    expect_true(articulated.bones.size() == 52, "articulated skeleton adds 30 finger bones to the original 22");
    expect_true(pcw::make_humanoid_skeleton().bones.size() == 22, "the original 22-bone skeleton remains available");
    expect_true(pcw::find_bone(articulated, "index_01_left") >= 0 && pcw::find_bone(articulated, "thumb_03_right") >= 0,
                "finger bones are named for each hand");
    expect_true(articulated.bones[static_cast<std::size_t>(pcw::find_bone(articulated, "index_01_left"))].parent ==
                    pcw::find_bone(articulated, "hand_left"),
                "left index finger is parented to the left hand");
    expect_true(articulated.bones[static_cast<std::size_t>(pcw::find_bone(articulated, "middle_02_right"))].parent ==
                    pcw::find_bone(articulated, "middle_01_right"),
                "finger joints form a parent-child chain");

    const pcw::Pose bind = pcw::make_bind_pose(articulated);
    const pcw::Pose fist = pcw::apply_hand_pose(articulated, bind, pcw::HandPoseId::Fist, true, true);
    const pcw::Pose grip = pcw::apply_hand_pose(articulated, bind, pcw::HandPoseId::Grip, false, true);
    const pcw::Pose relaxed = pcw::apply_hand_pose(articulated, bind, pcw::HandPoseId::Relaxed, true, false);
    const pcw::Pose open = pcw::apply_hand_pose(articulated, bind, pcw::HandPoseId::Open, true, true);
    const int index_left = pcw::find_bone(articulated, "index_02_left");
    const int index_right = pcw::find_bone(articulated, "index_02_right");
    expect_true(std::string(pcw::hand_pose_name(pcw::HandPoseId::Grip)) == "grip", "hand pose names are available");
    expect_true(!nearly_equal(fist.local[static_cast<std::size_t>(index_left)].rotation.x,
                              bind.local[static_cast<std::size_t>(index_left)].rotation.x) ||
                    !nearly_equal(fist.local[static_cast<std::size_t>(index_left)].rotation.w,
                                  bind.local[static_cast<std::size_t>(index_left)].rotation.w),
                "fist pose curls the left index finger");
    expect_true(nearly_equal(grip.local[static_cast<std::size_t>(index_left)].rotation.w,
                             bind.local[static_cast<std::size_t>(index_left)].rotation.w),
                "right-only grip leaves the left hand unchanged");
    expect_true(!nearly_equal(relaxed.local[static_cast<std::size_t>(index_left)].rotation.w,
                              bind.local[static_cast<std::size_t>(index_left)].rotation.w),
                "relaxed pose changes the left hand");
    expect_true(nearly_equal(open.local[static_cast<std::size_t>(index_right)].rotation.w,
                             bind.local[static_cast<std::size_t>(index_right)].rotation.w),
                "open pose keeps the bind-pose finger rotation");

    pcw::ClothingParams clothing;
    clothing.tunic = true;
    clothing.trousers = true;
    clothing.boots = true;
    clothing.gloves = true;
    clothing.belt = true;
    const pcw::Model garments = pcw::make_clothing(body, hands, clothing);
    expect_true(find_mesh(garments, "tunic") != nullptr && find_mesh(garments, "trousers") != nullptr &&
                    find_mesh(garments, "boot_left") != nullptr && find_mesh(garments, "glove_right") != nullptr &&
                    find_mesh(garments, "belt") != nullptr,
                "clothing generation creates tunic, trousers, boots, gloves, and a belt");
    pcw::Model garment_check = garments;
    garment_check.materials.push_back(pcw::Material{});
    expect_true(pcw::validate_model(garment_check).ok(), "generated clothing validates");

    pcw::ArmourParams armour;
    armour.helmet = true;
    armour.chest = true;
    armour.shoulders = true;
    armour.forearm_guards = true;
    armour.leg_guards = true;
    const pcw::Model plates = pcw::make_armour(body, armour);
    expect_true(find_mesh(plates, "helmet") != nullptr && find_mesh(plates, "chest_armour") != nullptr &&
                    find_mesh(plates, "pauldron_left") != nullptr && find_mesh(plates, "vambrace_right") != nullptr &&
                    find_mesh(plates, "greave_left") != nullptr,
                "armour generation creates helmet, chest, shoulders, vambraces, and greaves");
    pcw::Model armour_check = plates;
    armour_check.materials.push_back(pcw::Material{});
    expect_true(pcw::validate_model(armour_check).ok(), "generated armour validates");

    const std::vector<pcw::AttachmentPoint> attachments = pcw::make_humanoid_attachment_points();
    expect_true(pcw::find_attachment(attachments, "right_hand") != nullptr &&
                    pcw::find_attachment(attachments, "left_hand") != nullptr &&
                    pcw::find_attachment(attachments, "back") != nullptr &&
                    pcw::find_attachment(attachments, "belt") != nullptr &&
                    pcw::find_attachment(attachments, "head") != nullptr &&
                    pcw::find_attachment(attachments, "left_forearm") != nullptr &&
                    pcw::find_attachment(attachments, "right_forearm") != nullptr &&
                    pcw::find_attachment(attachments, "chest_front") != nullptr,
                "humanoid attachment points include hands, back, belt, head, forearms, and chest");
    std::vector<pcw::Mat4> globals;
    for (const pcw::Bone& bone : articulated.bones) {
        globals.push_back(bone.global_bind);
    }
    const pcw::AttachmentPoint* right_grip = pcw::find_attachment(attachments, "right_hand");
    const pcw::Mat4 grip_world = pcw::attachment_world_matrix(articulated, globals, *right_grip);
    const pcw::Vec3 grip_position{grip_world.m[12], grip_world.m[13], grip_world.m[14]};
    const pcw::Vec3 hand_position =
        pcw::bone_bind_position(articulated.bones[static_cast<std::size_t>(pcw::find_bone(articulated, "hand_right"))]);
    expect_true(pcw::length(grip_position - hand_position) < 0.05f,
                "right-hand attachment stays near the right-hand bone");

    const pcw::MaterialLibrary library = pcw::make_default_material_library();
    expect_true(library.find("skin") >= 0 && library.find("cloth") >= 0 && library.find("leather") >= 0 &&
                    library.find("metal") >= 0,
                "default material library contains skin, cloth, leather, and metal");
    expect_true(library.get(library.find("metal")).metallic > 0.7f, "metal material stores a metallic factor");
    const pcw::MaterialLibrary workshop = pcw::make_workshop_material_library();
    expect_true(workshop.find("steel_blackened") >= 0 && workshop.find("gold_worn") >= 0 &&
                    workshop.find("cloth_dark") >= 0 && workshop.find("leather_dark") >= 0 && workshop.find("hair") >= 0 &&
                    workshop.find("beard") >= 0,
                "workshop material library contains the worn reconstruction materials");
    expect_true(workshop.get(workshop.find("steel_blackened")).metallic > 0.7f &&
                    workshop.get(workshop.find("gold_worn")).metallic > 0.8f,
                "worn steel and gold keep metallic factors");
    expect_true(pcw::material_name_for_mesh("tunic") == "cloth" && pcw::material_name_for_mesh("chest_armour") == "metal" &&
                    pcw::material_name_for_mesh("breastplate") == "steel_blackened" &&
                    pcw::material_name_for_mesh("chest_emblem") == "gold_worn",
                "mesh material assignment is name-based rather than category-wide");
    expect_true(pcw::bind_target_for_mesh("chest_armour").mode == pcw::MeshBindMode::RigidToBone &&
                    pcw::bind_target_for_mesh("chest_armour").bone == "chest" &&
                    pcw::bind_target_for_mesh("tunic").mode == pcw::MeshBindMode::SkinnedAuto,
                "plate meshes bind rigidly while clothing stays skinned");

    const pcw::Mesh sword = pcw::make_sword_mesh();
    expect_true(pcw::validate_mesh(sword).ok(), "sword mesh validates");

    const pcw::AssembledCharacter warrior = pcw::assemble_character(pcw::make_modular_warrior_spec());
    expect_true(pcw::validate_model(warrior.skinned.model).ok(), "assembled warrior validates");
    expect_true(find_mesh(warrior.skinned.model, "hand_left") != nullptr &&
                    find_mesh(warrior.skinned.model, "tunic") != nullptr &&
                    find_mesh(warrior.skinned.model, "trousers") != nullptr &&
                    find_mesh(warrior.skinned.model, "boot_left") != nullptr &&
                    find_mesh(warrior.skinned.model, "glove_left") != nullptr &&
                    find_mesh(warrior.skinned.model, "pauldron_left") != nullptr &&
                    find_mesh(warrior.skinned.model, "sword") != nullptr,
                "assembled warrior contains body, clothing, armour, and a sword");
    expect_true(warrior.skinned.skeleton.bones.size() == 52, "assembled warrior uses the articulated skeleton");
    expect_true(warrior.skinned.skins.size() == warrior.skinned.model.meshes.size(),
                "every assembled mesh has a skin binding");

    const pcw::Mesh* left_hand_mesh = find_mesh(warrior.skinned.model, "hand_left");
    const int middle_tip_bone = pcw::find_bone(warrior.skinned.skeleton, "middle_03_left");
    bool finger_weighted = false;
    if (left_hand_mesh != nullptr) {
        for (std::size_t mesh_index = 0; mesh_index < warrior.skinned.model.meshes.size(); ++mesh_index) {
            if (warrior.skinned.model.meshes[mesh_index].name != "hand_left") {
                continue;
            }
            const pcw::MeshSkin& skin = warrior.skinned.skins[mesh_index];
            for (std::size_t vertex = 0; vertex < left_hand_mesh->vertices.size(); ++vertex) {
                if (pcw::length(left_hand_mesh->vertices[vertex].position - left.fingers[2].joints[3]) > 0.02f) {
                    continue;
                }
                for (int influence = 0; influence < 4; ++influence) {
                    if (skin.vertices[vertex].joints[influence] == middle_tip_bone &&
                        skin.vertices[vertex].weights[influence] > 0.05f) {
                        finger_weighted = true;
                    }
                }
            }
        }
    }
    expect_true(finger_weighted, "left middle fingertip is weighted to the distal finger bone");

    const pcw::Mesh* tunic = find_mesh(warrior.skinned.model, "tunic");
    const pcw::Mesh* sword_mesh = find_mesh(warrior.skinned.model, "sword");
    expect_true(tunic != nullptr && warrior.skinned.model.materials[tunic->material_index].name == "cloth",
                "tunic uses the cloth material");
    bool tunic_skinned = tunic != nullptr;
    if (tunic != nullptr) {
        for (std::size_t mesh_index = 0; mesh_index < warrior.skinned.model.meshes.size(); ++mesh_index) {
            if (warrior.skinned.model.meshes[mesh_index].name != "tunic") {
                continue;
            }
            int influenced_bones = 0;
            std::vector<char> seen(warrior.skinned.skeleton.bones.size(), 0);
            for (const pcw::SkinInfluence& influence : warrior.skinned.skins[mesh_index].vertices) {
                for (int i = 0; i < 4; ++i) {
                    if (influence.weights[i] > 0.05f && seen[influence.joints[i]] == 0) {
                        seen[influence.joints[i]] = 1;
                        ++influenced_bones;
                    }
                }
            }
            tunic_skinned = influenced_bones > 1;
        }
    }
    expect_true(tunic_skinned, "tunic stays skinned across more than one bone");
    expect_true(sword_mesh != nullptr && warrior.skinned.model.materials[sword_mesh->material_index].name == "metal",
                "sword uses the metal material");
    expect_true(sword_mesh != nullptr && mesh_has_vertex_near(*sword_mesh, grip_position, 0.20f),
                "sword is placed at the right-hand grip reference");

    const pcw::Mesh* chest_armour = find_mesh(warrior.skinned.model, "chest_armour");
    const pcw::Mesh* pauldron = find_mesh(warrior.skinned.model, "pauldron_left");
    bool chest_rigid = chest_armour != nullptr;
    bool pauldron_rigid = pauldron != nullptr;
    const int chest_bone = pcw::find_bone(warrior.skinned.skeleton, "chest");
    const int shoulder_bone = pcw::find_bone(warrior.skinned.skeleton, "shoulder_left");
    for (std::size_t mesh_index = 0; mesh_index < warrior.skinned.model.meshes.size(); ++mesh_index) {
        const pcw::MeshSkin& skin = warrior.skinned.skins[mesh_index];
        if (warrior.skinned.model.meshes[mesh_index].name == "chest_armour") {
            for (const pcw::SkinInfluence& influence : skin.vertices) {
                if (influence.joints[0] != chest_bone || influence.weights[0] < 0.999f) {
                    chest_rigid = false;
                }
            }
        }
        if (warrior.skinned.model.meshes[mesh_index].name == "pauldron_left") {
            for (const pcw::SkinInfluence& influence : skin.vertices) {
                if (influence.joints[0] != shoulder_bone || influence.weights[0] < 0.999f) {
                    pauldron_rigid = false;
                }
            }
        }
    }
    expect_true(chest_armour != nullptr && warrior.skinned.model.materials[chest_armour->material_index].name == "metal",
                "warrior chest armour keeps the metal material");
    expect_true(chest_rigid && pauldron_rigid, "warrior chest armour and pauldron bind rigidly to one bone");

    const pcw::AttachmentPoint* left_forearm = pcw::find_attachment(warrior.attachments, "left_forearm");
    const pcw::AttachmentPoint* head_point = pcw::find_attachment(warrior.attachments, "head");
    std::vector<pcw::Mat4> warrior_globals;
    for (const pcw::Bone& bone : warrior.skinned.skeleton.bones) {
        warrior_globals.push_back(bone.global_bind);
    }
    const pcw::Mat4 forearm_world = pcw::attachment_world_matrix(warrior.skinned.skeleton, warrior_globals, *left_forearm);
    const pcw::Vec3 forearm_position{forearm_world.m[12], forearm_world.m[13], forearm_world.m[14]};
    const pcw::Vec3 elbow_left = pcw::bone_bind_position(
        warrior.skinned.skeleton.bones[static_cast<std::size_t>(pcw::find_bone(warrior.skinned.skeleton, "elbow_left"))]);
    expect_true(pcw::is_finite(forearm_position) && forearm_position.x > elbow_left.x,
                "left-forearm attachment sits outside the left elbow");
    const pcw::Mat4 head_world = pcw::attachment_world_matrix(warrior.skinned.skeleton, warrior_globals, *head_point);
    const pcw::Vec3 head_attach{head_world.m[12], head_world.m[13], head_world.m[14]};
    expect_true(pcw::is_finite(head_attach), "head attachment produces a finite world transform");

    pcw::CharacterSpec equipped = pcw::make_modular_warrior_spec();
    pcw::CubeParams token;
    token.size = {0.04f, 0.04f, 0.04f};
    token.name = "head_token";
    pcw::EquipmentItem head_item;
    head_item.name = "head_token";
    head_item.attachment = "head";
    head_item.mesh = pcw::make_cube(token);
    head_item.material = "metal";
    equipped.equipment.push_back(head_item);
    token.name = "forearm_token";
    pcw::EquipmentItem forearm_item;
    forearm_item.name = "forearm_token";
    forearm_item.attachment = "left_forearm";
    forearm_item.mesh = pcw::make_cube(token);
    forearm_item.material = "steel_blackened";
    equipped.equipment.push_back(forearm_item);
    const pcw::AssembledCharacter carried = pcw::assemble_character(equipped);
    const pcw::Mesh* head_mesh = find_mesh(carried.skinned.model, "head_token");
    const pcw::Mesh* forearm_mesh = find_mesh(carried.skinned.model, "forearm_token");
    expect_true(head_mesh != nullptr && forearm_mesh != nullptr, "head and left-forearm attachments can carry equipment");
    bool head_bound = false;
    bool forearm_bound = false;
    const int head_bone = pcw::find_bone(carried.skinned.skeleton, "head");
    const int elbow_bone = pcw::find_bone(carried.skinned.skeleton, "elbow_left");
    for (std::size_t mesh_index = 0; mesh_index < carried.skinned.model.meshes.size(); ++mesh_index) {
        if (carried.skinned.model.meshes[mesh_index].name == "head_token") {
            head_bound = carried.skinned.skins[mesh_index].bone_index == head_bone &&
                         carried.skinned.skins[mesh_index].vertices.front().weights[0] > 0.999f;
        }
        if (carried.skinned.model.meshes[mesh_index].name == "forearm_token") {
            forearm_bound = carried.skinned.skins[mesh_index].bone_index == elbow_bone &&
                            carried.skinned.model.materials[carried.skinned.model.meshes[mesh_index].material_index].name ==
                                "steel_blackened";
        }
    }
    expect_true(head_bound, "head equipment binds rigidly to the head bone");
    expect_true(forearm_bound, "left-forearm equipment binds rigidly and keeps its material");

    pcw::CharacterSpec helmed = pcw::make_default_character_spec();
    helmed.armour.helmet = true;
    const pcw::AssembledCharacter helmeted = pcw::assemble_character(helmed);
    const pcw::Mesh* helmet_mesh = find_mesh(helmeted.skinned.model, "helmet");
    bool helmet_bound = helmet_mesh != nullptr &&
                        helmeted.skinned.model.materials[helmet_mesh->material_index].name == "steel_blackened";
    const int helmet_head_bone = pcw::find_bone(helmeted.skinned.skeleton, "head");
    if (helmet_mesh != nullptr) {
        for (std::size_t mesh_index = 0; mesh_index < helmeted.skinned.model.meshes.size(); ++mesh_index) {
            if (helmeted.skinned.model.meshes[mesh_index].name != "helmet") {
                continue;
            }
            helmet_bound = helmet_bound && helmeted.skinned.skins[mesh_index].bone_index == helmet_head_bone;
            for (const pcw::SkinInfluence& influence : helmeted.skinned.skins[mesh_index].vertices) {
                if (influence.joints[0] != helmet_head_bone || influence.weights[0] < 0.999f) {
                    helmet_bound = false;
                }
            }
        }
    }
    expect_true(helmet_bound, "existing helmet mesh can use worn steel and bind rigidly to the head");

    const std::filesystem::path path = std::filesystem::temp_directory_path() / "pcw_stage6_warrior.glb";
    const pcw::ExportResult exported = pcw::export_skinned_glb(warrior.skinned, path.string());
    expect_true(exported.ok, std::string("exports the assembled warrior") +
                                 (exported.ok ? "" : " (" + exported.error + ")"));

    cgltf_options options{};
    cgltf_data* data = nullptr;
    const cgltf_result parse_result = cgltf_parse_file(&options, path.string().c_str(), &data);
    expect_true(parse_result == cgltf_result_success, "warrior export parses as glTF");
    if (parse_result == cgltf_result_success) {
        expect_true(cgltf_load_buffers(&options, data, path.string().c_str()) == cgltf_result_success,
                    "warrior export loads buffers");
        expect_true(cgltf_validate(data) == cgltf_result_success, "warrior export passes cgltf_validate");
        expect_true(data->skins_count == 1 && data->skins[0].joints_count == warrior.skinned.skeleton.bones.size(),
                    "warrior export keeps the articulated skin");
        expect_true(data->meshes_count == warrior.skinned.model.meshes.size(),
                    "warrior export writes every assembled mesh");
        bool found_sword = false;
        bool found_metal = false;
        for (cgltf_size i = 0; i < data->meshes_count; ++i) {
            if (data->meshes[i].name != nullptr && std::string(data->meshes[i].name) == "sword") {
                found_sword = true;
            }
        }
        for (cgltf_size i = 0; i < data->materials_count; ++i) {
            if (data->materials[i].name != nullptr && std::string(data->materials[i].name) == "metal" &&
                data->materials[i].has_pbr_metallic_roughness &&
                data->materials[i].pbr_metallic_roughness.metallic_factor > 0.7f) {
                found_metal = true;
            }
        }
        expect_true(found_sword, "exported warrior contains the sword mesh");
        expect_true(found_metal, "exported warrior keeps the metallic material factor");
        cgltf_free(data);
    }

    if (g_failures != 0) {
        std::cerr << g_failures << " character test(s) failed\n";
        return 1;
    }
    std::cout << "All character tests passed\n";
    return 0;
}
