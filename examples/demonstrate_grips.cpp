#include "animation/animation.hpp"
#include "character/assembly.hpp"
#include "character/equipment.hpp"
#include "character/grip.hpp"
#include "character/grips.hpp"
#include "export/glb.hpp"
#include "skinning/skinning.hpp"

#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace {

pcw::AnimationClip clip_from_poses(const std::string& name, const pcw::Skeleton& skeleton,
                                  const std::vector<pcw::Pose>& poses, float duration) {
    pcw::AnimationClip clip;
    clip.name = name;
    clip.duration = duration;
    clip.looping = false;
    for (std::size_t bone = 0; bone < skeleton.bones.size(); ++bone) {
        pcw::AnimationChannel rotation;
        rotation.bone_index = static_cast<int>(bone);
        rotation.path = pcw::ChannelPath::Rotation;
        for (std::size_t i = 0; i < poses.size(); ++i) {
            const float time =
                poses.size() == 1 ? 0.0f : duration * static_cast<float>(i) / static_cast<float>(poses.size() - 1);
            rotation.rotation_keys.push_back({time, poses[i].local[bone].rotation});
        }
        clip.channels.push_back(rotation);
    }
    return clip;
}

void print_joint(const char* label, pcw::Vec3 point) {
    std::cout << label << "=(" << point.x << ", " << point.y << ", " << point.z << ")\n";
}

pcw::CharacterSpec two_handed_warrior_spec() {
    pcw::CharacterSpec spec = pcw::make_modular_warrior_spec();
    spec.equipment.clear();
    spec.equipment.push_back(pcw::make_sword_item("right_hand", pcw::make_two_handed_sword_params()));
    return spec;
}

bool write_posed(const pcw::AssembledCharacter& character, const pcw::Pose& pose, const std::filesystem::path& path) {
    const pcw::Model posed =
        pcw::deform_skinned_model(character.skinned, pcw::pose_global_matrices(character.skinned.skeleton, pose));
    const pcw::ExportResult exported = pcw::export_glb(posed, path.string());
    if (!exported.ok) {
        std::cerr << "Posed export failed for " << path.string() << ": " << exported.error << '\n';
        return false;
    }
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    const std::filesystem::path output_dir =
        argc > 1 ? std::filesystem::path(argv[1]) : std::filesystem::path("assets/generated");
    std::filesystem::create_directories(output_dir);

    try {
        const pcw::AssembledCharacter warrior = pcw::assemble_character(pcw::make_modular_warrior_spec());
        const pcw::Pose bind = pcw::make_bind_pose(warrior.skinned.skeleton);
        const pcw::WeaponGripDefinition one_handed = pcw::make_one_handed_sword_grip_definition();

        pcw::GripSolveRequest existing;
        existing.attachment = "right_hand";
        existing.grip = one_handed.primary;
        existing.target = {-0.26f, 1.16f, 0.24f};
        existing.weapon_axis = {0.0f, 0.20f, 1.0f};
        existing.improve_contact = false;
        const pcw::GripSolveResult existing_hold = pcw::solve_weapon_grip(warrior, bind, existing);
        print_joint("existing_grip", existing_hold.grip_world);

        pcw::GripSolveRequest improved = existing;
        improved.improve_contact = true;
        improved.contact = one_handed.contact;
        const pcw::GripSolveResult improved_hold = pcw::solve_weapon_grip(warrior, bind, improved);
        print_joint("improved_grip", improved_hold.grip_world);

        const pcw::AssembledCharacter two_hand = pcw::assemble_character(two_handed_warrior_spec());
        pcw::TwoHandedGripRequest two;
        two.grip = pcw::make_two_handed_sword_grip_definition();
        two.primary_target = {-0.14f, 1.18f, 0.26f};
        two.weapon_axis = {0.08f, 0.45f, 0.90f};
        const pcw::TwoHandedGripResult two_hold =
            pcw::solve_two_handed_grip(two_hand, pcw::make_bind_pose(two_hand.skinned.skeleton), two);
        print_joint("two_handed_primary", two_hold.primary_grip_world);
        print_joint("two_handed_secondary", two_hold.secondary_grip_world);

        std::vector<pcw::Pose> one_handed_move;
        std::vector<pcw::Pose> two_handed_move;
        for (int i = 0; i < 5; ++i) {
            const float t = static_cast<float>(i) / 4.0f;
            pcw::GripSolveRequest moving = improved;
            moving.target = {-0.26f + 0.10f * t, 1.16f + 0.08f * t, 0.24f - 0.06f * t};
            one_handed_move.push_back(pcw::solve_weapon_grip(warrior, bind, moving).pose);

            pcw::TwoHandedGripRequest moving_two = two;
            moving_two.primary_target = {-0.14f + 0.08f * t, 1.18f + 0.06f * t, 0.26f - 0.05f * t};
            const pcw::TwoHandedGripResult sample = pcw::solve_two_handed_grip(
                two_hand, pcw::make_bind_pose(two_hand.skinned.skeleton), moving_two);
            two_handed_move.push_back(sample.pose);
            print_joint("two_handed_move", sample.primary_grip_world);
        }

        if (!write_posed(warrior, existing_hold.pose, output_dir / "modular_warrior_grip_existing.glb") ||
            !write_posed(warrior, improved_hold.pose, output_dir / "modular_warrior_grip.glb")) {
            return 1;
        }

        // Two-handed holds move both shoulders. Export them as skinned clips so
        // the bind-pose mesh stays the validated source geometry.
        const std::vector<pcw::AnimationClip> two_handed_hold = {
            clip_from_poses("two_handed", two_hand.skinned.skeleton, {two_hold.pose, two_hold.pose}, 0.6f),
        };
        const pcw::ExportResult two_handed_posed = pcw::export_animated_glb(
            two_hand.skinned, two_handed_hold, (output_dir / "modular_warrior_two_handed.glb").string());
        if (!two_handed_posed.ok) {
            std::cerr << "Two-handed posed export failed: " << two_handed_posed.error << '\n';
            return 1;
        }

        const std::vector<pcw::AnimationClip> one_handed_clips = {
            clip_from_poses("one_handed", warrior.skinned.skeleton, {improved_hold.pose, improved_hold.pose}, 0.6f),
            clip_from_poses("one_handed_move", warrior.skinned.skeleton, one_handed_move, 1.4f),
        };
        const std::filesystem::path one_handed_path = output_dir / "modular_warrior_grips.glb";
        const pcw::ExportResult one_handed_animated =
            pcw::export_animated_glb(warrior.skinned, one_handed_clips, one_handed_path.string());
        if (!one_handed_animated.ok) {
            std::cerr << "One-handed grip animation export failed: " << one_handed_animated.error << '\n';
            return 1;
        }

        const std::vector<pcw::AnimationClip> two_handed_clips = {
            clip_from_poses("two_handed", two_hand.skinned.skeleton, {two_hold.pose, two_hold.pose}, 0.6f),
            clip_from_poses("two_handed_move", two_hand.skinned.skeleton, two_handed_move, 1.4f),
        };
        const std::filesystem::path two_handed_path = output_dir / "modular_warrior_two_handed_move.glb";
        const pcw::ExportResult two_handed_animated =
            pcw::export_animated_glb(two_hand.skinned, two_handed_clips, two_handed_path.string());
        if (!two_handed_animated.ok) {
            std::cerr << "Two-handed grip animation export failed: " << two_handed_animated.error << '\n';
            return 1;
        }

        std::cout << "Wrote existing, improved, two-handed, and moving grip demonstrations\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Grip demonstration failed: " << error.what() << '\n';
        return 1;
    }
}
