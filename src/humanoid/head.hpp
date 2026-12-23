#pragma once

#include "geometry/mesh.hpp"
#include "humanoid/params.hpp"

namespace pcw {

struct HeadSurfaceSample {
    Vec3 position;
    Vec3 normal;
};

// Shared stylised head surface. Hair, beard, and the deformable head mesh use
// the same facial structure so those pieces stay fitted to the skull.
HeadSurfaceSample sample_head_surface(const HumanoidParams& body, const HumanoidLayout& layout, float phi, float theta,
                                      float offset = 0.0f);

Mesh make_head_mesh(const HumanoidParams& body, const HumanoidLayout& layout);

}  // namespace pcw
