#include "character/underlayers.hpp"

#include "character/hard_surface.hpp"
#include "character/mesh_ops.hpp"
#include "geometry/conventions.hpp"

#include <cmath>
#include <stdexcept>
#include <utility>

namespace pcw {
namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::invalid_argument(message);
    }
}

void add_piece(std::vector<ClothingPiece>& pieces, const std::string& name, Mesh mesh, const std::string& material) {
    mesh.name = name;
    validate_generated_mesh(mesh, name);
    ClothingPiece piece;
    piece.name = name;
    piece.mesh = std::move(mesh);
    piece.material = material;
    piece.rigid = false;
    pieces.push_back(std::move(piece));
}

Mesh make_padded_torso_mesh(const std::string& name, const HumanoidParams& body, const HumanoidLayout& layout,
                            float padding, float clearance) {
    const float bulk = padding * 0.42f;
    const float rx_top = body.chest_width * 0.50f + clearance + bulk;
    const float rz_top = body.chest_depth * 0.50f + clearance + bulk;
    const float rx_bot = body.waist_width * 0.52f + clearance + bulk * 0.85f;
    const float rz_bot = body.waist_depth * 0.52f + clearance + bulk * 0.85f;
    const float height = body.torso_length * 0.94f;
    const Vec3 center = layout.torso_center + Vec3{0.0f, -body.torso_length * 0.01f, 0.0f};

    Mesh mesh = make_elliptical_shell_mesh(name, center, rx_top, rz_top, rx_bot, rz_bot, height, padding, 214.0f, true, 16,
                                           7);
    Mesh back = make_elliptical_shell_mesh(name, center, rx_top * 0.98f, rz_top * 0.96f, rx_bot * 0.98f, rz_bot * 0.96f,
                                           height * 0.96f, padding * 0.92f, 206.0f, false, 16, 6);
    append_mesh(mesh, back);

    const Vec3 skirt_center{0.0f, layout.pelvis_center.y + body.pelvis_height * 0.18f, 0.0f};
    Mesh skirt = make_elliptical_shell_mesh(name, skirt_center, rx_bot * 1.04f, rz_bot * 1.04f, rx_bot * 1.08f,
                                            rz_bot * 1.06f, body.pelvis_height * 0.58f, padding * 0.80f, 328.0f, true, 16,
                                            3);
    append_mesh(mesh, skirt);
    mesh.name = name;
    return mesh;
}

}  // namespace

void validate_underlayer_params(const UnderlayerParams& params) {
    require(is_finite(params.padding) && params.padding > 0.004f && params.padding < 0.05f,
            "underlayer padding must be between 0.004 and 0.05 metres");
    require(is_finite(params.clearance) && params.clearance >= 0.0f && params.clearance < 0.04f,
            "underlayer clearance must be between 0 and 0.04 metres");
    require(!params.cloth_material.empty() && !params.belt_material.empty(),
            "underlayer material names must not be empty");
}

UnderlayerParams make_full_underlayer_params() {
    UnderlayerParams params;
    params.gambeson = true;
    params.collar = true;
    params.sleeves = true;
    params.hose = true;
    params.belt = true;
    return params;
}

bool underlayers_enabled(const UnderlayerParams& params) {
    return params.gambeson || params.collar || params.sleeves || params.hose || params.belt;
}

std::vector<ClothingPiece> make_underlayers(const HumanoidParams& body, const UnderlayerParams& params) {
    validate_humanoid_params(body);
    validate_underlayer_params(params);

    const HumanoidLayout layout = layout_humanoid(body);
    std::vector<ClothingPiece> pieces;
    const float pad = params.padding;
    const float clear = params.clearance;

    if (params.gambeson) {
        add_piece(pieces, "gambeson", make_padded_torso_mesh("gambeson", body, layout, pad, clear), params.cloth_material);
    }

    if (params.collar) {
        const Vec3 start = layout.neck_center + Vec3{0.0f, -body.neck_length * 0.52f, 0.0f};
        const Vec3 end = layout.neck_center + Vec3{0.0f, body.neck_length * 0.38f, 0.0f};
        const float radius = body.neck_radius + clear + pad * 0.35f;
        add_piece(pieces, "collar",
                  make_wrapped_plate_mesh("collar", start, end, radius * 1.18f, radius * 1.04f, pad * 0.70f, 342.0f, 16, 3),
                  params.cloth_material);
    }

    if (params.sleeves) {
        auto add_sleeve = [&](const char* suffix, Vec3 shoulder, Vec3 elbow, Vec3 wrist) {
            const Vec3 arm = normalize(elbow - shoulder);
            const Vec3 forearm = normalize(wrist - elbow);
            const float upper_r = body.arm_radius + clear + pad * 0.38f;
            const float lower_r = body.arm_radius * 0.90f + clear + pad * 0.32f;
            // Start slightly toward the torso so the inner shoulder meets the gambeson.
            add_piece(pieces, std::string("sleeve_upper_") + suffix,
                      make_wrapped_plate_mesh(std::string("sleeve_upper_") + suffix, shoulder - arm * 0.054f,
                                              elbow + arm * 0.028f, upper_r * 1.18f, upper_r * 0.96f, pad * 0.62f, 350.0f,
                                              12, 5),
                      params.cloth_material);
            // Short cloth yoke covers the inner-shoulder opening without pulling the sleeve off the arm.
            const Vec3 inward{-shoulder.x, 0.0f, 0.0f};
            const Vec3 yoke_start = shoulder + normalize(inward) * 0.084f + Vec3{0.0f, -0.038f, 0.012f};
            const Vec3 yoke_end = shoulder + arm * 0.058f + Vec3{0.0f, -0.016f, 0.006f};
            const float opening = shoulder.x > 0.0f ? 90.0f : -90.0f;
            add_piece(pieces, std::string("sleeve_shoulder_") + suffix,
                      make_wrapped_plate_mesh(std::string("sleeve_shoulder_") + suffix, yoke_start, yoke_end,
                                              upper_r * 1.56f, upper_r * 1.28f, pad * 0.66f, 338.0f, 12, 4, opening),
                      params.cloth_material);
            add_piece(pieces, std::string("sleeve_lower_") + suffix,
                      make_wrapped_plate_mesh(std::string("sleeve_lower_") + suffix, elbow - forearm * 0.026f,
                                              wrist - forearm * 0.012f, lower_r * 1.04f, lower_r * 0.90f, pad * 0.55f,
                                              346.0f, 12, 5),
                      params.cloth_material);
        };
        add_sleeve("left", layout.shoulder_left, layout.elbow_left, layout.wrist_left);
        add_sleeve("right", layout.shoulder_right, layout.elbow_right, layout.wrist_right);
    }

    if (params.hose) {
        const Vec3 waist_center{0.0f, layout.pelvis_center.y + body.pelvis_height * 0.06f, 0.0f};
        add_piece(pieces, "hose_waist",
                  make_elliptical_shell_mesh("hose_waist", waist_center, body.waist_width * 0.52f + clear + pad * 0.32f,
                                             body.waist_depth * 0.52f + clear + pad * 0.32f,
                                             body.pelvis_width * 0.50f + clear + pad * 0.28f,
                                             body.pelvis_depth * 0.50f + clear + pad * 0.28f, body.pelvis_height * 0.70f,
                                             pad * 0.62f, 338.0f, true, 16, 4),
                  params.cloth_material);

        auto add_hose_leg = [&](const char* suffix, Vec3 hip, Vec3 knee) {
            const Vec3 thigh = normalize(knee - hip);
            const float radius = body.leg_radius + clear + pad * 0.30f;
            add_piece(pieces, std::string("hose_") + suffix,
                      make_wrapped_plate_mesh(std::string("hose_") + suffix, hip + thigh * 0.03f, knee - thigh * 0.05f,
                                              radius * 1.04f, radius * 0.94f, pad * 0.58f, 338.0f, 12, 5),
                      params.cloth_material);
        };
        add_hose_leg("left", layout.hip_left, layout.knee_left);
        add_hose_leg("right", layout.hip_right, layout.knee_right);
    }

    if (params.belt) {
        const Vec3 center{0.0f, layout.pelvis_center.y + body.pelvis_height * 0.40f, 0.0f};
        add_piece(pieces, "under_belt",
                  make_elliptical_shell_mesh("under_belt", center, body.waist_width * 0.54f + clear + pad * 0.45f,
                                             body.waist_depth * 0.54f + clear + pad * 0.45f,
                                             body.waist_width * 0.54f + clear + pad * 0.45f,
                                             body.waist_depth * 0.54f + clear + pad * 0.45f, 0.042f, 0.011f, 348.0f, true,
                                             16, 2),
                  params.belt_material);
    }

    return pieces;
}

}  // namespace pcw
