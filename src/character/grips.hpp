#pragma once

#include "character/equipment.hpp"
#include "character/poses.hpp"
#include "skeleton/transform.hpp"

#include <string>

namespace pcw {

// Contact settings shared by one-handed and two-handed solves. These are
// parameters, not character-specific offsets.
struct GripContactParams {
    float curl_scale = 1.0f;
    float wrap_clearance = 0.008f;
    Vec3 palm_facing;
    bool align_palm = true;
    bool refine_wrap = true;
};

// Character-independent description of how a weapon is held. Attachment names
// are configuration, not a character identity.
struct WeaponGripDefinition {
    std::string name;
    GripReference primary;
    GripReference secondary;
    bool two_handed = false;
    Vec3 primary_palm_facing;
    Vec3 secondary_palm_facing;
    GripContactParams contact;
    HandPoseId hand_pose = HandPoseId::Grip;
};

WeaponGripDefinition make_one_handed_sword_grip_definition(const SwordParams& params = {});

WeaponGripDefinition make_two_handed_sword_grip_definition(const SwordParams& params = make_two_handed_sword_params());

}  // namespace pcw
