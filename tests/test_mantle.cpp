#include "animation/animation.hpp"
#include "animation/humanoid_clips.hpp"
#include "character/assembly.hpp"
#include "character/mantle.hpp"
#include "character/materials.hpp"
#include "character/underlayers.hpp"
#include "export/glb.hpp"
#include "geometry/validate.hpp"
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

const pcw::ClothingPiece* find_piece(const std::vector<pcw::ClothingPiece>& pieces, const char* name) {
    for (const pcw::ClothingPiece& piece : pieces) {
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
        for (const pcw::SkinInfluence& influence : assembled.skinned.skins[i].vertices) {
            if (influence.joints[0] != bone || influence.weights[0] < 0.999f) {
                return false;
            }
        }
        return true;
    }
    return false;
}

bool mesh_is_skinned(const pcw::AssembledCharacter& assembled, const char* mesh_name) {
    for (std::size_t i = 0; i < assembled.skinned.model.meshes.size(); ++i) {
        if (assembled.skinned.model.meshes[i].name != mesh_name) {
            continue;
        }
        int influenced = 0;
        std::vector<char> seen(assembled.skinned.skeleton.bones.size(), 0);
        for (const pcw::SkinInfluence& influence : assembled.skinned.skins[i].vertices) {
            for (int slot = 0; slot < 4; ++slot) {
                if (influence.weights[slot] > 0.05f && seen[influence.joints[slot]] == 0) {
                    seen[influence.joints[slot]] = 1;
                    ++influenced;
                }
            }
        }
        return influenced > 1;
    }
    return false;
}

pcw::Model pieces_model(const std::vector<pcw::ClothingPiece>& pieces) {
    const pcw::MaterialLibrary library = pcw::make_workshop_material_library();
    pcw::Model model;
    model.materials = library.materials();
    for (const pcw::ClothingPiece& piece : pieces) {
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
    pcw::UnderlayerParams under_defaults;
    pcw::validate_underlayer_params(under_defaults);
    expect_true(!pcw::underlayers_enabled(under_defaults), "default underlayer flags stay off");
    expect_true(throws_invalid([]() {
                    pcw::UnderlayerParams bad;
                    bad.padding = 0.0f;
                    pcw::validate_underlayer_params(bad);
                }),
                "invalid underlayer padding is rejected");

    pcw::MantleParams mantle_defaults = pcw::make_default_mantle_params();
    pcw::validate_mantle_params(mantle_defaults);
    expect_true(mantle_defaults.enabled && mantle_defaults.attachment_side == pcw::BodySide::Left,
                "default mantle parameters enable a left-attached mantle");
    expect_true(throws_invalid([]() {
                    pcw::MantleParams bad = pcw::make_default_mantle_params();
                    bad.length = 0.1f;
                    pcw::validate_mantle_params(bad);
                }),
                "invalid mantle length is rejected");
    expect_true(throws_invalid([]() {
                    pcw::MantleParams bad = pcw::make_default_mantle_params();
                    bad.thickness = 0.0f;
                    pcw::validate_mantle_params(bad);
                }),
                "invalid mantle thickness is rejected");

    const pcw::HumanoidParams body;
    const pcw::UnderlayerParams under = pcw::make_full_underlayer_params();
    const std::vector<pcw::ClothingPiece> layers = pcw::make_underlayers(body, under);
    expect_true(find_piece(layers, "gambeson") != nullptr && find_piece(layers, "collar") != nullptr &&
                    find_piece(layers, "sleeve_upper_left") != nullptr && find_piece(layers, "sleeve_lower_right") != nullptr &&
                    find_piece(layers, "sleeve_shoulder_left") != nullptr &&
                    find_piece(layers, "sleeve_shoulder_right") != nullptr &&
                    find_piece(layers, "hose_left") != nullptr && find_piece(layers, "under_belt") != nullptr,
                "underlayer generators create gambeson, collar, sleeves, shoulder yokes, hose, and belt");
    bool layers_valid = !layers.empty();
    for (const pcw::ClothingPiece& piece : layers) {
        layers_valid = layers_valid && pcw::validate_mesh(piece.mesh).ok() && !piece.material.empty();
    }
    expect_true(layers_valid, "every underlayer piece validates and carries an explicit material");
    expect_true(find_piece(layers, "gambeson")->material == "cloth_dark" &&
                    find_piece(layers, "under_belt")->material == "leather_dark",
                "underlayers use explicit dark cloth and leather materials");
    pcw::UnderlayerParams custom_layers = under;
    custom_layers.cloth_material = "cloth";
    custom_layers.belt_material = "leather";
    const std::vector<pcw::ClothingPiece> recoloured = pcw::make_underlayers(body, custom_layers);
    expect_true(find_piece(recoloured, "gambeson")->material == "cloth" &&
                    find_piece(recoloured, "under_belt")->material == "leather",
                "underlayer cloth and belt materials can be assigned independently");

    const std::vector<pcw::ClothingPiece> left_mantle = pcw::make_mantle(body, mantle_defaults);
    expect_true(find_piece(left_mantle, "mantle") != nullptr && find_piece(left_mantle, "mantle_trim") != nullptr &&
                    find_piece(left_mantle, "clasp_left") != nullptr && find_piece(left_mantle, "clasp_right") != nullptr,
                "mantle generation creates cloth, trim, and clasps");
    bool mantle_valid = true;
    for (const pcw::ClothingPiece& piece : left_mantle) {
        mantle_valid = mantle_valid && pcw::validate_mesh(piece.mesh).ok();
    }
    expect_true(mantle_valid, "mantle meshes validate");
    expect_true(find_piece(left_mantle, "mantle")->material == "cloth_dark" &&
                    find_piece(left_mantle, "mantle_trim")->material == "gold_worn" &&
                    find_piece(left_mantle, "clasp_left")->rigid,
                "mantle pieces keep explicit cloth and gold materials");
    pcw::MantleParams custom_mantle = mantle_defaults;
    custom_mantle.cloth_material = "cloth";
    custom_mantle.trim_material = "steel_weathered";
    custom_mantle.clasp_material = "gold_worn";
    const std::vector<pcw::ClothingPiece> recoloured_mantle = pcw::make_mantle(body, custom_mantle);
    expect_true(find_piece(recoloured_mantle, "mantle")->material == "cloth" &&
                    find_piece(recoloured_mantle, "mantle_trim")->material == "steel_weathered",
                "mantle cloth and trim materials can be assigned independently");

    const pcw::Mesh& mantle_mesh = find_piece(left_mantle, "mantle")->mesh;
    const pcw::Vec3 mantle_min = mesh_min(mantle_mesh);
    const pcw::Vec3 mantle_max = mesh_max(mantle_mesh);
    const pcw::HumanoidLayout layout = pcw::layout_humanoid(body);
    const float mid_thigh = 0.5f * (layout.hip_left.y + layout.knee_left.y);
    expect_true(mantle_max.y > layout.shoulder_left.y && mantle_min.y < layout.hip_left.y - 0.12f &&
                    mantle_min.y > layout.knee_left.y - 0.04f && std::fabs(mantle_min.y - mid_thigh) < 0.16f,
                "mantle covers the shoulders and falls to mid-thigh");
    expect_true(mantle_max.x - mantle_min.x > body.shoulder_width && mantle_max.z - mantle_min.z > body.chest_depth,
                "mantle width and depth clear the torso");
    expect_true(mantle_min.z < -0.10f && mantle_max.z > 0.02f, "mantle has a readable front opening and rear drape");
    expect_true(mantle_max.x < body.shoulder_width * 0.5f + 0.18f,
                "mantle shoulder coverage leaves the outer pauldron silhouette readable");
    bool chest_front_open = true;
    for (const pcw::Vertex& vertex : mantle_mesh.vertices) {
        if (std::fabs(vertex.position.x) < 0.05f && vertex.position.y > 1.20f && vertex.position.y < 1.42f &&
            vertex.position.z > 0.10f) {
            chest_front_open = false;
        }
    }
    expect_true(chest_front_open, "mantle front opening leaves the chest readable");

    pcw::MantleParams right_params = mantle_defaults;
    right_params.attachment_side = pcw::BodySide::Right;
    const std::vector<pcw::ClothingPiece> right_mantle = pcw::make_mantle(body, right_params);
    expect_true(find_piece(right_mantle, "mantle") != nullptr &&
                    std::fabs(mesh_centre(find_piece(left_mantle, "mantle")->mesh).x +
                              mesh_centre(find_piece(right_mantle, "mantle")->mesh).x) < 0.03f,
                "left and right mantle attachment sides produce mirrored asymmetry");
    auto hem_side_drop = [](const pcw::Mesh& mesh, float side) {
        float lowest = mesh.vertices.front().position.y;
        for (const pcw::Vertex& vertex : mesh.vertices) {
            if (vertex.position.x * side > 0.04f) {
                lowest = std::min(lowest, vertex.position.y);
            }
        }
        return lowest;
    };
    expect_true(hem_side_drop(find_piece(left_mantle, "mantle")->mesh, 1.0f) <
                    hem_side_drop(find_piece(left_mantle, "mantle")->mesh, -1.0f) - 0.01f,
                "left attachment drops the left hem farther than the right hem");
    expect_true(hem_side_drop(find_piece(right_mantle, "mantle")->mesh, -1.0f) <
                    hem_side_drop(find_piece(right_mantle, "mantle")->mesh, 1.0f) - 0.01f,
                "right attachment drops the right hem farther than the left hem");

    pcw::MantleParams longer = mantle_defaults;
    longer.length = 0.88f;
    const std::vector<pcw::ClothingPiece> long_mantle = pcw::make_mantle(body, longer);
    expect_true(mesh_min(find_piece(long_mantle, "mantle")->mesh).y < mantle_min.y - 0.08f,
                "mantle length changes the hem height");

    pcw::MantleParams wider = mantle_defaults;
    wider.width = 0.70f;
    const std::vector<pcw::ClothingPiece> wide_mantle = pcw::make_mantle(body, wider);
    const pcw::Vec3 wide_min = mesh_min(find_piece(wide_mantle, "mantle")->mesh);
    const pcw::Vec3 wide_max = mesh_max(find_piece(wide_mantle, "mantle")->mesh);
    expect_true(wide_max.x - wide_min.x > mantle_max.x - mantle_min.x + 0.06f, "mantle width changes the hem span");

    const pcw::AssembledCharacter warrior = pcw::assemble_character(pcw::make_modular_warrior_spec());
    expect_true(find_mesh(warrior.skinned.model, "tunic") != nullptr &&
                    find_mesh(warrior.skinned.model, "mantle") == nullptr &&
                    find_mesh(warrior.skinned.model, "gambeson") == nullptr,
                "modular warrior clothing path stays unchanged");

    const pcw::AssembledCharacter armoured = pcw::assemble_character(pcw::make_armoured_humanoid_spec());
    expect_true(find_mesh(armoured.skinned.model, "breastplate") != nullptr &&
                    find_mesh(armoured.skinned.model, "mantle") == nullptr,
                "armoured humanoid plate path stays unchanged");

    const pcw::AssembledCharacter mantled = pcw::assemble_character(pcw::make_mantled_humanoid_spec());
    expect_true(pcw::validate_model(mantled.skinned.model).ok(), "assembled mantled humanoid validates");
    expect_true(find_mesh(mantled.skinned.model, "gambeson") != nullptr &&
                    find_mesh(mantled.skinned.model, "mantle") != nullptr &&
                    find_mesh(mantled.skinned.model, "breastplate") != nullptr &&
                    find_mesh(mantled.skinned.model, "tunic") == nullptr,
                "mantled humanoid combines underlayers, mantle, and plate armour");
    expect_true(mantled.skinned.model.materials[find_mesh(mantled.skinned.model, "mantle")->material_index].name ==
                        "cloth_dark" &&
                    mantled.skinned.model.materials[find_mesh(mantled.skinned.model, "clasp_left")->material_index].name ==
                        "gold_worn",
                "assembled mantle and clasps keep explicit materials");
    expect_true(mesh_is_skinned(mantled, "mantle") && mesh_is_skinned(mantled, "gambeson") &&
                    mesh_is_skinned(mantled, "sleeve_upper_left"),
                "mantle and underlayers stay skinned");
    expect_true(mesh_rigid_to_bone(mantled, "clasp_left", "shoulder_left") &&
                    mesh_rigid_to_bone(mantled, "clasp_right", "shoulder_right"),
                "mantle clasps bind rigidly to the shoulder bones");

    const pcw::AssembledCharacter unarmoured = pcw::assemble_character(pcw::make_mantled_unarmoured_spec());
    expect_true(find_mesh(unarmoured.skinned.model, "mantle") != nullptr &&
                    find_mesh(unarmoured.skinned.model, "breastplate") == nullptr,
                "unarmoured mantled demonstration keeps the mantle without plate");

    const pcw::Skeleton& skeleton = mantled.skinned.skeleton;
    const pcw::Pose bind = pcw::make_bind_pose(skeleton);
    const pcw::AnimationClip walk = pcw::make_humanoid_walk_clip(skeleton);
    const pcw::Pose walked = pcw::evaluate_clip(walk, skeleton, walk.duration * 0.35f);
    const pcw::Model bind_model = pcw::deform_skinned_model(mantled.skinned, pcw::pose_global_matrices(skeleton, bind));
    const pcw::Model walk_model = pcw::deform_skinned_model(mantled.skinned, pcw::pose_global_matrices(skeleton, walked));
    expect_true(find_mesh(bind_model, "mantle") != nullptr && find_mesh(walk_model, "mantle") != nullptr &&
                    pcw::length(mesh_centre(*find_mesh(walk_model, "mantle")) -
                                mesh_centre(*find_mesh(bind_model, "mantle"))) > 0.005f,
                "mantle follows the walk clip");
    expect_true(find_mesh(walk_model, "gambeson") != nullptr &&
                    pcw::length(mesh_centre(*find_mesh(walk_model, "gambeson")) -
                                mesh_centre(*find_mesh(bind_model, "gambeson"))) > 0.002f,
                "gambeson follows animated bones");

    const std::filesystem::path temp = std::filesystem::temp_directory_path();
    std::vector<pcw::ClothingPiece> kit = layers;
    kit.insert(kit.end(), left_mantle.begin(), left_mantle.end());
    expect_true(export_valid(pieces_model(kit), temp / "pcw_mantle_underlayer_kit.glb"),
                "mantle and underlayer kit export is valid glTF");
    const std::filesystem::path assembled_path = temp / "pcw_mantled_humanoid.glb";
    const pcw::ExportResult assembled_export = pcw::export_skinned_glb(mantled.skinned, assembled_path.string());
    expect_true(assembled_export.ok, "assembled mantled humanoid exports");
    if (assembled_export.ok) {
        cgltf_options options{};
        cgltf_data* data = nullptr;
        const bool parsed = cgltf_parse_file(&options, assembled_path.string().c_str(), &data) == cgltf_result_success;
        expect_true(parsed, "assembled mantled humanoid parses as glTF");
        if (parsed) {
            expect_true(cgltf_load_buffers(&options, data, assembled_path.string().c_str()) == cgltf_result_success &&
                            cgltf_validate(data) == cgltf_result_success,
                        "assembled mantled humanoid passes cgltf_validate");
            cgltf_free(data);
        }
    }

    if (g_failures != 0) {
        std::cerr << g_failures << " mantle test(s) failed\n";
        return 1;
    }
    std::cout << "All mantle tests passed\n";
    return 0;
}
