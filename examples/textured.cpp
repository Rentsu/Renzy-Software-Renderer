#include "renzy/mesh.hpp"
#include <fstream>
#include <iostream>
int main(int argc,char** argv) {
    if(argc!=4) { std::cerr << "Usage: renzy_textured model.obj texture.ppm output.ppm\n"; return 1; }
    try {
        std::ifstream model(argv[1]), image(argv[2]);
        auto mesh=renzy::load_obj(model); auto tex=renzy::load_ppm(image);
        renzy::Framebuffer fb(800,600); fb.clear({20,24,32});
        renzy::Rasterizer r(fb); r.set_texture(&tex);
        auto mvp=renzy::Mat4::perspective(1.0f,800.f/600,0.1f,100.f)*renzy::Mat4::look_at({3,2,4},{0,0,0},{0,1,0});
        for(auto t:mesh) r.triangle_3d(t[0],t[1],t[2],mvp);
        fb.save_ppm(argv[3]);
    } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
