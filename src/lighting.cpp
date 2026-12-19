#include "renzy/rasterizer.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace renzy {
namespace {
Vec3 unit(Vec3 v) {
    const double length = std::hypot(double(v.x), double(v.y), double(v.z));
    if (!(length > 0) || !std::isfinite(length)) return {};
    return {float(v.x / length), float(v.y / length), float(v.z / length)};
}

Color shade(Color color, Vec3 normal, Vec3 light, float ambient, float diffuse) {
    const float factor = std::clamp(ambient + diffuse * std::max(0.f, dot(normal, light)), 0.f, 1.f);
    auto channel = [factor](unsigned char c) {
        return static_cast<unsigned char>(std::lround(c * factor));
    };
    return {channel(color.r), channel(color.g), channel(color.b)};
}
}

void Rasterizer::lit_triangle(Vertex3D a, Vertex3D b, Vertex3D c,
                              const Mat4& model, const Mat4& view_projection,
                              const DirectionalLight& light, Shading shading) {
    if (!std::isfinite(light.ambient) || !std::isfinite(light.diffuse) ||
        light.ambient < 0 || light.diffuse < 0 || light.ambient > 1 || light.diffuse > 1)
        throw std::invalid_argument("Invalid light intensity");
    const Vec3 x{model.m[0], model.m[4], model.m[8]};
    const Vec3 y{model.m[1], model.m[5], model.m[9]};
    const Vec3 z{model.m[2], model.m[6], model.m[10]};
    const Vec3 nx = cross(y, z), ny = cross(z, x), nz = cross(x, y);
    const float det = dot(x, nx);
    const Vec3 face = unit(cross(model.transform_point(b.position) - model.transform_point(a.position),
                                 model.transform_point(c.position) - model.transform_point(a.position)));
    const Vec3 direction = unit(light.toward_light);
    for (auto* v : {&a, &b, &c}) {
        Vec3 n = face;
        if (shading == Shading::Smooth && std::isfinite(det) && det != 0) {
            const Vec3 transformed = unit((nx * v->normal.x + ny * v->normal.y + nz * v->normal.z) * (det < 0 ? -1.f : 1.f));
            if (dot(transformed, transformed) > 0) n = transformed;
        }
        v->color = shade(v->color, n, direction, light.ambient, light.diffuse);
    }
    triangle_3d(a, b, c, view_projection * model);
}
} // namespace renzy
