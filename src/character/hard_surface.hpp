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

// Tapered plate wrapped around the axis from `start` to `end`.
// `wrap_offset_degrees` rotates the wrap so the opening can face a chosen side.
Mesh make_wrapped_plate_mesh(const std::string& name, Vec3 start, Vec3 end, float radius_start, float radius_end,
                             float thickness, float wrap_degrees = 300.0f, int segments = 14, int rings = 4,
                             float wrap_offset_degrees = 0.0f);

// Elliptical torso shell. `arc_degrees` is centred on `front` when true, otherwise on the back.
Mesh make_elliptical_shell_mesh(const std::string& name, Vec3 center, float radius_x_top, float radius_z_top,
                                float radius_x_bottom, float radius_z_bottom, float height, float thickness,
                                float arc_degrees, bool front, int segments = 16, int rings = 6);

void validate_generated_mesh(const Mesh& mesh, const std::string& label);

}  // namespace pcw
