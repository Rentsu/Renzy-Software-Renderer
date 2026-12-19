#pragma once
#include "renzy/mesh.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace renzy {
inline void render_view(Framebuffer& fb, const std::vector<Triangle>& mesh,
                        const Framebuffer& texture, float yaw, float pitch,
                        float distance, unsigned workers) {
    if (!std::isfinite(yaw) || !std::isfinite(pitch) || !std::isfinite(distance))
        throw std::invalid_argument("Non-finite camera");
    fb.clear({13,15,18});
    Rasterizer r(fb);
    r.set_texture(&texture);
    auto model = Mat4::rotation_y(yaw) * Mat4::rotation_x(pitch);
    auto vp = Mat4::perspective(1.f, float(fb.width())/fb.height(), .1f, 100.f)
        * Mat4::look_at({0,0,std::clamp(distance,3.f,12.f)}, {0,0,0}, {0,1,0});
    r.begin_batch();
    for (const auto& t : mesh)
        r.lit_triangle(t[0],t[1],t[2],model,vp,{{-1,3,4},.25f,.75f},Shading::Flat);
    r.flush(workers);
}
}
