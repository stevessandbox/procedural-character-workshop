#include "animation/animation.hpp"
#include "animation/humanoid_clips.hpp"
#include "character/assembly.hpp"
#include "character/beard.hpp"
#include "character/hair.hpp"
#include "character/helmet.hpp"
#include "character/materials.hpp"
#include "export/glb.hpp"
#include "geometry/validate.hpp"
#include "humanoid/deformable.hpp"
#include "humanoid/head.hpp"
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
    pcw::HairParams hair_defaults;
    pcw::validate_hair_params(hair_defaults);
    expect_true(!hair_defaults.enabled, "default hair stays disabled");
    expect_true(throws_invalid([]() {
                    pcw::HairParams bad;
                    bad.volume = 0.0f;
                    pcw::validate_hair_params(bad);
                }),
                "invalid hair volume is rejected");
    expect_true(throws_invalid([]() {
                    pcw::HairParams bad;
                    bad.material.clear();
                    pcw::validate_hair_params(bad);
                }),
                "empty hair material is rejected");

    pcw::BeardParams beard_defaults;
    pcw::validate_beard_params(beard_defaults);
    expect_true(!beard_defaults.enabled, "default beard stays disabled");
    expect_true(throws_invalid([]() {
                    pcw::BeardParams bad;
                    bad.length = 0.20f;
                    pcw::validate_beard_params(bad);
                }),
                "invalid beard length is rejected");
    expect_true(throws_invalid([]() {
                    pcw::BeardParams bad;
                    bad.fullness = 0.0f;
                    pcw::validate_beard_params(bad);
                }),
                "invalid beard fullness is rejected");

    const pcw::HumanoidParams body;
    const pcw::HumanoidLayout layout = pcw::layout_humanoid(body);
    const pcw::Model deformable = pcw::make_deformable_humanoid(body);
    const pcw::Mesh* head = find_mesh(deformable, "head");
    expect_true(head != nullptr && pcw::validate_mesh(*head).ok(), "refined head mesh validates");
    if (head != nullptr) {
        const pcw::Vec3 head_min = mesh_min(*head);
        const pcw::Vec3 head_max = mesh_max(*head);
        expect_true(head_max.z > layout.head_center.z + body.head_depth * 0.50f + 0.008f,
                    "head geometry includes a readable nose projection");
        expect_true(head_max.y > layout.head_center.y + body.head_height * 0.45f &&
                        head_min.y < layout.head_center.y - body.head_height * 0.42f,
                    "head keeps the existing crown and chin envelope");
        const pcw::HeadSurfaceSample nose = pcw::sample_head_surface(body, layout, 1.57f, 0.0f);
        const pcw::HeadSurfaceSample cheek = pcw::sample_head_surface(body, layout, 1.62f, 0.85f);
        expect_true(nose.position.z > cheek.position.z + 0.006f, "nose sits forward of the cheek plane");
    }
    const std::vector<pcw::ClothingPiece> hair = pcw::make_hair(body, pcw::make_default_hair_params());
    const std::vector<pcw::ClothingPiece> beard = pcw::make_beard(body, pcw::make_default_beard_params());
    expect_true(hair.size() == 1 && hair.front().name == "hair" && pcw::validate_mesh(hair.front().mesh).ok(),
                "hair generation creates a valid hair mesh");
    expect_true(beard.size() == 1 && beard.front().name == "beard" && pcw::validate_mesh(beard.front().mesh).ok(),
                "beard generation creates a valid beard mesh");
    expect_true(hair.front().material == "hair" && beard.front().material == "beard" && hair.front().rigid &&
                    beard.front().rigid && hair.front().bone == "head" && beard.front().bone == "head",
                "hair and beard keep separate materials and head-bone binding");

    const pcw::Vec3 hair_min = mesh_min(hair.front().mesh);
    const pcw::Vec3 hair_max = mesh_max(hair.front().mesh);
    expect_true(hair_max.y > layout.head_center.y + body.head_height * 0.40f &&
                    hair_min.y < layout.head_center.y - body.head_height * 0.08f,
                "hair covers the crown and follows the skull down the sides");
    expect_true(hair_max.x - hair_min.x > body.head_width && hair_max.z - hair_min.z > body.head_depth * 0.85f,
                "hair volume sits outside the skull");
    expect_true(hair_max.z < layout.head_center.z + body.head_depth * 0.50f + 0.03f,
                "hair does not form a helmet over the face");

    const pcw::Vec3 beard_min = mesh_min(beard.front().mesh);
    const pcw::Vec3 beard_max = mesh_max(beard.front().mesh);
    expect_true(beard_max.y < layout.head_center.y + 0.040f && beard_min.y > layout.head_center.y - body.head_height * 0.62f,
                "beard stays on the lower face and jaw");
    expect_true(beard_max.x - beard_min.x > body.head_width * 0.70f && beard_max.z > layout.head_center.z + 0.04f,
                "beard covers the cheeks and projects at the chin");
    if (head != nullptr) {
        expect_true(beard_max.z > mesh_max(*head).z - 0.02f, "beard follows the refined chin and jaw");
        expect_true(beard_max.z < mesh_max(*head).z + 0.004f, "beard and moustache stay behind the nose tip");
        expect_true(hair_max.z < mesh_max(*head).z + 0.04f, "hair stays behind the refined face");
    }
    expect_true(beard_max.y - beard_min.y < body.head_height * 0.70f, "beard remains trimmed rather than flowing");

    pcw::HairParams longer = pcw::make_default_hair_params();
    longer.length = 0.055f;
    const std::vector<pcw::ClothingPiece> long_hair = pcw::make_hair(body, longer);
    expect_true(mesh_min(long_hair.front().mesh).y < hair_min.y - 0.008f, "hair length changes the nape coverage");

    pcw::BeardParams fuller = pcw::make_default_beard_params();
    fuller.fullness = 0.022f;
    const std::vector<pcw::ClothingPiece> full_beard = pcw::make_beard(body, fuller);
    expect_true(mesh_max(full_beard.front().mesh).z > beard_max.z + 0.004f, "beard fullness changes the chin volume");

    pcw::HairParams custom_hair = pcw::make_default_hair_params();
    custom_hair.material = "cloth_dark";
    pcw::BeardParams custom_beard = pcw::make_default_beard_params();
    custom_beard.material = "leather_dark";
    expect_true(pcw::make_hair(body, custom_hair).front().material == "cloth_dark" &&
                    pcw::make_beard(body, custom_beard).front().material == "leather_dark",
                "hair and beard materials can be assigned independently");

    const pcw::AssembledCharacter warrior = pcw::assemble_character(pcw::make_modular_warrior_spec());
    expect_true(find_mesh(warrior.skinned.model, "hair") == nullptr && find_mesh(warrior.skinned.model, "beard") == nullptr &&
                    find_mesh(warrior.skinned.model, "tunic") != nullptr,
                "modular warrior head path stays unchanged");

    const pcw::AssembledCharacter mantled = pcw::assemble_character(pcw::make_mantled_humanoid_spec());
    expect_true(find_mesh(mantled.skinned.model, "mantle") != nullptr && find_mesh(mantled.skinned.model, "hair") == nullptr,
                "mantled humanoid path stays unchanged");

    const pcw::AssembledCharacter haired = pcw::assemble_character(pcw::make_haired_humanoid_spec());
    expect_true(pcw::validate_model(haired.skinned.model).ok(), "assembled haired humanoid validates");
    expect_true(find_mesh(haired.skinned.model, "hair") != nullptr && find_mesh(haired.skinned.model, "beard") != nullptr &&
                    find_mesh(haired.skinned.model, "helmet") == nullptr,
                "haired humanoid contains hair and beard without a helmet");
    expect_true(haired.skinned.model.materials[find_mesh(haired.skinned.model, "hair")->material_index].name == "hair" &&
                    haired.skinned.model.materials[find_mesh(haired.skinned.model, "beard")->material_index].name == "beard",
                "assembled hair and beard keep separate materials");
    expect_true(mesh_rigid_to_bone(haired, "hair", "head") && mesh_rigid_to_bone(haired, "beard", "head"),
                "hair and beard bind rigidly to the head bone");

    const pcw::AssembledCharacter hair_only = pcw::assemble_character(pcw::make_hair_only_humanoid_spec());
    const pcw::AssembledCharacter beard_only = pcw::assemble_character(pcw::make_beard_only_humanoid_spec());
    expect_true(find_mesh(hair_only.skinned.model, "hair") != nullptr &&
                    find_mesh(hair_only.skinned.model, "beard") == nullptr,
                "hair-only demonstration omits the beard");
    expect_true(find_mesh(beard_only.skinned.model, "beard") != nullptr &&
                    find_mesh(beard_only.skinned.model, "hair") == nullptr,
                "beard-only demonstration omits the hair");

    const pcw::AssembledCharacter helmeted = pcw::assemble_character(pcw::make_helmeted_humanoid_spec());
    expect_true(find_mesh(helmeted.skinned.model, "helmet") != nullptr &&
                    find_mesh(helmeted.skinned.model, "hair") == nullptr &&
                    find_mesh(helmeted.skinned.model, "beard") == nullptr,
                "helmeted demonstration adds the helmet and omits hair and beard");
    expect_true(meshes_match(*find_mesh(haired.skinned.model, "head"), *find_mesh(helmeted.skinned.model, "head")),
                "helmet attachment does not rebuild the head geometry");
    expect_true(mesh_rigid_to_bone(helmeted, "helmet", "head"), "helmet remains rigidly attached to the head bone");
    if (find_mesh(helmeted.skinned.model, "helmet") != nullptr && find_mesh(helmeted.skinned.model, "head") != nullptr) {
        const pcw::Vec3 helm_min = mesh_min(*find_mesh(helmeted.skinned.model, "helmet"));
        const pcw::Vec3 helm_max = mesh_max(*find_mesh(helmeted.skinned.model, "helmet"));
        const pcw::Vec3 face_min = mesh_min(*find_mesh(helmeted.skinned.model, "head"));
        const pcw::Vec3 face_max = mesh_max(*find_mesh(helmeted.skinned.model, "head"));
        expect_true(helm_max.z > face_max.z && helm_min.z < face_min.z && helm_max.y > face_max.y &&
                        helm_min.y < face_min.y,
                    "helmet encloses the refined head");
    }

    const pcw::Skeleton& skeleton = haired.skinned.skeleton;
    const pcw::Pose bind = pcw::make_bind_pose(skeleton);
    const pcw::AnimationClip walk = pcw::make_humanoid_walk_clip(skeleton);
    const pcw::Pose walked = pcw::evaluate_clip(walk, skeleton, walk.duration * 0.35f);
    const pcw::Model bind_model = pcw::deform_skinned_model(haired.skinned, pcw::pose_global_matrices(skeleton, bind));
    const pcw::Model walk_model = pcw::deform_skinned_model(haired.skinned, pcw::pose_global_matrices(skeleton, walked));
    expect_true(find_mesh(walk_model, "hair") != nullptr &&
                    pcw::length(mesh_centre(*find_mesh(walk_model, "hair")) - mesh_centre(*find_mesh(bind_model, "hair"))) >
                        0.001f,
                "hair follows the walk clip with the head");

    const std::filesystem::path temp = std::filesystem::temp_directory_path();
    std::vector<pcw::ClothingPiece> kit = hair;
    kit.insert(kit.end(), beard.begin(), beard.end());
    expect_true(export_valid(pieces_model(kit), temp / "pcw_head_detail_kit.glb"), "head detail kit export is valid glTF");
    const std::filesystem::path assembled_path = temp / "pcw_haired_humanoid.glb";
    const pcw::ExportResult assembled_export = pcw::export_skinned_glb(haired.skinned, assembled_path.string());
    expect_true(assembled_export.ok, "assembled haired humanoid exports");
    if (assembled_export.ok) {
        cgltf_options options{};
        cgltf_data* data = nullptr;
        const bool parsed = cgltf_parse_file(&options, assembled_path.string().c_str(), &data) == cgltf_result_success;
        expect_true(parsed, "assembled haired humanoid parses as glTF");
        if (parsed) {
            expect_true(cgltf_load_buffers(&options, data, assembled_path.string().c_str()) == cgltf_result_success &&
                            cgltf_validate(data) == cgltf_result_success,
                        "assembled haired humanoid passes cgltf_validate");
            cgltf_free(data);
        }
    }

    if (g_failures != 0) {
        std::cerr << g_failures << " head test(s) failed\n";
        return 1;
    }
    std::cout << "All head tests passed\n";
    return 0;
}
