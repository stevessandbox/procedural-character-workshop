#include "animation/animation.hpp"
#include "animation/humanoid_clips.hpp"
#include "character/assembly.hpp"
#include "character/mantle.hpp"
#include "character/materials.hpp"
#include "character/underlayers.hpp"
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

pcw::Model pieces_model(const std::string& name, const std::vector<pcw::ClothingPiece>& pieces) {
    const pcw::MaterialLibrary library = pcw::make_workshop_material_library();
    pcw::Model model;
    model.name = name;
    model.materials = library.materials();
    for (const pcw::ClothingPiece& piece : pieces) {
        pcw::Mesh mesh = piece.mesh;
        mesh.material_index = static_cast<std::uint32_t>(material_index(library, piece.material));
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

bool write_skinned(const pcw::AssembledCharacter& assembled, const std::filesystem::path& path) {
    const pcw::ExportResult exported = pcw::export_skinned_glb(assembled.skinned, path.string());
    if (!exported.ok) {
        std::cerr << "Export failed for " << path.string() << ": " << exported.error << '\n';
        return false;
    }
    std::cout << "Wrote " << path.string() << " (" << assembled.skinned.model.meshes.size() << " parts, "
              << assembled.skinned.skeleton.bones.size() << " bones)\n";
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    const std::filesystem::path output_dir =
        argc > 1 ? std::filesystem::path(argv[1]) : std::filesystem::path("assets/generated");
    std::filesystem::create_directories(output_dir);

    try {
        const pcw::CharacterSpec mantled = pcw::make_mantled_humanoid_spec();
        std::vector<pcw::ClothingPiece> garments = pcw::make_underlayers(mantled.body, mantled.underlayers);
        const std::vector<pcw::ClothingPiece> mantle = pcw::make_mantle(mantled.body, mantled.mantle);
        garments.insert(garments.end(), mantle.begin(), mantle.end());
        if (!write_static(pieces_model("mantle_underlayer_kit", garments), output_dir / "mantle_underlayer_kit.glb")) {
            return 1;
        }

        const pcw::AssembledCharacter armoured = pcw::assemble_character(mantled);
        if (!write_skinned(armoured, output_dir / "mantled_humanoid.glb")) {
            return 1;
        }

        const pcw::AssembledCharacter unarmoured = pcw::assemble_character(pcw::make_mantled_unarmoured_spec());
        if (!write_skinned(unarmoured, output_dir / "mantled_unarmoured.glb")) {
            return 1;
        }

        std::vector<pcw::AnimationClip> clips = pcw::make_humanoid_demo_clips(armoured.skinned.skeleton);
        clips.push_back(pcw::make_humanoid_bend_clip(armoured.skinned.skeleton));
        const std::filesystem::path animated_path = output_dir / "mantled_humanoid_animated.glb";
        const pcw::ExportResult animated = pcw::export_animated_glb(armoured.skinned, clips, animated_path.string());
        if (!animated.ok) {
            std::cerr << "Mantled animation export failed: " << animated.error << '\n';
            return 1;
        }
        std::cout << "Wrote " << animated_path.string() << " (" << clips.size() << " clips)\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Mantle generation failed: " << error.what() << '\n';
        return 1;
    }
}
