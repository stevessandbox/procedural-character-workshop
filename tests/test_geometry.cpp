#include "geometry/primitives.hpp"
#include "geometry/validate.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <string>

namespace {

int g_failures = 0;

void expect_true(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++g_failures;
    } else {
        std::cout << "PASS: " << message << '\n';
    }
}

void expect_valid(const pcw::Mesh& mesh, const std::string& message) {
    const pcw::ValidationReport report = pcw::validate_mesh(mesh);
    if (!report.ok()) {
        std::cerr << "FAIL: " << message << " (" << report.summary() << ")\n";
        ++g_failures;
    } else {
        std::cout << "PASS: " << message << '\n';
    }
}

bool throws_geometry_error(void (*fn)()) {
    try {
        fn();
        return false;
    } catch (const pcw::GeometryError&) {
        return true;
    }
}

bool normals_point_away_from(const pcw::Mesh& mesh, pcw::Vec3 center) {
    for (std::size_t tri = 0; tri < mesh.indices.size() / 3; ++tri) {
        const pcw::Vertex& a = mesh.vertices[mesh.indices[tri * 3 + 0]];
        const pcw::Vertex& b = mesh.vertices[mesh.indices[tri * 3 + 1]];
        const pcw::Vertex& c = mesh.vertices[mesh.indices[tri * 3 + 2]];
        const pcw::Vec3 centroid{
            (a.position.x + b.position.x + c.position.x) / 3.0f,
            (a.position.y + b.position.y + c.position.y) / 3.0f,
            (a.position.z + b.position.z + c.position.z) / 3.0f,
        };
        const pcw::Vec3 face = pcw::normalize(
            pcw::cross(b.position - a.position, c.position - a.position));
        if (pcw::dot(face, centroid - center) <= 0.0f) {
            return false;
        }
    }
    return true;
}

}  // namespace

int main() {
    const pcw::Mesh cube = pcw::make_cube();
    expect_valid(cube, "default cube validates");
    expect_true(cube.vertices.size() == 24, "cube has 24 vertices for face normals and UVs");
    expect_true(cube.indices.size() == 36, "cube has 12 triangles");
    expect_true(normals_point_away_from(cube, {}), "cube faces wind outward");

    pcw::UvSphereParams sphere_params;
    sphere_params.segments = 16;
    sphere_params.rings = 8;
    const pcw::Mesh sphere = pcw::make_uv_sphere(sphere_params);
    expect_valid(sphere, "UV sphere validates");
    expect_true(normals_point_away_from(sphere, {}), "sphere faces wind outward");

    pcw::CylinderParams cylinder_params;
    cylinder_params.segments = 16;
    const pcw::Mesh cylinder = pcw::make_cylinder(cylinder_params);
    expect_valid(cylinder, "capped cylinder validates");
    expect_true(normals_point_away_from(cylinder, {}), "cylinder faces wind outward");

    pcw::CylinderParams open_cylinder = cylinder_params;
    open_cylinder.capped = false;
    const pcw::Mesh uncapped = pcw::make_cylinder(open_cylinder);
    expect_valid(uncapped, "uncapped cylinder validates");

    pcw::ExtrusionParams extrusion;
    extrusion.polygon = {{0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 0.4f}, {0.4f, 0.4f}, {0.4f, 1.0f}, {0.0f, 1.0f}};
    extrusion.depth = 0.25f;
    const pcw::Mesh extruded = pcw::make_extrusion(extrusion);
    expect_valid(extruded, "concave extrusion validates");
    expect_true(extruded.indices.size() >= 36, "extrusion produces caps and side walls");

    pcw::ExtrusionParams clockwise = extrusion;
    clockwise.polygon = {{0.0f, 0.0f}, {0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}};
    expect_valid(pcw::make_extrusion(clockwise), "clockwise polygon is accepted and normalised");

    expect_true(throws_geometry_error([]() {
                    pcw::CubeParams params;
                    params.size.x = 0.0f;
                    pcw::make_cube(params);
                }),
                "cube rejects zero width");
    expect_true(throws_geometry_error([]() {
                    pcw::UvSphereParams params;
                    params.segments = 2;
                    pcw::make_uv_sphere(params);
                }),
                "sphere rejects too few segments");
    expect_true(throws_geometry_error([]() {
                    pcw::CylinderParams params;
                    params.height = -1.0f;
                    pcw::make_cylinder(params);
                }),
                "cylinder rejects negative height");
    expect_true(throws_geometry_error([]() {
                    pcw::ExtrusionParams params;
                    params.polygon = {{0.0f, 0.0f}, {1.0f, 0.0f}};
                    pcw::make_extrusion(params);
                }),
                "extrusion rejects a polygon with fewer than 3 points");
    expect_true(throws_geometry_error([]() {
                    pcw::ExtrusionParams params;
                    params.polygon = {{0.0f, 0.0f}, {1.0f, 0.0f}, {2.0f, 0.0f}};
                    pcw::make_extrusion(params);
                }),
                "extrusion rejects a zero-area polygon");

    pcw::Mesh empty;
    empty.name = "empty";
    expect_true(!pcw::validate_mesh(empty).ok(), "empty mesh is rejected");

    pcw::Mesh bad_index = cube;
    bad_index.indices[0] = 999;
    expect_true(!pcw::validate_mesh(bad_index).ok(), "out-of-range index is rejected");

    pcw::Mesh incomplete = cube;
    incomplete.indices.pop_back();
    expect_true(!pcw::validate_mesh(incomplete).ok(), "incomplete triangle is rejected");

    pcw::Mesh nan_mesh = cube;
    nan_mesh.vertices[0].position.x = std::numeric_limits<float>::quiet_NaN();
    expect_true(!pcw::validate_mesh(nan_mesh).ok(), "non-finite position is rejected");

    pcw::Mesh degenerate = cube;
    degenerate.indices[0] = degenerate.indices[1];
    expect_true(!pcw::validate_mesh(degenerate).ok(), "degenerate triangle is rejected");

    pcw::Mesh bad_normal = cube;
    bad_normal.vertices[0].normal = {0.0f, 0.0f, 0.0f};
    expect_true(!pcw::validate_mesh(bad_normal).ok(), "zero-length normal is rejected");

    pcw::Mesh flipped = cube;
    std::swap(flipped.indices[1], flipped.indices[2]);
    expect_true(!pcw::validate_mesh(flipped).ok(), "winding that disagrees with normals is rejected");

    pcw::Model model;
    model.meshes.push_back(cube);
    model.materials.push_back(pcw::Material{});
    expect_true(pcw::validate_model(model).ok(), "model with a default material validates");

    model.meshes[0].material_index = 4;
    expect_true(!pcw::validate_model(model).ok(), "invalid material index is rejected");

    if (g_failures != 0) {
        std::cerr << g_failures << " geometry test(s) failed\n";
        return 1;
    }
    std::cout << "All geometry tests passed\n";
    return 0;
}
