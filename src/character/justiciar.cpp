#include "character/justiciar.hpp"

#include "animation/animation.hpp"
#include "character/emblem.hpp"
#include "character/grip.hpp"
#include "character/grips.hpp"
#include "character/helmet.hpp"
#include "character/shield.hpp"
#include "humanoid/hands.hpp"
#include "ik/humanoid_ik.hpp"
#include "ik/ik.hpp"

namespace pcw {
namespace {

AttachmentPoint* find_mutable_attachment(std::vector<AttachmentPoint>& points, const std::string& name) {
    for (AttachmentPoint& point : points) {
        if (point.name == name) {
            return &point;
        }
    }
    return nullptr;
}

void configure_justiciar_attachments(CharacterSpec& spec, float breast_front) {
    spec.attachments = make_humanoid_attachment_points();
    const HumanoidLayout layout = layout_humanoid(spec.body);
    const float breast_center_y = layout.torso_center.y + spec.body.torso_length * 0.08f;

    if (AttachmentPoint* chest = find_mutable_attachment(spec.attachments, "chest_front")) {
        // Seat the emblem on the breastplate rather than the default chest-bone offset.
        chest->local.translation = {0.0f, breast_center_y - layout.shoulder_left.y, breast_front + 0.008f};
    }
    if (AttachmentPoint* forearm = find_mutable_attachment(spec.attachments, "left_forearm")) {
        // Keep the shield on the left forearm, slightly farther out so the rim clears the vambrace.
        forearm->local.translation = {0.086f, 0.118f, 0.072f};
    }
    if (AttachmentPoint* hand = find_mutable_attachment(spec.attachments, "right_hand")) {
        hand->local.translation = {0.0f, 0.022f, -0.030f};
    }
}

}  // namespace

HumanoidParams make_justiciar_body_params() {
    HumanoidParams body;
    body.head_height = 0.242f;
    body.head_width = 0.188f;
    body.head_depth = 0.208f;
    body.neck_length = 0.096f;
    body.neck_radius = 0.058f;
    body.shoulder_width = 0.486f;
    body.chest_width = 0.368f;
    body.chest_depth = 0.236f;
    body.waist_width = 0.292f;
    body.waist_depth = 0.188f;
    body.torso_length = 0.528f;
    body.pelvis_width = 0.352f;
    body.pelvis_height = 0.208f;
    body.pelvis_depth = 0.208f;
    body.upper_arm_length = 0.318f;
    body.lower_arm_length = 0.276f;
    body.arm_radius = 0.050f;
    body.hand_length = 0.188f;
    body.hand_width = 0.094f;
    body.hand_thickness = 0.042f;
    body.upper_leg_length = 0.502f;
    body.lower_leg_length = 0.454f;
    body.leg_radius = 0.076f;
    body.foot_length = 0.272f;
    body.foot_width = 0.106f;
    body.foot_height = 0.084f;
    body.arm_drop_degrees = 18.0f;
    body.height = humanoid_crown_height(body);
    return body;
}

CharacterSpec make_solace_justiciar_procedural_spec() {
    CharacterSpec spec = make_default_character_spec();
    spec.name = "solace_justiciar";
    spec.body = make_justiciar_body_params();
    spec.hands = hand_params_from_humanoid(spec.body);
    spec.clothing.boots = true;
    spec.underlayers = make_full_underlayer_params();
    spec.underlayers.padding = 0.017f;
    spec.underlayers.clearance = 0.009f;

    spec.plate_armour = make_full_plate_armour_params();
    spec.plate_armour.trim = true;
    spec.plate_armour.thickness = 0.013f;
    spec.plate_armour.clearance = 0.020f;
    spec.plate_armour.curvature = 1.08f;
    spec.plate_armour.fauld_count = 4;
    spec.plate_armour.pauldron_lames = 3;
    spec.plate_armour.sabaton_lames = 3;

    spec.mantle = make_default_mantle_params();
    spec.mantle.length = 0.78f;
    spec.mantle.width = 0.63f;
    spec.mantle.clearance = 0.044f;
    spec.mantle.drape_bias = 0.13f;

    spec.hair = make_default_hair_params();
    spec.hair.length = 0.028f;
    spec.hair.volume = 0.011f;
    spec.beard = make_default_beard_params();
    spec.beard.length = 0.026f;
    spec.beard.fullness = 0.014f;
    spec.beard.width = 0.82f;

    spec.hand_pose = HandPoseId::Grip;

    ShieldParams shield;
    shield.diameter = 0.64f;
    shield.depth = 0.078f;
    shield.rim_thickness = 0.015f;
    shield.radial_details = false;
    shield.concentric_details = false;
    spec.equipment.push_back(make_shield_item("left_forearm", shield));

    SwordParams sword;
    spec.equipment.push_back(make_refined_sword_item("right_hand", sword));

    EmblemParams emblem;
    emblem.width = 0.112f;
    emblem.height = 0.130f;
    spec.equipment.push_back(make_emblem_item("chest_front", emblem));

    const float breast_front =
        spec.body.chest_depth * 0.82f * spec.plate_armour.curvature + spec.plate_armour.clearance + 0.028f;
    configure_justiciar_attachments(spec, breast_front);
    return spec;
}

CharacterSpec make_solace_justiciar_spec() {
    CharacterSpec spec = make_solace_justiciar_procedural_spec();
    spec.plate_armour.breastplate = false;
    ImportedAssetRef breastplate;
    breastplate.path = "assets/authored/justiciar_breastplate.glb";
    breastplate.material = "steel_blackened";
    breastplate.bone = "chest";
    breastplate.rigid = true;
    spec.imported_assets.push_back(breastplate);
    // The authored plate projects farther than the procedural shell.
    configure_justiciar_attachments(spec, 0.299f);
    return spec;
}

CharacterSpec make_solace_justiciar_helmeted_spec() {
    CharacterSpec spec = make_solace_justiciar_spec();
    spec.name = "solace_justiciar_helmeted";
    spec.hair = HairParams{};
    spec.beard = BeardParams{};

    HelmetParams helmet = helmet_params_from_humanoid(spec.body);
    helmet.width = spec.body.head_width * 1.26f;
    helmet.height = spec.body.head_height * 1.34f;
    helmet.depth = spec.body.head_depth * 1.42f;
    helmet.crown_roundness = 0.74f;
    helmet.visor_width = spec.body.head_width * 0.58f;
    helmet.visor_height = 0.016f;
    helmet.slit_stem = 0.042f;
    spec.equipment.push_back(make_helmet_item("head", helmet));
    return spec;
}

Pose make_solace_justiciar_armed_pose(const AssembledCharacter& character) {
    const Skeleton& skeleton = character.skinned.skeleton;
    const Pose bind = make_bind_pose(skeleton);
    const WeaponGripDefinition grip = make_one_handed_sword_grip_definition();

    GripSolveRequest request;
    request.attachment = "right_hand";
    request.grip = grip.primary;
    request.target = {-0.24f, 0.94f, 0.12f};
    request.weapon_axis = {0.03f, -1.0f, 0.10f};
    request.improve_contact = true;
    const GripSolveResult hold = solve_weapon_grip(character, bind, request);

    IkChain left = make_humanoid_arm_chain(skeleton, BodySide::Left);
    const IkApplyResult lowered =
        apply_two_bone_ik(skeleton, hold.pose, left, {0.27f, 0.90f, 0.16f}, {0.52f, 1.08f, -0.12f});
    return lowered.pose;
}

}  // namespace pcw
