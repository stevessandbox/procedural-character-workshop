#pragma once

#include "character/attachments.hpp"
#include "geometry/mesh.hpp"

#include <string>
#include <vector>

namespace pcw {

// Reusable chest insignia. The default motif is a raised cross with a circular
// centre. It is a visual fitting, not a locked lore mark.
struct EmblemParams {
    float width = 0.12f;
    float height = 0.14f;
    float depth = 0.012f;
    float arm_width = 0.028f;
    float center_radius = 0.034f;
    bool rays = true;
    std::string material = "gold_worn";
    std::string center_material = "gold_worn";
};

void validate_emblem_params(const EmblemParams& params);
std::vector<EquipmentPart> make_emblem_parts(const EmblemParams& params = {});
EquipmentItem make_emblem_item(const std::string& attachment = "chest_front", const EmblemParams& params = {});

}  // namespace pcw
