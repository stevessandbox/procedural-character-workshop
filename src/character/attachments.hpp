#pragma once

#include "skeleton/skeleton.hpp"
#include "skeleton/transform.hpp"

#include <string>
#include <vector>

namespace pcw {

struct AttachmentPoint {
    std::string name;
    std::string bone;
    Transform local;
};

struct EquipmentItem {
    std::string name;
    std::string attachment;
    Mesh mesh;
    std::string material = "metal";
};

std::vector<AttachmentPoint> make_humanoid_attachment_points();

// World transform of an attachment: bone_global * local_offset.
Mat4 attachment_world_matrix(const Skeleton& skeleton, const std::vector<Mat4>& globals,
                             const AttachmentPoint& point);

const AttachmentPoint* find_attachment(const std::vector<AttachmentPoint>& points, const std::string& name);

}  // namespace pcw
