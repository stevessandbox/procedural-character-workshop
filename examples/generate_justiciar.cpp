#include "animation/animation.hpp"
#include "animation/humanoid_clips.hpp"
#include "character/assembly.hpp"
#include "character/grip.hpp"
#include "character/grips.hpp"
#include "character/justiciar.hpp"
#include "export/glb.hpp"
#include "skinning/skinning.hpp"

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

bool write_armed(const pcw::AssembledCharacter& assembled, const std::filesystem::path& path) {
    const pcw::Pose bind = pcw::make_bind_pose(assembled.skinned.skeleton);
    const pcw::WeaponGripDefinition grip = pcw::make_one_handed_sword_grip_definition();
    pcw::GripSolveRequest request;
    request.attachment = "right_hand";
    request.grip = grip.primary;
    request.target = {-0.28f, 1.22f, 0.26f};
    request.weapon_axis = {0.0f, 0.18f, 1.0f};
    request.improve_contact = true;
    const pcw::GripSolveResult hold = pcw::solve_weapon_grip(assembled, bind, request);
    std::cout << "armed_reached=" << (hold.reached ? "true" : "false") << " grip=(" << hold.grip_world.x << ", "
              << hold.grip_world.y << ", " << hold.grip_world.z << ")\n";

    const pcw::Model posed =
        pcw::deform_skinned_model(assembled.skinned, pcw::pose_global_matrices(assembled.skinned.skeleton, hold.pose));
    const pcw::ExportResult exported = pcw::export_glb(posed, path.string());
    if (!exported.ok) {
        std::cerr << "Armed export failed for " << path.string() << ": " << exported.error << '\n';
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
        if (!write_armed(unhelmeted, output_dir / "justiciar_armed.glb")) {
            return 1;
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Justiciar generation failed: " << error.what() << '\n';
        return 1;
    }
}
