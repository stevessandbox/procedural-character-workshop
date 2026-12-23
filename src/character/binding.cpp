#include "character/binding.hpp"

namespace pcw {
namespace {

bool contains(const std::string& value, const char* token) {
    return value.find(token) != std::string::npos;
}

bool is_gold_mesh(const std::string& name) {
    return contains(name, "trim") || contains(name, "emblem") || contains(name, "clasp") || name == "sword_guard" ||
           name == "sword_pommel" || name == "sword_fitting" || name == "shield_rim" || name == "shield_boss" ||
           name == "belt_buckle";
}

bool is_plate_mesh(const std::string& name) {
    return name == "helmet" || name == "chest_armour" || name == "breastplate" || name == "backplate" ||
           name == "gorget" || contains(name, "pauldron") || contains(name, "vambrace") || contains(name, "greave") ||
           contains(name, "rerebrace") || contains(name, "couter") || contains(name, "poleyn") ||
           contains(name, "cuisse") || contains(name, "sabaton") || contains(name, "fauld") || contains(name, "tasset") ||
           contains(name, "gauntlet_cuff") || name == "shield" || name == "shield_detail" || name == "helmet_ridge" ||
           name == "chest_emblem" || name == "breastplate_trim";
}

std::string plate_bone_for_mesh(const std::string& name) {
    if (name == "helmet" || name == "helmet_ridge" || name == "helmet_trim") {
        return "head";
    }
    if (name == "gorget") {
        return "neck";
    }
    if (name == "chest_armour" || name == "breastplate" || name == "breastplate_trim" || name == "backplate" ||
        name == "chest_emblem") {
        return "chest";
    }
    if (contains(name, "fauld")) {
        return "pelvis";
    }
    if (contains(name, "tasset_left") || contains(name, "cuisse_left") || contains(name, "poleyn_left")) {
        return contains(name, "poleyn") ? "knee_left" : "hip_left";
    }
    if (contains(name, "tasset_right") || contains(name, "cuisse_right") || contains(name, "poleyn_right")) {
        return contains(name, "poleyn") ? "knee_right" : "hip_right";
    }
    if (contains(name, "pauldron_left") || contains(name, "rerebrace_left")) {
        return "shoulder_left";
    }
    if (contains(name, "pauldron_right") || contains(name, "rerebrace_right")) {
        return "shoulder_right";
    }
    if (contains(name, "couter_left") || contains(name, "vambrace_left") || name == "shield" || name == "shield_rim" ||
        name == "shield_boss" || name == "shield_detail") {
        return "elbow_left";
    }
    if (contains(name, "couter_right") || contains(name, "vambrace_right")) {
        return "elbow_right";
    }
    if (contains(name, "gauntlet_cuff_left")) {
        return "wrist_left";
    }
    if (contains(name, "gauntlet_cuff_right")) {
        return "wrist_right";
    }
    if (contains(name, "greave_left")) {
        return "knee_left";
    }
    if (contains(name, "greave_right")) {
        return "knee_right";
    }
    if (contains(name, "sabaton_left")) {
        return "foot_left";
    }
    if (contains(name, "sabaton_right")) {
        return "foot_right";
    }
    if (contains(name, "_left")) {
        return "chest";
    }
    if (contains(name, "_right")) {
        return "chest";
    }
    return "chest";
}

}  // namespace

std::string material_name_for_mesh(const std::string& mesh_name) {
    if (mesh_name == "hair") {
        return "hair";
    }
    if (mesh_name == "beard") {
        return "beard";
    }
    if (mesh_name == "mantle" || mesh_name == "undertunic" || mesh_name == "gambeson" || mesh_name == "collar" ||
        mesh_name == "hose_waist" || mesh_name.find("sleeve_") != std::string::npos ||
        mesh_name.find("hose_") != std::string::npos) {
        return "cloth_dark";
    }
    if (mesh_name == "under_belt") {
        return "leather_dark";
    }
    if (is_gold_mesh(mesh_name)) {
        return "gold_worn";
    }
    if (mesh_name == "helmet" || mesh_name == "breastplate" || mesh_name == "backplate" || mesh_name == "gorget" ||
        mesh_name == "shield" || mesh_name == "helmet_ridge" || mesh_name == "shield_detail" ||
        contains(mesh_name, "rerebrace") || contains(mesh_name, "couter") || contains(mesh_name, "poleyn") ||
        contains(mesh_name, "cuisse") || contains(mesh_name, "sabaton") || contains(mesh_name, "fauld") ||
        contains(mesh_name, "tasset") || contains(mesh_name, "gauntlet") || contains(mesh_name, "pauldron_lame")) {
        return "steel_blackened";
    }
    if (mesh_name.find("boot") != std::string::npos || mesh_name == "belt" || mesh_name.find("glove") != std::string::npos) {
        return "leather";
    }
    if (mesh_name == "tunic" || mesh_name == "trousers") {
        return "cloth";
    }
    if (mesh_name == "chest_armour" || mesh_name.find("pauldron") != std::string::npos ||
        mesh_name.find("vambrace") != std::string::npos || mesh_name.find("greave") != std::string::npos) {
        return "metal";
    }
    return "skin";
}

MeshBindTarget bind_target_for_mesh(const std::string& mesh_name) {
    MeshBindTarget target;
    if (mesh_name.find("gauntlet") != std::string::npos || mesh_name.find("glove") != std::string::npos ||
        mesh_name.find("hand") != std::string::npos || mesh_name == "mantle" || mesh_name == "undertunic" ||
        mesh_name == "gambeson" || mesh_name == "collar" || mesh_name == "hose_waist" || mesh_name == "under_belt" ||
        mesh_name.find("sleeve_") != std::string::npos || mesh_name.find("hose_") != std::string::npos ||
        mesh_name == "tunic" || mesh_name == "trousers" || mesh_name == "belt" || mesh_name.find("boot") != std::string::npos ||
        mesh_name == "hair" || mesh_name == "beard") {
        if (mesh_name.find("gauntlet_cuff") == std::string::npos) {
            if (mesh_name == "hair" || mesh_name == "beard") {
                target.mode = MeshBindMode::RigidToBone;
                target.bone = "head";
            }
            return target;
        }
    }
    if (is_plate_mesh(mesh_name) || is_gold_mesh(mesh_name)) {
        target.mode = MeshBindMode::RigidToBone;
        target.bone = plate_bone_for_mesh(mesh_name);
        if (mesh_name == "belt_buckle") {
            target.bone = "pelvis";
        }
        if (contains(mesh_name, "clasp_left")) {
            target.bone = "shoulder_left";
        }
        if (contains(mesh_name, "clasp_right")) {
            target.bone = "shoulder_right";
        }
        if (mesh_name == "mantle_trim") {
            target.mode = MeshBindMode::SkinnedAuto;
            target.bone.clear();
        }
    }
    return target;
}

}  // namespace pcw
