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

// One horizontal sample of a shaped torso plate. Samples run from the upper edge to the lower edge.
struct TorsoPlateSample {
    float y = 0.0f;
    float radius_x = 0.0f;
    float radius_z = 0.0f;
    float keel = 0.0f;
};

// Profiled torso plate with optional centre keel and a shaped lower edge.
// `hem_drop` lowers the centre of the last sample.
Mesh make_torso_plate_mesh(const std::string& name, float center_x, float center_z,
                           const std::vector<TorsoPlateSample>& samples, float thickness, float arc_degrees, bool front,
                           int segments = 16, float hem_drop = 0.0f);

// Wrapped plate with a per-ring radius profile. `radii` must contain rings + 1 entries.
Mesh make_shaped_wrap_mesh(const std::string& name, Vec3 start, Vec3 end, const std::vector<float>& radii, float thickness,
                           float wrap_degrees = 300.0f, int segments = 14, float wrap_offset_degrees = 0.0f,
                           float oval_x = 1.0f, float oval_z = 1.0f, float keel = 0.0f);

void validate_generated_mesh(const Mesh& mesh, const std::string& label);

}  // namespace pcw
