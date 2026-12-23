#pragma once

#include "character/armour.hpp"
#include "character/attachments.hpp"
#include "character/beard.hpp"
#include "character/clothing.hpp"
#include "character/equipment.hpp"
#include "character/hair.hpp"
#include "character/import_mesh.hpp"
#include "character/mantle.hpp"
#include "character/materials.hpp"
#include "character/plate_armour.hpp"
#include "character/poses.hpp"
#include "character/underlayers.hpp"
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
    UnderlayerParams underlayers;
    MantleParams mantle;
    HairParams hair;
    BeardParams beard;
    MaterialLibrary materials;
    std::vector<AttachmentPoint> attachments;
    std::vector<EquipmentItem> equipment;
    std::vector<ImportedAssetRef> imported_assets;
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

// Generic mantled humanoid using underlayers, the plate kit, and the mantle.
// This is not a named character and does not include hair, beard, or insignia.
CharacterSpec make_mantled_humanoid_spec();

// Same underlayers and mantle without plate armour, for silhouette checks.
CharacterSpec make_mantled_unarmoured_spec();

// Generic unhelmeted humanoid with short hair and a trimmed beard.
// This is not a named character and does not assemble the Justiciar.
CharacterSpec make_haired_humanoid_spec();
CharacterSpec make_hair_only_humanoid_spec();
CharacterSpec make_beard_only_humanoid_spec();

// Same head construction with the existing helmet attached and hair omitted.
CharacterSpec make_helmeted_humanoid_spec();

}  // namespace pcw
