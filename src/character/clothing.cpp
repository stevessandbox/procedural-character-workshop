#include "character/clothing.hpp"

#include "character/mesh_ops.hpp"
#include "geometry/primitives.hpp"
#include "geometry/validate.hpp"
#include "humanoid/deformable.hpp"

#include <stdexcept>
#include <string>
#include <utility>

namespace pcw {
namespace {

const Mesh* find_mesh(const Model& model, const char* name) {
    for (const Mesh& mesh : model.meshes) {
        if (mesh.name == name) {
            return &mesh;
        }
    }
    return nullptr;
}

void add_mesh(Model& model, Mesh mesh) {
    model.meshes.push_back(std::move(mesh));
}

}  // namespace

Model make_clothing(const HumanoidParams& body, const HandParams& hands, const ClothingParams& clothing) {
    const HumanoidLayout layout = layout_humanoid(body);
    const Model body_model = make_deformable_humanoid(body);

    Model garments;
    garments.name = "clothing";

    if (clothing.tunic) {
        const Mesh* torso = find_mesh(body_model, "torso");
        if (torso == nullptr) {
            throw std::runtime_error("clothing generation requires a torso mesh");
        }
        Mesh tunic = inflate_mesh(*torso, clothing.cloth_offset);
        tunic.name = "tunic";
        tunic.material_index = 0;
        add_mesh(garments, std::move(tunic));
    }

    if (clothing.trousers) {
        Mesh trousers;
        trousers.name = "trousers";
        const Mesh* pelvis = find_mesh(body_model, "pelvis");
        const Mesh* left = find_mesh(body_model, "leg_left");
        const Mesh* right = find_mesh(body_model, "leg_right");
        if (pelvis == nullptr || left == nullptr || right == nullptr) {
            throw std::runtime_error("clothing generation requires pelvis and leg meshes");
        }
        append_mesh(trousers, inflate_mesh(*pelvis, clothing.cloth_offset));
        append_mesh(trousers, inflate_mesh(*left, clothing.cloth_offset * 0.85f));
        append_mesh(trousers, inflate_mesh(*right, clothing.cloth_offset * 0.85f));
        add_mesh(garments, std::move(trousers));
    }

    if (clothing.boots) {
        auto add_boot = [&](const char* name, Vec3 foot, Vec3 ankle) {
            Mesh boot;
            boot.name = name;
            CubeParams sole;
            sole.size = {body.foot_width * 1.12f, body.foot_height * 1.18f, body.foot_length * 1.08f};
            sole.center = foot;
            sole.name = name;
            append_mesh(boot, make_cube(sole));
            append_mesh(boot, make_oriented_cylinder_mesh(name, ankle + Vec3{0.0f, clothing.boot_height, 0.0f},
                                                          ankle + Vec3{0.0f, -body.foot_height * 0.15f, 0.0f},
                                                          body.leg_radius * 1.18f, 12));
            add_mesh(garments, std::move(boot));
        };
        add_boot("boot_left", layout.foot_left, layout.ankle_left);
        add_boot("boot_right", layout.foot_right, layout.ankle_right);
    }

    if (clothing.gloves) {
        auto add_glove = [&](const char* name, BodySide side) {
            const HandLayout hand = layout_hand(body, hands, side);
            Mesh glove = inflate_mesh(make_hand_mesh(hand, hands, name), clothing.cloth_offset * 0.45f);
            glove.name = name;
            add_mesh(garments, std::move(glove));
        };
        add_glove("glove_left", BodySide::Left);
        add_glove("glove_right", BodySide::Right);
    }

    if (clothing.belt) {
        CylinderParams belt;
        belt.radius = body.waist_width * 0.54f;
        belt.height = 0.035f;
        belt.segments = 16;
        belt.center = {0.0f, layout.pelvis_center.y + body.pelvis_height * 0.42f, 0.0f};
        belt.name = "belt";
        Mesh mesh = make_cylinder(belt);
        for (Vertex& vertex : mesh.vertices) {
            vertex.position.z *= (body.waist_depth / body.waist_width);
            vertex.normal = normalize(
                {vertex.normal.x, vertex.normal.y, vertex.normal.z * (body.waist_width / body.waist_depth)});
        }
        add_mesh(garments, std::move(mesh));
    }

    const ValidationReport report = validate_model([&]() {
        Model checked = garments;
        checked.materials.push_back(Material{});
        return checked;
    }());
    if (!garments.meshes.empty() && !report.ok()) {
        throw std::runtime_error("generated clothing failed mesh validation: " + report.summary());
    }
    return garments;
}

}  // namespace pcw
