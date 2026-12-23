#include "export/glb.hpp"
#include "geometry/primitives.hpp"

#include <cgltf.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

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

pcw::Model make_model(const pcw::Mesh& mesh, pcw::Vec3 color) {
    pcw::Model model;
    model.name = mesh.name;
    model.meshes.push_back(mesh);
    pcw::Material material;
    material.name = mesh.name + "_material";
    material.base_color = color;
    model.materials.push_back(material);
    return model;
}

bool read_magic(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    char magic[4] = {};
    in.read(magic, 4);
    return in.good() && magic[0] == 'g' && magic[1] == 'l' && magic[2] == 'T' && magic[3] == 'F';
}

}  // namespace

int main() {
    const std::filesystem::path output_dir =
        std::filesystem::temp_directory_path() / "pcw_stage1_export_tests";
    std::filesystem::create_directories(output_dir);

    pcw::ExtrusionParams extrusion;
    extrusion.polygon = {{0.0f, 0.0f}, {0.8f, 0.0f}, {0.8f, 0.3f}, {0.3f, 0.3f}, {0.3f, 0.8f}, {0.0f, 0.8f}};
    extrusion.depth = 0.2f;

    struct Case {
        const char* filename;
        pcw::Model model;
    };

    const Case cases[] = {
        {"cube.glb", make_model(pcw::make_cube(), {0.75f, 0.18f, 0.16f})},
        {"sphere.glb", make_model(pcw::make_uv_sphere(), {0.20f, 0.45f, 0.78f})},
        {"cylinder.glb", make_model(pcw::make_cylinder(), {0.22f, 0.62f, 0.34f})},
        {"extrusion.glb", make_model(pcw::make_extrusion(extrusion), {0.83f, 0.68f, 0.21f})},
    };

    for (const Case& test_case : cases) {
        const std::filesystem::path path = output_dir / test_case.filename;
        const pcw::ExportResult exported = pcw::export_glb(test_case.model, path.string());
        expect_true(exported.ok, std::string("export ") + test_case.filename +
                                     (exported.ok ? "" : " (" + exported.error + ")"));
        expect_true(std::filesystem::exists(path), std::string(test_case.filename) + " exists");
        expect_true(read_magic(path), std::string(test_case.filename) + " has GLB magic");

        cgltf_options options{};
        cgltf_data* data = nullptr;
        const cgltf_result parse_result = cgltf_parse_file(&options, path.string().c_str(), &data);
        expect_true(parse_result == cgltf_result_success, std::string(test_case.filename) + " parses as glTF");
        if (parse_result == cgltf_result_success) {
            const cgltf_result load_result = cgltf_load_buffers(&options, data, path.string().c_str());
            expect_true(load_result == cgltf_result_success,
                        std::string(test_case.filename) + " loads GLB buffers");
            expect_true(cgltf_validate(data) == cgltf_result_success,
                        std::string(test_case.filename) + " passes cgltf_validate");
            expect_true(data->meshes_count == 1, std::string(test_case.filename) + " contains one mesh");
            expect_true(data->materials_count == 1, std::string(test_case.filename) + " contains one material");
            if (data->materials_count == 1 && data->materials[0].has_pbr_metallic_roughness) {
                const float* color = data->materials[0].pbr_metallic_roughness.base_color_factor;
                const pcw::Vec3 expected = test_case.model.materials[0].base_color;
                const bool color_ok = std::abs(color[0] - expected.x) < 1.0e-5f &&
                                      std::abs(color[1] - expected.y) < 1.0e-5f &&
                                      std::abs(color[2] - expected.z) < 1.0e-5f;
                expect_true(color_ok, std::string(test_case.filename) + " preserves base colour");
            } else {
                expect_true(false, std::string(test_case.filename) + " is missing PBR material data");
            }
            if (data->meshes_count == 1 && data->meshes[0].primitives_count == 1) {
                const cgltf_primitive& primitive = data->meshes[0].primitives[0];
                expect_true(primitive.attributes_count >= 3,
                            std::string(test_case.filename) + " has position, normal, and UV attributes");
                expect_true(primitive.indices != nullptr, std::string(test_case.filename) + " has indices");
            }
            cgltf_free(data);
        }
    }

    pcw::Model invalid;
    invalid.meshes.push_back(pcw::make_cube());
    invalid.meshes[0].indices[0] = 1000;
    invalid.materials.push_back(pcw::Material{});
    const pcw::ExportResult rejected =
        pcw::export_glb(invalid, (output_dir / "invalid.glb").string());
    expect_true(!rejected.ok, "export refuses an invalid mesh");

    if (g_failures != 0) {
        std::cerr << g_failures << " export test(s) failed\n";
        return 1;
    }
    std::cout << "All export tests passed\n";
    return 0;
}
