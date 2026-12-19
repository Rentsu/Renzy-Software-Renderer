#include <vector>
#include <algorithm>
extern "C" int renderer_init(int,int);
extern "C" const unsigned char* renderer_frame(float,float,float);
int main(){if(renderer_frame(0,0,5)||renderer_init(0,10)||!renderer_init(160,120))return 1;auto p=renderer_frame(.6,.3,5);if(!p)return 2;std::vector<unsigned char> a(p,p+160*120*4);p=renderer_frame(1.2,.3,5);if(!p||std::equal(a.begin(),a.end(),p))return 3;for(std::size_t i=3;i<a.size();i+=4)if(a[i]!=255)return 4;return 0;}
