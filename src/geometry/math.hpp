#pragma once

#include <cmath>

namespace pcw {

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

inline Vec3 operator+(Vec3 a, Vec3 b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

inline Vec3 operator-(Vec3 a, Vec3 b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

inline Vec3 operator*(Vec3 v, float s) {
    return {v.x * s, v.y * s, v.z * s};
}

inline Vec3 operator*(float s, Vec3 v) {
    return v * s;
}

inline float dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline Vec3 cross(Vec3 a, Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

inline float length_squared(Vec3 v) {
    return dot(v, v);
}

inline float length(Vec3 v) {
    return std::sqrt(length_squared(v));
}

inline Vec3 normalize(Vec3 v) {
    const float len = length(v);
    if (len <= 0.0f) {
        return {0.0f, 0.0f, 0.0f};
    }
    return v * (1.0f / len);
}

inline bool is_finite(float value) {
    return std::isfinite(value);
}

inline bool is_finite(Vec2 v) {
    return is_finite(v.x) && is_finite(v.y);
}

inline bool is_finite(Vec3 v) {
    return is_finite(v.x) && is_finite(v.y) && is_finite(v.z);
}

}  // namespace pcw
