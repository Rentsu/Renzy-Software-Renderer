#include "renzy/rasterizer.hpp"

#include <array>
#include <chrono>
#include <exception>
#include <iostream>
#include <string>

namespace {

using namespace renzy;
using Palette = std::array<Color, 6>;

void draw_cube(Rasterizer& raster, const Mat4& mvp, const Palette& palette) {
    constexpr std::array<Vec3, 8> corners{{
        {-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1},
        {-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1}
    }};
    constexpr std::array<std::array<int, 4>, 6> faces{{
        {{3, 2, 1, 0}}, {{4, 5, 6, 7}}, {{0, 1, 5, 4}},
        {{7, 6, 2, 3}}, {{0, 3, 7, 4}}, {{5, 6, 2, 1}}
    }};

    // No face sorting. Depth testing is responsible for visibility.
    for (std::size_t i = 0; i < faces.size(); ++i) {
        const auto& v = faces[i];
        const Color color = palette[i];
        const Vertex3D a{corners[v[0]], color};
        const Vertex3D b{corners[v[1]], color};
        const Vertex3D c{corners[v[2]], color};
        const Vertex3D d{corners[v[3]], color};

        raster.triangle_3d(a, b, c, mvp);
        raster.triangle_3d(a, c, d, mvp);
    }
}

} // namespace

int main(int argc, char** argv) {
    try {
        const std::string output = argc > 1 ? argv[1] : "cube.ppm";
        Framebuffer frame(800, 600);
        Rasterizer raster(frame);
        raster.set_cull_mode(CullMode::Back);
        frame.clear({13, 15, 18});

        const Mat4 view = Mat4::look_at({0, 2.5f, 8}, {0, 0, 0},
                                        {0, 1, 0});
        const Mat4 projection = Mat4::perspective(
            0.85f, static_cast<float>(frame.width()) / frame.height(),
            0.1f, 100.0f);
        const Mat4 vp = projection * view;

        constexpr Palette lime{{
            {109, 160, 59}, {184, 255, 92}, {66, 98, 40},
            {238, 255, 187}, {143, 209, 69}, {101, 146, 48}
        }};
        constexpr Palette violet{{
            {80, 48, 145}, {159, 118, 245}, {67, 42, 120},
            {200, 176, 255}, {121, 85, 205}, {95, 65, 169}
        }};
        constexpr Palette amber{{
            {176, 102, 40}, {255, 196, 77}, {138, 73, 33},
            {255, 234, 164}, {234, 152, 58}, {199, 119, 40}
        }};

        const auto start = std::chrono::steady_clock::now();
        draw_cube(raster, vp * Mat4::translation({0.35f, -0.3f, 0.8f}) *
                  Mat4::rotation_y(0.58f) *
                  Mat4::scale({0.88f, 0.88f, 0.88f}), lime);
        draw_cube(raster, vp * Mat4::translation({-1.37f, 0.15f, -0.6f}) *
                  Mat4::rotation_y(-0.48f), violet);
        draw_cube(raster, vp * Mat4::translation({1.65f, 0.28f, -1.15f}) *
                  Mat4::rotation_y(0.85f) *
                  Mat4::rotation_z(-0.14f) *
                  Mat4::scale({0.82f, 0.82f, 0.82f}), amber);
        const auto stop = std::chrono::steady_clock::now();

        frame.save_ppm(output);
        const auto time = std::chrono::duration<double, std::milli>(
            stop - start).count();

        std::cout << "Renzy Software Renderer | Build 003\n"
                  << "Output: " << output << '\n'
                  << "Triangles: " << raster.stats().submitted << '\n'
                  << "Pixel writes: " << raster.stats().pixels_written << '\n'
                  << "Depth rejects: " << raster.stats().depth_rejected << '\n'
                  << "Projection rejects: " << raster.stats().projection_rejected << '\n'
                  << "Culled triangles: " << raster.stats().culled << '\n' 
                  << "Render time: " << time << " ms\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
