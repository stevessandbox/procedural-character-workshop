#pragma once

#include "geometry/math.hpp"
#include "geometry/mesh.hpp"

#include <stdexcept>
#include <vector>

namespace pcw {

struct CubeParams {
    Vec3 size{1.0f, 1.0f, 1.0f};
    Vec3 center{0.0f, 0.0f, 0.0f};
    std::string name = "cube";
};

struct UvSphereParams {
    float radius = 0.5f;
    int segments = 32;
    int rings = 16;
    Vec3 center{0.0f, 0.0f, 0.0f};
    std::string name = "uv_sphere";
};

struct CylinderParams {
    float radius = 0.5f;
    float height = 1.0f;
    int segments = 32;
    bool capped = true;
    Vec3 center{0.0f, 0.0f, 0.0f};
    std::string name = "cylinder";
};

// Extrudes a simple polygon in the XY plane along Z.
// The polygon may be clockwise or counter-clockwise; it is normalised to
// counter-clockwise when viewed from +Z. Concave simple polygons are allowed.
struct ExtrusionParams {
    std::vector<Vec2> polygon;
    float depth = 1.0f;
    Vec3 center{0.0f, 0.0f, 0.0f};
    std::string name = "extrusion";
};

class GeometryError : public std::invalid_argument {
public:
    explicit GeometryError(const std::string& message) : std::invalid_argument(message) {}
};

Mesh make_cube(const CubeParams& params = {});
Mesh make_uv_sphere(const UvSphereParams& params = {});
Mesh make_cylinder(const CylinderParams& params = {});
Mesh make_extrusion(const ExtrusionParams& params);

}  // namespace pcw
