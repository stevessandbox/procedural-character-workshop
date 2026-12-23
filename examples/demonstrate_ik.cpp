#include "animation/animation.hpp"
#include "character/assembly.hpp"
#include "character/equipment.hpp"
#include "character/grip.hpp"
#include "character/poses.hpp"
#include "export/glb.hpp"
#include "ik/humanoid_ik.hpp"
#include "ik/ik.hpp"
#include "skinning/skinning.hpp"

#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace {

pcw::AnimationClip clip_from_poses(const std::string& name, const pcw::Skeleton& skeleton,
                                  const std::vector<pcw::Pose>& poses, float duration, bool looping) {
    pcw::AnimationClip clip;
    clip.name = name;
    clip.duration = duration;
    clip.looping = looping;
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

}  // namespace

int main(int argc, char** argv) {
    const std::filesystem::path output_dir =
        argc > 1 ? std::filesystem::path(argv[1]) : std::filesystem::path("assets/generated");
    std::filesystem::create_directories(output_dir);

    try {
        const pcw::AssembledCharacter warrior = pcw::assemble_character(pcw::make_modular_warrior_spec());
        const pcw::Skeleton& skeleton = warrior.skinned.skeleton;
        const pcw::Pose bind = pcw::make_bind_pose(skeleton);
        const pcw::IkChain right_arm = pcw::make_humanoid_arm_chain(skeleton, pcw::BodySide::Right);
        const pcw::IkChain left_arm = pcw::make_humanoid_arm_chain(skeleton, pcw::BodySide::Left);
        const pcw::IkChain left_leg = pcw::make_humanoid_leg_chain(skeleton, pcw::BodySide::Left);

        const pcw::Vec3 right_wrist = pcw::pose_bone_position(skeleton, bind, right_arm.end);
        const pcw::IkApplyResult reach_a =
            pcw::apply_two_bone_ik(skeleton, bind, right_arm, right_wrist + pcw::Vec3{0.10f, 0.12f, 0.16f},
                                   pcw::default_humanoid_pole(skeleton, bind, right_arm));
        const pcw::IkApplyResult reach_b =
            pcw::apply_two_bone_ik(skeleton, bind, left_arm,
                                   pcw::pose_bone_position(skeleton, bind, left_arm.end) + pcw::Vec3{-0.06f, 0.18f, 0.10f},
                                   pcw::default_humanoid_pole(skeleton, bind, left_arm));
        print_joint("reach_right_wrist", pcw::pose_bone_position(skeleton, reach_a.pose, right_arm.end));
        print_joint("reach_left_wrist", pcw::pose_bone_position(skeleton, reach_b.pose, left_arm.end));

        const pcw::Vec3 elbow_target = right_wrist + pcw::Vec3{0.22f, 0.10f, 0.18f};
        const pcw::Vec3 pole_back = pcw::pose_bone_position(skeleton, bind, right_arm.mid) + pcw::Vec3{0.0f, 0.0f, -0.45f};
        const pcw::Vec3 pole_down = pcw::pose_bone_position(skeleton, bind, right_arm.mid) + pcw::Vec3{0.0f, -0.45f, 0.0f};
        const pcw::IkApplyResult pole_a = pcw::apply_two_bone_ik(skeleton, bind, right_arm, elbow_target, pole_back);
        const pcw::IkApplyResult pole_b = pcw::apply_two_bone_ik(skeleton, bind, right_arm, elbow_target, pole_down);
        print_joint("elbow_pole_back", pcw::pose_bone_position(skeleton, pole_a.pose, right_arm.mid));
        print_joint("elbow_pole_down", pcw::pose_bone_position(skeleton, pole_b.pose, right_arm.mid));

        const pcw::Vec3 ankle = pcw::pose_bone_position(skeleton, bind, left_leg.end);
        const pcw::IkApplyResult leg =
            pcw::apply_two_bone_ik(skeleton, bind, left_leg, ankle + pcw::Vec3{0.0f, 0.10f, 0.12f},
                                   pcw::default_humanoid_pole(skeleton, bind, left_leg));
        print_joint("leg_knee", pcw::pose_bone_position(skeleton, leg.pose, left_leg.mid));
        print_joint("leg_ankle", pcw::pose_bone_position(skeleton, leg.pose, left_leg.end));

        const pcw::Pose open = pcw::apply_hand_pose(skeleton, bind, pcw::HandPoseId::Open, true, true);
        const pcw::Pose fist = pcw::apply_hand_pose(skeleton, bind, pcw::HandPoseId::Fist, true, true);

        pcw::GripSolveRequest grip;
        grip.grip = pcw::make_sword_grip();
        grip.weapon_axis = {0.0f, 0.20f, 1.0f};
        grip.target = {-0.26f, 1.16f, 0.24f};
        grip.attachment = "right_hand";
        const pcw::GripSolveResult held = pcw::solve_weapon_grip(warrior, bind, grip);
        print_joint("grip_target", grip.target);
        print_joint("grip_world", held.grip_world);

        std::vector<pcw::Pose> grip_reach;
        for (int i = 0; i < 5; ++i) {
            const float t = static_cast<float>(i) / 4.0f;
            pcw::GripSolveRequest moving = grip;
            moving.target = {-0.26f + 0.10f * t, 1.16f + 0.08f * t, 0.24f - 0.06f * t};
            grip_reach.push_back(pcw::solve_weapon_grip(warrior, bind, moving).pose);
            print_joint("grip_reach", pcw::solve_weapon_grip(warrior, bind, moving).grip_world);
        }

        const std::vector<pcw::AnimationClip> clips = {
            clip_from_poses("reach", skeleton, {bind, reach_a.pose, reach_b.pose, bind}, 1.5f, false),
            clip_from_poses("elbow_pole", skeleton, {pole_a.pose, pole_b.pose}, 1.0f, false),
            clip_from_poses("leg_reach", skeleton, {bind, leg.pose, bind}, 1.0f, false),
            clip_from_poses("open_hand", skeleton, {open, open}, 0.5f, false),
            clip_from_poses("fist", skeleton, {fist, fist}, 0.5f, false),
            clip_from_poses("grip", skeleton, {held.pose, held.pose}, 0.5f, false),
            clip_from_poses("grip_reach", skeleton, grip_reach, 1.6f, false),
        };

        const std::filesystem::path animated_path = output_dir / "modular_warrior_ik.glb";
        const pcw::ExportResult animated = pcw::export_animated_glb(warrior.skinned, clips, animated_path.string());
        if (!animated.ok) {
            std::cerr << "IK animation export failed: " << animated.error << '\n';
            return 1;
        }

        const pcw::Model posed =
            pcw::deform_skinned_model(warrior.skinned, pcw::pose_global_matrices(skeleton, held.pose));
        const std::filesystem::path posed_path = output_dir / "modular_warrior_grip.glb";
        const pcw::ExportResult posed_export = pcw::export_glb(posed, posed_path.string());
        if (!posed_export.ok) {
            std::cerr << "Posed grip export failed: " << posed_export.error << '\n';
            return 1;
        }

        std::cout << "Wrote " << animated_path.string() << " and " << posed_path.string() << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "IK demonstration failed: " << error.what() << '\n';
        return 1;
    }
}
