#include "renzy/mesh.hpp"
#include <sstream>
#include <stdexcept>
using namespace renzy;
void check(bool ok) { if(!ok) throw std::runtime_error("Test failed"); }
int main() {
    std::istringstream obj("v -1 -1 0\nv 1 -1 0\nv 1 1 0\nv -1 1 0\nvt 0 0\nvt 1 0\nvt 1 1\nvt 0 1\nf -4/1 -3/2 -2/3 -1/4\n");
    auto mesh=load_obj(obj); check(mesh.size()==2); check(mesh[1][2].uv.y==1);
    std::istringstream ppm("P3\n# test\n2 2\n255\n255 0 0 0 255 0 0 0 255 255 255 255");
    auto tex=load_ppm(ppm); check(tex.pixel(0,0)==Color{255,0,0});
    Framebuffer fb(32,32); Rasterizer r(fb); r.set_texture(&tex);
    for(auto t:mesh) r.triangle_3d(t[0],t[1],t[2],Mat4::identity());
    check(fb.pixel(4,4)==Color{255,0,0}); check(fb.pixel(28,4)==Color{0,255,0});
    check(fb.pixel(4,28)==Color{0,0,255}); check(fb.pixel(28,28)==Color{255,255,255});
    bool failed=false; try { std::istringstream bad("v 0 0 0\nf 1 2 3"); load_obj(bad); } catch(const std::exception&) {failed=true;} check(failed);
}
