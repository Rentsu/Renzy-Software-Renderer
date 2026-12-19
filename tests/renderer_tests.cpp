#include "renzy/rasterizer.hpp"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <string>

using namespace renzy;

namespace {

int checks = 0;

void check(bool condition, const char* message) {
    ++checks;
    if (!condition) {
        throw std::runtime_error(message);
    }
}

bool near(float a, float b) {
    return std::abs(a - b) < 0.0001f;
}

void math_tests() {
    const Vec3 p{1, 2, 3};
    const Vec3 identity = Mat4::identity().transform_point(p);
    check(near(identity.x, 1) && near(identity.y, 2) &&
          near(identity.z, 3), "identity");

    const Mat4 transform = Mat4::translation({4, 5, 6}) *
                           Mat4::scale({2, 3, 4});
    const Vec3 result = transform.transform_point(p);
    check(near(result.x, 6) && near(result.y, 11) &&
          near(result.z, 18), "matrix composition");

    constexpr float half_pi = 1.57079632679f;
    const Vec3 rx = Mat4::rotation_x(half_pi).transform_point({0, 1, 0});
    const Vec3 ry = Mat4::rotation_y(half_pi).transform_point({1, 0, 0});
    const Vec3 rz = Mat4::rotation_z(half_pi).transform_point({1, 0, 0});
    check(near(rx.z, 1) && near(rx.y, 0), "rotation X");
    check(near(ry.z, -1) && near(ry.x, 0), "rotation Y");
    check(near(rz.y, 1) && near(rz.x, 0), "rotation Z");

    const Vec3 normal = cross({1, 0, 0}, {0, 1, 0});
    check(near(normal.z, 1), "cross product");
    check(near(dot(p, p), 14), "dot product");
}

void framebuffer_tests() {
    Framebuffer frame(4, 3);
    const Color background{3, 4, 5};
    frame.clear(background);

    for (int y = 0; y < frame.height(); ++y) {
        for (int x = 0; x < frame.width(); ++x) {
            check(frame.pixel(x, y) == background, "clear");
        }
    }

    check(!frame.set_pixel(-1, 0, {}), "negative x");
    check(!frame.set_pixel(0, -1, {}), "negative y");
    check(!frame.set_pixel(4, 0, {}), "width boundary");
    check(!frame.set_pixel(0, 3, {}), "height boundary");
    check(frame.set_pixel(3, 2, {9, 8, 7}), "last pixel");
    check(frame.pixel(3, 2) == Color{9, 8, 7}, "pixel write");

    bool rejected = false;
    try {
        Framebuffer invalid(0, 1);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    check(rejected, "invalid size");

    rejected = false;
    try {
        Framebuffer invalid(4097, 1);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    check(rejected, "oversized framebuffer");

    rejected = false;
    try {
        (void)frame.pixel(4, 2);
    } catch (const std::out_of_range&) {
        rejected = true;
    }
    check(rejected, "invalid read");

    const std::string path = "renzy-test-output.ppm";
    frame.save_ppm(path);
    std::ifstream in(path, std::ios::binary);
    std::string bytes((std::istreambuf_iterator<char>(in)), {});
    const std::string header = "P6\n4 3\n255\n";
    check(bytes.substr(0, header.size()) == header, "PPM header");
    check(bytes.size() == header.size() + 36, "PPM size");
    check(static_cast<unsigned char>(bytes.back()) == 7, "PPM final channel");
    in.close();
    std::remove(path.c_str());
}

void raster_tests() {
    Framebuffer frame(8, 8);
    Rasterizer raster(frame);
    const Color red{255, 0, 0};
    const Color green{0, 255, 0};

    raster.triangle({0, 0}, {8, 0}, {8, 8}, red);
    raster.triangle({0, 0}, {8, 8}, {0, 8}, green);
    check(raster.stats().submitted == 2, "submitted");
    check(raster.stats().rasterized == 2, "rasterized");
    check(raster.stats().pixels_written == 64, "shared edge ownership");

    const auto original = frame.pixels();
    for (const Color color : original) {
        check(color == red || color == green, "no cracks");
    }

    frame.clear({});
    raster.reset_stats();
    raster.triangle({8, 8}, {8, 0}, {0, 0}, red);
    raster.triangle({0, 8}, {8, 8}, {0, 0}, green);
    check(frame.pixels() == original, "winding independence");

    frame.clear({});
    raster.reset_stats();
    raster.triangle({-4, -4}, {20, -4}, {-4, 20}, red);
    check(raster.stats().pixels_written == 64, "viewport bounds");

    raster.reset_stats();
    raster.triangle({-9, -9}, {-1, -9}, {-1, -1}, red);
    raster.triangle({0, 0}, {1, 1}, {2, 2}, red);
    const float nan = std::numeric_limits<float>::quiet_NaN();
    raster.triangle({nan, 0}, {8, 0}, {0, 8}, red);
    const float inf = std::numeric_limits<float>::infinity();
    raster.triangle({0, inf}, {8, 0}, {0, 8}, red);
    check(raster.stats().submitted == 4, "invalid submissions");
    check(raster.stats().pixels_written == 0, "invalid triangles skipped");

    frame.clear({});
    raster.reset_stats();
    raster.triangle({{0, 0}, red}, {{8, 0}, green},
                    {{0, 8}, {0, 0, 255}});
    const Color sample = frame.pixel(1, 1);
    check(sample == Color{159, 48, 48}, "barycentric interpolation");

    // Extreme coordinates must not be cast to invalid integer bounds.
    const float large = std::numeric_limits<float>::max();
    raster.reset_stats();
    raster.triangle({large, large}, {large, 0}, {large, -large}, red);
    check(raster.stats().pixels_written == 0, "extreme degenerate");
    raster.triangle({-large, -large}, {large, -large}, {0, large}, red);
    check(raster.stats().pixels_written == 64, "extreme onscreen");
}

void camera_tests() {
    const Mat4 view = Mat4::look_at({0, 0, 5}, {0, 0, 0}, {0, 1, 0});
    const Vec3 origin = view.transform_point({0, 0, 0});
    check(near(origin.z, -5), "camera target on negative Z");
    const Vec3 eye = view.transform_point({0, 0, 5});
    check(near(eye.x, 0) && near(eye.y, 0) && near(eye.z, 0),
          "camera eye maps to origin");

    const Mat4 side = Mat4::look_at({5, 0, 0}, {0, 0, 0}, {0, 1, 0});
    const Vec3 point = side.transform_point({0, 0, 0});
    check(near(point.z, -5), "camera rotation");
    const Vec3 vertical = side.transform_point({0, 1, 0});
    check(near(vertical.y, 1), "camera up orientation");

    const Mat4 projection = Mat4::perspective(1.5707963f, 2, 1, 10);
    const Vec4 n = projection.transform({0, 0, -1, 1});
    const Vec4 f = projection.transform({0, 0, -10, 1});
    check(near(n.z / n.w, -1), "near NDC plane");
    check(near(f.z / f.w, 1), "far NDC plane");
    const Vec4 a = projection.transform({1, 1, -2, 1});
    const Vec4 b = projection.transform({1, 1, -4, 1});
    check(near(a.x / a.w, 0.25f), "aspect correction");
    check(near(a.y / a.w, 0.5f), "vertical FOV");
    check(near(a.x / a.w, 2 * b.x / b.w), "perspective distance");

    for (int i = 0; i < 5; ++i) {
        bool rejected = false;
        try {
            if (i == 0) Mat4::perspective(0, 1, 1, 10);
            if (i == 1) Mat4::perspective(1, 0, 1, 10);
            if (i == 2) Mat4::perspective(1, 1, 10, 1);
            if (i == 3) Mat4::look_at({0, 0, 0}, {0, 0, 0}, {0, 1, 0});
            if (i == 4) Mat4::look_at({0, 0, 0}, {0, 1, 0}, {0, 2, 0});
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        check(rejected, "invalid camera parameters");
    }
}

void depth_tests() {
    constexpr Color red{255, 0, 0};
    constexpr Color green{0, 255, 0};
    constexpr Color blue{0, 0, 255};
    Framebuffer frame(8, 8);
    check(std::isinf(frame.depth(0, 0)), "initial depth");
    check(frame.depth_test_and_write(0, 0, 1, red), "far plane included");
    check(!frame.depth_test_and_write(0, 0, 1, green), "equal depth stable");
    check(frame.pixel(0, 0) == red, "first writer preserved");
    check(frame.depth_test_and_write(0, 0, 0, green), "near plane included");
    check(frame.pixel(0, 0) == green && frame.depth(0, 0) == 0,
          "depth and color updated together");
    check(!frame.depth_test_and_write(0, 0, -0.01, red), "negative depth");
    check(!frame.depth_test_and_write(0, 0, 1.01, red), "overfar depth");
    check(!frame.depth_test_and_write(-1, 0, 0, red), "depth bounds");
    check(!frame.depth_test_and_write(0, 0,
        std::numeric_limits<double>::quiet_NaN(), red), "nonfinite depth");

    frame.clear({});
    check(std::isinf(frame.depth(0, 0)), "clear resets depth");
    Rasterizer raster(frame);
    auto draw = [&](double z, Color c) {
        raster.depth_triangle({{0, 0}, c, z}, {{8, 0}, c, z},
                              {{0, 8}, c, z});
    };

    draw(0.8, blue);
    draw(0.2, red);
    const auto reference = frame.pixels();
    check(frame.pixel(1, 1) == red, "near triangle wins");
    frame.clear({});
    raster.reset_stats();
    draw(0.2, red);
    draw(0.8, blue);
    check(frame.pixels() == reference, "depth order independence");
    check(raster.stats().depth_rejected > 0, "depth rejection counter");

    frame.clear({});
    // Intersecting depth gradients must not be rendered by triangle sorting.
    raster.depth_triangle({{0, 0}, red, 0.1}, {{8, 0}, red, 0.9},
                          {{0, 8}, red, 0.1});
    draw(0.5, green);
    check(frame.pixel(0, 0) == red, "crossing depth near side");
    check(frame.pixel(5, 0) == green, "crossing depth far side");

    frame.clear({});
    raster.depth_triangle({{0, 0}, red, 0.5, 1},
                          {{8, 0}, green, 0.5, 2},
                          {{0, 8}, blue, 0.5, 1});
    check(frame.pixel(1, 1) == Color{134, 81, 40},
          "perspective-correct color");
}

void projection_tests() {
    Framebuffer frame(32, 32);
    Rasterizer raster(frame);
    const Mat4 projection = Mat4::perspective(1.5707963f, 1, 1, 10);
    constexpr Color red{255, 0, 0};
    constexpr Color blue{0, 0, 255};

    auto draw = [&](float z, Color c) {
        const float scale = -z * 0.5f;
        raster.triangle_3d({{-scale, -scale, z}, c},
                           {{scale, -scale, z}, c},
                           {{0, scale, z}, c}, projection);
    };

    draw(-4, blue);
    draw(-2, red);
    const auto reference = frame.pixels();
    check(frame.pixel(16, 16) == red, "3D center occlusion");
    check(frame.depth(16, 16) < 0.7f, "projected depth");
    frame.clear({});
    draw(-2, red);
    draw(-4, blue);
    check(frame.pixels() == reference, "3D draw order independent");

    raster.reset_stats();
    draw(2, red);
    draw(-0.5f, red);
    draw(-11, red);
    check(raster.stats().projection_rejected == 3, "outside rejected");
    check(raster.stats().pixels_written == 0, "outside no writes");
    check(frame.pixels() == reference, "outside preserves frame");
    const Vec3 outside[] = {{-4,0,-2},{4,0,-2},{0,-4,-2},
                            {0,4,-2},{0,1,-0.5f},{0,1,-12},{0,1,1}};
    for (auto v : outside) {
        frame.clear({});
        raster.reset_stats();
        raster.triangle_3d({{-0.5f,-0.5f,-2},red},
                           {{0.5f,-0.5f,-2},red},{v,red},projection);
        check(raster.stats().clipped == 1, "crossing clipped");
        check(raster.stats().pixels_written > 0, "visible portion retained");
    }
    for (auto mode : {CullMode::Back, CullMode::Front, CullMode::None}) {
        raster.set_cull_mode(mode);
        for (bool reverse : {false,true}) {
            frame.clear({});
            raster.reset_stats();
            Vertex3D a{{-1,-1,-2},red}, b{{1,-1,-2},red}, c{{0,1,-2},red};
            if (reverse) std::swap(b,c);
            raster.triangle_3d(a,b,c,projection);
            const bool visible = mode == CullMode::None ||
                (mode == CullMode::Back && !reverse) ||
                (mode == CullMode::Front && reverse);
            check((raster.stats().pixels_written > 0) == visible, "culling winding");
            check((raster.stats().culled == 1) == !visible, "culling counter");
        }
    }

}

} // namespace

int main() {
    try {
        math_tests();
        framebuffer_tests();
        raster_tests();
        camera_tests();
        depth_tests();
        projection_tests();
        std::cout << "PASS: " << checks << " checks\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
