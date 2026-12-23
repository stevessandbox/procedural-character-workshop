#include "export/glb.hpp"
#include "geometry/validate.hpp"
#include "humanoid/humanoid.hpp"
#include "humanoid/params.hpp"

#include <cgltf.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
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

struct Bounds {
    pcw::Vec3 min{std::numeric_limits<float>::max(), std::numeric_limits<float>::max(),
                  std::numeric_limits<float>::max()};
    pcw::Vec3 max{-std::numeric_limits<float>::max(), -std::numeric_limits<float>::max(),
                  -std::numeric_limits<float>::max()};
};

void include_point(Bounds& bounds, pcw::Vec3 point) {
    bounds.min.x = std::min(bounds.min.x, point.x);
    bounds.min.y = std::min(bounds.min.y, point.y);
    bounds.min.z = std::min(bounds.min.z, point.z);
    bounds.max.x = std::max(bounds.max.x, point.x);
    bounds.max.y = std::max(bounds.max.y, point.y);
    bounds.max.z = std::max(bounds.max.z, point.z);
}

Bounds model_bounds(const pcw::Model& model) {
    Bounds bounds;
    for (const pcw::Mesh& mesh : model.meshes) {
        for (const pcw::Vertex& vertex : mesh.vertices) {
            include_point(bounds, vertex.position);
        }
    }
    return bounds;
}

const pcw::Mesh* find_part(const pcw::Model& model, const char* name) {
    for (const pcw::Mesh& mesh : model.meshes) {
        if (mesh.name == name) {
            return &mesh;
        }
    }
    return nullptr;
}

Bounds mesh_bounds(const pcw::Mesh& mesh) {
    Bounds bounds;
    for (const pcw::Vertex& vertex : mesh.vertices) {
        include_point(bounds, vertex.position);
    }
    return bounds;
}

bool throws_humanoid_error(void (*fn)()) {
    try {
        fn();
        return false;
    } catch (const pcw::HumanoidError&) {
        return true;
    }
}

pcw::HumanoidParams alternate_params() {
    pcw::HumanoidParams params;
    params.head_height = 0.26f;
    params.head_width = 0.20f;
    params.head_depth = 0.22f;
    params.neck_length = 0.10f;
    params.shoulder_width = 0.52f;
    params.chest_width = 0.42f;
    params.chest_depth = 0.26f;
    params.waist_width = 0.34f;
    params.waist_depth = 0.22f;
    params.torso_length = 0.56f;
    params.pelvis_width = 0.40f;
    params.pelvis_height = 0.22f;
    params.pelvis_depth = 0.24f;
    params.upper_arm_length = 0.34f;
    params.lower_arm_length = 0.30f;
    params.arm_radius = 0.055f;
    params.hand_length = 0.20f;
    params.hand_width = 0.10f;
    params.upper_leg_length = 0.52f;
    params.lower_leg_length = 0.48f;
    params.leg_radius = 0.085f;
    params.foot_length = 0.30f;
    params.foot_width = 0.12f;
    params.foot_height = 0.09f;
    params.arm_drop_degrees = 16.0f;
    params.height = pcw::humanoid_crown_height(params);
    return params;
}

void check_generated_humanoid(const pcw::HumanoidParams& params, const std::string& label) {
    const pcw::Model model = pcw::make_humanoid(params);
    const pcw::HumanoidLayout layout = pcw::layout_humanoid(params);
    expect_true(pcw::validate_model(model).ok(), label + " model validates");
    expect_true(model.meshes.size() == pcw::humanoid_part_names().size(),
                label + " has the expected part count");
    expect_true(model.materials.size() == 8, label + " has region materials");

    for (const char* name : pcw::humanoid_part_names()) {
        const pcw::Mesh* part = find_part(model, name);
        expect_true(part != nullptr, label + " contains " + name);
        if (part != nullptr) {
            expect_true(pcw::validate_mesh(*part).ok(), label + " part validates: " + name);
        }
    }

    const Bounds bounds = model_bounds(model);
    expect_true(std::fabs(bounds.min.y) < 0.002f, label + " stands on the ground plane");
    expect_true(std::fabs(bounds.max.y - params.height) < pcw::kHumanoidHeightTolerance + 0.01f,
                label + " crown matches the requested height");
    expect_true(std::fabs(bounds.min.x + bounds.max.x) < 0.02f, label + " is centred on X");
    expect_true(bounds.max.y - bounds.min.y > params.height * 0.95f, label + " has a standing height");

    expect_true(layout.shoulder_right.x < 0.0f && layout.shoulder_left.x > 0.0f,
                label + " places the right shoulder on -X");
    expect_true(layout.elbow_right.y < layout.shoulder_right.y &&
                    layout.elbow_left.y < layout.shoulder_left.y,
                label + " drops the arms below the shoulders");
    expect_true(std::fabs(layout.wrist_right.x) > params.chest_width * 0.5f + 0.04f &&
                    std::fabs(layout.wrist_left.x) > params.chest_width * 0.5f + 0.04f,
                label + " keeps the hands away from the torso");
    expect_true(layout.ankle_left.x - layout.ankle_right.x > params.shoulder_width * 0.7f,
                label + " places the legs about shoulder-width apart");
    expect_true(layout.foot_left.z > 0.0f && layout.foot_right.z > 0.0f,
                label + " places the feet forward of the ankles");

    const pcw::Mesh* left_foot = find_part(model, "foot_left");
    if (left_foot != nullptr) {
        const Bounds foot = mesh_bounds(*left_foot);
        expect_true(foot.max.z - foot.min.z > foot.max.x - foot.min.x,
                    label + " left foot is longer than it is wide");
        expect_true(foot.max.z > 0.05f, label + " left foot points forward");
    }
}

}  // namespace

int main() {
    const pcw::HumanoidParams defaults;
    expect_true(std::fabs(pcw::humanoid_crown_height(defaults) - defaults.height) <
                    pcw::kHumanoidHeightTolerance,
                "default crown agrees with the default height");
    check_generated_humanoid(defaults, "default");

    const pcw::HumanoidParams alternate = alternate_params();
    check_generated_humanoid(alternate, "alternate");
    expect_true(std::fabs(alternate.height - defaults.height) > 0.05f,
                "alternate proportions change the standing height");

    const pcw::Model default_model = pcw::make_humanoid(defaults);
    const pcw::Model alternate_model = pcw::make_humanoid(alternate);
    expect_true(model_bounds(alternate_model).max.x > model_bounds(default_model).max.x,
                "broader alternate proportions increase the silhouette width");

    expect_true(throws_humanoid_error([]() {
                    pcw::HumanoidParams params;
                    params.height = -1.0f;
                    pcw::make_humanoid(params);
                }),
                "rejects a negative height");
    expect_true(throws_humanoid_error([]() {
                    pcw::HumanoidParams params;
                    params.upper_arm_length = 0.0f;
                    pcw::make_humanoid(params);
                }),
                "rejects a zero upper-arm length");
    expect_true(throws_humanoid_error([]() {
                    pcw::HumanoidParams params;
                    params.shoulder_width = 0.20f;
                    params.chest_width = 0.40f;
                    pcw::make_humanoid(params);
                }),
                "rejects shoulders narrower than the chest");
    expect_true(throws_humanoid_error([]() {
                    pcw::HumanoidParams params;
                    params.leg_radius = 0.20f;
                    pcw::make_humanoid(params);
                }),
                "rejects legs that would intersect");
    expect_true(throws_humanoid_error([]() {
                    pcw::HumanoidParams params;
                    params.height = 3.0f;
                    pcw::make_humanoid(params);
                }),
                "rejects a height that does not match the body lengths");
    expect_true(throws_humanoid_error([]() {
                    pcw::HumanoidParams params;
                    params.arm_drop_degrees = 0.0f;
                    pcw::make_humanoid(params);
                }),
                "rejects a non A-pose arm angle");

    const std::filesystem::path output =
        std::filesystem::temp_directory_path() / "pcw_stage2_humanoid.glb";
    const pcw::ExportResult exported = pcw::export_glb(default_model, output.string());
    expect_true(exported.ok, std::string("exports the default humanoid") +
                                 (exported.ok ? "" : " (" + exported.error + ")"));

    std::ifstream in(output, std::ios::binary);
    char magic[4] = {};
    in.read(magic, 4);
    expect_true(in.good() && magic[0] == 'g' && magic[1] == 'l' && magic[2] == 'T' && magic[3] == 'F',
                "exported humanoid has GLB magic");

    cgltf_options options{};
    cgltf_data* data = nullptr;
    const cgltf_result parse_result = cgltf_parse_file(&options, output.string().c_str(), &data);
    expect_true(parse_result == cgltf_result_success, "exported humanoid parses as glTF");
    if (parse_result == cgltf_result_success) {
        expect_true(cgltf_load_buffers(&options, data, output.string().c_str()) == cgltf_result_success,
                    "exported humanoid loads buffers");
        expect_true(cgltf_validate(data) == cgltf_result_success, "exported humanoid passes cgltf_validate");
        expect_true(data->meshes_count == 16, "exported humanoid contains 16 meshes");
        expect_true(data->materials_count == 8, "exported humanoid contains 8 materials");
        cgltf_free(data);
    }

    if (g_failures != 0) {
        std::cerr << g_failures << " humanoid test(s) failed\n";
        return 1;
    }
    std::cout << "All humanoid tests passed\n";
    return 0;
}
