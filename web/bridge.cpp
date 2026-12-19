#include "renzy/viewer.hpp"
#include <fstream>
#include <memory>
namespace {
std::unique_ptr<renzy::Framebuffer> fb, texture;
std::vector<renzy::Triangle> mesh;
std::vector<unsigned char> rgba;
}
extern "C" int renderer_init(int w,int h) {
    try {
        if(w<1||h<1||w>960||h>960)return 0;
        std::ifstream a("assets/cube.obj"), b("assets/checker.ppm");
        auto m=renzy::load_obj(a); auto t=renzy::load_ppm(b);
        auto f=std::make_unique<renzy::Framebuffer>(w,h);
        std::vector<unsigned char> pixels(size_t(w)*h*4);
        mesh=std::move(m); texture=std::make_unique<renzy::Framebuffer>(std::move(t)); fb=std::move(f); rgba=std::move(pixels); return 1;
    } catch (...) { return 0; }
}
extern "C" const unsigned char* renderer_frame(float yaw,float pitch,float distance) {
    try {
        if(!fb||!texture)return nullptr;
        renzy::render_view(*fb,mesh,*texture,yaw,pitch,distance,1);
        size_t i=0; for(auto c:fb->pixels()){rgba[i++]=c.r;rgba[i++]=c.g;rgba[i++]=c.b;rgba[i++]=255;}
        return rgba.data();
    } catch (...) {return nullptr;}
}
