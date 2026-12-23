#include "humanoid/hands.hpp"

#include "geometry/primitives.hpp"

#include <algorithm>
#include <cmath>

namespace pcw {
namespace {

struct Frame {
    Vec3 x;
    Vec3 y;
    Vec3 z;
};

Frame frame_from_axes(Vec3 x, Vec3 y, Vec3 z) {
    Frame frame;
    frame.x = normalize(x);
    frame.y = normalize(y);
    frame.z = normalize(z);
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

void append_mesh(Mesh& destination, const Mesh& source) {
    const std::uint32_t base = static_cast<std::uint32_t>(destination.vertices.size());
    destination.vertices.insert(destination.vertices.end(), source.vertices.begin(), source.vertices.end());
    destination.indices.reserve(destination.indices.size() + source.indices.size());
    for (std::uint32_t index : source.indices) {
        destination.indices.push_back(base + index);
    }
}

Mesh make_oriented_box(Vec3 center, Vec3 size, const Frame& frame) {
    CubeParams cube;
    cube.size = size;
    cube.center = {0.0f, 0.0f, 0.0f};
    Mesh mesh = make_cube(cube);
    place_mesh(mesh, center, frame);
    return mesh;
}

Mesh make_oriented_cylinder(Vec3 start, Vec3 end, float radius) {
    const Vec3 delta = end - start;
    const float height = length(delta);
    if (height <= radius * 0.35f) {
        throw HumanoidError("finger segment is too short to construct");
    }
    CylinderParams cylinder;
    cylinder.radius = radius;
    cylinder.height = height;
    cylinder.segments = 8;
    cylinder.capped = true;
    cylinder.center = {0.0f, 0.0f, 0.0f};
    Mesh mesh = make_cylinder(cylinder);
    const Vec3 y = normalize(delta);
    const Vec3 reference = std::fabs(y.z) < 0.9f ? Vec3{0.0f, 0.0f, 1.0f} : Vec3{0.0f, 1.0f, 0.0f};
    const Vec3 x = normalize(cross(y, reference));
    const Vec3 z = cross(x, y);
    place_mesh(mesh, (start + end) * 0.5f, frame_from_axes(x, y, z));
    return mesh;
}

const char* side_suffix(BodySide side) {
    return side == BodySide::Left ? "left" : "right";
}

}  // namespace

const std::vector<const char*>& hand_finger_names() {
    static const std::vector<const char*> names = {"thumb", "index", "middle", "ring", "pinky"};
    return names;
}

std::string finger_bone_name(BodySide side, int finger, int joint) {
    if (finger < 0 || finger > 4 || joint < 1 || joint > 3) {
        throw HumanoidError("finger bone index is out of range");
    }
    return std::string(hand_finger_names()[static_cast<std::size_t>(finger)]) + "_0" + std::to_string(joint) + "_" +
           side_suffix(side);
}

HandParams hand_params_from_humanoid(const HumanoidParams& params) {
    HandParams hands;
    hands.width = params.hand_width;
    hands.palm_length = params.hand_length * 0.48f;
    hands.finger_length = params.hand_length * 0.52f;
    hands.thickness = params.hand_thickness;
    hands.finger_thickness = std::max(0.012f, params.hand_thickness * 0.42f);
    return hands;
}

void validate_hand_params(const HandParams& params) {
    if (!is_finite(params.width) || params.width <= 0.0f || !is_finite(params.palm_length) ||
        params.palm_length <= 0.0f || !is_finite(params.finger_length) || params.finger_length <= 0.0f ||
        !is_finite(params.thickness) || params.thickness <= 0.0f || !is_finite(params.finger_thickness) ||
        params.finger_thickness <= 0.0f) {
        throw HumanoidError("hand dimensions must be finite and greater than zero");
    }
    if (params.thickness >= params.width) {
        throw HumanoidError("hand thickness must be smaller than hand width");
    }
    if (params.finger_thickness * 2.0f >= params.width) {
        throw HumanoidError("finger thickness is too large for the palm width");
    }
}

HandLayout layout_hand(const HumanoidParams& body, const HandParams& hands, BodySide side) {
    validate_hand_params(hands);
    const HumanoidLayout layout = layout_humanoid(body);
    HandLayout hand;
    hand.side = side;
    hand.wrist = side == BodySide::Left ? layout.wrist_left : layout.wrist_right;
    const Vec3 elbow = side == BodySide::Left ? layout.elbow_left : layout.elbow_right;
    hand.along = normalize(hand.wrist - elbow);
    hand.palm_normal = normalize(Vec3{0.0f, 0.0f, -1.0f} - hand.along * dot(Vec3{0.0f, 0.0f, -1.0f}, hand.along));
    if (length(hand.palm_normal) <= 1.0e-4f) {
        hand.palm_normal = {0.0f, -1.0f, 0.0f};
    }
    hand.across = normalize(cross(hand.palm_normal, hand.along));
    if (side == BodySide::Right) {
        hand.across = hand.across * -1.0f;
    }
    hand.palm_center = hand.wrist + hand.along * (hands.palm_length * 0.50f);

    const float spread = hands.width * 0.32f;
    const float finger_offsets[4] = {-spread, -spread * 0.33f, spread * 0.33f, spread};
    const float finger_scales[4] = {0.92f, 1.0f, 0.96f, 0.82f};
    const float segment_weights[3] = {0.42f, 0.33f, 0.25f};

    for (int finger = 0; finger < 4; ++finger) {
        FingerLayout& item = hand.fingers[finger + 1];
        item.name = hand_finger_names()[static_cast<std::size_t>(finger + 1)];
        item.radius = hands.finger_thickness * 0.50f * finger_scales[finger];
        const Vec3 base = hand.wrist + hand.along * hands.palm_length + hand.across * finger_offsets[finger];
        item.joints[0] = base;
        float travelled = 0.0f;
        const float length_finger = hands.finger_length * finger_scales[finger];
        for (int joint = 0; joint < 3; ++joint) {
            travelled += length_finger * segment_weights[joint];
            item.joints[joint + 1] = base + hand.along * travelled;
        }
    }

    FingerLayout& thumb = hand.fingers[0];
    thumb.name = "thumb";
    thumb.radius = hands.finger_thickness * 0.58f;
    const float thumb_side = side == BodySide::Left ? 1.0f : -1.0f;
    const Vec3 thumb_dir = normalize(hand.along * 0.55f + hand.across * (0.72f * thumb_side) + hand.palm_normal * -0.18f);
    thumb.joints[0] = hand.wrist + hand.along * (hands.palm_length * 0.28f) +
                      hand.across * (hands.width * 0.42f * thumb_side) + hand.palm_normal * (hands.thickness * 0.10f);
    const float thumb_length = hands.finger_length * 0.78f;
    thumb.joints[1] = thumb.joints[0] + thumb_dir * (thumb_length * 0.40f);
    thumb.joints[2] = thumb.joints[1] + thumb_dir * (thumb_length * 0.34f);
    thumb.joints[3] = thumb.joints[2] + thumb_dir * (thumb_length * 0.26f);
    return hand;
}

Mesh make_hand_mesh(const HandLayout& layout, const HandParams& params, const std::string& name) {
    validate_hand_params(params);
    Mesh mesh;
    mesh.name = name;
    // The palm box needs a right-handed frame so cube winding stays consistent
    // with the transformed normals. `across` is kept for finger placement.
    const Vec3 palm_x = normalize(cross(layout.along, layout.palm_normal));
    const Frame palm_frame = frame_from_axes(palm_x, layout.along, layout.palm_normal);
    append_mesh(mesh, make_oriented_box(layout.palm_center, {params.width, params.palm_length, params.thickness},
                                        palm_frame));
    for (const FingerLayout& finger : layout.fingers) {
        for (int segment = 0; segment < 3; ++segment) {
            Vec3 start = finger.joints[segment];
            Vec3 end = finger.joints[segment + 1];
            const Vec3 direction = end - start;
            const float segment_length = length(direction);
            if (segment_length > 1.0e-5f) {
                const Vec3 axis = direction * (1.0f / segment_length);
                // Overlap neighbouring segments and seat the first segment in the
                // palm so the simple cylinders leave smaller visual gaps.
                const float overlap = finger.radius * 0.55f;
                start = start - axis * (segment == 0 ? overlap * 0.85f : overlap);
                if (segment < 2) {
                    end = end + axis * overlap;
                }
            }
            append_mesh(mesh, make_oriented_cylinder(start, end, finger.radius));
        }
    }
    return mesh;
}

}  // namespace pcw
