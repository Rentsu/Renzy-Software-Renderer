#include "renzy/mesh.hpp"
#include <sstream>
#include <stdexcept>
using namespace renzy;
void check(bool ok) { if (!ok) throw std::runtime_error("Lighting test failed"); }
int main() {
    Framebuffer fb(32,32); Rasterizer r(fb);
    Vertex3D a{{-1,-1,0},{200,200,200}}, b{{1,-1,0},{200,200,200}}, c{{0,1,0},{200,200,200}};
    auto id = Mat4::identity();
    r.lit_triangle(a,b,c,id,id,{{0,0,1},0.2f,0.8f},Shading::Flat);
    check(fb.pixel(16,16)==Color{200,200,200});
    fb.clear({});
    r.lit_triangle(a,b,c,id,id,{{0,0,-1},0.2f,0.8f},Shading::Flat);
    check(fb.pixel(16,16)==Color{40,40,40});
    fb.clear({}); a.normal=b.normal=c.normal={0,0,-1};
    r.lit_triangle(a,b,c,id,id,{{0,0,1},0.2f,0.8f},Shading::Smooth);
    check(fb.pixel(16,16)==Color{40,40,40});
    fb.clear({}); a.normal=b.normal=c.normal={1,0,1};
    r.lit_triangle(a,b,c,Mat4::scale({2,1,1}),id,{{0,0,1},0,1},Shading::Smooth);
    check(fb.pixel(16,16)==Color{179,179,179});
    std::istringstream obj("v 0 0 0\nv 1 0 0\nv 0 1 0\nvn 0 0 1\nf 1//-1 2//1 3//1\n");
    check(load_obj(obj)[0][0].normal.z==1);
    fb.clear({}); a.normal={0,0,1}; b.normal=c.normal={0,0,-1};
    r.lit_triangle(a,b,c,id,id,{{0,0,1},0,1},Shading::Smooth);
    check(fb.pixel(8,24).r > fb.pixel(23,24).r);
}
