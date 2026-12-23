#include "character/attachments.hpp"

#include <stdexcept>

namespace pcw {

std::vector<AttachmentPoint> make_humanoid_attachment_points() {
    std::vector<AttachmentPoint> points;

    AttachmentPoint right_hand;
    right_hand.name = "right_hand";
    right_hand.bone = "hand_right";
    // Local -Z is the palm. Seat the grip in the palm so fingers can wrap it.
    right_hand.local.translation = {0.0f, 0.02f, -0.028f};
    points.push_back(right_hand);

    AttachmentPoint left_hand;
    left_hand.name = "left_hand";
    left_hand.bone = "hand_left";
    left_hand.local.translation = {0.0f, 0.02f, -0.028f};
    points.push_back(left_hand);

    AttachmentPoint back;
    back.name = "back";
    back.bone = "chest";
    back.local.translation = {0.0f, 0.04f, -0.12f};
    points.push_back(back);

    AttachmentPoint belt;
    belt.name = "belt";
    belt.bone = "pelvis";
    belt.local.translation = {0.12f, 0.02f, 0.08f};
    points.push_back(belt);

    AttachmentPoint head;
    head.name = "head";
    head.bone = "head";
    head.local.translation = {0.0f, 0.08f, 0.0f};
    points.push_back(head);

    // Forearm points sit along the elbow-to-wrist axis and outside the arm, so a
    // carried shield does not use the palm grip.
    AttachmentPoint left_forearm;
    left_forearm.name = "left_forearm";
    left_forearm.bone = "elbow_left";
    left_forearm.local.translation = {0.055f, 0.11f, 0.0f};
    points.push_back(left_forearm);

    AttachmentPoint right_forearm;
    right_forearm.name = "right_forearm";
    right_forearm.bone = "elbow_right";
    right_forearm.local.translation = {-0.055f, 0.11f, 0.0f};
    points.push_back(right_forearm);

    AttachmentPoint chest_front;
    chest_front.name = "chest_front";
    chest_front.bone = "chest";
    chest_front.local.translation = {0.0f, 0.02f, 0.14f};
    points.push_back(chest_front);

    return points;
}

Mat4 attachment_world_matrix(const Skeleton& skeleton, const std::vector<Mat4>& globals,
                             const AttachmentPoint& point) {
    const int bone = find_bone(skeleton, point.bone);
    if (bone < 0) {
        throw SkeletonError("attachment '" + point.name + "' refers to missing bone '" + point.bone + "'");
    }
    if (globals.size() != skeleton.bones.size()) {
        throw SkeletonError("attachment evaluation requires one global matrix per bone");
    }
    return mat4_multiply(globals[static_cast<std::size_t>(bone)], mat4_from_trs(point.local));
}

const AttachmentPoint* find_attachment(const std::vector<AttachmentPoint>& points, const std::string& name) {
    for (const AttachmentPoint& point : points) {
        if (point.name == name) {
            return &point;
        }
    }
    return nullptr;
}

}  // namespace pcw
