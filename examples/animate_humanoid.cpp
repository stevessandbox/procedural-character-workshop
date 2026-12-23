#include "animation/animation.hpp"
#include "animation/humanoid_clips.hpp"
#include "export/glb.hpp"
#include "skeleton/humanoid_skeleton.hpp"
#include "skinning/humanoid_skin.hpp"
#include "skinning/skinning.hpp"

#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace {

void print_pose(const char* label, const pcw::Skeleton& skeleton, const pcw::Pose& pose) {
    const std::vector<pcw::Mat4> globals = pcw::pose_global_matrices(skeleton, pose);
    const int head = pcw::find_bone(skeleton, "head");
    const int hand = pcw::find_bone(skeleton, "hand_right");
    const int foot = pcw::find_bone(skeleton, "foot_left");
    std::cout << label << " head=(" << globals[static_cast<std::size_t>(head)].m[12] << ", "
              << globals[static_cast<std::size_t>(head)].m[13] << ", "
              << globals[static_cast<std::size_t>(head)].m[14] << ") hand_right=("
              << globals[static_cast<std::size_t>(hand)].m[12] << ", "
              << globals[static_cast<std::size_t>(hand)].m[13] << ", "
              << globals[static_cast<std::size_t>(hand)].m[14] << ") foot_left=("
              << globals[static_cast<std::size_t>(foot)].m[12] << ", "
              << globals[static_cast<std::size_t>(foot)].m[13] << ", "
              << globals[static_cast<std::size_t>(foot)].m[14] << ")\n";
}

const pcw::Mesh* find_mesh(const pcw::Model& model, const char* name) {
    for (const pcw::Mesh& mesh : model.meshes) {
        if (mesh.name == name) {
            return &mesh;
        }
    }
    return nullptr;
}

}  // namespace

int main(int argc, char** argv) {
    const std::filesystem::path output_dir =
        argc > 1 ? std::filesystem::path(argv[1]) : std::filesystem::path("assets/generated");
    std::filesystem::create_directories(output_dir);

    try {
        const pcw::SkinnedModel humanoid = pcw::make_skinned_humanoid();
        const std::vector<pcw::AnimationClip> clips = pcw::make_humanoid_demo_clips(humanoid.skeleton);
        const std::filesystem::path path = output_dir / "humanoid_animated.glb";
        const pcw::ExportResult exported = pcw::export_animated_glb(humanoid, clips, path.string());
        if (!exported.ok) {
            std::cerr << "Animated export failed: " << exported.error << '\n';
            return 1;
        }
        std::cout << "Wrote " << path.string() << " with " << clips.size() << " clips\n";

        pcw::AnimationPlayer player;
        player.set_skeleton(humanoid.skeleton);
        for (const pcw::AnimationClip& clip : clips) {
            player.set_clip(clip);
            player.set_settings({clip.looping, 1.0f});
            player.play();
            player.update(clip.duration * 0.5f);
            print_pose(clip.name.c_str(), humanoid.skeleton, player.pose());
            if (clip.looping) {
                player.update(clip.duration);
                std::cout << clip.name << " loop time " << player.time() << '\n';
            } else {
                player.update(clip.duration);
                std::cout << clip.name << " completed=" << (player.completed() ? "yes" : "no") << '\n';
            }
        }

        const pcw::Pose idle = pcw::evaluate_clip(clips[0], humanoid.skeleton, 1.0f);
        const pcw::Pose walk = pcw::evaluate_clip(clips[1], humanoid.skeleton, 0.25f);
        print_pose("crossfade", humanoid.skeleton, pcw::blend_poses(idle, walk, 0.5f));

        player.stop();
        print_pose("bind", humanoid.skeleton, player.pose());

        const pcw::SkinnedModel deformable = pcw::make_skinned_deformable_humanoid();
        std::vector<pcw::AnimationClip> deformable_clips = pcw::make_humanoid_demo_clips(deformable.skeleton);
        deformable_clips.push_back(pcw::make_humanoid_bend_clip(deformable.skeleton));
        const std::filesystem::path deformable_path = output_dir / "humanoid_deformable_animated.glb";
        const pcw::ExportResult deformable_export =
            pcw::export_animated_glb(deformable, deformable_clips, deformable_path.string());
        if (!deformable_export.ok) {
            std::cerr << "Deformable animated export failed: " << deformable_export.error << '\n';
            return 1;
        }
        std::cout << "Wrote " << deformable_path.string() << " with " << deformable_clips.size() << " clips\n";

        const pcw::AnimationClip& bend = deformable_clips.back();
        const pcw::Pose bend_pose = pcw::evaluate_clip(bend, deformable.skeleton, 0.8f);
        const pcw::Model bent =
            pcw::deform_skinned_model(deformable, pcw::pose_global_matrices(deformable.skeleton, bend_pose));
        const pcw::Mesh* bind_arm = find_mesh(deformable.model, "arm_left");
        const pcw::Mesh* bent_arm = find_mesh(bent, "arm_left");
        if (bind_arm != nullptr && bent_arm != nullptr && !bind_arm->vertices.empty()) {
            const pcw::Vec3 bind_tip = bind_arm->vertices.front().position;
            const pcw::Vec3 bent_tip = bent_arm->vertices.front().position;
            std::cout << "bend arm_left sample bind=(" << bind_tip.x << ", " << bind_tip.y << ", " << bind_tip.z
                      << ") posed=(" << bent_tip.x << ", " << bent_tip.y << ", " << bent_tip.z << ")\n";
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Animation demonstration failed: " << error.what() << '\n';
        return 1;
    }
}
