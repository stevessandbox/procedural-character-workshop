#include "animation/animation.hpp"
#include "animation/humanoid_clips.hpp"
#include "character/assembly.hpp"
#include "character/beard.hpp"
#include "character/hair.hpp"
#include "character/materials.hpp"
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
        const pcw::CharacterSpec haired = pcw::make_haired_humanoid_spec();
        std::vector<pcw::ClothingPiece> kit = pcw::make_hair(haired.body, haired.hair);
        const std::vector<pcw::ClothingPiece> beard = pcw::make_beard(haired.body, haired.beard);
        kit.insert(kit.end(), beard.begin(), beard.end());
        if (!write_static(pieces_model("head_detail_kit", kit), output_dir / "head_detail_kit.glb")) {
            return 1;
        }

        if (!write_skinned(pcw::assemble_character(haired), output_dir / "haired_humanoid.glb")) {
            return 1;
        }
        if (!write_skinned(pcw::assemble_character(pcw::make_hair_only_humanoid_spec()),
                           output_dir / "hair_only_humanoid.glb")) {
            return 1;
        }
        if (!write_skinned(pcw::assemble_character(pcw::make_beard_only_humanoid_spec()),
                           output_dir / "beard_only_humanoid.glb")) {
            return 1;
        }
        if (!write_skinned(pcw::assemble_character(pcw::make_helmeted_humanoid_spec()),
                           output_dir / "helmeted_humanoid.glb")) {
            return 1;
        }

        const pcw::AssembledCharacter assembled = pcw::assemble_character(haired);
        std::vector<pcw::AnimationClip> clips = pcw::make_humanoid_demo_clips(assembled.skinned.skeleton);
        clips.push_back(pcw::make_humanoid_bend_clip(assembled.skinned.skeleton));
        const std::filesystem::path animated_path = output_dir / "haired_humanoid_animated.glb";
        const pcw::ExportResult animated = pcw::export_animated_glb(assembled.skinned, clips, animated_path.string());
        if (!animated.ok) {
            std::cerr << "Haired animation export failed: " << animated.error << '\n';
            return 1;
        }
        std::cout << "Wrote " << animated_path.string() << " (" << clips.size() << " clips)\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Head generation failed: " << error.what() << '\n';
        return 1;
    }
}
