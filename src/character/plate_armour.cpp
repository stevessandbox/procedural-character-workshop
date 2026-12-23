#include "character/plate_armour.hpp"

#include "character/hard_surface.hpp"
#include "character/mesh_ops.hpp"
#include "skeleton/transform.hpp"

#include <algorithm>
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

void add_piece(std::vector<PlateArmourPiece>& pieces, const std::string& name, Mesh mesh, const std::string& material,
               const std::string& bone, bool rigid) {
    mesh.name = name;
    validate_generated_mesh(mesh, name);
    PlateArmourPiece piece;
    piece.name = name;
    piece.mesh = std::move(mesh);
    piece.material = material;
    piece.bone = bone;
    piece.rigid = rigid;
    pieces.push_back(std::move(piece));
}

Vec3 side_offset(float sign, const PlateSideAdjust& adjust) {
    return adjust.offset + Vec3{sign * 0.0f, 0.0f, 0.0f};
}

float wrap_opening_inward(float sign) {
    // Rotate the wrap so the remaining opening faces the body centre.
    return sign > 0.0f ? 90.0f : -90.0f;
}

Mesh make_pauldron_shell(const std::string& name, Vec3 shoulder, Vec3 elbow, float sign, float scale, float clearance,
                         float thickness, float curvature) {
    const Vec3 along = normalize(elbow - shoulder);
    const Vec3 outward{sign, 0.18f, 0.04f};
    const Vec3 top = shoulder + Vec3{sign * 0.026f, 0.070f * scale, 0.0f} - along * 0.012f;
    const Vec3 bottom = shoulder + along * (0.124f * scale) + Vec3{sign * 0.038f * scale, 0.0f, 0.0f};
    Mesh shell = make_wrapped_plate_mesh(name, top, bottom, (0.100f + clearance) * scale * curvature,
                                         (0.116f + clearance) * scale, thickness, 258.0f, 14, 4,
                                         wrap_opening_inward(sign));
    Mesh cap = make_convex_disc_mesh(name, 0.114f * scale * curvature, 0.038f * scale, 5, 16);
    rotate_mesh(cap, quat_from_to({0.0f, 1.0f, 0.0f}, normalize(outward)));
    translate_mesh(cap, shoulder + Vec3{sign * 0.046f * scale, 0.052f * scale, 0.006f});
    append_mesh(shell, cap);
    return shell;
}

}  // namespace

void validate_plate_armour_params(const PlateArmourParams& params) {
    require(is_finite(params.thickness) && params.thickness > 0.004f && params.thickness < 0.04f,
            "plate thickness must be between 0.004 and 0.04 metres");
    require(is_finite(params.clearance) && params.clearance >= 0.0f && params.clearance < 0.05f,
            "plate clearance must be between 0 and 0.05 metres");
    require(is_finite(params.curvature) && params.curvature >= 0.55f && params.curvature <= 1.60f,
            "plate curvature must be between 0.55 and 1.60");
    require(params.fauld_count >= 1 && params.fauld_count <= 6, "fauld count must be between 1 and 6");
    require(params.pauldron_lames >= 1 && params.pauldron_lames <= 5, "pauldron lame count must be between 1 and 5");
    require(params.sabaton_lames >= 1 && params.sabaton_lames <= 5, "sabaton lame count must be between 1 and 5");
    require(is_finite(params.left.scale) && params.left.scale > 0.4f && params.left.scale < 1.8f,
            "left plate scale must be between 0.4 and 1.8");
    require(is_finite(params.right.scale) && params.right.scale > 0.4f && params.right.scale < 1.8f,
            "right plate scale must be between 0.4 and 1.8");
    require(is_finite(params.left.offset) && is_finite(params.right.offset), "plate side offsets must be finite");
    require(!params.steel_material.empty() && !params.detail_material.empty() && !params.trim_material.empty(),
            "plate armour material names must not be empty");
}

PlateArmourParams make_full_plate_armour_params() {
    PlateArmourParams params;
    params.gorget = true;
    params.breastplate = true;
    params.backplate = true;
    params.faulds = true;
    params.pauldrons = true;
    params.rerebraces = true;
    params.couters = true;
    params.vambraces = true;
    params.gauntlets = true;
    params.cuisses = true;
    params.poleyns = true;
    params.greaves = true;
    params.sabatons = true;
    return params;
}

bool plate_armour_enabled(const PlateArmourParams& params) {
    return params.gorget || params.breastplate || params.backplate || params.faulds || params.pauldrons ||
           params.rerebraces || params.couters || params.vambraces || params.gauntlets || params.cuisses ||
           params.poleyns || params.greaves || params.sabatons;
}

std::vector<PlateArmourPiece> make_plate_armour(const HumanoidParams& body, const HandParams& hands,
                                                const PlateArmourParams& params) {
    validate_humanoid_params(body);
    validate_hand_params(hands);
    validate_plate_armour_params(params);

    const HumanoidLayout layout = layout_humanoid(body);
    std::vector<PlateArmourPiece> pieces;
    const float thickness = params.thickness;
    const float clearance = params.clearance;
    const float curve = params.curvature;

    if (params.gorget) {
        const Vec3 start = layout.neck_center + Vec3{0.0f, -body.neck_length * 0.78f, 0.0f};
        const Vec3 end = layout.neck_center + Vec3{0.0f, body.neck_length * 0.38f, 0.0f};
        const float radius = body.neck_radius + clearance + 0.012f;
        add_piece(pieces, "gorget",
                  make_wrapped_plate_mesh("gorget", start, end, radius * 1.16f, radius * 1.02f, thickness, 320.0f, 16, 3),
                  params.steel_material, "neck", true);
    }

    if (params.breastplate) {
        const Vec3 center = layout.torso_center + Vec3{0.0f, body.torso_length * 0.06f, 0.0f};
        const float height = body.torso_length * 0.70f;
        add_piece(pieces, "breastplate",
                  make_elliptical_shell_mesh("breastplate", center, body.chest_width * 0.54f + clearance,
                                             body.chest_depth * 0.58f * curve + clearance,
                                             body.waist_width * 0.56f + clearance,
                                             body.waist_depth * 0.58f * curve + clearance, height, thickness, 228.0f,
                                             true, 16, 7),
                  params.steel_material, "chest", true);
        if (params.trim) {
            Mesh ridge = make_oriented_cylinder_mesh("breastplate_trim", center + Vec3{0.0f, height * 0.42f, 0.0f},
                                                     center + Vec3{0.0f, -height * 0.42f, body.chest_depth * 0.08f},
                                                     0.008f, 8);
            add_piece(pieces, "breastplate_trim", std::move(ridge), params.trim_material, "chest", true);
        }
    }

    if (params.backplate) {
        const Vec3 center = layout.torso_center + Vec3{0.0f, body.torso_length * 0.04f, 0.0f};
        add_piece(pieces, "backplate",
                  make_elliptical_shell_mesh("backplate", center, body.chest_width * 0.52f + clearance,
                                             body.chest_depth * 0.52f * curve + clearance,
                                             body.waist_width * 0.54f + clearance,
                                             body.waist_depth * 0.52f * curve + clearance, body.torso_length * 0.66f,
                                             thickness, 220.0f, false, 16, 6),
                  params.steel_material, "chest", true);
    }

    if (params.faulds) {
        const float waist_y = layout.torso_center.y - body.torso_length * 0.34f;
        for (int i = 0; i < params.fauld_count; ++i) {
            const float t = static_cast<float>(i);
            const Vec3 center{0.0f, waist_y - t * 0.038f, 0.0f};
            const float grow = t * 0.008f;
            const std::string name = "fauld_" + std::to_string(i);
            add_piece(pieces, name,
                      make_elliptical_shell_mesh(name, center, body.waist_width * 0.58f + clearance + grow,
                                                 body.waist_depth * 0.62f * curve + clearance + grow,
                                                 body.pelvis_width * 0.56f + clearance + grow,
                                                 body.pelvis_depth * 0.58f * curve + clearance + grow, 0.072f, thickness,
                                                 250.0f, true, 16, 3),
                      i == 0 ? params.steel_material : params.detail_material, "pelvis", true);
        }
    }

    struct Side {
        const char* suffix;
        float sign;
        PlateSideAdjust adjust;
        Vec3 shoulder;
        Vec3 elbow;
        Vec3 wrist;
        Vec3 hip;
        Vec3 knee;
        Vec3 ankle;
        Vec3 foot;
        BodySide body_side;
    };
    const Side sides[2] = {
        {"left", 1.0f, params.left, layout.shoulder_left, layout.elbow_left, layout.wrist_left, layout.hip_left,
         layout.knee_left, layout.ankle_left, layout.foot_left, BodySide::Left},
        {"right", -1.0f, params.right, layout.shoulder_right, layout.elbow_right, layout.wrist_right, layout.hip_right,
         layout.knee_right, layout.ankle_right, layout.foot_right, BodySide::Right},
    };

    for (const Side& side : sides) {
        const float scale = side.adjust.scale;
        const Vec3 offset = side_offset(side.sign, side.adjust);
        const Vec3 arm = normalize(side.elbow - side.shoulder);
        const Vec3 forearm = normalize(side.wrist - side.elbow);
        const Vec3 thigh = normalize(side.knee - side.hip);
        const Vec3 shin = normalize(side.ankle - side.knee);
        const float arm_r = (body.arm_radius + clearance) * scale;
        const float leg_r = (body.leg_radius + clearance) * scale;
        const float opening = wrap_opening_inward(side.sign);

        auto place = [&](Mesh mesh) {
            translate_mesh(mesh, offset);
            return mesh;
        };

        if (params.pauldrons) {
            const std::string pauldron = std::string("pauldron_") + side.suffix;
            add_piece(pieces, pauldron,
                      place(make_pauldron_shell(pauldron, side.shoulder, side.elbow, side.sign, scale, clearance, thickness,
                                                curve)),
                      params.steel_material, std::string("shoulder_") + side.suffix, true);
            for (int lame = 0; lame < params.pauldron_lames; ++lame) {
                const float t0 = 0.08f + static_cast<float>(lame) * 0.070f;
                const float t1 = t0 + 0.090f;
                const std::string name = std::string("pauldron_lame_") + side.suffix + "_" + std::to_string(lame);
                add_piece(pieces, name,
                          place(make_wrapped_plate_mesh(name, side.shoulder + arm * (body.upper_arm_length * t0),
                                                        side.shoulder + arm * (body.upper_arm_length * t1),
                                                        arm_r + 0.036f * scale - static_cast<float>(lame) * 0.004f,
                                                        arm_r + 0.030f * scale - static_cast<float>(lame) * 0.004f,
                                                        thickness, 260.0f, 12, 2, opening)),
                          params.detail_material, std::string("shoulder_") + side.suffix, true);
            }
        }

        if (params.rerebraces) {
            const std::string name = std::string("rerebrace_") + side.suffix;
            add_piece(pieces, name,
                      place(make_wrapped_plate_mesh(name, side.shoulder + arm * (body.upper_arm_length * 0.22f),
                                                    side.elbow - arm * 0.028f, arm_r + 0.012f, arm_r + 0.008f, thickness,
                                                    330.0f, 12, 4, opening)),
                      params.steel_material, std::string("shoulder_") + side.suffix, true);
        }

        if (params.couters) {
            const std::string name = std::string("couter_") + side.suffix;
            add_piece(pieces, name,
                      place(make_wrapped_plate_mesh(name, side.elbow - arm * 0.070f, side.elbow + forearm * 0.070f,
                                                    arm_r + 0.028f * scale, arm_r + 0.026f * scale, thickness, 292.0f, 12,
                                                    3, opening)),
                      params.detail_material, std::string("elbow_") + side.suffix, true);
        }

        if (params.vambraces) {
            const std::string name = std::string("vambrace_") + side.suffix;
            add_piece(pieces, name,
                      place(make_wrapped_plate_mesh(name, side.elbow + forearm * 0.030f, side.wrist - forearm * 0.012f,
                                                    arm_r + 0.010f, arm_r * 0.90f, thickness, 330.0f, 12, 4, opening)),
                      params.steel_material, std::string("elbow_") + side.suffix, true);
        }

        if (params.gauntlets) {
            const HandLayout hand = layout_hand(body, hands, side.body_side);
            const std::string gauntlet = std::string("gauntlet_") + side.suffix;
            Mesh glove = inflate_mesh(make_hand_mesh(hand, hands, gauntlet), 0.007f * scale);
            add_piece(pieces, gauntlet, place(std::move(glove)), params.steel_material,
                      std::string("hand_") + side.suffix, false);

            const std::string cuff = std::string("gauntlet_cuff_") + side.suffix;
            add_piece(pieces, cuff,
                      place(make_wrapped_plate_mesh(cuff, side.wrist - forearm * 0.030f, side.wrist + forearm * 0.034f,
                                                    arm_r * 0.94f, arm_r * 1.00f, thickness, 318.0f, 12, 2, opening)),
                      params.detail_material, std::string("wrist_") + side.suffix, true);
        }

        if (params.cuisses) {
            const std::string name = std::string("cuisse_") + side.suffix;
            add_piece(pieces, name,
                      place(make_wrapped_plate_mesh(name, side.hip + thigh * 0.040f, side.knee - thigh * 0.032f,
                                                    leg_r + 0.014f, leg_r + 0.008f, thickness, 330.0f, 14, 5, opening)),
                      params.steel_material, std::string("hip_") + side.suffix, true);
        }

        if (params.poleyns) {
            const std::string name = std::string("poleyn_") + side.suffix;
            add_piece(pieces, name,
                      place(make_wrapped_plate_mesh(name, side.knee - thigh * 0.080f, side.knee + shin * 0.080f,
                                                    leg_r + 0.032f * scale, leg_r + 0.030f * scale, thickness, 292.0f, 12,
                                                    3, opening)),
                      params.detail_material, std::string("knee_") + side.suffix, true);
        }

        if (params.greaves) {
            const std::string name = std::string("greave_") + side.suffix;
            add_piece(pieces, name,
                      place(make_wrapped_plate_mesh(name, side.knee + shin * 0.032f, side.ankle - shin * 0.012f,
                                                    leg_r + 0.012f, leg_r * 0.92f, thickness, 330.0f, 14, 5, opening)),
                      params.steel_material, std::string("knee_") + side.suffix, true);
        }

        if (params.sabatons) {
            const Vec3 heel = side.ankle + Vec3{0.0f, body.foot_height * 0.06f, -body.foot_length * 0.10f};
            const Vec3 toe = side.foot + Vec3{0.0f, body.foot_height * 0.04f, body.foot_length * 0.48f};
            for (int lame = 0; lame < params.sabaton_lames; ++lame) {
                const float t0 = static_cast<float>(lame) / static_cast<float>(params.sabaton_lames);
                const float t1 = static_cast<float>(lame + 1) / static_cast<float>(params.sabaton_lames) + 0.12f;
                const std::string name = lame == 0 ? std::string("sabaton_") + side.suffix
                                                   : std::string("sabaton_lame_") + side.suffix + "_" + std::to_string(lame);
                add_piece(pieces, name,
                          place(make_wrapped_plate_mesh(name, pcw::lerp(heel, toe, t0), pcw::lerp(heel, toe, std::min(t1, 1.0f)),
                                                        (body.foot_width * 0.62f + clearance) * scale,
                                                        (body.foot_width * 0.54f + clearance) * scale, thickness, 250.0f,
                                                        12, 2, 90.0f)),
                          lame == 0 ? params.steel_material : params.detail_material,
                          std::string("foot_") + side.suffix, true);
            }
        }
    }

    return pieces;
}

}  // namespace pcw
