#include "renzy/math.hpp"

#include <stdexcept>

namespace renzy {

Mat4 Mat4::identity() {
    Mat4 result;
    result.m[0] = result.m[5] = result.m[10] = result.m[15] = 1;
    return result;
}

Mat4 Mat4::translation(Vec3 offset) {
    Mat4 result = identity();
    result.m[3] = offset.x;
    result.m[7] = offset.y;
    result.m[11] = offset.z;
    return result;
}

Mat4 Mat4::scale(Vec3 factors) {
    Mat4 result = identity();
    result.m[0] = factors.x;
    result.m[5] = factors.y;
    result.m[10] = factors.z;
    return result;
}

Mat4 Mat4::rotation_x(float radians) {
    Mat4 result = identity();
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    result.m[5] = c;
    result.m[6] = -s;
    result.m[9] = s;
    result.m[10] = c;
    return result;
}

Mat4 Mat4::rotation_y(float radians) {
    Mat4 result = identity();
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    result.m[0] = c;
    result.m[2] = s;
    result.m[8] = -s;
    result.m[10] = c;
    return result;
}

Mat4 Mat4::rotation_z(float radians) {
    Mat4 result = identity();
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    result.m[0] = c;
    result.m[1] = -s;
    result.m[4] = s;
    result.m[5] = c;
    return result;
}

Mat4 Mat4::operator*(const Mat4& rhs) const {
    Mat4 result;
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            for (int k = 0; k < 4; ++k) {
                result.m[row * 4 + col] +=
                    m[row * 4 + k] * rhs.m[k * 4 + col];
            }
        }
    }
    return result;
}

namespace {

Vec3 normalized(Vec3 v) {
    const double length = std::hypot(
        static_cast<double>(v.x), static_cast<double>(v.y),
        static_cast<double>(v.z));
    if (!std::isfinite(length) || length == 0) {
        throw std::invalid_argument("Invalid camera direction");
    }

    return {
        static_cast<float>(v.x / length),
        static_cast<float>(v.y / length),
        static_cast<float>(v.z / length)
    };
}

} // namespace

Mat4 Mat4::perspective(float fov_y, float aspect,
                       float near_plane, float far_plane) {
    constexpr double pi = 3.141592653589793;
    if (!std::isfinite(fov_y) || !std::isfinite(aspect) ||
        !std::isfinite(near_plane) || !std::isfinite(far_plane) ||
        fov_y <= 0 || fov_y >= pi || aspect <= 0 ||
        near_plane <= 0 || far_plane <= near_plane) {
        throw std::invalid_argument("Invalid perspective parameters");
    }

    const double f = 1.0 / std::tan(fov_y * 0.5);
    const double n = near_plane;
    const double z = far_plane;
    Mat4 result;
    result.m[0] = static_cast<float>(f / aspect);
    result.m[5] = static_cast<float>(f);
    result.m[10] = static_cast<float>(-(z + n) / (z - n));
    result.m[11] = static_cast<float>(-2.0 * z * n / (z - n));
    result.m[14] = -1;

    for (float value : result.m) {
        if (!std::isfinite(value)) {
            throw std::invalid_argument("Perspective matrix overflow");
        }
    }
    return result;
}

Mat4 Mat4::look_at(Vec3 eye, Vec3 target, Vec3 up) {
    const Vec3 forward = normalized(target - eye);
    const Vec3 right = normalized(cross(forward, normalized(up)));
    const Vec3 vertical = cross(right, forward);

    Mat4 result = identity();
    result.m[0] = right.x;
    result.m[1] = right.y;
    result.m[2] = right.z;
    result.m[3] = -dot(right, eye);
    result.m[4] = vertical.x;
    result.m[5] = vertical.y;
    result.m[6] = vertical.z;
    result.m[7] = -dot(vertical, eye);
    result.m[8] = -forward.x;
    result.m[9] = -forward.y;
    result.m[10] = -forward.z;
    result.m[11] = dot(forward, eye);

    for (float value : result.m) {
        if (!std::isfinite(value)) {
            throw std::invalid_argument("View matrix overflow");
        }
    }
    return result;
}

Vec4 Mat4::transform(Vec4 p) const {
    return {
        m[0] * p.x + m[1] * p.y + m[2] * p.z + m[3] * p.w,
        m[4] * p.x + m[5] * p.y + m[6] * p.z + m[7] * p.w,
        m[8] * p.x + m[9] * p.y + m[10] * p.z + m[11] * p.w,
        m[12] * p.x + m[13] * p.y + m[14] * p.z + m[15] * p.w
    };
}

Vec3 Mat4::transform_point(Vec3 p) const {
    return {
        m[0] * p.x + m[1] * p.y + m[2] * p.z + m[3],
        m[4] * p.x + m[5] * p.y + m[6] * p.z + m[7],
        m[8] * p.x + m[9] * p.y + m[10] * p.z + m[11]
    };
}

} // namespace renzy
