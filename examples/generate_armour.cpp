#include "animation/animation.hpp"
#include "animation/humanoid_clips.hpp"
#include "character/assembly.hpp"
#include "character/materials.hpp"
#include "character/plate_armour.hpp"
#include "export/glb.hpp"
#include "geometry/validate.hpp"
#include "ik/humanoid_ik.hpp"
#include "ik/ik.hpp"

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

pcw::Model kit_model(const std::vector<pcw::PlateArmourPiece>& pieces) {
    const pcw::MaterialLibrary library = pcw::make_workshop_material_library();
    pcw::Model model;
    model.name = "armour_plate_kit";
    model.materials = library.materials();
    for (const pcw::PlateArmourPiece& piece : pieces) {
        pcw::Mesh mesh = piece.mesh;
        mesh.material_index = static_cast<std::uint32_t>(material_index(library, piece.material));
        model.meshes.push_back(std::move(mesh));
    }
    return model;
}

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

}  // namespace

int main(int argc, char** argv) {
    const std::filesystem::path output_dir =
        argc > 1 ? std::filesystem::path(argv[1]) : std::filesystem::path("assets/generated");
    std::filesystem::create_directories(output_dir);

    try {
        const pcw::CharacterSpec spec = pcw::make_armoured_humanoid_spec();
        const std::vector<pcw::PlateArmourPiece> pieces =
            pcw::make_plate_armour(spec.body, spec.hands, spec.plate_armour);
        const pcw::Model kit = kit_model(pieces);
        const pcw::ValidationReport kit_report = pcw::validate_model(kit);
        if (!kit_report.ok()) {
            std::cerr << "Plate kit validation failed: " << kit_report.summary() << '\n';
            return 1;
        }
        const std::filesystem::path kit_path = output_dir / "armour_plate_kit.glb";
        const pcw::ExportResult kit_export = pcw::export_glb(kit, kit_path.string());
        if (!kit_export.ok) {
            std::cerr << "Plate kit export failed: " << kit_export.error << '\n';
            return 1;
        }
        std::cout << "Wrote " << kit_path.string() << " (" << pieces.size() << " pieces)\n";

        const pcw::AssembledCharacter assembled = pcw::assemble_character(spec);
        const std::filesystem::path assembled_path = output_dir / "armoured_humanoid.glb";
        const pcw::ExportResult assembled_export = pcw::export_skinned_glb(assembled.skinned, assembled_path.string());
        if (!assembled_export.ok) {
            std::cerr << "Armoured humanoid export failed: " << assembled_export.error << '\n';
            return 1;
        }
        std::cout << "Wrote " << assembled_path.string() << " (" << assembled.skinned.model.meshes.size() << " parts, "
                  << assembled.skinned.skeleton.bones.size() << " bones)\n";

        const pcw::Skeleton& skeleton = assembled.skinned.skeleton;
        const pcw::Pose bind = pcw::make_bind_pose(skeleton);
        const pcw::IkChain right_arm = pcw::make_humanoid_arm_chain(skeleton, pcw::BodySide::Right);
        const pcw::IkChain left_leg = pcw::make_humanoid_leg_chain(skeleton, pcw::BodySide::Left);
        const pcw::Vec3 wrist = pcw::pose_bone_position(skeleton, bind, right_arm.end);
        const pcw::IkApplyResult elbow =
            pcw::apply_two_bone_ik(skeleton, bind, right_arm, wrist + pcw::Vec3{0.16f, 0.14f, 0.18f},
                                   pcw::default_humanoid_pole(skeleton, bind, right_arm));
        const pcw::Vec3 ankle = pcw::pose_bone_position(skeleton, bind, left_leg.end);
        const pcw::IkApplyResult knee =
            pcw::apply_two_bone_ik(skeleton, bind, left_leg, ankle + pcw::Vec3{0.0f, 0.12f, 0.14f},
                                   pcw::default_humanoid_pole(skeleton, bind, left_leg));

        std::vector<pcw::AnimationClip> clips = pcw::make_humanoid_demo_clips(skeleton);
        clips.push_back(pcw::make_humanoid_bend_clip(skeleton));
        clips.push_back(clip_from_poses("bent_elbow", skeleton, {bind, elbow.pose, bind}, 1.2f, false));
        clips.push_back(clip_from_poses("bent_knee", skeleton, {bind, knee.pose, bind}, 1.2f, false));

        const std::filesystem::path animated_path = output_dir / "armoured_humanoid_animated.glb";
        const pcw::ExportResult animated = pcw::export_animated_glb(assembled.skinned, clips, animated_path.string());
        if (!animated.ok) {
            std::cerr << "Armoured animation export failed: " << animated.error << '\n';
            return 1;
        }
        std::cout << "Wrote " << animated_path.string() << " (" << clips.size() << " clips)\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Armour generation failed: " << error.what() << '\n';
        return 1;
    }
}
