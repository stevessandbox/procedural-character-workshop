#include "animation/animation.hpp"
#include "animation/humanoid_clips.hpp"
#include "character/assembly.hpp"
#include "character/binding.hpp"
#include "character/helmet.hpp"
#include "character/materials.hpp"
#include "character/plate_armour.hpp"
#include "export/glb.hpp"
#include "geometry/validate.hpp"
#include "ik/humanoid_ik.hpp"
#include "ik/ik.hpp"
#include "skeleton/humanoid_skeleton.hpp"
#include "skinning/skinning.hpp"

#include <cgltf.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>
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

const pcw::PlateArmourPiece* find_piece(const std::vector<pcw::PlateArmourPiece>& pieces, const char* name) {
    for (const pcw::PlateArmourPiece& piece : pieces) {
        if (piece.name == name) {
            return &piece;
        }
    }
    return nullptr;
}

pcw::Vec3 mesh_min(const pcw::Mesh& mesh) {
    pcw::Vec3 value = mesh.vertices.front().position;
    for (const pcw::Vertex& vertex : mesh.vertices) {
        value.x = std::min(value.x, vertex.position.x);
        value.y = std::min(value.y, vertex.position.y);
        value.z = std::min(value.z, vertex.position.z);
    }
    return value;
}

pcw::Vec3 mesh_max(const pcw::Mesh& mesh) {
    pcw::Vec3 value = mesh.vertices.front().position;
    for (const pcw::Vertex& vertex : mesh.vertices) {
        value.x = std::max(value.x, vertex.position.x);
        value.y = std::max(value.y, vertex.position.y);
        value.z = std::max(value.z, vertex.position.z);
    }
    return value;
}

pcw::Vec3 mesh_centre(const pcw::Mesh& mesh) {
    pcw::Vec3 value{};
    for (const pcw::Vertex& vertex : mesh.vertices) {
        value = value + vertex.position;
    }
    return value * (1.0f / static_cast<float>(mesh.vertices.size()));
}

bool throws_invalid(void (*fn)()) {
    try {
        fn();
    } catch (const std::invalid_argument&) {
        return true;
    } catch (...) {
        return false;
    }
    return false;
}

bool mesh_rigid_to_bone(const pcw::AssembledCharacter& assembled, const char* mesh_name, const char* bone_name) {
    const int bone = pcw::find_bone(assembled.skinned.skeleton, bone_name);
    for (std::size_t i = 0; i < assembled.skinned.model.meshes.size(); ++i) {
        if (assembled.skinned.model.meshes[i].name != mesh_name) {
            continue;
        }
        if (assembled.skinned.skins[i].bone_index != bone) {
            return false;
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

bool ranges_overlap(float a0, float a1, float b0, float b1) {
    return a0 <= b1 && b0 <= a1;
}

pcw::Model kit_model(const std::vector<pcw::PlateArmourPiece>& pieces) {
    const pcw::MaterialLibrary library = pcw::make_workshop_material_library();
    pcw::Model model;
    model.materials = library.materials();
    for (const pcw::PlateArmourPiece& piece : pieces) {
        pcw::Mesh mesh = piece.mesh;
        mesh.material_index = static_cast<std::uint32_t>(library.find(piece.material));
        model.meshes.push_back(std::move(mesh));
    }
    return model;
}

bool export_valid(const pcw::Model& model, const std::filesystem::path& path) {
    const pcw::ExportResult exported = pcw::export_glb(model, path.string());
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
    pcw::PlateArmourParams defaults;
    pcw::validate_plate_armour_params(defaults);
    expect_true(!pcw::plate_armour_enabled(defaults), "default plate armour flags stay off");

    pcw::PlateArmourParams full = pcw::make_full_plate_armour_params();
    pcw::validate_plate_armour_params(full);
    expect_true(pcw::plate_armour_enabled(full) && full.breastplate && full.pauldrons && full.sabatons,
                "full plate armour parameters enable the kit");
    expect_true(throws_invalid([]() {
                    pcw::PlateArmourParams bad;
                    bad.thickness = 0.0f;
                    pcw::validate_plate_armour_params(bad);
                }),
                "invalid plate thickness is rejected");
    expect_true(throws_invalid([]() {
                    pcw::PlateArmourParams bad;
                    bad.fauld_count = 0;
                    pcw::validate_plate_armour_params(bad);
                }),
                "invalid fauld count is rejected");
    expect_true(throws_invalid([]() {
                    pcw::PlateArmourParams bad;
                    bad.left.scale = 0.1f;
                    pcw::validate_plate_armour_params(bad);
                }),
                "invalid left plate scale is rejected");
    expect_true(throws_invalid([]() {
                    pcw::PlateArmourParams bad;
                    bad.steel_material.clear();
                    pcw::validate_plate_armour_params(bad);
                }),
                "empty plate material names are rejected");

    const pcw::HumanoidParams body;
    const pcw::HandParams hands = pcw::hand_params_from_humanoid(body);
    const std::vector<pcw::PlateArmourPiece> pieces = pcw::make_plate_armour(body, hands, full);
    expect_true(find_piece(pieces, "gorget") != nullptr && find_piece(pieces, "breastplate") != nullptr &&
                    find_piece(pieces, "backplate") != nullptr && find_piece(pieces, "fauld_0") != nullptr,
                "torso generators create gorget, breastplate, backplate, and faulds");
    expect_true(find_piece(pieces, "pauldron_left") != nullptr && find_piece(pieces, "pauldron_right") != nullptr &&
                    find_piece(pieces, "pauldron_lame_left_0") != nullptr &&
                    find_piece(pieces, "rerebrace_left") != nullptr && find_piece(pieces, "couter_left") != nullptr &&
                    find_piece(pieces, "vambrace_left") != nullptr && find_piece(pieces, "gauntlet_left") != nullptr,
                "arm generators create pauldrons, lames, rerebraces, couters, vambraces, and gauntlets");
    expect_true(find_piece(pieces, "cuisse_left") != nullptr && find_piece(pieces, "poleyn_left") != nullptr &&
                    find_piece(pieces, "greave_left") != nullptr && find_piece(pieces, "sabaton_left") != nullptr,
                "leg generators create cuisses, poleyns, greaves, and sabatons");

    bool all_valid = !pieces.empty();
    for (const pcw::PlateArmourPiece& piece : pieces) {
        all_valid = all_valid && pcw::validate_mesh(piece.mesh).ok() && !piece.material.empty() && !piece.bone.empty();
    }
    expect_true(all_valid, "every plate piece validates and carries an explicit material and bone");
    expect_true(find_piece(pieces, "breastplate")->material == "steel_blackened" &&
                    find_piece(pieces, "couter_left")->material == "steel_weathered" &&
                    find_piece(pieces, "breastplate")->bone == "chest" &&
                    find_piece(pieces, "backplate")->bone == "chest",
                "plate pieces use explicit steel materials and torso bones");
    expect_true(!find_piece(pieces, "gauntlet_left")->rigid && find_piece(pieces, "gauntlet_cuff_left")->rigid,
                "gauntlets stay skinned while cuffs bind rigidly");

    const pcw::PlateArmourPiece* breastplate = find_piece(pieces, "breastplate");
    const pcw::PlateArmourPiece* backplate = find_piece(pieces, "backplate");
    if (breastplate != nullptr && backplate != nullptr) {
        const pcw::Vec3 front_max = mesh_max(breastplate->mesh);
        const pcw::Vec3 back_min = mesh_min(backplate->mesh);
        expect_true(front_max.z > 0.08f && back_min.z < -0.08f, "breastplate and backplate occupy distinct front and rear volumes");
        expect_true(front_max.x - mesh_min(breastplate->mesh).x > body.chest_width,
                    "breastplate width covers the chest silhouette");
        float chest_front = -1.0e9f;
        float waist_front = -1.0e9f;
        float hem_centre_y = 1.0e9f;
        float hem_side_y = 1.0e9f;
        const float mid_y = (mesh_min(breastplate->mesh).y + mesh_max(breastplate->mesh).y) * 0.5f + 0.04f;
        const float waist_y = mesh_min(breastplate->mesh).y + 0.05f;
        for (const pcw::Vertex& vertex : breastplate->mesh.vertices) {
            if (std::fabs(vertex.position.x) < 0.03f && std::fabs(vertex.position.y - mid_y) < 0.04f) {
                chest_front = std::max(chest_front, vertex.position.z);
            }
            if (std::fabs(vertex.position.x) < 0.03f && vertex.position.y < waist_y) {
                waist_front = std::max(waist_front, vertex.position.z);
            }
            if (vertex.position.y < mesh_min(breastplate->mesh).y + 0.04f) {
                if (std::fabs(vertex.position.x) < 0.03f) {
                    hem_centre_y = std::min(hem_centre_y, vertex.position.y);
                }
                if (std::fabs(vertex.position.x) > body.chest_width * 0.28f) {
                    hem_side_y = std::min(hem_side_y, vertex.position.y);
                }
            }
        }
        expect_true(chest_front > waist_front + 0.012f, "breastplate has a convex chest and a tapered waist");
        expect_true(hem_centre_y < hem_side_y - 0.008f, "breastplate lower edge drops at the centre");
    } else {
        expect_true(false, "breastplate and backplate occupy distinct front and rear volumes");
        expect_true(false, "breastplate width covers the chest silhouette");
    }

    pcw::PlateArmourParams thicker = full;
    thicker.thickness = 0.020f;
    const std::vector<pcw::PlateArmourPiece> thick_pieces = pcw::make_plate_armour(body, hands, thicker);
    expect_true(find_piece(thick_pieces, "breastplate") != nullptr &&
                    find_piece(thick_pieces, "breastplate")->mesh.vertices.size() == breastplate->mesh.vertices.size(),
                "changing thickness keeps the breastplate topology");

    const pcw::PlateArmourPiece* left_pauldron = find_piece(pieces, "pauldron_left");
    const pcw::PlateArmourPiece* right_pauldron = find_piece(pieces, "pauldron_right");
    if (left_pauldron != nullptr && right_pauldron != nullptr) {
        const pcw::Vec3 left_c = mesh_centre(left_pauldron->mesh);
        const pcw::Vec3 right_c = mesh_centre(right_pauldron->mesh);
        expect_true(left_c.x > 0.10f && right_c.x < -0.10f && std::fabs(left_c.x + right_c.x) < 0.04f,
                    "default pauldrons are left/right symmetric");
    } else {
        expect_true(false, "default pauldrons are left/right symmetric");
    }

    pcw::PlateArmourParams asymmetric = full;
    asymmetric.left.scale = 1.25f;
    asymmetric.right.offset = {0.0f, 0.03f, 0.0f};
    const std::vector<pcw::PlateArmourPiece> asym_pieces = pcw::make_plate_armour(body, hands, asymmetric);
    const pcw::PlateArmourPiece* left_big = find_piece(asym_pieces, "pauldron_left");
    const pcw::PlateArmourPiece* right_shift = find_piece(asym_pieces, "pauldron_right");
    if (left_pauldron != nullptr && left_big != nullptr && right_pauldron != nullptr && right_shift != nullptr) {
        const float left_span = mesh_max(left_big->mesh).x - mesh_min(left_big->mesh).x;
        const float default_span = mesh_max(left_pauldron->mesh).x - mesh_min(left_pauldron->mesh).x;
        expect_true(left_span > default_span + 0.01f, "left pauldron scale can change independently");
        expect_true(mesh_centre(right_shift->mesh).y > mesh_centre(right_pauldron->mesh).y + 0.02f,
                    "right pauldron offset can change independently");
    } else {
        expect_true(false, "left pauldron scale can change independently");
        expect_true(false, "right pauldron offset can change independently");
    }

    const pcw::PlateArmourPiece* rerebrace = find_piece(pieces, "rerebrace_left");
    const pcw::PlateArmourPiece* couter = find_piece(pieces, "couter_left");
    const pcw::PlateArmourPiece* vambrace = find_piece(pieces, "vambrace_left");
    const pcw::PlateArmourPiece* cuisse = find_piece(pieces, "cuisse_left");
    const pcw::PlateArmourPiece* poleyn = find_piece(pieces, "poleyn_left");
    const pcw::PlateArmourPiece* greave = find_piece(pieces, "greave_left");
    const pcw::PlateArmourPiece* fauld = find_piece(pieces, "fauld_0");
    if (breastplate != nullptr && fauld != nullptr) {
        expect_true(ranges_overlap(mesh_min(breastplate->mesh).y, mesh_max(breastplate->mesh).y, mesh_min(fauld->mesh).y,
                                   mesh_max(fauld->mesh).y),
                    "breastplate overlaps the first fauld");
    } else {
        expect_true(false, "breastplate overlaps the first fauld");
    }
    if (rerebrace != nullptr && couter != nullptr && vambrace != nullptr) {
        expect_true(ranges_overlap(mesh_min(rerebrace->mesh).y, mesh_max(rerebrace->mesh).y, mesh_min(couter->mesh).y,
                                   mesh_max(couter->mesh).y) &&
                        ranges_overlap(mesh_min(couter->mesh).y, mesh_max(couter->mesh).y, mesh_min(vambrace->mesh).y,
                                       mesh_max(vambrace->mesh).y),
                    "couter overlaps the upper-arm and forearm plates");
    } else {
        expect_true(false, "couter overlaps the upper-arm and forearm plates");
    }
    if (cuisse != nullptr && poleyn != nullptr && greave != nullptr) {
        expect_true(ranges_overlap(mesh_min(cuisse->mesh).y, mesh_max(cuisse->mesh).y, mesh_min(poleyn->mesh).y,
                                   mesh_max(poleyn->mesh).y) &&
                        ranges_overlap(mesh_min(poleyn->mesh).y, mesh_max(poleyn->mesh).y, mesh_min(greave->mesh).y,
                                       mesh_max(greave->mesh).y),
                    "poleyn overlaps the thigh and shin plates");
        const float greave_span = mesh_max(greave->mesh).x - mesh_min(greave->mesh).x;
        expect_true(greave_span < body.leg_radius * 3.2f, "greave stays close to the lower leg");
        const float cuisse_top = mesh_max(cuisse->mesh).x - mesh_min(cuisse->mesh).x;
        const float cuisse_bottom_span = [&]() {
            float min_x = 1.0e9f;
            float max_x = -1.0e9f;
            const float y_cut = mesh_min(cuisse->mesh).y + 0.04f;
            for (const pcw::Vertex& vertex : cuisse->mesh.vertices) {
                if (vertex.position.y <= y_cut) {
                    min_x = std::min(min_x, vertex.position.x);
                    max_x = std::max(max_x, vertex.position.x);
                }
            }
            return max_x - min_x;
        }();
        expect_true(cuisse_top > cuisse_bottom_span + 0.004f, "cuisse tapers from the thigh toward the knee");
    } else {
        expect_true(false, "poleyn overlaps the thigh and shin plates");
        expect_true(false, "greave stays close to the lower leg");
    }

    const pcw::AssembledCharacter warrior = pcw::assemble_character(pcw::make_modular_warrior_spec());
    expect_true(find_mesh(warrior.skinned.model, "chest_armour") != nullptr &&
                    find_mesh(warrior.skinned.model, "pauldron_left") != nullptr &&
                    find_mesh(warrior.skinned.model, "breastplate") == nullptr,
                "modular warrior still uses the primitive armour path");
    expect_true(warrior.skinned.model.materials[find_mesh(warrior.skinned.model, "chest_armour")->material_index].name ==
                    "metal",
                "modular warrior chest armour keeps the metal material");

    const pcw::CharacterSpec armoured_spec = pcw::make_armoured_humanoid_spec();
    expect_true(!armoured_spec.armour.chest && !armoured_spec.armour.shoulders && armoured_spec.plate_armour.breastplate &&
                    !armoured_spec.clothing.gloves,
                "armoured humanoid spec uses the plate kit instead of primitive armour");
    const pcw::AssembledCharacter armoured = pcw::assemble_character(armoured_spec);
    expect_true(pcw::validate_model(armoured.skinned.model).ok(), "assembled armoured humanoid validates");
    expect_true(find_mesh(armoured.skinned.model, "breastplate") != nullptr &&
                    find_mesh(armoured.skinned.model, "backplate") != nullptr &&
                    find_mesh(armoured.skinned.model, "gauntlet_left") != nullptr &&
                    find_mesh(armoured.skinned.model, "sabaton_right") != nullptr &&
                    find_mesh(armoured.skinned.model, "chest_armour") == nullptr,
                "assembled armoured humanoid contains the layered plate kit");
    expect_true(armoured.skinned.model.materials[find_mesh(armoured.skinned.model, "breastplate")->material_index].name ==
                        "steel_blackened" &&
                    armoured.skinned.model.materials[find_mesh(armoured.skinned.model, "couter_left")->material_index]
                            .name == "steel_weathered",
                "assembled plates keep explicit blackened and weathered steel materials");
    expect_true(mesh_rigid_to_bone(armoured, "breastplate", "chest") && mesh_rigid_to_bone(armoured, "gorget", "neck") &&
                    mesh_rigid_to_bone(armoured, "fauld_0", "pelvis") &&
                    mesh_rigid_to_bone(armoured, "pauldron_left", "shoulder_left") &&
                    mesh_rigid_to_bone(armoured, "rerebrace_right", "shoulder_right") &&
                    mesh_rigid_to_bone(armoured, "couter_left", "elbow_left") &&
                    mesh_rigid_to_bone(armoured, "vambrace_right", "elbow_right") &&
                    mesh_rigid_to_bone(armoured, "cuisse_left", "hip_left") &&
                    mesh_rigid_to_bone(armoured, "poleyn_right", "knee_right") &&
                    mesh_rigid_to_bone(armoured, "greave_left", "knee_left") &&
                    mesh_rigid_to_bone(armoured, "sabaton_left", "foot_left"),
                "plate pieces bind rigidly to the intended bones");

    bool gauntlet_skinned = false;
    for (std::size_t i = 0; i < armoured.skinned.model.meshes.size(); ++i) {
        if (armoured.skinned.model.meshes[i].name != "gauntlet_left") {
            continue;
        }
        int influenced = 0;
        std::vector<char> seen(armoured.skinned.skeleton.bones.size(), 0);
        for (const pcw::SkinInfluence& influence : armoured.skinned.skins[i].vertices) {
            for (int slot = 0; slot < 4; ++slot) {
                if (influence.weights[slot] > 0.05f && seen[influence.joints[slot]] == 0) {
                    seen[influence.joints[slot]] = 1;
                    ++influenced;
                }
            }
        }
        gauntlet_skinned = influenced > 1;
    }
    expect_true(gauntlet_skinned, "gauntlets stay skinned to the articulated hand");

    const pcw::Skeleton& skeleton = armoured.skinned.skeleton;
    const pcw::Pose bind = pcw::make_bind_pose(skeleton);
    const pcw::AnimationClip bend = pcw::make_humanoid_bend_clip(skeleton);
    const pcw::Pose bent = pcw::evaluate_clip(bend, skeleton, bend.duration * 0.5f);
    const pcw::Model bind_model = pcw::deform_skinned_model(armoured.skinned, pcw::pose_global_matrices(skeleton, bind));
    const pcw::Model bent_model = pcw::deform_skinned_model(armoured.skinned, pcw::pose_global_matrices(skeleton, bent));
    const pcw::Mesh* bind_vambrace = find_mesh(bind_model, "vambrace_left");
    const pcw::Mesh* bent_vambrace = find_mesh(bent_model, "vambrace_left");
    const pcw::Mesh* bind_greave = find_mesh(bind_model, "greave_left");
    const pcw::Mesh* bent_greave = find_mesh(bent_model, "greave_left");
    expect_true(bind_vambrace != nullptr && bent_vambrace != nullptr &&
                    pcw::length(mesh_centre(*bent_vambrace) - mesh_centre(*bind_vambrace)) > 0.01f,
                "vambrace follows the animated elbow");
    expect_true(bind_greave != nullptr && bent_greave != nullptr &&
                    pcw::length(mesh_centre(*bent_greave) - mesh_centre(*bind_greave)) > 0.01f,
                "greave follows the animated knee");

    const pcw::IkChain right_arm = pcw::make_humanoid_arm_chain(skeleton, pcw::BodySide::Right);
    const pcw::IkChain left_leg = pcw::make_humanoid_leg_chain(skeleton, pcw::BodySide::Left);
    const pcw::Vec3 wrist = pcw::pose_bone_position(skeleton, bind, right_arm.end);
    const pcw::IkApplyResult elbow_pose =
        pcw::apply_two_bone_ik(skeleton, bind, right_arm, wrist + pcw::Vec3{0.16f, 0.14f, 0.18f},
                               pcw::default_humanoid_pole(skeleton, bind, right_arm));
    const pcw::Vec3 ankle = pcw::pose_bone_position(skeleton, bind, left_leg.end);
    const pcw::IkApplyResult knee_pose =
        pcw::apply_two_bone_ik(skeleton, bind, left_leg, ankle + pcw::Vec3{0.0f, 0.12f, 0.14f},
                               pcw::default_humanoid_pole(skeleton, bind, left_leg));
    expect_true(elbow_pose.applied && knee_pose.applied, "existing IK can pose a bent elbow and a bent knee");
    const pcw::Model elbow_model =
        pcw::deform_skinned_model(armoured.skinned, pcw::pose_global_matrices(skeleton, elbow_pose.pose));
    const pcw::Model knee_model =
        pcw::deform_skinned_model(armoured.skinned, pcw::pose_global_matrices(skeleton, knee_pose.pose));
    expect_true(find_mesh(elbow_model, "couter_right") != nullptr && find_mesh(knee_model, "poleyn_left") != nullptr,
                "joint cops remain present in bent elbow and knee poses");
    const pcw::Vec3 bind_elbow = pcw::pose_bone_position(skeleton, bind, right_arm.mid);
    const pcw::Vec3 posed_elbow = pcw::pose_bone_position(skeleton, elbow_pose.pose, right_arm.mid);
    const pcw::Mesh* posed_couter = find_mesh(elbow_model, "couter_right");
    expect_true(posed_couter != nullptr && pcw::length(mesh_centre(*posed_couter) - posed_elbow) < 0.12f &&
                    pcw::length(posed_elbow - bind_elbow) > 0.01f,
                "couter stays near the bent elbow");
    const pcw::Vec3 posed_knee = pcw::pose_bone_position(skeleton, knee_pose.pose, left_leg.mid);
    const pcw::Mesh* posed_poleyn = find_mesh(knee_model, "poleyn_left");
    expect_true(posed_poleyn != nullptr && pcw::length(mesh_centre(*posed_poleyn) - posed_knee) < 0.14f,
                "poleyn stays near the bent knee");

    pcw::CharacterSpec equipped = pcw::make_modular_warrior_spec();
    equipped.equipment.push_back(pcw::make_helmet_item("head"));
    const pcw::AssembledCharacter carried = pcw::assemble_character(equipped);
    expect_true(find_mesh(carried.skinned.model, "helmet") != nullptr && mesh_rigid_to_bone(carried, "helmet", "head"),
                "existing helmet equipment still attaches after the plate kit");

    const std::filesystem::path temp = std::filesystem::temp_directory_path();
    expect_true(export_valid(kit_model(pieces), temp / "pcw_armour_plate_kit.glb"),
                "plate kit demonstration export is valid glTF");
    const std::filesystem::path assembled_path = temp / "pcw_armoured_humanoid.glb";
    const pcw::ExportResult assembled_export = pcw::export_skinned_glb(armoured.skinned, assembled_path.string());
    expect_true(assembled_export.ok, "assembled armoured humanoid exports");
    if (assembled_export.ok) {
        cgltf_options options{};
        cgltf_data* data = nullptr;
        const bool parsed = cgltf_parse_file(&options, assembled_path.string().c_str(), &data) == cgltf_result_success;
        expect_true(parsed, "assembled armoured humanoid parses as glTF");
        if (parsed) {
            expect_true(cgltf_load_buffers(&options, data, assembled_path.string().c_str()) == cgltf_result_success &&
                            cgltf_validate(data) == cgltf_result_success,
                        "assembled armoured humanoid passes cgltf_validate");
            cgltf_free(data);
        }
    }

    if (g_failures != 0) {
        std::cerr << g_failures << " armour test(s) failed\n";
        return 1;
    }
    std::cout << "All armour tests passed\n";
    return 0;
}
