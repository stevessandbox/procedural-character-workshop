#pragma once

#include "character/assembly.hpp"
#include "character/equipment.hpp"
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
};

struct GripSolveResult {
    Pose pose;
    Vec3 grip_world;
    Vec3 grip_axis;
    Vec3 hand_world;
    Vec3 wrist_world;
    bool reached = false;
};

// Reads the weapon grip reference, places that grip on `target`, solves the
// supporting arm, optionally aligns the grip axis, and applies a reusable hand
// pose. A zero `weapon_axis` keeps the solved grip axis. A secondary attachment
// name is accepted for later two-handed grips and is unused here.
GripSolveResult solve_weapon_grip(const AssembledCharacter& character, Pose pose, const GripSolveRequest& request);

float grip_axis_distance(Vec3 point, Vec3 grip_origin, Vec3 grip_axis);

Vec3 grip_world_axis(const Mat4& attachment_world, const GripReference& grip);

}  // namespace pcw
