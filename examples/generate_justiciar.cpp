#include "animation/animation.hpp"
#include "animation/humanoid_clips.hpp"
#include "character/assembly.hpp"
#include "character/grip.hpp"
#include "character/grips.hpp"
#include "character/import_mesh.hpp"
#include "character/justiciar.hpp"
#include "character/materials.hpp"
#include "character/plate_armour.hpp"
#include "export/glb.hpp"
#include "skinning/skinning.hpp"

#include <cmath>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace {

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

bool write_animated(const pcw::AssembledCharacter& assembled, const std::filesystem::path& path) {
    std::vector<pcw::AnimationClip> clips = pcw::make_humanoid_demo_clips(assembled.skinned.skeleton);
    clips.push_back(pcw::make_humanoid_bend_clip(assembled.skinned.skeleton));
    const pcw::ExportResult animated = pcw::export_animated_glb(assembled.skinned, clips, path.string());
    if (!animated.ok) {
        std::cerr << "Animation export failed for " << path.string() << ": " << animated.error << '\n';
        return false;
    }
    std::cout << "Wrote " << path.string() << " (" << clips.size() << " clips)\n";
    return true;
}

pcw::AnimationClip make_armed_hold_clip(const pcw::Skeleton& skeleton, const pcw::Pose& pose) {
    pcw::AnimationClip clip;
    clip.name = "armed";
    clip.duration = 1.0f;
    clip.looping = true;
    const pcw::Pose bind = pcw::make_bind_pose(skeleton);
    for (std::size_t i = 0; i < skeleton.bones.size(); ++i) {
        const pcw::Transform& local = pose.local[i];
        const pcw::Transform& rest = bind.local[i];
        const bool moved = pcw::length(local.translation - rest.translation) > 1.0e-6f ||
                           std::fabs(local.rotation.x - rest.rotation.x) > 1.0e-6f ||
                           std::fabs(local.rotation.y - rest.rotation.y) > 1.0e-6f ||
                           std::fabs(local.rotation.z - rest.rotation.z) > 1.0e-6f ||
                           std::fabs(local.rotation.w - rest.rotation.w) > 1.0e-6f;
        if (!moved) {
            continue;
        }
        pcw::AnimationChannel rotation;
        rotation.bone_index = static_cast<int>(i);
        rotation.path = pcw::ChannelPath::Rotation;
        rotation.rotation_keys = {{0.0f, local.rotation}, {1.0f, local.rotation}};
        clip.channels.push_back(rotation);
        if (pcw::length(local.translation - rest.translation) > 1.0e-6f) {
            pcw::AnimationChannel translation;
            translation.bone_index = static_cast<int>(i);
            translation.path = pcw::ChannelPath::Translation;
            translation.vec3_keys = {{0.0f, local.translation}, {1.0f, local.translation}};
            clip.channels.push_back(translation);
        }
    }
    return clip;
}

bool write_armed(const pcw::AssembledCharacter& assembled, const std::filesystem::path& path) {
    const pcw::Pose armed = pcw::make_solace_justiciar_armed_pose(assembled);
    const pcw::AnimationClip hold = make_armed_hold_clip(assembled.skinned.skeleton, armed);
    const pcw::ExportResult exported = pcw::export_animated_glb(assembled.skinned, {hold}, path.string());
    if (!exported.ok) {
        std::cerr << "Armed export failed for " << path.string() << ": " << exported.error << '\n';
        return false;
    }
    std::cout << "Wrote " << path.string() << " (armed presentation clip)\n";
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    const std::filesystem::path output_dir =
        argc > 1 ? std::filesystem::path(argv[1]) : std::filesystem::path("assets/generated");
    std::filesystem::create_directories(output_dir);

    try {
        const pcw::AssembledCharacter procedural = pcw::assemble_character(pcw::make_solace_justiciar_procedural_spec());
        if (!write_skinned(procedural, output_dir / "justiciar_procedural.glb")) {
            return 1;
        }

        pcw::Model procedural_plate;
        procedural_plate.name = "breastplate_procedural";
        procedural_plate.materials = pcw::make_workshop_material_library().materials();
        for (const pcw::Mesh& mesh : procedural.skinned.model.meshes) {
            if (mesh.name == "breastplate" || mesh.name == "breastplate_trim") {
                procedural_plate.meshes.push_back(mesh);
            }
        }
        const pcw::ExportResult procedural_plate_export =
            pcw::export_glb(procedural_plate, (output_dir / "breastplate_procedural.glb").string());
        if (!procedural_plate_export.ok) {
            std::cerr << "Procedural breastplate export failed: " << procedural_plate_export.error << '\n';
            return 1;
        }
        std::cout << "Wrote " << (output_dir / "breastplate_procedural.glb").string() << '\n';

        pcw::Model authored_plate;
        authored_plate.name = "breastplate_authored";
        authored_plate.materials = pcw::make_workshop_material_library().materials();
        const pcw::MaterialLibrary authored_materials = pcw::make_workshop_material_library();
        for (const pcw::ImportedMesh& imported : pcw::load_glb_meshes("assets/authored/justiciar_breastplate.glb")) {
            pcw::Mesh mesh = imported.mesh;
            const int material = authored_materials.find(
                imported.material_name.empty() ? "steel_blackened" : imported.material_name);
            mesh.material_index = static_cast<std::uint32_t>(material < 0 ? 0 : material);
            authored_plate.meshes.push_back(std::move(mesh));
        }
        const pcw::ExportResult authored_plate_export =
            pcw::export_glb(authored_plate, (output_dir / "breastplate_authored.glb").string());
        if (!authored_plate_export.ok) {
            std::cerr << "Authored breastplate export failed: " << authored_plate_export.error << '\n';
            return 1;
        }
        std::cout << "Wrote " << (output_dir / "breastplate_authored.glb").string() << '\n';

        const pcw::AssembledCharacter unhelmeted = pcw::assemble_character(pcw::make_solace_justiciar_spec());
        if (!write_skinned(unhelmeted, output_dir / "justiciar_unhelmeted.glb")) {
            return 1;
        }
        if (!write_animated(unhelmeted, output_dir / "justiciar_unhelmeted_animated.glb")) {
            return 1;
        }

        const pcw::AssembledCharacter helmeted = pcw::assemble_character(pcw::make_solace_justiciar_helmeted_spec());
        if (!write_skinned(helmeted, output_dir / "justiciar_helmeted.glb")) {
            return 1;
        }
        if (!write_animated(helmeted, output_dir / "justiciar_helmeted_animated.glb")) {
            return 1;
        }
        if (!write_armed(unhelmeted, output_dir / "justiciar_unhelmeted_armed.glb")) {
            return 1;
        }
        if (!write_armed(unhelmeted, output_dir / "justiciar_armed.glb")) {
            return 1;
        }
        if (!write_armed(helmeted, output_dir / "justiciar_helmeted_armed.glb")) {
            return 1;
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Justiciar generation failed: " << error.what() << '\n';
        return 1;
    }
}
