#include "humanoid/deformable.hpp"

#include "geometry/conventions.hpp"
#include "geometry/primitives.hpp"
#include "geometry/validate.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace pcw {
namespace {

struct Frame {
    Vec3 x;
    Vec3 y;
    Vec3 z;
};

Frame frame_from_direction(Vec3 direction) {
    Frame frame;
    frame.y = normalize(direction);
    if (length(frame.y) <= 0.0f) {
        frame.y = {0.0f, 1.0f, 0.0f};
    }
    const Vec3 reference = std::fabs(frame.y.z) < 0.9f ? Vec3{0.0f, 0.0f, 1.0f} : Vec3{0.0f, 1.0f, 0.0f};
    frame.x = normalize(cross(frame.y, reference));
    frame.z = cross(frame.x, frame.y);
    return frame;
}

Vec3 mul(const Frame& frame, Vec3 local) {
    return frame.x * local.x + frame.y * local.y + frame.z * local.z;
}

void place_mesh(Mesh& mesh, Vec3 center, const Frame& frame) {
    for (Vertex& vertex : mesh.vertices) {
        vertex.position = mul(frame, vertex.position) + center;
        vertex.normal = normalize(mul(frame, vertex.normal));
    }
}

void add_triangle(Mesh& mesh, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    mesh.indices.push_back(a);
    mesh.indices.push_back(b);
    mesh.indices.push_back(c);
}

struct RingSample {
    Vec3 center;
    float radius_x = 0.05f;
    float radius_z = 0.05f;
    float v = 0.0f;
};

void push_ring(std::vector<RingSample>& rings, RingSample ring) {
    if (!rings.empty() && length(ring.center - rings.back().center) < 1.0e-4f) {
        rings.back() = ring;
        return;
    }
    rings.push_back(ring);
}

Mesh make_chain_tube(const std::string& name, const std::vector<RingSample>& rings, int segments) {
    if (rings.size() < 2 || segments < 3) {
        throw HumanoidError(name + " needs at least two rings and three segments");
    }

    Mesh mesh;
    mesh.name = name;
    const int columns = segments + 1;
    for (std::size_t ring = 0; ring < rings.size(); ++ring) {
        Vec3 tangent;
        if (ring == 0) {
            tangent = rings[1].center - rings[0].center;
        } else if (ring + 1 == rings.size()) {
            tangent = rings[ring].center - rings[ring - 1].center;
        } else {
            tangent = rings[ring + 1].center - rings[ring - 1].center;
        }
        const Frame frame = frame_from_direction(tangent);
        const float radius_x = std::max(rings[ring].radius_x, 1.0e-4f);
        const float radius_z = std::max(rings[ring].radius_z, 1.0e-4f);
        for (int segment = 0; segment < columns; ++segment) {
            const float u = static_cast<float>(segment) / static_cast<float>(segments);
            const float phi = u * conventions::kPi * 2.0f;
            const float c = std::cos(phi);
            const float s = std::sin(phi);
            const Vec3 offset = frame.x * (radius_x * c) + frame.z * (radius_z * s);
            const Vec3 normal = normalize(frame.x * (c / radius_x) + frame.z * (s / radius_z));
            mesh.vertices.push_back({rings[ring].center + offset, normal, {u, rings[ring].v}});
        }
    }

    // Rings advance along the chain tangent. This winding keeps front faces
    // counter-clockwise when viewed from outside.
    for (std::size_t ring = 0; ring + 1 < rings.size(); ++ring) {
        const std::uint32_t base0 = static_cast<std::uint32_t>(ring * static_cast<std::size_t>(columns));
        const std::uint32_t base1 = static_cast<std::uint32_t>((ring + 1) * static_cast<std::size_t>(columns));
        for (int segment = 0; segment < segments; ++segment) {
            const std::uint32_t i0 = base0 + static_cast<std::uint32_t>(segment);
            const std::uint32_t i1 = i0 + 1;
            const std::uint32_t i2 = base1 + static_cast<std::uint32_t>(segment);
            const std::uint32_t i3 = i2 + 1;
            add_triangle(mesh, i0, i2, i1);
            add_triangle(mesh, i1, i2, i3);
        }
    }

    const std::uint32_t start_center = static_cast<std::uint32_t>(mesh.vertices.size());
    const Frame start_frame = frame_from_direction(rings[1].center - rings[0].center);
    mesh.vertices.push_back({rings.front().center, start_frame.y * -1.0f, {0.5f, 0.5f}});
    const std::uint32_t start_ring = static_cast<std::uint32_t>(mesh.vertices.size());
    for (int segment = 0; segment < columns; ++segment) {
        mesh.vertices.push_back(mesh.vertices[static_cast<std::size_t>(segment)]);
        mesh.vertices.back().normal = start_frame.y * -1.0f;
    }
    for (int segment = 0; segment < segments; ++segment) {
        add_triangle(mesh, start_center, start_ring + static_cast<std::uint32_t>(segment),
                     start_ring + static_cast<std::uint32_t>(segment + 1));
    }

    const std::uint32_t end_center = static_cast<std::uint32_t>(mesh.vertices.size());
    const Frame end_frame = frame_from_direction(rings.back().center - rings[rings.size() - 2].center);
    mesh.vertices.push_back({rings.back().center, end_frame.y, {0.5f, 0.5f}});
    const std::uint32_t end_ring = static_cast<std::uint32_t>(mesh.vertices.size());
    const std::uint32_t last_side =
        static_cast<std::uint32_t>((rings.size() - 1) * static_cast<std::size_t>(columns));
    for (int segment = 0; segment < columns; ++segment) {
        mesh.vertices.push_back(mesh.vertices[last_side + static_cast<std::size_t>(segment)]);
        mesh.vertices.back().normal = end_frame.y;
    }
    for (int segment = 0; segment < segments; ++segment) {
        add_triangle(mesh, end_center, end_ring + static_cast<std::uint32_t>(segment + 1),
                     end_ring + static_cast<std::uint32_t>(segment));
    }
    return mesh;
}

void append_joint_rings(std::vector<RingSample>& rings, Vec3 previous, Vec3 joint, Vec3 next, float radius_x,
                        float radius_z, float travelled, float total) {
    const Vec3 in_dir = normalize(joint - previous);
    const Vec3 out_dir = normalize(next - joint);
    const float in_length = length(joint - previous);
    const float out_length = length(next - joint);
    const float inset =
        std::min(std::max(std::max(radius_x, radius_z) * 0.85f, 0.02f), 0.32f * std::min(in_length, out_length));
    push_ring(rings, {joint - in_dir * inset, radius_x, radius_z, travelled / total});
    push_ring(rings, {joint, radius_x * 1.04f, radius_z * 1.04f, (travelled + inset) / total});
    push_ring(rings, {joint + out_dir * inset, radius_x, radius_z, (travelled + inset * 2.0f) / total});
}

Mesh make_limb_chain(const std::string& name, Vec3 start, Vec3 joint_a, Vec3 joint_b, Vec3 end, float radius_start,
                     float radius_end, int segments) {
    const float first = length(joint_a - start);
    const float second = length(joint_b - joint_a);
    const float third = length(end - joint_b);
    const float total = std::max(0.001f, first + second + third);
    const float mid_radius = (radius_start + radius_end) * 0.5f;

    std::vector<RingSample> rings;
    push_ring(rings, {start, radius_start, radius_start, 0.0f});
    push_ring(rings, {start + (joint_a - start) * 0.33f, radius_start, radius_start, first * 0.33f / total});
    push_ring(rings, {start + (joint_a - start) * 0.66f, radius_start, radius_start, first * 0.66f / total});
    append_joint_rings(rings, start, joint_a, joint_b, mid_radius, mid_radius, first, total);
    push_ring(rings, {joint_a + (joint_b - joint_a) * 0.50f, mid_radius, mid_radius, (first + second * 0.50f) / total});
    append_joint_rings(rings, joint_a, joint_b, end, radius_end, radius_end, first + second, total);
    push_ring(rings, {end, radius_end, radius_end, 1.0f});
    return make_chain_tube(name, rings, segments);
}

Material make_material(const char* name, Vec3 color) {
    Material material;
    material.name = name;
    material.base_color = color;
    material.metallic = 0.02f;
    material.roughness = 0.62f;
    return material;
}

void add_part(Model& model, Mesh mesh, std::uint32_t material_index) {
    mesh.material_index = material_index;
    model.meshes.push_back(std::move(mesh));
}

}  // namespace

const std::vector<const char*>& deformable_humanoid_part_names() {
    static const std::vector<const char*> names = {
        "head",      "neck",      "torso",     "pelvis",    "arm_left",  "arm_right",
        "hand_left", "hand_right", "leg_left", "leg_right", "foot_left", "foot_right",
    };
    return names;
}

Model make_deformable_humanoid(const HumanoidParams& params) {
    const HumanoidLayout layout = layout_humanoid(params);

    Model model;
    model.name = "humanoid_deformable";
    model.materials = {
        make_material("head", {0.86f, 0.75f, 0.64f}),
        make_material("neck", {0.78f, 0.67f, 0.56f}),
        make_material("torso", {0.45f, 0.58f, 0.72f}),
        make_material("pelvis", {0.32f, 0.40f, 0.52f}),
        make_material("arm", {0.82f, 0.70f, 0.58f}),
        make_material("hand", {0.90f, 0.78f, 0.66f}),
        make_material("leg", {0.40f, 0.48f, 0.58f}),
        make_material("foot", {0.25f, 0.27f, 0.32f}),
    };

    UvSphereParams head_params;
    head_params.radius = 0.5f;
    head_params.segments = 16;
    head_params.rings = 12;
    head_params.center = layout.head_center;
    head_params.name = "head";
    Mesh head = make_uv_sphere(head_params);
    for (Vertex& vertex : head.vertices) {
        vertex.position = {layout.head_center.x + (vertex.position.x - layout.head_center.x) * params.head_width,
                           layout.head_center.y + (vertex.position.y - layout.head_center.y) * params.head_height,
                           layout.head_center.z + (vertex.position.z - layout.head_center.z) * params.head_depth};
        vertex.normal = normalize({vertex.normal.x / params.head_width, vertex.normal.y / params.head_height,
                                   vertex.normal.z / params.head_depth});
    }
    add_part(model, std::move(head), 0);

    const float torso_top = layout.torso_center.y + params.torso_length * 0.5f;
    const float torso_bottom = layout.torso_center.y - params.torso_length * 0.5f;
    const float neck_bottom = torso_top - 0.012f;
    const float neck_top = layout.head_center.y - params.head_height * 0.5f + 0.012f;
    add_part(model,
             make_chain_tube("neck",
                             {{{0.0f, neck_bottom, 0.0f}, params.neck_radius * 1.12f, params.neck_radius * 1.08f, 0.0f},
                              {{0.0f, neck_bottom + (neck_top - neck_bottom) * 0.28f, 0.0f}, params.neck_radius * 1.04f,
                               params.neck_radius, 0.28f},
                              {{0.0f, neck_bottom + (neck_top - neck_bottom) * 0.62f, 0.0f}, params.neck_radius,
                               params.neck_radius * 0.98f, 0.62f},
                              {{0.0f, neck_top, 0.0f}, params.neck_radius * 0.92f, params.neck_radius * 0.94f, 1.0f}},
                             12),
             1);

    const float chest_y = torso_bottom + params.torso_length * 0.45f;
    add_part(model,
             make_chain_tube("torso",
                             {{{0.0f, torso_bottom, 0.0f}, params.waist_width * 0.50f, params.waist_depth * 0.50f, 0.0f},
                              {{0.0f, torso_bottom + params.torso_length * 0.16f, 0.0f}, params.waist_width * 0.52f,
                               params.waist_depth * 0.52f, 0.16f},
                              {{0.0f, (torso_bottom + chest_y) * 0.5f, 0.0f},
                               (params.waist_width + params.chest_width) * 0.25f,
                               (params.waist_depth + params.chest_depth) * 0.25f, 0.30f},
                              {{0.0f, chest_y, 0.0f}, params.chest_width * 0.52f, params.chest_depth * 0.52f, 0.45f},
                              {{0.0f, (chest_y + layout.shoulder_left.y) * 0.5f, 0.0f},
                               (params.chest_width + params.shoulder_width) * 0.26f, params.chest_depth * 0.48f, 0.62f},
                              {{0.0f, layout.shoulder_left.y, 0.0f}, params.shoulder_width * 0.52f,
                               params.chest_depth * 0.44f, 0.78f},
                              {{0.0f, torso_top, 0.0f}, params.chest_width * 0.36f, params.chest_depth * 0.36f, 1.0f}},
                             16),
             2);

    const float pelvis_bottom = layout.pelvis_center.y - params.pelvis_height * 0.5f;
    const float pelvis_top = layout.pelvis_center.y + params.pelvis_height * 0.5f;
    add_part(model,
             make_chain_tube("pelvis",
                             {{{0.0f, pelvis_bottom, 0.0f}, params.pelvis_width * 0.44f, params.pelvis_depth * 0.44f,
                               0.0f},
                              {{0.0f, pelvis_bottom + params.pelvis_height * 0.28f, 0.0f}, params.pelvis_width * 0.50f,
                               params.pelvis_depth * 0.50f, 0.28f},
                              {{0.0f, layout.pelvis_center.y, 0.0f}, params.pelvis_width * 0.52f,
                               params.pelvis_depth * 0.50f, 0.5f},
                              {{0.0f, pelvis_top, 0.0f}, params.waist_width * 0.50f, params.waist_depth * 0.50f, 1.0f}},
                             16),
             3);

    const Vec3 left_arm = normalize(layout.elbow_left - layout.shoulder_left);
    const Vec3 right_arm = normalize(layout.elbow_right - layout.shoulder_right);
    const float arm_inset =
        std::max(0.0f, params.shoulder_width * 0.5f - params.chest_width * 0.5f) + params.arm_radius * 1.15f;
    add_part(model,
             make_limb_chain("arm_left", layout.shoulder_left - left_arm * arm_inset, layout.elbow_left,
                             layout.wrist_left, layout.wrist_left + left_arm * (params.hand_length * 0.38f),
                             params.arm_radius, params.arm_radius * 0.88f, 12),
             4);
    add_part(model,
             make_limb_chain("arm_right", layout.shoulder_right - right_arm * arm_inset, layout.elbow_right,
                             layout.wrist_right, layout.wrist_right + right_arm * (params.hand_length * 0.38f),
                             params.arm_radius, params.arm_radius * 0.88f, 12),
             4);

    auto add_hand = [&](const char* name, Vec3 wrist, Vec3 elbow) {
        const Vec3 direction = normalize(wrist - elbow);
        const Frame frame = frame_from_direction(direction);
        CubeParams cube;
        cube.size = {params.hand_width, params.hand_length, params.hand_thickness};
        cube.center = {0.0f, 0.0f, 0.0f};
        cube.name = name;
        Mesh hand = make_cube(cube);
        place_mesh(hand, wrist + direction * (params.hand_length * 0.42f), frame);
        add_part(model, std::move(hand), 5);
    };
    add_hand("hand_left", layout.wrist_left, layout.elbow_left);
    add_hand("hand_right", layout.wrist_right, layout.elbow_right);

    add_part(model,
             make_limb_chain("leg_left", layout.hip_left + Vec3{0.0f, params.leg_radius * 1.05f, 0.0f}, layout.knee_left,
                             layout.ankle_left, layout.ankle_left + Vec3{0.0f, -params.foot_height * 0.42f, 0.0f},
                             params.leg_radius, params.leg_radius * 0.86f, 12),
             6);
    add_part(model,
             make_limb_chain("leg_right", layout.hip_right + Vec3{0.0f, params.leg_radius * 1.05f, 0.0f},
                             layout.knee_right, layout.ankle_right,
                             layout.ankle_right + Vec3{0.0f, -params.foot_height * 0.42f, 0.0f}, params.leg_radius,
                             params.leg_radius * 0.86f, 12),
             6);

    auto add_foot = [&](const char* name, Vec3 center) {
        CubeParams cube;
        cube.size = {params.foot_width, params.foot_height, params.foot_length};
        cube.center = center;
        cube.name = name;
        add_part(model, make_cube(cube), 7);
    };
    add_foot("foot_left", layout.foot_left);
    add_foot("foot_right", layout.foot_right);

    const ValidationReport report = validate_model(model);
    if (!report.ok()) {
        throw HumanoidError("generated deformable humanoid failed mesh validation: " + report.summary());
    }
    return model;
}

}  // namespace pcw
