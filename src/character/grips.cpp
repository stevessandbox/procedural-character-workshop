#include "character/grips.hpp"

namespace pcw {

WeaponGripDefinition make_one_handed_sword_grip_definition(const SwordParams& params) {
    WeaponGripDefinition definition;
    definition.name = "one_handed_sword";
    definition.primary = make_sword_grip(params);
    definition.two_handed = false;
    definition.hand_pose = HandPoseId::Grip;
    definition.contact.curl_scale = 1.0f;
    definition.contact.wrap_clearance = 0.008f;
    definition.contact.align_palm = true;
    definition.contact.refine_wrap = true;
    return definition;
}

WeaponGripDefinition make_two_handed_sword_grip_definition(const SwordParams& params) {
    WeaponGripDefinition definition;
    definition.name = "two_handed_sword";
    definition.primary = make_sword_grip(params);
    definition.secondary = make_sword_secondary_grip(params);
    definition.two_handed = true;
    definition.hand_pose = HandPoseId::Grip;
    definition.contact.curl_scale = 1.0f;
    definition.contact.wrap_clearance = 0.008f;
    definition.contact.align_palm = true;
    definition.contact.refine_wrap = true;
    return definition;
}

}  // namespace pcw
