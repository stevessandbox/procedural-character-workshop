#include "character/armour.hpp"

#include "character/mesh_ops.hpp"
#include "geometry/primitives.hpp"
#include "geometry/validate.hpp"
#include "humanoid/deformable.hpp"

#include <stdexcept>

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

}  // namespace

Model make_armour(const HumanoidParams& body, const ArmourParams& armour) {
    const HumanoidLayout layout = layout_humanoid(body);
    const Model body_model = make_deformable_humanoid(body);
    Model pieces;
    pieces.name = "armour";

    if (armour.helmet) {
        UvSphereParams helmet;
        helmet.radius = 0.5f;
        helmet.segments = 14;
        helmet.rings = 10;
        helmet.center = layout.head_center + Vec3{0.0f, body.head_height * 0.04f, 0.0f};
        helmet.name = "helmet";
        Mesh mesh = make_uv_sphere(helmet);
        for (Vertex& vertex : mesh.vertices) {
            vertex.position = {helmet.center.x + (vertex.position.x - helmet.center.x) * body.head_width * armour.helmet_scale,
                               helmet.center.y + (vertex.position.y - helmet.center.y) * body.head_height * armour.helmet_scale,
                               helmet.center.z + (vertex.position.z - helmet.center.z) * body.head_depth * armour.helmet_scale};
            vertex.normal = normalize({vertex.normal.x / body.head_width, vertex.normal.y / body.head_height,
                                       vertex.normal.z / body.head_depth});
        }
        pieces.meshes.push_back(std::move(mesh));
    }

    if (armour.chest) {
        const Mesh* torso = find_mesh(body_model, "torso");
        if (torso == nullptr) {
            throw std::runtime_error("armour generation requires a torso mesh");
        }
        Mesh plate = inflate_mesh(*torso, armour.thickness);
        plate.name = "chest_armour";
        plate.material_index = 0;
        pieces.meshes.push_back(std::move(plate));
    }

    if (armour.shoulders) {
        auto add_pauldron = [&](const char* name, Vec3 shoulder, float side) {
            UvSphereParams sphere;
            sphere.radius = armour.pauldron_radius;
            sphere.segments = 12;
            sphere.rings = 8;
            sphere.center = shoulder + Vec3{side * armour.pauldron_radius * 0.15f, armour.pauldron_radius * 0.12f, 0.0f};
            sphere.name = name;
            pieces.meshes.push_back(make_uv_sphere(sphere));
        };
        add_pauldron("pauldron_left", layout.shoulder_left, 1.0f);
        add_pauldron("pauldron_right", layout.shoulder_right, -1.0f);
    }

    if (armour.forearm_guards) {
        pieces.meshes.push_back(make_oriented_cylinder_mesh(
            "vambrace_left", layout.elbow_left, layout.wrist_left, body.arm_radius + armour.thickness, 12));
        pieces.meshes.push_back(make_oriented_cylinder_mesh(
            "vambrace_right", layout.elbow_right, layout.wrist_right, body.arm_radius + armour.thickness, 12));
    }

    if (armour.leg_guards) {
        pieces.meshes.push_back(make_oriented_cylinder_mesh(
            "greave_left", layout.knee_left, layout.ankle_left, body.leg_radius + armour.thickness, 12));
        pieces.meshes.push_back(make_oriented_cylinder_mesh(
            "greave_right", layout.knee_right, layout.ankle_right, body.leg_radius + armour.thickness, 12));
    }

    if (!pieces.meshes.empty()) {
        Model checked = pieces;
        checked.materials.push_back(Material{});
        const ValidationReport report = validate_model(checked);
        if (!report.ok()) {
            throw std::runtime_error("generated armour failed mesh validation: " + report.summary());
        }
    }
    return pieces;
}

}  // namespace pcw
