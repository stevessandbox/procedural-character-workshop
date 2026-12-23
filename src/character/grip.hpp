#pragma once

#include "character/assembly.hpp"
#include "character/equipment.hpp"
#include "character/grips.hpp"
#include "character/poses.hpp"
#include "ik/humanoid_ik.hpp"
#include "ik/ik.hpp"

#include <string>

namespace pcw {

struct GripSolveRequest {
    std::string attachment = "right_hand";
    std::string secondary_attachment;
    GripReference grip;
    Vec3 target;
    Vec3 pole;
    Vec3 weapon_axis;
    HandPoseId hand_pose = HandPoseId::Grip;
    bool match_weapon_axis = true;
    bool apply_hand_pose = true;
    bool improve_contact = true;
    GripContactParams contact;
};

struct GripSolveResult {
    Pose pose;
    Vec3 grip_world;
    Vec3 grip_axis;
    Vec3 hand_world;
    Vec3 wrist_world;
    Vec3 palm_normal;
    bool reached = false;
};

struct TwoHandedGripRequest {
    std::string primary_attachment = "right_hand";
    std::string secondary_attachment = "left_hand";
    WeaponGripDefinition grip = make_two_handed_sword_grip_definition();
    Vec3 primary_target;
    Vec3 weapon_axis;
    Vec3 primary_pole;
    Vec3 secondary_pole;
    bool apply_hand_pose = true;
    bool improve_contact = true;
};

struct TwoHandedGripResult {
    Pose pose;
    Vec3 primary_grip_world;
    Vec3 secondary_grip_world;
    Vec3 primary_hand_world;
    Vec3 secondary_hand_world;
    Vec3 weapon_axis;
    Vec3 primary_palm_normal;
    Vec3 secondary_palm_normal;
    bool primary_reached = false;
    bool secondary_reached = false;
    bool aligned = false;
};

// Reads the weapon grip reference, places that grip on `target`, solves the
// supporting arm, optionally aligns the grip axis and palm, and applies a
// reusable hand pose. A zero `weapon_axis` keeps the solved grip axis.
// `improve_contact` adds palm roll and a parameterized finger wrap. A secondary
// attachment name is validated when present; two-handed holds use
// `solve_two_handed_grip`.
GripSolveResult solve_weapon_grip(const AssembledCharacter& character, Pose pose, const GripSolveRequest& request);

// Treats the weapon as the shared object. The primary hand is solved first and
// the weapon follows that attachment. The secondary target is then derived from
// the weapon's secondary grip reference, and the second arm is solved to that
// point. The primary arm is not re-solved afterwards, so the first hold stays
// stable. Simultaneous coupled arm IK is not used.
TwoHandedGripResult solve_two_handed_grip(const AssembledCharacter& character, Pose pose,
                                          const TwoHandedGripRequest& request);

float grip_axis_distance(Vec3 point, Vec3 grip_origin, Vec3 grip_axis);

Vec3 grip_world_axis(const Mat4& attachment_world, const GripReference& grip);

Vec3 hand_palm_world_normal(const Skeleton& skeleton, const Pose& pose, BodySide side);

Vec3 default_palm_facing(BodySide side);

}  // namespace pcw
