#include "animation/humanoid_clips.hpp"
#include "export/glb.hpp"
#include "geometry/validate.hpp"
#include "humanoid/deformable.hpp"
#include "humanoid/humanoid.hpp"
#include "humanoid/params.hpp"
#include "skeleton/humanoid_skeleton.hpp"
#include "skinning/humanoid_skin.hpp"

#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace {

bool write_static_humanoid(const pcw::HumanoidParams& params, const std::filesystem::path& path) {
    try {
        const pcw::Model model = pcw::make_humanoid(params);
        const pcw::ValidationReport report = pcw::validate_model(model);
        if (!report.ok()) {
            std::cerr << "Validation failed for " << path.string() << ": " << report.summary() << '\n';
            return false;
        }
        const pcw::ExportResult exported = pcw::export_glb(model, path.string());
        if (!exported.ok) {
            std::cerr << "Export failed for " << path.string() << ": " << exported.error << '\n';
            return false;
        }
        std::cout << "Wrote " << path.string() << " (height " << params.height << " m, "
                  << model.meshes.size() << " parts)\n";
        return true;
    } catch (const pcw::HumanoidError& error) {
        std::cerr << "Humanoid generation failed: " << error.what() << '\n';
        return false;
    }
}

bool write_skinned_humanoid(const pcw::HumanoidParams& params, const std::filesystem::path& path) {
    try {
        const pcw::SkinnedModel skinned = pcw::make_skinned_humanoid(params);
        const pcw::ExportResult exported = pcw::export_skinned_glb(skinned, path.string());
        if (!exported.ok) {
            std::cerr << "Skinned export failed for " << path.string() << ": " << exported.error << '\n';
            return false;
        }
        std::cout << "Wrote " << path.string() << " (height " << params.height << " m, "
                  << skinned.model.meshes.size() << " parts, " << skinned.skeleton.bones.size()
                  << " bones)\n";
        return true;
    } catch (const pcw::HumanoidError& error) {
        std::cerr << "Humanoid generation failed: " << error.what() << '\n';
        return false;
    } catch (const pcw::SkeletonError& error) {
        std::cerr << "Skeleton generation failed: " << error.what() << '\n';
        return false;
    }
}

pcw::HumanoidParams alternate_params() {
    pcw::HumanoidParams params;
    params.head_height = 0.26f;
    params.head_width = 0.20f;
    params.head_depth = 0.22f;
    params.neck_length = 0.10f;
    params.shoulder_width = 0.52f;
    params.chest_width = 0.42f;
    params.chest_depth = 0.26f;
    params.waist_width = 0.34f;
    params.waist_depth = 0.22f;
    params.torso_length = 0.56f;
    params.pelvis_width = 0.40f;
    params.pelvis_height = 0.22f;
    params.pelvis_depth = 0.24f;
    params.upper_arm_length = 0.34f;
    params.lower_arm_length = 0.30f;
    params.arm_radius = 0.055f;
    params.hand_length = 0.20f;
    params.hand_width = 0.10f;
    params.upper_leg_length = 0.52f;
    params.lower_leg_length = 0.48f;
    params.leg_radius = 0.085f;
    params.foot_length = 0.30f;
    params.foot_width = 0.12f;
    params.foot_height = 0.09f;
    params.arm_drop_degrees = 16.0f;
    params.height = pcw::humanoid_crown_height(params);
    return params;
}

}  // namespace

int main(int argc, char** argv) {
    const std::filesystem::path output_dir =
        argc > 1 ? std::filesystem::path(argv[1]) : std::filesystem::path("assets/generated");
    std::filesystem::create_directories(output_dir);

    const pcw::HumanoidParams defaults;
    const pcw::HumanoidParams alternate = alternate_params();
    const bool default_static = write_static_humanoid(defaults, output_dir / "humanoid.glb");
    const bool alternate_static = write_static_humanoid(alternate, output_dir / "humanoid_alternate.glb");
    const bool default_skinned = write_skinned_humanoid(defaults, output_dir / "humanoid_skinned.glb");
    const bool alternate_skinned =
        write_skinned_humanoid(alternate, output_dir / "humanoid_alternate_skinned.glb");

    bool animated_ok = false;
    try {
        const pcw::SkinnedModel skinned = pcw::make_skinned_humanoid(defaults);
        const std::vector<pcw::AnimationClip> clips = pcw::make_humanoid_demo_clips(skinned.skeleton);
        const pcw::ExportResult exported =
            pcw::export_animated_glb(skinned, clips, (output_dir / "humanoid_animated.glb").string());
        if (!exported.ok) {
            std::cerr << "Animated export failed: " << exported.error << '\n';
        } else {
            std::cout << "Wrote " << (output_dir / "humanoid_animated.glb").string() << " ("
                      << clips.size() << " clips)\n";
            animated_ok = true;
        }
    } catch (const std::exception& error) {
        std::cerr << "Animated humanoid generation failed: " << error.what() << '\n';
    }

    bool deformable_ok = false;
    try {
        const pcw::Model deformable = pcw::make_deformable_humanoid(defaults);
        const pcw::ExportResult static_export =
            pcw::export_glb(deformable, (output_dir / "humanoid_deformable.glb").string());
        const pcw::SkinnedModel skinned = pcw::make_skinned_deformable_humanoid(defaults);
        std::vector<pcw::AnimationClip> clips = pcw::make_humanoid_demo_clips(skinned.skeleton);
        clips.push_back(pcw::make_humanoid_bend_clip(skinned.skeleton));
        const pcw::ExportResult animated_export = pcw::export_animated_glb(
            skinned, clips, (output_dir / "humanoid_deformable_animated.glb").string());
        if (!static_export.ok) {
            std::cerr << "Deformable export failed: " << static_export.error << '\n';
        } else if (!animated_export.ok) {
            std::cerr << "Deformable animated export failed: " << animated_export.error << '\n';
        } else {
            std::cout << "Wrote " << (output_dir / "humanoid_deformable.glb").string() << " ("
                      << deformable.meshes.size() << " parts)\n";
            std::cout << "Wrote " << (output_dir / "humanoid_deformable_animated.glb").string() << " ("
                      << clips.size() << " clips)\n";
            deformable_ok = true;
        }
    } catch (const std::exception& error) {
        std::cerr << "Deformable humanoid generation failed: " << error.what() << '\n';
    }

    return default_static && alternate_static && default_skinned && alternate_skinned && animated_ok &&
                   deformable_ok
               ? 0
               : 1;
}
