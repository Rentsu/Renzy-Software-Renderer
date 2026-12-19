#include <jni.h>
#include <android/bitmap.h>
#include <sstream>
#include <memory>
#include "renzy/viewer.hpp"
using namespace renzy;
struct Scene {
    std::vector<Triangle> mesh;
    Framebuffer texture;
    std::unique_ptr<Framebuffer> frame;
    Scene(std::istream& obj, std::istream& ppm): mesh(load_obj(obj)), texture(load_ppm(ppm)) {}
};
static std::string read(JNIEnv* env, jstring s) {
    const char* p = env->GetStringUTFChars(s,nullptr);
    if (!p) throw std::runtime_error("String allocation failed");
    struct Guard { JNIEnv* e; jstring s; const char* p; ~Guard(){e->ReleaseStringUTFChars(s,p);} } guard{env,s,p};
    return p;
}
static void fail(JNIEnv* e, const char* msg) {
    if (!e->ExceptionCheck()) e->ThrowNew(e->FindClass("java/lang/IllegalStateException"),msg);
}
extern "C" JNIEXPORT jlong JNICALL Java_com_renzy_renderer_MainActivity_create(JNIEnv* e,jclass,jstring obj,jstring ppm) {
    try { std::istringstream a(read(e,obj)), b(read(e,ppm)); return reinterpret_cast<jlong>(new Scene(a,b)); }
    catch(const std::exception& ex){fail(e,ex.what()); return 0;}
}
extern "C" JNIEXPORT void JNICALL Java_com_renzy_renderer_MainActivity_destroy(JNIEnv*,jclass,jlong h){delete reinterpret_cast<Scene*>(h);}
extern "C" JNIEXPORT void JNICALL Java_com_renzy_renderer_MainActivity_render(JNIEnv* e,jclass,jlong h,jobject bitmap,jfloat yaw,jfloat pitch,jfloat distance,jint workers){
    try {
        auto* s = reinterpret_cast<Scene*>(h);
        AndroidBitmapInfo info{};
        if (!s || AndroidBitmap_getInfo(e,bitmap,&info)!=0 || info.format!=ANDROID_BITMAP_FORMAT_RGBA_8888 || info.width>2048 || info.height>2048 || !info.width || !info.height || info.stride<info.width*4) throw std::runtime_error("Invalid bitmap or scene");
        if (!s->frame || s->frame->width()!=int(info.width) || s->frame->height()!=int(info.height)) s->frame=std::make_unique<Framebuffer>(info.width,info.height);
        render_view(*s->frame,s->mesh,s->texture,yaw,pitch,distance,std::clamp(workers,0,16));
        void* pixels=nullptr;
        if (AndroidBitmap_lockPixels(e,bitmap,&pixels)!=0) throw std::runtime_error("Bitmap lock failed");
        for(unsigned y=0;y<info.height;++y){
            auto* row=static_cast<unsigned char*>(pixels)+y*info.stride;
            for(unsigned x=0;x<info.width;++x){auto c=s->frame->pixels()[y*info.width+x]; row[4*x]=c.r; row[4*x+1]=c.g; row[4*x+2]=c.b; row[4*x+3]=255;}
        }
        AndroidBitmap_unlockPixels(e,bitmap);
    } catch(const std::exception& ex){fail(e,ex.what());}
}
