#pragma once

#include <array>
#include <cmath>

namespace renzy {

struct Vec2 {
    float x = 0;
    float y = 0;
};

struct Vec3 {
    float x = 0;
    float y = 0;
    float z = 0;

    Vec3 operator+(Vec3 other) const {
        return {x + other.x, y + other.y, z + other.z};
    }

    Vec3 operator-(Vec3 other) const {
        return {x - other.x, y - other.y, z - other.z};
    }

    Vec3 operator*(float scale) const {
        return {x * scale, y * scale, z * scale};
    }
};

struct Vec4 {
    float x = 0;
    float y = 0;
    float z = 0;
    float w = 0;
};

inline float dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline Vec3 cross(Vec3 a, Vec3 b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

// Row-major storage; column-vector convention.
// A * B applies B first, then A.
struct Mat4 {
    std::array<float, 16> m{};

    static Mat4 identity();
    static Mat4 translation(Vec3 offset);
    static Mat4 scale(Vec3 factors);
    static Mat4 rotation_x(float radians);
    static Mat4 rotation_y(float radians);
    static Mat4 rotation_z(float radians);

    Mat4 operator*(const Mat4& rhs) const;

    // Right-handed view, camera looks down -Z. NDC depth is [-1, 1].
    static Mat4 perspective(float fov_y, float aspect,
                            float near_plane, float far_plane);
    static Mat4 look_at(Vec3 eye, Vec3 target, Vec3 up);

    Vec4 transform(Vec4 point) const;

    // Affine transforms only; use transform() for projection.
    Vec3 transform_point(Vec3 point) const;
};

} // namespace renzy
