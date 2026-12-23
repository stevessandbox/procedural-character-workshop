#pragma once

// Coordinate, unit, winding, and UV conventions for the geometry core.
// These rules are independent of file export. The GLB writer converts only
// where the glTF 2.0 specification requires a different encoding.

namespace pcw {
namespace conventions {

// Right-handed coordinates, matching glTF 2.0:
//   +X right, +Y up, +Z forward.
// The front of an asset faces +Z.
inline constexpr const char* kHandedness = "right-handed";
inline constexpr const char* kUpAxis = "+Y";
inline constexpr const char* kForwardAxis = "+Z";

// One unit equals one metre, matching glTF 2.0.
inline constexpr const char* kUnits = "metres";

// Front faces use counter-clockwise winding when viewed from outside.
inline constexpr const char* kWinding = "counter-clockwise";

// Mesh UV convention used by generators:
//   (0, 0) is the lower-left of the parameter domain,
//   U increases to the right, V increases upward.
// GLB export flips V because glTF texture space places (0, 0) at the upper left.
inline constexpr const char* kMeshUvOrigin = "lower-left";

inline constexpr float kPi = 3.14159265358979323846f;

}  // namespace conventions
}  // namespace pcw
