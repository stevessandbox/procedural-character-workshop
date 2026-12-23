#include "character/assembly.hpp"
#include "character/import_mesh.hpp"
#include "character/justiciar.hpp"
#include "character/materials.hpp"
#include "export/glb.hpp"
#include "geometry/primitives.hpp"
#include "geometry/validate.hpp"
#include "skeleton/skeleton.hpp"
#include "skinning/skinning.hpp"

#include <cgltf.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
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
    bool loaded = false;
    std::vector<pcw::ImportedMesh> authored;
    try {
        authored = pcw::load_glb_meshes("assets/authored/justiciar_breastplate.glb");
        loaded = true;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
    }
    expect_true(loaded && authored.size() == 2, "authored breastplate GLB loads two named meshes");
    const pcw::ImportedMesh* plate = nullptr;
    const pcw::ImportedMesh* trim = nullptr;
    for (const pcw::ImportedMesh& mesh : authored) {
        if (mesh.mesh.name == "breastplate") {
            plate = &mesh;
        }
        if (mesh.mesh.name == "breastplate_trim") {
            trim = &mesh;
        }
    }
    expect_true(plate != nullptr && trim != nullptr, "imported asset keeps breastplate and breastplate_trim names");
    if (plate != nullptr) {
        expect_true(pcw::validate_mesh(plate->mesh).ok(), "imported breastplate geometry and normals validate");
        expect_true(!plate->mesh.vertices.empty() && plate->mesh.vertices.front().normal.z != 0.0f,
                    "imported breastplate preserves normals");
        expect_true(plate->mesh.vertices.front().uv.x >= 0.0f, "imported breastplate preserves UVs");
        const pcw::Vec3 lo = mesh_min(plate->mesh);
        const pcw::Vec3 hi = mesh_max(plate->mesh);
        expect_true(hi.x - lo.x > 0.40f && hi.y - lo.y > 0.38f && hi.z > 0.27f,
                    "imported breastplate keeps metre-scale bind-pose coordinates");
        expect_true(plate->material_name == "steel_blackened", "imported breastplate keeps its authored material name");
    } else {
        expect_true(false, "imported breastplate geometry and normals validate");
        expect_true(false, "imported breastplate preserves normals");
        expect_true(false, "imported breastplate preserves UVs");
        expect_true(false, "imported breastplate keeps metre-scale bind-pose coordinates");
        expect_true(false, "imported breastplate keeps its authored material name");
    }
    if (trim != nullptr) {
        expect_true(trim->material_name == "gold_worn", "imported breastplate trim keeps its authored material name");
    } else {
        expect_true(false, "imported breastplate trim keeps its authored material name");
    }

    bool missing_threw = false;
    try {
        pcw::load_glb_meshes("assets/authored/missing_breastplate.glb");
    } catch (const std::exception&) {
        missing_threw = true;
    }
    expect_true(missing_threw, "missing imported assets fail with a clear error");

    const std::filesystem::path invalid_path = std::filesystem::temp_directory_path() / "pcw_invalid_import.glb";
    {
        std::ofstream invalid(invalid_path, std::ios::binary);
        invalid << "not a glb";
    }
    bool invalid_threw = false;
    try {
        pcw::load_glb_meshes(invalid_path.string());
    } catch (const std::exception&) {
        invalid_threw = true;
    }
    expect_true(invalid_threw, "invalid imported assets fail with a clear error");

    pcw::Model cube_model;
    cube_model.name = "import_roundtrip";
    cube_model.materials.push_back(pcw::make_surface_material("steel_blackened", {0.12f, 0.12f, 0.13f}, 0.78f, 0.54f));
    pcw::CubeParams cube;
    cube.size = {0.10f, 0.20f, 0.30f};
    cube.name = "roundtrip_cube";
    cube_model.meshes.push_back(pcw::make_cube(cube));
    const std::filesystem::path cube_path = std::filesystem::temp_directory_path() / "pcw_import_roundtrip.glb";
    expect_true(pcw::export_glb(cube_model, cube_path.string()).ok, "roundtrip cube exports");
    const std::vector<pcw::ImportedMesh> roundtrip = pcw::load_glb_meshes(cube_path.string());
    expect_true(roundtrip.size() == 1 && roundtrip.front().mesh.vertices.size() == cube_model.meshes.front().vertices.size(),
                "GLB import preserves exported vertex counts");
    if (!roundtrip.empty()) {
        const pcw::Vec3 lo = mesh_min(roundtrip.front().mesh);
        const pcw::Vec3 hi = mesh_max(roundtrip.front().mesh);
        expect_true(std::fabs((hi.x - lo.x) - 0.10f) < 1.0e-4f && std::fabs((hi.y - lo.y) - 0.20f) < 1.0e-4f &&
                        std::fabs((hi.z - lo.z) - 0.30f) < 1.0e-4f,
                    "GLB import preserves coordinate scale");
    } else {
        expect_true(false, "GLB import preserves coordinate scale");
    }

    pcw::CharacterSpec placed = pcw::make_default_character_spec();
    placed.imported_assets.push_back(pcw::ImportedAssetRef{});
    placed.imported_assets.back().path = cube_path.string();
    placed.imported_assets.back().material = "steel_blackened";
    placed.imported_assets.back().bone = "chest";
    placed.imported_assets.back().translation = {0.20f, 0.0f, 0.0f};
    placed.imported_assets.back().uniform_scale = 2.0f;
    const pcw::AssembledCharacter placed_character = pcw::assemble_character(placed);
    const pcw::Mesh* placed_cube = find_mesh(placed_character.skinned.model, "roundtrip_cube");
    expect_true(placed_cube != nullptr, "imported meshes can be added through the reusable asset reference");
    if (placed_cube != nullptr) {
        const pcw::Vec3 lo = mesh_min(*placed_cube);
        const pcw::Vec3 hi = mesh_max(*placed_cube);
        expect_true(std::fabs((hi.x - lo.x) - 0.20f) < 1.0e-4f && lo.x > 0.0f,
                    "imported mesh scale and translation are applied");
        expect_true(std::string(mesh_material(placed_character.skinned.model, "roundtrip_cube")) == "steel_blackened",
                    "imported meshes receive the requested material");
        expect_true(mesh_rigid_to_bone(placed_character, "roundtrip_cube", "chest"),
                    "imported meshes bind rigidly to the requested bone");
    } else {
        expect_true(false, "imported mesh scale and translation are applied");
        expect_true(false, "imported meshes receive the requested material");
        expect_true(false, "imported meshes bind rigidly to the requested bone");
    }

    const pcw::AssembledCharacter hybrid = pcw::assemble_character(pcw::make_solace_justiciar_spec());
    expect_true(find_mesh(hybrid.skinned.model, "breastplate") != nullptr &&
                    find_mesh(hybrid.skinned.model, "breastplate_trim") != nullptr,
                "hybrid Justiciar uses the imported breastplate meshes");
    expect_true(mesh_rigid_to_bone(hybrid, "breastplate", "chest") &&
                    mesh_rigid_to_bone(hybrid, "breastplate_trim", "chest"),
                "imported Justiciar breastplate binds rigidly to the chest bone");
    expect_true(std::string(mesh_material(hybrid.skinned.model, "breastplate")) == "steel_blackened" &&
                    std::string(mesh_material(hybrid.skinned.model, "breastplate_trim")) == "gold_worn",
                "imported Justiciar breastplate maps authored materials onto the workshop library");
    const pcw::Mesh* hybrid_plate = find_mesh(hybrid.skinned.model, "breastplate");
    const pcw::Mesh* emblem = find_mesh(hybrid.skinned.model, "chest_emblem");
    if (hybrid_plate != nullptr && emblem != nullptr) {
        float plate_front = mesh_max(*hybrid_plate).z;
        float emblem_front = mesh_max(*emblem).z;
        float emblem_back = mesh_min(*emblem).z;
        expect_true(emblem_back > plate_front - 0.02f && emblem_front > plate_front,
                    "chest emblem remains seated on the imported breastplate");
    } else {
        expect_true(false, "chest emblem remains seated on the imported breastplate");
    }
    const std::filesystem::path hybrid_path = std::filesystem::temp_directory_path() / "pcw_hybrid_justiciar.glb";
    expect_true(export_skinned_valid(hybrid.skinned, hybrid_path), "hybrid Justiciar exports a valid skinned GLB");

    const pcw::AssembledCharacter procedural = pcw::assemble_character(pcw::make_solace_justiciar_procedural_spec());
    expect_true(find_mesh(procedural.skinned.model, "breastplate") != nullptr &&
                    procedural.spec.imported_assets.empty() && procedural.spec.plate_armour.breastplate,
                "procedural Justiciar breastplate generator remains available");
    expect_true(mesh_rigid_to_bone(procedural, "breastplate", "chest"),
                "procedural breastplate still binds rigidly to the chest bone");

    const pcw::AssembledCharacter warrior = pcw::assemble_character(pcw::make_modular_warrior_spec());
    expect_true(find_mesh(warrior.skinned.model, "tunic") != nullptr &&
                    find_mesh(warrior.skinned.model, "breastplate") == nullptr,
                "modular warrior remains unchanged by the import path");

    pcw::CharacterSpec replacement = pcw::make_solace_justiciar_procedural_spec();
    replacement.plate_armour.breastplate = false;
    replacement.imported_assets.push_back(pcw::ImportedAssetRef{});
    replacement.imported_assets.back().path = "assets/authored/justiciar_breastplate.glb";
    replacement.imported_assets.back().bone = "chest";
    const pcw::AssembledCharacter replaced = pcw::assemble_character(replacement);
    expect_true(find_mesh(replaced.skinned.model, "breastplate") != nullptr &&
                    mesh_max(*find_mesh(replaced.skinned.model, "breastplate")).z > 0.27f,
                "imported breastplate can replace the procedural plate without changing assembly code");

    if (g_failures != 0) {
        std::cerr << g_failures << " test(s) failed\n";
        return 1;
    }
    std::cout << "All import tests passed\n";
    return 0;
}
