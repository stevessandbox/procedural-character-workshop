#include "character/assembly.hpp"
#include "character/emblem.hpp"
#include "character/equipment.hpp"
#include "character/helmet.hpp"
#include "character/materials.hpp"
#include "character/shield.hpp"
#include "export/glb.hpp"
#include "geometry/validate.hpp"

#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace {

int material_index(const pcw::MaterialLibrary& library, const std::string& name) {
    const int index = library.find(name);
    if (index < 0) {
        throw std::runtime_error("missing material '" + name + "'");
    }
    return index;
}

pcw::Model parts_model(const std::string& name, const std::vector<pcw::EquipmentPart>& parts) {
    const pcw::MaterialLibrary library = pcw::make_workshop_material_library();
    pcw::Model model;
    model.name = name;
    model.materials = library.materials();
    for (const pcw::EquipmentPart& part : parts) {
        pcw::Mesh mesh = part.mesh;
        mesh.name = part.name;
        mesh.material_index = static_cast<std::uint32_t>(material_index(library, part.material));
        model.meshes.push_back(std::move(mesh));
    }
    return model;
}

bool write_static(const pcw::Model& model, const std::filesystem::path& path) {
    const pcw::ValidationReport report = pcw::validate_model(model);
    if (!report.ok()) {
        std::cerr << "Validation failed for " << model.name << ": " << report.summary() << '\n';
        return false;
    }
    const pcw::ExportResult exported = pcw::export_glb(model, path.string());
    if (!exported.ok) {
        std::cerr << "Export failed for " << path.string() << ": " << exported.error << '\n';
        return false;
    }
    std::cout << "Wrote " << path.string() << '\n';
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    const std::filesystem::path output_dir =
        argc > 1 ? std::filesystem::path(argv[1]) : std::filesystem::path("assets/generated");
    std::filesystem::create_directories(output_dir);

    try {
        bool ok = true;
        ok = write_static(parts_model("equipment_helmet", pcw::make_helmet_parts()), output_dir / "equipment_helmet.glb") &&
             ok;
        ok = write_static(parts_model("equipment_shield", pcw::make_shield_parts()), output_dir / "equipment_shield.glb") &&
             ok;
        ok = write_static(parts_model("equipment_emblem", pcw::make_emblem_parts()), output_dir / "equipment_emblem.glb") &&
             ok;
        ok = write_static(parts_model("equipment_sword", pcw::make_refined_sword_parts()),
                          output_dir / "equipment_sword.glb") &&
             ok;

        pcw::CharacterSpec demo = pcw::make_modular_warrior_spec();
        demo.name = "modular_warrior_equipment";
        demo.equipment.push_back(pcw::make_helmet_item("head", pcw::helmet_params_from_humanoid(demo.body)));
        demo.equipment.push_back(pcw::make_shield_item("left_forearm"));
        const pcw::AssembledCharacter assembled = pcw::assemble_character(demo);
        const std::filesystem::path assembled_path = output_dir / "modular_warrior_equipment.glb";
        const pcw::ExportResult exported = pcw::export_skinned_glb(assembled.skinned, assembled_path.string());
        if (!exported.ok) {
            std::cerr << "Character export failed: " << exported.error << '\n';
            return 1;
        }
        std::cout << "Wrote " << assembled_path.string() << " (" << assembled.skinned.model.meshes.size() << " parts, "
                  << assembled.skinned.skeleton.bones.size() << " bones)\n";
        return ok ? 0 : 1;
    } catch (const std::exception& error) {
        std::cerr << "Equipment generation failed: " << error.what() << '\n';
        return 1;
    }
}
