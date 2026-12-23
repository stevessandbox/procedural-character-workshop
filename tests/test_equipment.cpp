#include "character/assembly.hpp"
#include "character/attachments.hpp"
#include "character/emblem.hpp"
#include "character/equipment.hpp"
#include "character/helmet.hpp"
#include "character/materials.hpp"
#include "character/shield.hpp"
#include "export/glb.hpp"
#include "geometry/validate.hpp"
#include "skeleton/humanoid_skeleton.hpp"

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

const pcw::EquipmentPart* find_part(const std::vector<pcw::EquipmentPart>& parts, const char* name) {
    for (const pcw::EquipmentPart& part : parts) {
        if (part.name == name) {
            return &part;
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

pcw::Model parts_model(const std::vector<pcw::EquipmentPart>& parts) {
    const pcw::MaterialLibrary library = pcw::make_workshop_material_library();
    pcw::Model model;
    model.materials = library.materials();
    for (const pcw::EquipmentPart& part : parts) {
        pcw::Mesh mesh = part.mesh;
        mesh.material_index = static_cast<std::uint32_t>(library.find(part.material));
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
    pcw::HelmetParams helmet_params;
    pcw::validate_helmet_params(helmet_params);
    expect_true(true, "default helmet parameters are valid");
    expect_true(throws_invalid([]() {
                    pcw::HelmetParams bad;
                    bad.width = 0.0f;
                    pcw::validate_helmet_params(bad);
                }),
                "invalid helmet width is rejected");
    expect_true(throws_invalid([]() {
                    pcw::HelmetParams bad;
                    bad.visor_width = 1.0f;
                    pcw::validate_helmet_params(bad);
                }),
                "invalid helmet visor width is rejected");

    const std::vector<pcw::EquipmentPart> helmet_parts = pcw::make_helmet_parts(helmet_params);
    const pcw::EquipmentPart* helmet_shell = find_part(helmet_parts, "helmet");
    expect_true(helmet_shell != nullptr && pcw::validate_mesh(helmet_shell->mesh).ok(), "helmet mesh validates");
    expect_true(find_part(helmet_parts, "helmet_ridge") != nullptr && find_part(helmet_parts, "helmet_trim") != nullptr,
                "helmet generation creates ridge and trim parts");
    expect_true(helmet_shell != nullptr && helmet_shell->material == "steel_blackened",
                "helmet shell uses an explicit blackened-steel material");

    pcw::ShieldParams shield_params;
    pcw::validate_shield_params(shield_params);
    expect_true(throws_invalid([]() {
                    pcw::ShieldParams bad;
                    bad.diameter = -0.2f;
                    pcw::validate_shield_params(bad);
                }),
                "invalid shield diameter is rejected");
    const std::vector<pcw::EquipmentPart> shield_parts = pcw::make_shield_parts(shield_params);
    const pcw::EquipmentPart* shield_face = find_part(shield_parts, "shield");
    const pcw::EquipmentPart* shield_rim = find_part(shield_parts, "shield_rim");
    const pcw::EquipmentPart* shield_boss = find_part(shield_parts, "shield_boss");
    expect_true(shield_face != nullptr && shield_rim != nullptr && shield_boss != nullptr &&
                    pcw::validate_mesh(shield_face->mesh).ok() && pcw::validate_mesh(shield_rim->mesh).ok() &&
                    pcw::validate_mesh(shield_boss->mesh).ok(),
                "shield face, rim, and boss validate");
    if (shield_rim != nullptr) {
        const pcw::Vec3 min = mesh_min(shield_rim->mesh);
        const pcw::Vec3 max = mesh_max(shield_rim->mesh);
        const float span_x = max.x - min.x;
        const float span_y = max.y - min.y;
        expect_true(std::fabs(span_x - shield_params.diameter) < 0.04f && std::fabs(span_y - shield_params.diameter) < 0.04f,
                    "shield diameter matches the requested size");
        expect_true(max.z - min.z > shield_params.depth * 0.3f, "shield keeps a usable depth");
        if (shield_face != nullptr) {
            const pcw::Vec3 face_min = mesh_min(shield_face->mesh);
            const pcw::Vec3 face_max = mesh_max(shield_face->mesh);
            expect_true(face_max.x - face_min.x > shield_params.diameter * 0.86f &&
                            face_max.y - face_min.y > shield_params.diameter * 0.86f,
                        "shield face covers a solid round body");
            expect_true(face_max.z - face_min.z > shield_params.depth * 0.45f, "shield body keeps substantial thickness");
        }
        const pcw::EquipmentPart* details = find_part(shield_parts, "shield_detail");
        if (details != nullptr) {
            const pcw::Vec3 detail_min = mesh_min(details->mesh);
            const pcw::Vec3 detail_max = mesh_max(details->mesh);
            expect_true(detail_max.z - detail_min.z < shield_params.diameter * 0.25f,
                        "shield details stay on the face instead of sticking through it");
        }
    } else {
        expect_true(false, "shield diameter matches the requested size");
        expect_true(false, "shield keeps a usable depth");
    }
    expect_true(shield_face != nullptr && shield_face->material == "steel_blackened" && shield_rim != nullptr &&
                    shield_rim->material == "gold_worn" && shield_boss != nullptr && shield_boss->material == "gold_worn",
                "shield components keep explicit material assignments");

    pcw::EmblemParams emblem_params;
    pcw::validate_emblem_params(emblem_params);
    expect_true(throws_invalid([]() {
                    pcw::EmblemParams bad;
                    bad.arm_width = 1.0f;
                    pcw::validate_emblem_params(bad);
                }),
                "invalid emblem arm width is rejected");
    const std::vector<pcw::EquipmentPart> emblem_parts = pcw::make_emblem_parts(emblem_params);
    expect_true(find_part(emblem_parts, "chest_emblem") != nullptr &&
                    find_part(emblem_parts, "chest_emblem_center") != nullptr &&
                    pcw::validate_mesh(find_part(emblem_parts, "chest_emblem")->mesh).ok(),
                "chest emblem generation validates");

    const pcw::Mesh sword = pcw::make_sword_mesh();
    expect_true(pcw::validate_mesh(sword).ok(), "refined combined sword mesh validates");
    const pcw::GripReference grip = pcw::make_sword_grip();
    expect_true(grip.local_position.x == 0.0f && grip.local_position.y == 0.0f && grip.local_axis.y == 1.0f,
                "sword grip origin and axis stay unchanged");
    const std::vector<pcw::EquipmentPart> sword_parts = pcw::make_refined_sword_parts();
    expect_true(find_part(sword_parts, "sword") != nullptr && find_part(sword_parts, "sword_grip") != nullptr &&
                    find_part(sword_parts, "sword_guard") != nullptr && find_part(sword_parts, "sword_pommel") != nullptr,
                "refined sword creates blade, grip, guard, and pommel parts");
    expect_true(find_part(sword_parts, "sword_grip")->material == "leather_dark" &&
                    find_part(sword_parts, "sword_guard")->material == "gold_worn",
                "refined sword uses explicit leather and gold materials");
    if (find_part(sword_parts, "sword") != nullptr) {
        const pcw::Mesh& blade = find_part(sword_parts, "sword")->mesh;
        float base_width = 0.0f;
        float tip_width = 0.0f;
        const pcw::Vec3 blade_min = mesh_min(blade);
        const pcw::Vec3 blade_max = mesh_max(blade);
        for (const pcw::Vertex& vertex : blade.vertices) {
            if (vertex.position.y < blade_min.y + 0.08f) {
                base_width = std::max(base_width, std::fabs(vertex.position.x));
            }
            if (vertex.position.y > blade_max.y - 0.08f) {
                tip_width = std::max(tip_width, std::fabs(vertex.position.x));
            }
        }
        expect_true(base_width > tip_width + 0.004f, "refined sword blade tapers toward the tip");
        expect_true(blade_max.y - blade_min.y > 0.60f && blade_max.y - blade_min.y < 0.90f,
                    "refined sword keeps one-handed blade proportions");
    }

    pcw::CharacterSpec warrior = pcw::make_modular_warrior_spec();
    const pcw::AssembledCharacter assembled_warrior = pcw::assemble_character(warrior);
    expect_true(find_mesh(assembled_warrior.skinned.model, "sword") != nullptr &&
                    assembled_warrior.skinned.model
                            .materials[find_mesh(assembled_warrior.skinned.model, "sword")->material_index]
                            .name == "metal",
                "modular warrior sword regression keeps the metal material");

    pcw::CharacterSpec equipped = pcw::make_modular_warrior_spec();
    equipped.equipment.push_back(pcw::make_helmet_item("head", pcw::helmet_params_from_humanoid(equipped.body)));
    equipped.equipment.push_back(pcw::make_shield_item("left_forearm"));
    equipped.equipment.push_back(pcw::make_emblem_item("chest_front"));
    const pcw::AssembledCharacter carried = pcw::assemble_character(equipped);
    expect_true(find_mesh(carried.skinned.model, "helmet") != nullptr &&
                    find_mesh(carried.skinned.model, "shield") != nullptr &&
                    find_mesh(carried.skinned.model, "chest_emblem") != nullptr,
                "helmet, shield, and emblem attach through the existing equipment path");
    expect_true(mesh_rigid_to_bone(carried, "helmet", "head") && mesh_rigid_to_bone(carried, "helmet_trim", "head"),
                "helmet attaches rigidly to the head bone");
    expect_true(mesh_rigid_to_bone(carried, "shield", "elbow_left") &&
                    mesh_rigid_to_bone(carried, "shield_rim", "elbow_left"),
                "shield attaches rigidly to the left forearm bone");
    expect_true(mesh_rigid_to_bone(carried, "chest_emblem", "chest"), "chest emblem attaches rigidly to the chest bone");

    const pcw::Mesh* shield_mesh = find_mesh(carried.skinned.model, "shield");
    const pcw::Vec3 elbow_left = pcw::bone_bind_position(
        carried.skinned.skeleton.bones[static_cast<std::size_t>(pcw::find_bone(carried.skinned.skeleton, "elbow_left"))]);
    bool shield_outside = shield_mesh != nullptr;
    if (shield_mesh != nullptr) {
        pcw::Vec3 centre{};
        for (const pcw::Vertex& vertex : shield_mesh->vertices) {
            centre = centre + vertex.position;
        }
        centre = centre * (1.0f / static_cast<float>(shield_mesh->vertices.size()));
        shield_outside = centre.x > elbow_left.x;
    }
    expect_true(shield_outside, "assembled shield sits outside the left elbow");

    const pcw::Mesh* helmet_mesh = find_mesh(carried.skinned.model, "helmet");
    const pcw::Vec3 head = pcw::bone_bind_position(
        carried.skinned.skeleton.bones[static_cast<std::size_t>(pcw::find_bone(carried.skinned.skeleton, "head"))]);
    bool helmet_encloses = helmet_mesh != nullptr;
    if (helmet_mesh != nullptr) {
        const pcw::Vec3 min = mesh_min(*helmet_mesh);
        const pcw::Vec3 max = mesh_max(*helmet_mesh);
        helmet_encloses = min.x < head.x && max.x > head.x && min.y < head.y && max.y > head.y && min.z < head.z &&
                          max.z > head.z;
    }
    expect_true(helmet_encloses, "assembled helmet encloses the head bone");

    const std::filesystem::path temp = std::filesystem::temp_directory_path();
    expect_true(export_valid(parts_model(helmet_parts), temp / "pcw_equipment_helmet.glb"),
                "helmet demonstration export is valid glTF");
    expect_true(export_valid(parts_model(shield_parts), temp / "pcw_equipment_shield.glb"),
                "shield demonstration export is valid glTF");
    expect_true(export_valid(parts_model(emblem_parts), temp / "pcw_equipment_emblem.glb"),
                "emblem demonstration export is valid glTF");
    expect_true(export_valid(parts_model(sword_parts), temp / "pcw_equipment_sword.glb"),
                "refined sword demonstration export is valid glTF");

    const std::filesystem::path assembled_path = temp / "pcw_warrior_equipment.glb";
    const pcw::ExportResult assembled_export = pcw::export_skinned_glb(carried.skinned, assembled_path.string());
    expect_true(assembled_export.ok, "assembled helmet and shield warrior exports");
    if (assembled_export.ok) {
        cgltf_options options{};
        cgltf_data* data = nullptr;
        const bool parsed = cgltf_parse_file(&options, assembled_path.string().c_str(), &data) == cgltf_result_success;
        expect_true(parsed, "assembled equipment export parses as glTF");
        if (parsed) {
            expect_true(cgltf_load_buffers(&options, data, assembled_path.string().c_str()) == cgltf_result_success &&
                            cgltf_validate(data) == cgltf_result_success,
                        "assembled equipment export passes cgltf_validate");
            cgltf_free(data);
        }
    }

    if (g_failures != 0) {
        std::cerr << g_failures << " equipment test(s) failed\n";
        return 1;
    }
    std::cout << "All equipment tests passed\n";
    return 0;
}
