#include "renzy/rasterizer.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>
using namespace renzy;
void scene(Rasterizer& r) {
    for (int i=0;i<180;++i) {
        float x=float((i*37)%500), y=float((i*53)%350);
        double d=1.0-i/200.0;
        r.depth_triangle({{x,y},{255,30,20},d},{{x+300,y+20},{20,255,30},d},{{x+40,y+240},{20,30,255},d});
    }
}
int main() {
    Framebuffer a(801,603), b(801,603); Rasterizer x(a),y(b);
    auto start=std::chrono::steady_clock::now(); scene(x);
    auto mid=std::chrono::steady_clock::now(); y.begin_batch(); scene(y); y.flush(4);
    auto end=std::chrono::steady_clock::now();
    if(a.pixels()!=b.pixels()) throw std::runtime_error("color mismatch");
    for(int j=0;j<a.height();++j) for(int i=0;i<a.width();++i) if(a.depth(i,j)!=b.depth(i,j)) throw std::runtime_error("depth mismatch");
    auto p=x.stats(),q=y.stats();
    if(p.submitted!=q.submitted || p.rasterized!=q.rasterized || p.pixels_written!=q.pixels_written || p.depth_rejected!=q.depth_rejected) throw std::runtime_error("stats mismatch");
    std::cout << "Immediate ms: " << std::chrono::duration<double,std::milli>(mid-start).count() << "\n4-worker ms: " << std::chrono::duration<double,std::milli>(end-mid).count() << '\n';
}
