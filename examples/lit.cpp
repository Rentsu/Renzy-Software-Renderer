#include "renzy/mesh.hpp"
#include <fstream>
#include <iostream>
int main(int argc, char** argv) {
    using namespace renzy;
    if (argc != 4) return 1;
    try {
        std::ifstream model(argv[1]), image(argv[2]);
        auto mesh = load_obj(model); auto texture = load_ppm(image);
        Framebuffer fb(800,600); fb.clear({20,24,32});
        Rasterizer r(fb); r.set_texture(&texture);
        auto vp = Mat4::perspective(1.f,800.f/600,0.1f,100.f) * Mat4::look_at({3,2,4},{0,0,0},{0,1,0});
        for (auto t : mesh) r.lit_triangle(t[0],t[1],t[2],Mat4::identity(),vp,{{-1,3,4},0.18f,0.82f},Shading::Flat);
        fb.save_ppm(argv[3]);
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
