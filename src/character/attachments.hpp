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

// One named mesh of a multi-part equipment item. Material is assigned
// explicitly; mesh-name tables are only a fallback for generated clothing.
struct EquipmentPart {
    std::string name;
    Mesh mesh;
    std::string material = "metal";
};

struct EquipmentItem {
    std::string name;
    std::string attachment;
    Mesh mesh;
    std::string material = "metal";
    // When parts is non-empty, assembly places those meshes and ignores `mesh`.
    std::vector<EquipmentPart> parts;
};

std::vector<AttachmentPoint> make_humanoid_attachment_points();

// World transform of an attachment: bone_global * local_offset.
Mat4 attachment_world_matrix(const Skeleton& skeleton, const std::vector<Mat4>& globals,
                             const AttachmentPoint& point);

const AttachmentPoint* find_attachment(const std::vector<AttachmentPoint>& points, const std::string& name);

}  // namespace pcw
