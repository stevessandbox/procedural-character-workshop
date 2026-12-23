#include "character/plate_armour.hpp"

#include "character/hard_surface.hpp"
#include "character/mesh_ops.hpp"
#include "skeleton/transform.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>
#include <vector>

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

std::vector<float> lerp_radii(float start, float end, int rings) {
    std::vector<float> radii(static_cast<std::size_t>(rings) + 1);
    for (int ring = 0; ring <= rings; ++ring) {
        const float t = static_cast<float>(ring) / static_cast<float>(rings);
        radii[static_cast<std::size_t>(ring)] = start + (end - start) * t;
    }
    return radii;
}

std::vector<float> swell_radii(float start, float mid, float end, int rings) {
    std::vector<float> radii(static_cast<std::size_t>(rings) + 1);
    for (int ring = 0; ring <= rings; ++ring) {
        const float t = static_cast<float>(ring) / static_cast<float>(rings);
        if (t < 0.5f) {
            radii[static_cast<std::size_t>(ring)] = start + (mid - start) * (t * 2.0f);
        } else {
            radii[static_cast<std::size_t>(ring)] = mid + (end - mid) * ((t - 0.5f) * 2.0f);
        }
    }
    return radii;
}

Mesh make_pauldron_shell(const std::string& name, Vec3 shoulder, Vec3 elbow, float sign, float scale, float clearance,
                         float thickness, float curvature) {
    const Vec3 along = normalize(elbow - shoulder);
    const Vec3 outward{sign, 0.22f, 0.06f};
    const Vec3 top = shoulder + Vec3{sign * 0.018f, 0.078f * scale, 0.004f} - along * 0.008f;
    const Vec3 bottom = shoulder + along * (0.138f * scale) + Vec3{sign * 0.042f * scale, -0.006f, 0.0f};
    const std::vector<float> radii = swell_radii((0.108f + clearance) * scale * curvature,
                                                 (0.128f + clearance) * scale * curvature,
                                                 (0.112f + clearance) * scale, 5);
    Mesh shell = make_shaped_wrap_mesh(name, top, bottom, radii, thickness, 250.0f, 16, wrap_opening_inward(sign), 1.10f,
                                       0.90f, 0.010f * scale);
    Mesh cap = make_convex_disc_mesh(name, 0.146f * scale * curvature, 0.062f * scale, 7, 18);
    rotate_mesh(cap, quat_from_to({0.0f, 1.0f, 0.0f}, normalize(outward)));
    translate_mesh(cap, shoulder + Vec3{sign * 0.050f * scale, 0.058f * scale, 0.008f});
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
        const Vec3 start = layout.neck_center + Vec3{0.0f, -body.neck_length * 0.86f, 0.0f};
        const Vec3 end = layout.neck_center + Vec3{0.0f, body.neck_length * 0.36f, 0.0f};
        const float radius = body.neck_radius + clearance + 0.012f;
        const std::vector<float> radii = lerp_radii(radius * 1.22f, radius * 1.04f, 4);
        add_piece(pieces, "gorget", make_shaped_wrap_mesh("gorget", start, end, radii, thickness, 328.0f, 16, 0.0f, 1.04f, 0.96f),
                  params.steel_material, "neck", true);
    }

    if (params.breastplate) {
        const float y_top = layout.torso_center.y + body.torso_length * 0.40f;
        const float y_hem = layout.torso_center.y - body.torso_length * 0.34f;
        const float chest_rx = body.chest_width * 0.56f + clearance;
        const float chest_rz = body.chest_depth * 0.82f * curve + clearance;
        const float waist_rx = body.waist_width * 0.58f + clearance;
        const float waist_rz = body.waist_depth * 0.58f * curve + clearance;
        const std::vector<TorsoPlateSample> samples = {
            {y_top, chest_rx * 0.86f, chest_rz * 0.74f, 0.006f},
            {y_top - (y_top - y_hem) * 0.18f, chest_rx * 0.98f, chest_rz * 0.96f, 0.016f},
            {y_top - (y_top - y_hem) * 0.38f, chest_rx, chest_rz, 0.028f},
            {y_top - (y_top - y_hem) * 0.58f, chest_rx * 0.92f, chest_rz * 0.84f, 0.014f},
            {y_top - (y_top - y_hem) * 0.80f, waist_rx * 1.04f, waist_rz * 1.04f, 0.006f},
            {y_hem, waist_rx * 0.98f, waist_rz * 0.96f, 0.004f},
        };
        add_piece(pieces, "breastplate",
                  make_torso_plate_mesh("breastplate", 0.0f, 0.0f, samples, thickness, 238.0f, true, 18, 0.038f),
                  params.steel_material, "chest", true);
        if (params.trim) {
            const float front_top = samples[1].radius_z + samples[1].keel + 0.004f;
            const float front_hem = samples.back().radius_z + samples.back().keel + 0.004f;
            Mesh ridge = make_oriented_cylinder_mesh("breastplate_trim", {0.0f, samples[1].y, front_top},
                                                     {0.0f, y_hem - 0.028f, front_hem}, 0.006f, 8);
            add_piece(pieces, "breastplate_trim", std::move(ridge), params.trim_material, "chest", true);
        }
    }

    if (params.backplate) {
        const float y_top = layout.torso_center.y + body.torso_length * 0.36f;
        const float y_hem = layout.torso_center.y - body.torso_length * 0.30f;
        const float chest_rx = body.chest_width * 0.54f + clearance;
        const float chest_rz = body.chest_depth * 0.58f * curve + clearance;
        const float waist_rx = body.waist_width * 0.56f + clearance;
        const float waist_rz = body.waist_depth * 0.54f * curve + clearance;
        const std::vector<TorsoPlateSample> samples = {
            {y_top, chest_rx * 0.90f, chest_rz * 0.86f, 0.002f},
            {y_top - (y_top - y_hem) * 0.28f, chest_rx, chest_rz, 0.008f},
            {y_top - (y_top - y_hem) * 0.58f, chest_rx * 0.94f, chest_rz * 0.92f, 0.006f},
            {y_hem, waist_rx, waist_rz, 0.003f},
        };
        add_piece(pieces, "backplate",
                  make_torso_plate_mesh("backplate", 0.0f, 0.0f, samples, thickness, 228.0f, false, 16, 0.018f),
                  params.steel_material, "chest", true);
    }

    if (params.faulds) {
        const float waist_y = layout.torso_center.y - body.torso_length * 0.32f;
        for (int i = 0; i < params.fauld_count; ++i) {
            const float t = static_cast<float>(i);
            const float y_top = waist_y - t * 0.036f + 0.034f;
            const float y_hem = y_top - 0.070f;
            const float grow = t * 0.008f;
            const std::string name = "fauld_" + std::to_string(i);
            const std::vector<TorsoPlateSample> samples = {
                {y_top, body.waist_width * 0.58f + clearance + grow, body.waist_depth * 0.62f * curve + clearance + grow,
                 0.003f},
                {y_hem, body.pelvis_width * 0.56f + clearance + grow, body.pelvis_depth * 0.58f * curve + clearance + grow,
                 0.004f},
            };
            add_piece(pieces, name, make_torso_plate_mesh(name, 0.0f, 0.0f, samples, thickness, 252.0f, true, 16, 0.012f),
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
                const float t0 = 0.10f + static_cast<float>(lame) * 0.068f;
                const float t1 = t0 + 0.092f;
                const std::string name = std::string("pauldron_lame_") + side.suffix + "_" + std::to_string(lame);
                const float lame_r = arm_r + 0.040f * scale - static_cast<float>(lame) * 0.005f;
                add_piece(pieces, name,
                          place(make_shaped_wrap_mesh(name, side.shoulder + arm * (body.upper_arm_length * t0),
                                                      side.shoulder + arm * (body.upper_arm_length * t1),
                                                      lerp_radii(lame_r, lame_r - 0.008f, 2), thickness, 256.0f, 12,
                                                      opening, 1.06f, 0.92f, 0.006f)),
                          params.detail_material, std::string("shoulder_") + side.suffix, true);
            }
        }

        if (params.rerebraces) {
            const std::string name = std::string("rerebrace_") + side.suffix;
            add_piece(pieces, name,
                      place(make_shaped_wrap_mesh(name, side.shoulder + arm * (body.upper_arm_length * 0.22f),
                                                  side.elbow - arm * 0.028f,
                                                  swell_radii(arm_r + 0.016f, arm_r + 0.020f, arm_r + 0.008f, 5),
                                                  thickness, 300.0f, 14, opening, 1.10f, 0.88f, 0.008f)),
                      params.steel_material, std::string("shoulder_") + side.suffix, true);
        }

        if (params.couters) {
            const std::string name = std::string("couter_") + side.suffix;
            add_piece(pieces, name,
                      place(make_shaped_wrap_mesh(name, side.elbow - arm * 0.074f, side.elbow + forearm * 0.074f,
                                                  swell_radii(arm_r + 0.024f * scale, arm_r + 0.040f * scale,
                                                              arm_r + 0.022f * scale, 4),
                                                  thickness, 286.0f, 14, opening, 1.12f, 0.90f, 0.012f)),
                      params.detail_material, std::string("elbow_") + side.suffix, true);
        }

        if (params.vambraces) {
            const std::string name = std::string("vambrace_") + side.suffix;
            add_piece(pieces, name,
                      place(make_shaped_wrap_mesh(name, side.elbow + forearm * 0.030f, side.wrist - forearm * 0.012f,
                                                  swell_radii(arm_r + 0.012f, arm_r + 0.008f, arm_r * 0.88f, 5), thickness,
                                                  304.0f, 14, opening, 1.08f, 0.88f, 0.007f)),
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
                      place(make_shaped_wrap_mesh(cuff, side.wrist - forearm * 0.034f, side.wrist + forearm * 0.038f,
                                                  lerp_radii(arm_r * 0.92f, arm_r * 1.06f, 3), thickness, 322.0f, 12,
                                                  opening, 1.04f, 0.96f)),
                      params.detail_material, std::string("wrist_") + side.suffix, true);
        }

        if (params.cuisses) {
            const std::string name = std::string("cuisse_") + side.suffix;
            add_piece(pieces, name,
                      place(make_shaped_wrap_mesh(name, side.hip + thigh * 0.036f, side.knee - thigh * 0.030f,
                                                  swell_radii(leg_r + 0.020f, leg_r + 0.016f, leg_r + 0.008f, 6),
                                                  thickness, 304.0f, 16, opening, 1.12f, 0.88f, 0.010f)),
                      params.steel_material, std::string("hip_") + side.suffix, true);
        }

        if (params.poleyns) {
            const std::string name = std::string("poleyn_") + side.suffix;
            add_piece(pieces, name,
                      place(make_shaped_wrap_mesh(name, side.knee - thigh * 0.084f, side.knee + shin * 0.084f,
                                                  swell_radii(leg_r + 0.026f * scale, leg_r + 0.044f * scale,
                                                              leg_r + 0.024f * scale, 4),
                                                  thickness, 286.0f, 14, opening, 1.14f, 0.90f, 0.014f)),
                      params.detail_material, std::string("knee_") + side.suffix, true);
        }

        if (params.greaves) {
            const std::string name = std::string("greave_") + side.suffix;
            add_piece(pieces, name,
                      place(make_shaped_wrap_mesh(name, side.knee + shin * 0.030f, side.ankle - shin * 0.010f,
                                                  swell_radii(leg_r + 0.010f, leg_r + 0.016f, leg_r * 0.86f, 6), thickness,
                                                  304.0f, 16, opening, 1.06f, 0.92f, 0.006f)),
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
                          place(make_shaped_wrap_mesh(name, pcw::lerp(heel, toe, t0), pcw::lerp(heel, toe, std::min(t1, 1.0f)),
                                                      lerp_radii((body.foot_width * 0.64f + clearance) * scale,
                                                                 (body.foot_width * 0.50f + clearance) * scale, 2),
                                                      thickness, 258.0f, 12, 90.0f, 1.08f, 0.86f)),
                          lame == 0 ? params.steel_material : params.detail_material,
                          std::string("foot_") + side.suffix, true);
            }
        }
    }

    return pieces;
}

}  // namespace pcw
