#include "character/assembly.hpp"

#include "character/beard.hpp"
#include "character/binding.hpp"
#include "character/hair.hpp"
#include "character/helmet.hpp"
#include "character/import_mesh.hpp"
#include "character/mantle.hpp"
#include "character/mesh_ops.hpp"
#include "character/plate_armour.hpp"
#include "character/underlayers.hpp"
#include "geometry/validate.hpp"
#include "humanoid/deformable.hpp"
#include "skeleton/humanoid_skeleton.hpp"
#include "skinning/skinning.hpp"

#include <stdexcept>
#include <utility>

namespace pcw {
namespace {

void replace_mesh(Model& model, const std::string& name, Mesh mesh) {
    for (Mesh& existing : model.meshes) {
        if (existing.name == name) {
            mesh.material_index = existing.material_index;
            existing = std::move(mesh);
            return;
        }
    }
    model.meshes.push_back(std::move(mesh));
}

int material_index(const MaterialLibrary& library, const std::string& name) {
    const int index = library.find(name);
    if (index < 0) {
        throw std::runtime_error("missing material '" + name + "'");
    }
    return index;
}

void assign_material(Model& model, const std::string& mesh_name, int index) {
    for (Mesh& mesh : model.meshes) {
        if (mesh.name == mesh_name) {
            mesh.material_index = static_cast<std::uint32_t>(index);
            return;
        }
    }
}

MeshSkin skin_mesh(const Mesh& mesh, const Skeleton& skeleton, const SkinWeightOptions& options) {
    MeshSkin skin;
    skin.mesh_name = mesh.name;
    skin.vertices = assign_skin_weights(mesh, skeleton, options);
    skin.bone_index = 0;
    float best = -1.0f;
    std::vector<float> scores(skeleton.bones.size(), 0.0f);
    for (const SkinInfluence& influence : skin.vertices) {
        for (int i = 0; i < 4; ++i) {
            if (influence.weights[i] > 0.0f) {
                scores[influence.joints[i]] += influence.weights[i];
            }
        }
    }
    for (std::size_t i = 0; i < scores.size(); ++i) {
        if (scores[i] > best) {
            best = scores[i];
            skin.bone_index = static_cast<int>(i);
        }
    }
    return skin;
}

MeshSkin rigid_skin(const Mesh& mesh, const Skeleton& skeleton, const std::string& bone_name) {
    const int bone = find_bone(skeleton, bone_name);
    if (bone < 0) {
        throw SkeletonError("equipment bone '" + bone_name + "' is missing");
    }
    MeshSkin skin;
    skin.mesh_name = mesh.name;
    skin.bone_index = bone;
    skin.vertices.assign(mesh.vertices.size(), SkinInfluence{});
    for (SkinInfluence& influence : skin.vertices) {
        influence.joints[0] = static_cast<std::uint16_t>(bone);
        influence.weights[0] = 1.0f;
        influence.weights[1] = influence.weights[2] = influence.weights[3] = 0.0f;
    }
    return skin;
}

std::vector<Mat4> bind_globals(const Skeleton& skeleton) {
    std::vector<Mat4> globals;
    globals.reserve(skeleton.bones.size());
    for (const Bone& bone : skeleton.bones) {
        globals.push_back(bone.global_bind);
    }
    return globals;
}

}  // namespace

CharacterSpec make_default_character_spec() {
    CharacterSpec spec;
    spec.hands = hand_params_from_humanoid(spec.body);
    spec.materials = make_workshop_material_library();
    spec.attachments = make_humanoid_attachment_points();
    spec.clothing.tunic = false;
    spec.clothing.trousers = false;
    spec.clothing.boots = false;
    spec.clothing.gloves = false;
    spec.clothing.belt = false;
    return spec;
}

CharacterSpec make_modular_warrior_spec() {
    CharacterSpec spec = make_default_character_spec();
    spec.name = "modular_warrior";
    spec.clothing.tunic = true;
    spec.clothing.trousers = true;
    spec.clothing.boots = true;
    spec.clothing.gloves = true;
    spec.clothing.belt = true;
    spec.armour.shoulders = true;
    spec.armour.chest = true;
    spec.hand_pose = HandPoseId::Grip;
    spec.equipment.push_back(make_sword_item("right_hand"));
    return spec;
}

CharacterSpec make_armoured_humanoid_spec() {
    CharacterSpec spec = make_modular_warrior_spec();
    spec.name = "armoured_humanoid";
    spec.clothing.gloves = false;
    spec.armour = ArmourParams{};
    spec.plate_armour = make_full_plate_armour_params();
    return spec;
}

CharacterSpec make_mantled_humanoid_spec() {
    CharacterSpec spec = make_armoured_humanoid_spec();
    spec.name = "mantled_humanoid";
    spec.clothing.tunic = false;
    spec.clothing.trousers = false;
    spec.clothing.belt = false;
    spec.underlayers = make_full_underlayer_params();
    spec.mantle = make_default_mantle_params();
    spec.plate_armour.clearance = 0.018f;
    return spec;
}

CharacterSpec make_mantled_unarmoured_spec() {
    CharacterSpec spec = make_mantled_humanoid_spec();
    spec.name = "mantled_unarmoured";
    spec.plate_armour = PlateArmourParams{};
    spec.clothing.boots = true;
    return spec;
}

CharacterSpec make_haired_humanoid_spec() {
    CharacterSpec spec = make_default_character_spec();
    spec.name = "haired_humanoid";
    spec.clothing.boots = true;
    spec.hair = make_default_hair_params();
    spec.beard = make_default_beard_params();
    return spec;
}

CharacterSpec make_hair_only_humanoid_spec() {
    CharacterSpec spec = make_haired_humanoid_spec();
    spec.name = "hair_only_humanoid";
    spec.beard = BeardParams{};
    return spec;
}

CharacterSpec make_beard_only_humanoid_spec() {
    CharacterSpec spec = make_haired_humanoid_spec();
    spec.name = "beard_only_humanoid";
    spec.hair = HairParams{};
    return spec;
}

CharacterSpec make_helmeted_humanoid_spec() {
    CharacterSpec spec = make_haired_humanoid_spec();
    spec.name = "helmeted_humanoid";
    spec.hair = HairParams{};
    spec.beard = BeardParams{};
    spec.equipment.push_back(make_helmet_item("head", helmet_params_from_humanoid(spec.body)));
    return spec;
}

AssembledCharacter assemble_character(const CharacterSpec& spec) {
    validate_humanoid_params(spec.body);
    validate_hand_params(spec.hands);

    AssembledCharacter assembled;
    assembled.spec = spec;
    assembled.attachments = spec.attachments.empty() ? make_humanoid_attachment_points() : spec.attachments;

    MaterialLibrary materials = spec.materials.materials().empty() ? make_workshop_material_library() : spec.materials;

    Model model = make_deformable_humanoid(spec.body);
    model.name = spec.name;
    model.materials = materials.materials();

    const int skin = material_index(materials, "skin");
    for (Mesh& mesh : model.meshes) {
        mesh.material_index = static_cast<std::uint32_t>(skin);
    }

    if (spec.use_articulated_hands) {
        replace_mesh(model, "hand_left",
                     make_hand_mesh(layout_hand(spec.body, spec.hands, BodySide::Left), spec.hands, "hand_left"));
        replace_mesh(model, "hand_right",
                     make_hand_mesh(layout_hand(spec.body, spec.hands, BodySide::Right), spec.hands, "hand_right"));
        assign_material(model, "hand_left", skin);
        assign_material(model, "hand_right", skin);
    }

    Model garments = make_clothing(spec.body, spec.hands, spec.clothing);
    for (Mesh& mesh : garments.meshes) {
        mesh.material_index = static_cast<std::uint32_t>(material_index(materials, material_name_for_mesh(mesh.name)));
        model.meshes.push_back(std::move(mesh));
    }

    Model armour = make_armour(spec.body, spec.armour);
    for (Mesh& mesh : armour.meshes) {
        mesh.material_index = static_cast<std::uint32_t>(material_index(materials, material_name_for_mesh(mesh.name)));
        model.meshes.push_back(std::move(mesh));
    }

    std::vector<ClothingPiece> garment_pieces;
    auto append_garments = [&](const std::vector<ClothingPiece>& generated) {
        for (const ClothingPiece& piece : generated) {
            for (const Mesh& existing : model.meshes) {
                if (existing.name == piece.name) {
                    throw std::runtime_error("assembled character already contains mesh '" + piece.name + "'");
                }
            }
            Mesh mesh = piece.mesh;
            mesh.material_index = static_cast<std::uint32_t>(material_index(materials, piece.material));
            model.meshes.push_back(std::move(mesh));
            garment_pieces.push_back(piece);
        }
    };
    if (underlayers_enabled(spec.underlayers)) {
        append_garments(make_underlayers(spec.body, spec.underlayers));
    }
    if (spec.mantle.enabled) {
        append_garments(make_mantle(spec.body, spec.mantle));
    }
    if (spec.hair.enabled) {
        append_garments(make_hair(spec.body, spec.hair));
    }
    if (spec.beard.enabled) {
        append_garments(make_beard(spec.body, spec.beard));
    }

    std::vector<PlateArmourPiece> plate_pieces;
    if (plate_armour_enabled(spec.plate_armour)) {
        plate_pieces = make_plate_armour(spec.body, spec.hands, spec.plate_armour);
        for (PlateArmourPiece& piece : plate_pieces) {
            for (const Mesh& existing : model.meshes) {
                if (existing.name == piece.name) {
                    throw std::runtime_error("assembled character already contains mesh '" + piece.name + "'");
                }
            }
            piece.mesh.material_index = static_cast<std::uint32_t>(material_index(materials, piece.material));
            model.meshes.push_back(piece.mesh);
        }
    }

    assembled.skinned.skeleton = spec.use_articulated_hands ? make_articulated_humanoid_skeleton(spec.body)
                                                            : make_humanoid_skeleton(spec.body);

    const std::vector<Mat4> globals = bind_globals(assembled.skinned.skeleton);
    auto mesh_name_taken = [&](const std::string& name) {
        for (const Mesh& mesh : model.meshes) {
            if (mesh.name == name) {
                return true;
            }
        }
        return false;
    };
    struct ImportedBinding {
        std::string name;
        std::string bone;
        bool rigid = true;
    };
    std::vector<ImportedBinding> imported_bindings;
    for (const ImportedAssetRef& asset : spec.imported_assets) {
        const std::vector<ImportedMesh> loaded = load_glb_meshes(asset.path);
        for (const ImportedMesh& imported : loaded) {
            if (mesh_name_taken(imported.mesh.name)) {
                throw std::runtime_error("assembled character already contains mesh '" + imported.mesh.name + "'");
            }
            Mesh mesh = imported.mesh;
            if (asset.uniform_scale != 1.0f) {
                scale_mesh(mesh, {asset.uniform_scale, asset.uniform_scale, asset.uniform_scale});
            }
            if (length(asset.translation) > 0.0f) {
                translate_mesh(mesh, asset.translation);
            }
            std::string material_name = asset.material;
            if (!imported.material_name.empty() && materials.find(imported.material_name) >= 0) {
                material_name = imported.material_name;
            }
            mesh.material_index = static_cast<std::uint32_t>(material_index(materials, material_name));
            imported_bindings.push_back({mesh.name, asset.bone, asset.rigid});
            model.meshes.push_back(std::move(mesh));
        }
    }
    auto place_equipment_mesh = [&](Mesh mesh, const std::string& name, const std::string& material,
                                    const AttachmentPoint& point) {
        if (mesh_name_taken(name)) {
            throw std::runtime_error("assembled character already contains mesh '" + name + "'");
        }
        mesh.name = name;
        mesh.material_index = static_cast<std::uint32_t>(material_index(materials, material));
        transform_mesh(mesh, attachment_world_matrix(assembled.skinned.skeleton, globals, point));
        model.meshes.push_back(std::move(mesh));
    };
    for (const EquipmentItem& item : spec.equipment) {
        const AttachmentPoint* point = find_attachment(assembled.attachments, item.attachment);
        if (point == nullptr) {
            throw std::runtime_error("equipment '" + item.name + "' refers to missing attachment '" + item.attachment +
                                     "'");
        }
        if (item.parts.empty()) {
            place_equipment_mesh(item.mesh, item.name, item.material, *point);
            continue;
        }
        for (const EquipmentPart& part : item.parts) {
            place_equipment_mesh(part.mesh, part.name, part.material, *point);
        }
    }

    const ValidationReport report = validate_model(model);
    if (!report.ok()) {
        throw std::runtime_error("assembled character failed mesh validation: " + report.summary());
    }

    assembled.skinned.model = std::move(model);

    SkinWeightOptions body_weights;
    SkinWeightOptions hand_weights;
    hand_weights.minimum_radius = 0.012f;
    hand_weights.radius_scale = 0.70f;

    for (const Mesh& mesh : assembled.skinned.model.meshes) {
        const EquipmentItem* equipment = nullptr;
        for (const EquipmentItem& item : spec.equipment) {
            if (item.parts.empty()) {
                if (item.name == mesh.name) {
                    equipment = &item;
                }
                continue;
            }
            for (const EquipmentPart& part : item.parts) {
                if (part.name == mesh.name) {
                    equipment = &item;
                }
            }
        }
        if (equipment != nullptr) {
            const AttachmentPoint* point = find_attachment(assembled.attachments, equipment->attachment);
            assembled.skinned.skins.push_back(rigid_skin(mesh, assembled.skinned.skeleton, point->bone));
            continue;
        }
        const PlateArmourPiece* plate = nullptr;
        for (const PlateArmourPiece& piece : plate_pieces) {
            if (piece.name == mesh.name) {
                plate = &piece;
                break;
            }
        }
        if (plate != nullptr) {
            if (plate->rigid) {
                assembled.skinned.skins.push_back(rigid_skin(mesh, assembled.skinned.skeleton, plate->bone));
            } else {
                assembled.skinned.skins.push_back(skin_mesh(mesh, assembled.skinned.skeleton, hand_weights));
            }
            continue;
        }
        const ImportedBinding* imported = nullptr;
        for (const ImportedBinding& binding : imported_bindings) {
            if (binding.name == mesh.name) {
                imported = &binding;
                break;
            }
        }
        if (imported != nullptr) {
            if (imported->rigid) {
                assembled.skinned.skins.push_back(rigid_skin(mesh, assembled.skinned.skeleton, imported->bone));
            } else {
                assembled.skinned.skins.push_back(skin_mesh(mesh, assembled.skinned.skeleton, body_weights));
            }
            continue;
        }
        const ClothingPiece* garment = nullptr;
        for (const ClothingPiece& piece : garment_pieces) {
            if (piece.name == mesh.name) {
                garment = &piece;
                break;
            }
        }
        if (garment != nullptr) {
            if (garment->rigid) {
                assembled.skinned.skins.push_back(rigid_skin(mesh, assembled.skinned.skeleton, garment->bone));
            } else {
                assembled.skinned.skins.push_back(skin_mesh(mesh, assembled.skinned.skeleton, body_weights));
            }
            continue;
        }
        const MeshBindTarget bind = bind_target_for_mesh(mesh.name);
        if (bind.mode == MeshBindMode::RigidToBone) {
            assembled.skinned.skins.push_back(rigid_skin(mesh, assembled.skinned.skeleton, bind.bone));
            continue;
        }
        const bool hand_like = mesh.name.find("hand") != std::string::npos || mesh.name.find("glove") != std::string::npos ||
                               mesh.name.find("gauntlet") != std::string::npos;
        assembled.skinned.skins.push_back(
            skin_mesh(mesh, assembled.skinned.skeleton, hand_like ? hand_weights : body_weights));
    }

    // Hand poses remain data. The assembled mesh stays in the skeleton bind pose
    // so export and later playback do not double-apply finger rotations.
    validate_skinned_model(assembled.skinned);
    return assembled;
}

}  // namespace pcw
