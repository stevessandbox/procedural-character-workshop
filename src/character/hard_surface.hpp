#pragma once

#include "geometry/mesh.hpp"
#include "geometry/math.hpp"

#include <string>
#include <vector>

namespace pcw {

// Closed or open surface of revolution around local +Y.
// Profile points are (radius, height). Radius 0 collapses to a pole.
Mesh make_lathe_mesh(const std::string& name, const std::vector<Vec2>& profile, int segments = 16);

// Convex disc in the XZ plane, facing local +Y. `convexity` is the centre rise.
Mesh make_convex_disc_mesh(const std::string& name, float radius, float convexity, int rings = 6, int segments = 20);

// Annular ring in the XZ plane, facing local +Y.
Mesh make_ring_mesh(const std::string& name, float outer_radius, float inner_radius, float thickness, int segments = 20);

void validate_generated_mesh(const Mesh& mesh, const std::string& label);

}  // namespace pcw
