#include "export/glb.hpp"
#include "geometry/primitives.hpp"
#include "geometry/validate.hpp"

#include <filesystem>
#include <iostream>
#include <string>
#include <utility>

namespace {

pcw::Material make_material(const std::string& name, pcw::Vec3 color) {
    pcw::Material material;
    material.name = name;
    material.base_color = color;
    material.metallic = 0.05f;
    material.roughness = 0.55f;
    return material;
}

bool write_model(const pcw::Model& model, const std::filesystem::path& path) {
    const pcw::ValidationReport report = pcw::validate_model(model);
    if (!report.ok()) {
        std::cerr << "Validation failed for " << model.name << ": " << report.summary() << '\n';
        return false;
    }
    const pcw::ExportResult exported = pcw::export_glb(model, path.string());
    if (!exported.ok) {
        std::cerr << "Export failed for " << path.string() << ": " << exported.error << '\n';
        return false;
    }
    std::cout << "Wrote " << path.string() << '\n';
    return true;
}

pcw::Model single_mesh_model(const std::string& name, pcw::Mesh mesh, pcw::Material material) {
    pcw::Model model;
    model.name = name;
    mesh.material_index = 0;
    model.meshes.push_back(std::move(mesh));
    model.materials.push_back(std::move(material));
    return model;
}

}  // namespace

int main(int argc, char** argv) {
    const std::filesystem::path output_dir =
        argc > 1 ? std::filesystem::path(argv[1]) : std::filesystem::path("assets/generated");
    std::filesystem::create_directories(output_dir);

    pcw::CubeParams cube_params;
    cube_params.size = {1.0f, 1.0f, 1.0f};

    pcw::UvSphereParams sphere_params;
    sphere_params.radius = 0.5f;
    sphere_params.segments = 32;
    sphere_params.rings = 16;

    pcw::CylinderParams cylinder_params;
    cylinder_params.radius = 0.4f;
    cylinder_params.height = 1.0f;
    cylinder_params.segments = 32;

    pcw::ExtrusionParams extrusion_params;
    extrusion_params.polygon = {
        {0.00f, 0.00f}, {0.90f, 0.00f}, {0.90f, 0.30f}, {0.35f, 0.30f}, {0.35f, 0.90f}, {0.00f, 0.90f},
    };
    extrusion_params.depth = 0.25f;

    const pcw::Mesh cube = pcw::make_cube(cube_params);
    const pcw::Mesh sphere = pcw::make_uv_sphere(sphere_params);
    const pcw::Mesh cylinder = pcw::make_cylinder(cylinder_params);
    const pcw::Mesh extrusion = pcw::make_extrusion(extrusion_params);

    bool ok = true;
    ok = write_model(single_mesh_model("cube", cube, make_material("cube_red", {0.75f, 0.18f, 0.16f})),
                     output_dir / "cube.glb") &&
         ok;
    ok = write_model(single_mesh_model("uv_sphere", sphere, make_material("sphere_blue", {0.20f, 0.45f, 0.78f})),
                     output_dir / "uv_sphere.glb") &&
         ok;
    ok = write_model(single_mesh_model("cylinder", cylinder, make_material("cylinder_green", {0.22f, 0.62f, 0.34f})),
                     output_dir / "cylinder.glb") &&
         ok;
    ok = write_model(
             single_mesh_model("extrusion", extrusion, make_material("extrusion_gold", {0.83f, 0.68f, 0.21f})),
             output_dir / "extrusion.glb") &&
         ok;

    pcw::Model combined;
    combined.name = "stage1_primitives";
    combined.materials = {
        make_material("cube_red", {0.75f, 0.18f, 0.16f}),
        make_material("sphere_blue", {0.20f, 0.45f, 0.78f}),
        make_material("cylinder_green", {0.22f, 0.62f, 0.34f}),
        make_material("extrusion_gold", {0.83f, 0.68f, 0.21f}),
    };

    pcw::Mesh placed_cube = cube;
    pcw::Mesh placed_sphere = sphere;
    pcw::Mesh placed_cylinder = cylinder;
    pcw::Mesh placed_extrusion = extrusion;
    auto translate = [](pcw::Mesh& mesh, pcw::Vec3 offset) {
        for (pcw::Vertex& vertex : mesh.vertices) {
            vertex.position = vertex.position + offset;
        }
    };
    translate(placed_cube, {-1.8f, 0.0f, 0.0f});
    translate(placed_cylinder, {1.8f, 0.0f, 0.0f});
    translate(placed_extrusion, {3.4f, -0.45f, 0.0f});
    placed_cube.material_index = 0;
    placed_sphere.material_index = 1;
    placed_cylinder.material_index = 2;
    placed_extrusion.material_index = 3;
    combined.meshes = {placed_cube, placed_sphere, placed_cylinder, placed_extrusion};

    ok = write_model(combined, output_dir / "primitives.glb") && ok;
    return ok ? 0 : 1;
}
