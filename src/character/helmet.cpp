#include "character/helmet.hpp"

#include "character/hard_surface.hpp"
#include "character/mesh_ops.hpp"
#include "geometry/primitives.hpp"

#include <stdexcept>

namespace pcw {
namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::invalid_argument(message);
    }
}

EquipmentPart make_part(const std::string& name, Mesh mesh, const std::string& material) {
    mesh.name = name;
    validate_generated_mesh(mesh, name);
    EquipmentPart part;
    part.name = name;
    part.mesh = std::move(mesh);
    part.material = material;
    return part;
}

Mesh make_box(const std::string& name, Vec3 size, Vec3 center) {
    CubeParams params;
    params.name = name;
    params.size = size;
    params.center = center;
    return make_cube(params);
}

}  // namespace

void validate_helmet_params(const HelmetParams& params) {
    require(params.width > 0.0f && params.height > 0.0f && params.depth > 0.0f,
            "helmet dimensions must be greater than zero");
    require(params.crown_roundness > 0.2f && params.crown_roundness <= 1.0f,
            "helmet crown_roundness must be in (0.2, 1]");
    require(params.visor_width > 0.0f && params.visor_width < params.width, "helmet visor_width is invalid");
    require(params.visor_height > 0.0f && params.visor_height < params.height * 0.25f, "helmet visor_height is invalid");
    require(params.slit_stem >= 0.0f && params.slit_stem < params.height * 0.35f, "helmet slit_stem is invalid");
    require(params.segments >= 8, "helmet segments must be at least 8");
    require(is_finite(params.seat_offset), "helmet seat_offset must be finite");
    require(!params.shell_material.empty(), "helmet shell material must be named");
}

HelmetParams helmet_params_from_humanoid(const HumanoidParams& body) {
    HelmetParams params;
    params.width = body.head_width * 1.22f;
    params.height = body.head_height * 1.30f;
    params.depth = body.head_depth * 1.36f;
    params.visor_width = body.head_width * 0.72f;
    params.seat_offset = {0.0f, -0.08f, 0.0f};
    return params;
}

std::vector<EquipmentPart> make_helmet_parts(const HelmetParams& params) {
    validate_helmet_params(params);

    const float half_h = params.height * 0.5f;
    const float crown = params.crown_roundness;
    const std::vector<Vec2> profile = {
        {0.00f, -half_h},
        {params.width * 0.32f, -half_h},
        {params.width * 0.44f, -half_h * 0.70f},
        {params.width * 0.50f, -half_h * 0.28f},
        {params.width * 0.51f, half_h * 0.08f},
        {params.width * 0.48f, half_h * 0.36f},
        {params.width * 0.36f * crown + params.width * 0.08f, half_h * 0.64f},
        {params.width * 0.16f * crown, half_h * 0.86f},
        {params.width * 0.05f, half_h * 0.96f},
        {0.00f, half_h},
    };

    Mesh shell = make_lathe_mesh("helmet", profile, params.segments);
    scale_mesh(shell, {1.0f, 1.0f, params.depth / params.width});
    translate_mesh(shell, params.seat_offset);

    const float face_z = params.seat_offset.z + params.depth * 0.52f;
    const float visor_y = params.seat_offset.y + params.visor_y;
    Mesh visor;
    visor.name = "helmet";
    append_mesh(visor, make_box("visor_brow", {params.visor_width, params.visor_height * 2.0f, 0.012f},
                                {0.0f, visor_y + params.visor_height * 1.6f, face_z}));
    append_mesh(visor, make_box("visor_bevor", {params.visor_width * 0.96f, params.height * 0.16f, 0.012f},
                                {0.0f, visor_y - params.height * 0.12f, face_z}));
    append_mesh(visor, make_box("visor_left", {0.018f, params.visor_height * 1.2f, 0.012f},
                                {-params.visor_width * 0.5f + 0.009f, visor_y, face_z}));
    append_mesh(visor, make_box("visor_right", {0.018f, params.visor_height * 1.2f, 0.012f},
                                {params.visor_width * 0.5f - 0.009f, visor_y, face_z}));
    if (params.slit_stem > 0.0f) {
        append_mesh(visor, make_box("visor_stem_left", {0.010f, params.slit_stem, 0.012f},
                                    {-0.012f, visor_y - params.slit_stem * 0.5f, face_z}));
        append_mesh(visor, make_box("visor_stem_right", {0.010f, params.slit_stem, 0.012f},
                                    {0.012f, visor_y - params.slit_stem * 0.5f, face_z}));
    }
    append_mesh(shell, visor);

    std::vector<EquipmentPart> parts;
    parts.push_back(make_part("helmet", std::move(shell), params.shell_material));

    if (params.ridges) {
        Mesh ridges;
        ridges.name = "helmet_ridge";
        append_mesh(ridges, make_box("ridge_brow", {params.width * 0.70f, 0.010f, 0.008f},
                                     {0.0f, visor_y + params.visor_height * 2.6f, face_z + 0.004f}));
        append_mesh(ridges, make_box("ridge_left", {0.008f, params.height * 0.34f, 0.008f},
                                     {-params.width * 0.30f, params.seat_offset.y + params.height * 0.04f,
                                      params.seat_offset.z + params.depth * 0.16f}));
        append_mesh(ridges, make_box("ridge_right", {0.008f, params.height * 0.34f, 0.008f},
                                     {params.width * 0.30f, params.seat_offset.y + params.height * 0.04f,
                                      params.seat_offset.z + params.depth * 0.16f}));
        parts.push_back(make_part("helmet_ridge", std::move(ridges), params.ridge_material));
    }

    if (params.trim) {
        Mesh trim;
        trim.name = "helmet_trim";
        Mesh brow = make_ring_mesh("trim_brow", params.width * 0.50f, params.width * 0.46f, 0.010f, params.segments);
        scale_mesh(brow, {1.0f, 1.0f, params.depth / params.width});
        translate_mesh(brow, params.seat_offset + Vec3{0.0f, params.visor_y + params.visor_height * 2.6f, 0.0f});
        Mesh lower = make_ring_mesh("trim_lower", params.width * 0.42f, params.width * 0.38f, 0.008f, params.segments);
        scale_mesh(lower, {1.0f, 1.0f, params.depth / params.width});
        translate_mesh(lower, params.seat_offset + Vec3{0.0f, -params.height * 0.42f, 0.0f});
        append_mesh(trim, brow);
        append_mesh(trim, lower);
        append_mesh(trim, make_box("trim_slit", {params.visor_width + 0.012f, 0.005f, 0.008f},
                                   {0.0f, visor_y + params.visor_height * 1.15f, face_z + 0.008f}));
        parts.push_back(make_part("helmet_trim", std::move(trim), params.trim_material));
    }

    return parts;
}

EquipmentItem make_helmet_item(const std::string& attachment, const HelmetParams& params) {
    EquipmentItem item;
    item.name = "helmet";
    item.attachment = attachment;
    item.material = params.shell_material;
    item.parts = make_helmet_parts(params);
    if (!item.parts.empty()) {
        item.mesh = item.parts.front().mesh;
    }
    return item;
}

}  // namespace pcw
