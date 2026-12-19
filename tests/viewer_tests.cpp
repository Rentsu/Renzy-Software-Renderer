#include "renzy/viewer.hpp"
#include <fstream>
#include <iostream>
int main(int argc,char** argv){
    if(argc!=3)return 1;
    std::ifstream a(argv[1]),b(argv[2]);auto mesh=renzy::load_obj(a);auto tex=renzy::load_ppm(b);
    renzy::Framebuffer x(320,240),y(320,240);
    renzy::render_view(x,mesh,tex,.6f,.3f,5,1);
    renzy::render_view(y,mesh,tex,.6f,.3f,5,4);
    if(x.pixels()!=y.pixels())return 2;
    renzy::render_view(y,mesh,tex,1.2f,.3f,5,4);
    if(x.pixels()==y.pixels())return 3;
    size_t visible=0;for(auto c:x.pixels())if(!(c==renzy::Color{13,15,18}))++visible;
    if(!visible)return 4;
    std::cout<<"Viewer checks passed: "<<visible<<" visible pixels\n";
}
