#include "character/assembly.hpp"
#include "export/glb.hpp"

#include <exception>
#include <filesystem>
#include <iostream>

int main(int argc, char** argv) {
    const std::filesystem::path output_dir =
        argc > 1 ? std::filesystem::path(argv[1]) : std::filesystem::path("assets/generated");
    std::filesystem::create_directories(output_dir);

    try {
        const pcw::AssembledCharacter warrior = pcw::assemble_character(pcw::make_modular_warrior_spec());
        const std::filesystem::path path = output_dir / "modular_warrior.glb";
        const pcw::ExportResult exported = pcw::export_skinned_glb(warrior.skinned, path.string());
        if (!exported.ok) {
            std::cerr << "Character export failed: " << exported.error << '\n';
            return 1;
        }
        std::cout << "Wrote " << path.string() << " (" << warrior.skinned.model.meshes.size() << " parts, "
                  << warrior.skinned.skeleton.bones.size() << " bones)\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Character generation failed: " << error.what() << '\n';
        return 1;
    }
}
