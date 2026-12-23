#include "humanoid/humanoid.hpp"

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

Vec3 mul(const Frame& frame, Vec3 local) {
    return frame.x * local.x + frame.y * local.y + frame.z * local.z;
}

Frame frame_from_direction(Vec3 direction) {
    Frame frame;
    frame.y = normalize(direction);
    const Vec3 reference = std::fabs(frame.y.z) < 0.9f ? Vec3{0.0f, 0.0f, 1.0f} : Vec3{0.0f, 1.0f, 0.0f};
    frame.x = normalize(cross(frame.y, reference));
    frame.z = cross(frame.x, frame.y);
    return frame;
}

void place_mesh(Mesh& mesh, Vec3 center, const Frame& frame) {
    for (Vertex& vertex : mesh.vertices) {
        vertex.position = mul(frame, vertex.position) + center;
        vertex.normal = normalize(mul(frame, vertex.normal));
    }
}

void scale_mesh_about(Mesh& mesh, Vec3 center, Vec3 scale) {
    for (Vertex& vertex : mesh.vertices) {
        vertex.position = {center.x + (vertex.position.x - center.x) * scale.x,
                           center.y + (vertex.position.y - center.y) * scale.y,
                           center.z + (vertex.position.z - center.z) * scale.z};
        vertex.normal = normalize({vertex.normal.x / scale.x, vertex.normal.y / scale.y,
                                   vertex.normal.z / scale.z});
    }
}

void add_quad(Mesh& mesh, Vec3 desired_normal, Vec3 a, Vec3 b, Vec3 c, Vec3 d) {
    Vec3 normal = cross(b - a, c - a);
    if (dot(normal, desired_normal) < 0.0f) {
        std::swap(b, d);
        normal = cross(b - a, c - a);
    }
    normal = normalize(normal);
    if (length(normal) <= 0.0f) {
        throw HumanoidError("torso construction produced a degenerate face");
    }

    const std::uint32_t base = static_cast<std::uint32_t>(mesh.vertices.size());
    mesh.vertices.push_back({a, normal, {0.0f, 0.0f}});
    mesh.vertices.push_back({b, normal, {1.0f, 0.0f}});
    mesh.vertices.push_back({c, normal, {1.0f, 1.0f}});
    mesh.vertices.push_back({d, normal, {0.0f, 1.0f}});
    mesh.indices.push_back(base + 0);
    mesh.indices.push_back(base + 1);
    mesh.indices.push_back(base + 2);
    mesh.indices.push_back(base + 0);
    mesh.indices.push_back(base + 2);
    mesh.indices.push_back(base + 3);
}

struct Ring {
    float y = 0.0f;
    float half_width = 0.0f;
    float half_depth = 0.0f;
};

Vec3 ring_corner(const Ring& ring, int corner) {
    const float x = (corner == 0 || corner == 3) ? -ring.half_width : ring.half_width;
    const float z = (corner < 2) ? -ring.half_depth : ring.half_depth;
    return {x, ring.y, z};
}

Mesh make_torso(const HumanoidParams& params, Vec3 center) {
    const float bottom = center.y - params.torso_length * 0.5f;
    const float top = center.y + params.torso_length * 0.5f;
    const float mid = bottom + params.torso_length * 0.45f;

    const Ring rings[3] = {
        {bottom, params.waist_width * 0.5f, params.waist_depth * 0.5f},
        {mid, params.chest_width * 0.5f, params.chest_depth * 0.5f},
        {top, params.shoulder_width * 0.5f, params.chest_depth * 0.42f},
    };

    Mesh mesh;
    mesh.name = "torso";

    add_quad(mesh, {0.0f, -1.0f, 0.0f}, ring_corner(rings[0], 0), ring_corner(rings[0], 1),
             ring_corner(rings[0], 2), ring_corner(rings[0], 3));
    add_quad(mesh, {0.0f, 1.0f, 0.0f}, ring_corner(rings[2], 0), ring_corner(rings[2], 3),
             ring_corner(rings[2], 2), ring_corner(rings[2], 1));

    const Vec3 side_normals[4] = {
        {0.0f, 0.0f, -1.0f},
        {1.0f, 0.0f, 0.0f},
        {0.0f, 0.0f, 1.0f},
        {-1.0f, 0.0f, 0.0f},
    };
    for (int band = 0; band < 2; ++band) {
        for (int edge = 0; edge < 4; ++edge) {
            const int next = (edge + 1) % 4;
            add_quad(mesh, side_normals[edge], ring_corner(rings[band], edge),
                     ring_corner(rings[band], next), ring_corner(rings[band + 1], next),
                     ring_corner(rings[band + 1], edge));
        }
    }
    return mesh;
}

Mesh make_limb(const std::string& name, Vec3 start, Vec3 end, float radius, int segments) {
    const Vec3 delta = end - start;
    const float limb_length = length(delta);
    if (limb_length <= radius * 0.5f) {
        throw HumanoidError(name + " length is too small to construct");
    }

    CylinderParams params;
    params.radius = radius;
    params.height = limb_length;
    params.segments = segments;
    params.capped = true;
    params.center = {0.0f, 0.0f, 0.0f};
    params.name = name;

    Mesh mesh = make_cylinder(params);
    place_mesh(mesh, (start + end) * 0.5f, frame_from_direction(delta));
    return mesh;
}

Mesh make_oriented_box(const std::string& name, Vec3 center, Vec3 size, const Frame& frame) {
    CubeParams params;
    params.size = size;
    params.center = {0.0f, 0.0f, 0.0f};
    params.name = name;
    Mesh mesh = make_cube(params);
    place_mesh(mesh, center, frame);
    return mesh;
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

Vec3 extend_segment(Vec3 start, Vec3 end, float extra_start, float extra_end, Vec3& out_start,
                    Vec3& out_end) {
    const Vec3 direction = normalize(end - start);
    out_start = start - direction * extra_start;
    out_end = end + direction * extra_end;
    return direction;
}

}  // namespace

Model make_humanoid(const HumanoidParams& params) {
    const HumanoidLayout layout = layout_humanoid(params);

    Model model;
    model.name = "humanoid";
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
    head_params.segments = 14;
    head_params.rings = 10;
    head_params.center = layout.head_center;
    head_params.name = "head";
    Mesh head = make_uv_sphere(head_params);
    scale_mesh_about(head, layout.head_center, {params.head_width, params.head_height, params.head_depth});
    add_part(model, std::move(head), 0);

    const float torso_top = layout.torso_center.y + params.torso_length * 0.5f;
    const float head_bottom = layout.head_center.y - params.head_height * 0.5f;
    const float neck_bottom = torso_top - 0.012f;
    const float neck_top = head_bottom + 0.012f;
    CylinderParams neck_params;
    neck_params.radius = params.neck_radius;
    neck_params.height = std::max(params.neck_length, neck_top - neck_bottom);
    neck_params.segments = 12;
    neck_params.center = {0.0f, (neck_bottom + neck_top) * 0.5f, 0.0f};
    neck_params.name = "neck";
    add_part(model, make_cylinder(neck_params), 1);

    add_part(model, make_torso(params, layout.torso_center), 2);

    CubeParams pelvis_params;
    pelvis_params.size = {params.pelvis_width, params.pelvis_height, params.pelvis_depth};
    pelvis_params.center = layout.pelvis_center;
    pelvis_params.name = "pelvis";
    add_part(model, make_cube(pelvis_params), 3);

    const float arm_inset = std::max(0.0f, params.shoulder_width * 0.5f - params.chest_width * 0.5f) +
                            params.arm_radius;
    const float joint_overlap = params.arm_radius * 0.85f;

    auto add_arm = [&](const char* upper_name, const char* forearm_name, const char* hand_name,
                       Vec3 shoulder, Vec3 elbow, Vec3 wrist) {
        Vec3 upper_start;
        Vec3 upper_end;
        const Vec3 direction = extend_segment(shoulder, elbow, arm_inset, joint_overlap, upper_start, upper_end);
        add_part(model, make_limb(upper_name, upper_start, upper_end, params.arm_radius, 12), 4);

        Vec3 forearm_start;
        Vec3 forearm_end;
        extend_segment(elbow, wrist, joint_overlap, joint_overlap, forearm_start, forearm_end);
        add_part(model, make_limb(forearm_name, forearm_start, forearm_end, params.arm_radius * 0.92f, 12), 4);

        const Frame hand_frame = frame_from_direction(direction);
        const Vec3 hand_center = wrist + direction * (params.hand_length * 0.42f);
        add_part(model,
                 make_oriented_box(hand_name, hand_center,
                                   {params.hand_width, params.hand_length, params.hand_thickness},
                                   hand_frame),
                 5);
    };

    add_arm("upper_arm_right", "forearm_right", "hand_right", layout.shoulder_right, layout.elbow_right,
            layout.wrist_right);
    add_arm("upper_arm_left", "forearm_left", "hand_left", layout.shoulder_left, layout.elbow_left,
            layout.wrist_left);

    const float leg_overlap = params.leg_radius * 0.7f;
    const float ankle_overlap = std::min(params.leg_radius * 0.45f, layout.ankle_right.y * 0.45f);

    auto add_leg = [&](const char* thigh_name, const char* shin_name, const char* foot_name, Vec3 hip,
                       Vec3 knee, Vec3 ankle, Vec3 foot_center) {
        Vec3 thigh_start;
        Vec3 thigh_end;
        extend_segment(hip, knee, leg_overlap, leg_overlap * 0.5f, thigh_start, thigh_end);
        add_part(model, make_limb(thigh_name, thigh_start, thigh_end, params.leg_radius, 12), 6);

        Vec3 shin_start;
        Vec3 shin_end;
        extend_segment(knee, ankle, leg_overlap * 0.5f, ankle_overlap, shin_start, shin_end);
        if (shin_end.y < params.foot_height * 0.15f) {
            shin_end.y = params.foot_height * 0.15f;
        }
        add_part(model, make_limb(shin_name, shin_start, shin_end, params.leg_radius * 0.88f, 12), 6);

        CubeParams foot_params;
        foot_params.size = {params.foot_width, params.foot_height, params.foot_length};
        foot_params.center = foot_center;
        foot_params.name = foot_name;
        add_part(model, make_cube(foot_params), 7);
    };

    add_leg("thigh_right", "shin_right", "foot_right", layout.hip_right, layout.knee_right,
            layout.ankle_right, layout.foot_right);
    add_leg("thigh_left", "shin_left", "foot_left", layout.hip_left, layout.knee_left, layout.ankle_left,
            layout.foot_left);

    const ValidationReport report = validate_model(model);
    if (!report.ok()) {
        throw HumanoidError("generated humanoid failed mesh validation: " + report.summary());
    }
    return model;
}

}  // namespace pcw
