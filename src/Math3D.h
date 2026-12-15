#pragma once

#include <cmath>

// Owner: Member 1 (Tech Lead — Physics & Core Engine)
// Lightweight 3D vector and angle helpers shared across all modules.

constexpr float PI_F = 3.14159265358979323846f;
constexpr float DEG_TO_RAD = PI_F / 180.0f;
constexpr float RAD_TO_DEG = 180.0f / PI_F;

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

inline Vec3 operator+(const Vec3& a, const Vec3& b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

inline Vec3 operator-(const Vec3& a, const Vec3& b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

inline Vec3 operator*(const Vec3& v, float s) {
    return {v.x * s, v.y * s, v.z * s};
}

inline Vec3& operator+=(Vec3& a, const Vec3& b) {
    return a = a + b;
}

inline float dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline Vec3 cross(const Vec3& a, const Vec3& b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

inline float length(const Vec3& v) {
    return std::sqrt(dot(v, v));
}

inline float distance(const Vec3& a, const Vec3& b) {
    return length(a - b);
}

// Returns the zero vector for (near-)zero input instead of dividing by zero.
inline Vec3 normalize(const Vec3& v) {
    const float len = length(v);
    return (len < 1e-6f) ? Vec3{} : v * (1.0f / len);
}

// Blends from `a` to `b` as `t` goes from 0 to 1.
inline float mix(float a, float b, float t) {
    return a + (b - a) * t;
}

inline Vec3 mix(const Vec3& a, const Vec3& b, float t) {
    return a + (b - a) * t;
}

// 0 below `low`, 1 above `high`, and a smooth S-curve in between.
inline float smoothstep(float low, float high, float x) {
    const float t = std::fmin(std::fmax((x - low) / (high - low), 0.0f), 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// Wraps any angle into [-180, 180] degrees.
inline float wrapDegrees(float deg) {
    return std::remainder(deg, 360.0f);
}
