#pragma once

#include "character/armour.hpp"
#include "character/attachments.hpp"
#include "character/clothing.hpp"
#include "character/equipment.hpp"
#include "character/materials.hpp"
#include "character/plate_armour.hpp"
#include "character/poses.hpp"
#include "humanoid/hands.hpp"
#include "humanoid/params.hpp"
#include "skeleton/skeleton.hpp"

#include <string>
#include <vector>

namespace pcw {

struct CharacterSpec {
    std::string name = "character";
    HumanoidParams body;
    HandParams hands;
    ClothingParams clothing;
    ArmourParams armour;
    PlateArmourParams plate_armour;
    MaterialLibrary materials;
    std::vector<AttachmentPoint> attachments;
    std::vector<EquipmentItem> equipment;
    HandPoseId hand_pose = HandPoseId::Relaxed;
    bool use_articulated_hands = true;
};

struct AssembledCharacter {
    CharacterSpec spec;
    SkinnedModel skinned;
    std::vector<AttachmentPoint> attachments;
};

CharacterSpec make_default_character_spec();
AssembledCharacter assemble_character(const CharacterSpec& spec);

// Demonstration loadout: deformable body, clothing, one armour group, and a
// right-hand sword. This is a generic modular warrior, not a named character.
CharacterSpec make_modular_warrior_spec();

// Generic armoured humanoid using the layered plate kit. This is not a named
// character and does not include Justiciar-specific mantle or insignia.
CharacterSpec make_armoured_humanoid_spec();

}  // namespace pcw
