#pragma once

#include "geometry/math.hpp"

#include <cmath>

namespace pcw {

// Quaternion stored as glTF does: x, y, z, w.
struct Quat {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 1.0f;
};

// Column-major 4x4 matrix, matching glTF.
// A point is transformed as p' = M * p.
// Composition is parent_global * local.
struct Mat4 {
    float m[16] = {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1,
    };
};

struct Transform {
    Vec3 translation;
    Quat rotation;
    Vec3 scale{1.0f, 1.0f, 1.0f};
};

inline Quat quat_normalize(Quat q) {
    const float len = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (len <= 0.0f) {
        return {};
    }
    return {q.x / len, q.y / len, q.z / len, q.w / len};
}

inline Quat quat_conjugate(Quat q) {
    return {-q.x, -q.y, -q.z, q.w};
}

inline Quat quat_multiply(Quat a, Quat b) {
    return {
        a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
        a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
        a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
        a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
    };
}

inline Vec3 quat_rotate(Quat q, Vec3 v) {
    const Quat p{v.x, v.y, v.z, 0.0f};
    const Quat r = quat_multiply(quat_multiply(q, p), quat_conjugate(q));
    return {r.x, r.y, r.z};
}

inline float quat_dot(Quat a, Quat b) {
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

inline Vec3 lerp(Vec3 a, Vec3 b, float t) {
    return a + (b - a) * t;
}

// Shortest-path spherical interpolation. `q` and `-q` represent the same rotation.
inline Quat quat_slerp(Quat a, Quat b, float t) {
    a = quat_normalize(a);
    b = quat_normalize(b);
    float dot = quat_dot(a, b);
    if (dot < 0.0f) {
        b = {-b.x, -b.y, -b.z, -b.w};
        dot = -dot;
    }
    if (dot > 0.9995f) {
        return quat_normalize({a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t,
                               a.w + (b.w - a.w) * t});
    }
    const float theta = std::acos(dot < -1.0f ? -1.0f : (dot > 1.0f ? 1.0f : dot));
    const float sine = std::sin(theta);
    const float wa = std::sin((1.0f - t) * theta) / sine;
    const float wb = std::sin(t * theta) / sine;
    return quat_normalize({a.x * wa + b.x * wb, a.y * wa + b.y * wb, a.z * wa + b.z * wb, a.w * wa + b.w * wb});
}

inline Quat quat_from_axis_angle(Vec3 axis, float radians) {
    const Vec3 n = normalize(axis);
    const float half = radians * 0.5f;
    const float s = std::sin(half);
    return quat_normalize({n.x * s, n.y * s, n.z * s, std::cos(half)});
}

inline Mat4 mat4_identity() {
    return {};
}

inline Mat4 mat4_multiply(const Mat4& a, const Mat4& b) {
    Mat4 out;
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
            out.m[col * 4 + row] =
                a.m[0 * 4 + row] * b.m[col * 4 + 0] + a.m[1 * 4 + row] * b.m[col * 4 + 1] +
                a.m[2 * 4 + row] * b.m[col * 4 + 2] + a.m[3 * 4 + row] * b.m[col * 4 + 3];
        }
    }
    return out;
}

inline Vec3 mat4_transform_point(const Mat4& m, Vec3 p) {
    return {
        m.m[0] * p.x + m.m[4] * p.y + m.m[8] * p.z + m.m[12],
        m.m[1] * p.x + m.m[5] * p.y + m.m[9] * p.z + m.m[13],
        m.m[2] * p.x + m.m[6] * p.y + m.m[10] * p.z + m.m[14],
    };
}

inline Vec3 mat4_translation(const Mat4& m) {
    return {m.m[12], m.m[13], m.m[14]};
}

inline Vec3 mat4_axis(const Mat4& m, int axis) {
    return {m.m[axis * 4 + 0], m.m[axis * 4 + 1], m.m[axis * 4 + 2]};
}

inline Mat4 mat4_from_trs(const Transform& transform) {
    const Quat q = quat_normalize(transform.rotation);
    const float xx = q.x * q.x;
    const float yy = q.y * q.y;
    const float zz = q.z * q.z;
    const float xy = q.x * q.y;
    const float xz = q.x * q.z;
    const float yz = q.y * q.z;
    const float wx = q.w * q.x;
    const float wy = q.w * q.y;
    const float wz = q.w * q.z;

    Mat4 out;
    out.m[0] = (1.0f - 2.0f * (yy + zz)) * transform.scale.x;
    out.m[1] = (2.0f * (xy + wz)) * transform.scale.x;
    out.m[2] = (2.0f * (xz - wy)) * transform.scale.x;
    out.m[3] = 0.0f;
    out.m[4] = (2.0f * (xy - wz)) * transform.scale.y;
    out.m[5] = (1.0f - 2.0f * (xx + zz)) * transform.scale.y;
    out.m[6] = (2.0f * (yz + wx)) * transform.scale.y;
    out.m[7] = 0.0f;
    out.m[8] = (2.0f * (xz + wy)) * transform.scale.z;
    out.m[9] = (2.0f * (yz - wx)) * transform.scale.z;
    out.m[10] = (1.0f - 2.0f * (xx + yy)) * transform.scale.z;
    out.m[11] = 0.0f;
    out.m[12] = transform.translation.x;
    out.m[13] = transform.translation.y;
    out.m[14] = transform.translation.z;
    out.m[15] = 1.0f;
    return out;
}

// Inverse of an affine transform whose last row is (0, 0, 0, 1).
inline Mat4 mat4_inverse_affine(const Mat4& m) {
    const float a00 = m.m[0];
    const float a10 = m.m[1];
    const float a20 = m.m[2];
    const float a01 = m.m[4];
    const float a11 = m.m[5];
    const float a21 = m.m[6];
    const float a02 = m.m[8];
    const float a12 = m.m[9];
    const float a22 = m.m[10];

    const float c00 = a11 * a22 - a12 * a21;
    const float c01 = a12 * a20 - a10 * a22;
    const float c02 = a10 * a21 - a11 * a20;
    const float det = a00 * c00 + a01 * c01 + a02 * c02;
    if (std::fabs(det) <= 1.0e-12f) {
        return mat4_identity();
    }
    const float inv_det = 1.0f / det;

    Mat4 out;
    out.m[0] = c00 * inv_det;
    out.m[1] = c01 * inv_det;
    out.m[2] = c02 * inv_det;
    out.m[3] = 0.0f;
    out.m[4] = (a02 * a21 - a01 * a22) * inv_det;
    out.m[5] = (a00 * a22 - a02 * a20) * inv_det;
    out.m[6] = (a01 * a20 - a00 * a21) * inv_det;
    out.m[7] = 0.0f;
    out.m[8] = (a01 * a12 - a02 * a11) * inv_det;
    out.m[9] = (a02 * a10 - a00 * a12) * inv_det;
    out.m[10] = (a00 * a11 - a01 * a10) * inv_det;
    out.m[11] = 0.0f;

    const Vec3 t{m.m[12], m.m[13], m.m[14]};
    out.m[12] = -(out.m[0] * t.x + out.m[4] * t.y + out.m[8] * t.z);
    out.m[13] = -(out.m[1] * t.x + out.m[5] * t.y + out.m[9] * t.z);
    out.m[14] = -(out.m[2] * t.x + out.m[6] * t.y + out.m[10] * t.z);
    out.m[15] = 1.0f;
    return out;
}

inline Quat quat_from_basis(Vec3 x, Vec3 y, Vec3 z) {
    const float trace = x.x + y.y + z.z;
    Quat q;
    if (trace > 0.0f) {
        const float s = std::sqrt(trace + 1.0f) * 2.0f;
        q.w = 0.25f * s;
        q.x = (y.z - z.y) / s;
        q.y = (z.x - x.z) / s;
        q.z = (x.y - y.x) / s;
    } else if (x.x > y.y && x.x > z.z) {
        const float s = std::sqrt(1.0f + x.x - y.y - z.z) * 2.0f;
        q.w = (y.z - z.y) / s;
        q.x = 0.25f * s;
        q.y = (y.x + x.y) / s;
        q.z = (z.x + x.z) / s;
    } else if (y.y > z.z) {
        const float s = std::sqrt(1.0f + y.y - x.x - z.z) * 2.0f;
        q.w = (z.x - x.z) / s;
        q.x = (y.x + x.y) / s;
        q.y = 0.25f * s;
        q.z = (z.y + y.z) / s;
    } else {
        const float s = std::sqrt(1.0f + z.z - x.x - y.y) * 2.0f;
        q.w = (x.y - y.x) / s;
        q.x = (z.x + x.z) / s;
        q.y = (z.y + y.z) / s;
        q.z = 0.25f * s;
    }
    return quat_normalize(q);
}

inline Quat quat_from_mat4(const Mat4& m) {
    return quat_from_basis(normalize(mat4_axis(m, 0)), normalize(mat4_axis(m, 1)), normalize(mat4_axis(m, 2)));
}

// Shortest rotation that takes `from` onto `to`.
inline Quat quat_from_to(Vec3 from, Vec3 to) {
    from = normalize(from);
    to = normalize(to);
    const float d = dot(from, to);
    if (d > 0.999999f) {
        return {};
    }
    if (d < -0.999999f) {
        Vec3 axis = cross({1.0f, 0.0f, 0.0f}, from);
        if (length(axis) <= 1.0e-4f) {
            axis = cross({0.0f, 1.0f, 0.0f}, from);
        }
        return quat_from_axis_angle(axis, 3.14159265358979323846f);
    }
    const Vec3 axis = cross(from, to);
    return quat_normalize({axis.x, axis.y, axis.z, 1.0f + d});
}

// Builds a rotation whose local +Y axis follows `direction`.
inline Quat quat_from_y_axis(Vec3 direction) {
    const Vec3 y = normalize(direction);
    const Vec3 reference = std::fabs(y.z) < 0.9f ? Vec3{0.0f, 0.0f, 1.0f} : Vec3{0.0f, 1.0f, 0.0f};
    const Vec3 x = normalize(cross(y, reference));
    const Vec3 z = cross(x, y);
    return quat_from_basis(x, y, z);
}

inline Quat quat_from_z_axis(Vec3 direction) {
    const Vec3 z = normalize(direction);
    const Vec3 reference = std::fabs(z.y) < 0.9f ? Vec3{0.0f, 1.0f, 0.0f} : Vec3{1.0f, 0.0f, 0.0f};
    const Vec3 x = normalize(cross(reference, z));
    const Vec3 y = cross(z, x);
    return quat_from_basis(x, y, z);
}

}  // namespace pcw
