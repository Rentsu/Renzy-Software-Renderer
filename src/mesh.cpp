#include "renzy/mesh.hpp"
#include <sstream>
#include <stdexcept>
namespace renzy {
namespace {
void require(bool ok) { if (!ok) throw std::runtime_error("Invalid mesh or texture"); }
std::size_t index(const std::string& s, std::size_t size) {
    std::size_t end = 0;
    long long n = std::stoll(s, &end);
    require(end == s.size() && n != 0 && size <= 1000000);
    if (n < 0) n += static_cast<long long>(size) + 1;
    require(n > 0 && n <= static_cast<long long>(size));
    return static_cast<std::size_t>(n-1);
}
std::string token(std::istream& in) {
    std::string s;
    while (in >> s) {
        if (s[0] != '#') return s;
        std::getline(in,s);
    }
    throw std::runtime_error("Unexpected end of PPM");
}
int number(std::istream& in) {
    auto s = token(in); std::size_t end = 0;
    int n = std::stoi(s,&end); require(end == s.size()); return n;
}
}
std::vector<Triangle> load_obj(std::istream& input) {
    std::vector<Vec3> positions;
    std::vector<Vec2> uv;
    std::vector<Vec3> normals;
    std::vector<Triangle> result;
    std::string line;
    while (std::getline(input,line)) {
        require(line.size() <= 1048576);
        std::istringstream row(line.substr(0,line.find('#')));
        std::string tag; row >> tag;
        if (tag == "v") {
            Vec3 p; require(bool(row >> p.x >> p.y >> p.z));
            require(std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z));
            require(positions.size()<1000000); positions.push_back(p);
        } else if (tag == "vt") {
            Vec2 t; require(bool(row >> t.x >> t.y));
            require(std::isfinite(t.x)&&std::isfinite(t.y));
            require(uv.size()<1000000); uv.push_back(t);
        } else if (tag == "vn") {
            Vec3 n; require(bool(row >> n.x >> n.y >> n.z));
            require(std::isfinite(n.x) && std::isfinite(n.y) && std::isfinite(n.z));
            require(normals.size() < 1000000); normals.push_back(n);
        } else if (tag == "f") {
            std::vector<Vertex3D> face; std::string s;
            while (row >> s) {
                auto slash=s.find('/');
                Vertex3D v{positions.at(index(s.substr(0,slash),positions.size())),{255,255,255}};
                if (slash!=std::string::npos) {
                    auto next=s.find('/',slash+1);
                    auto t=s.substr(slash+1,next==std::string::npos?next:next-slash-1);
                    if (!t.empty()) v.uv=uv.at(index(t,uv.size()));
                    if (next != std::string::npos) {
                        auto n = s.substr(next + 1);
                        if (!n.empty()) v.normal = normals.at(index(n, normals.size()));
                    }
                }
                require(face.size()<4096); face.push_back(v);
            }
            require(face.size()>=3);
            for (std::size_t i=1;i+1<face.size();++i) {
                require(result.size()<1000000); result.push_back({face[0],face[i],face[i+1]});
            }
        }
    }
    require(!input.bad() && !result.empty()); return result;
}
Framebuffer load_ppm(std::istream& input) {
    require(token(input)=="P3");
    int w=number(input), h=number(input); require(number(input)==255);
    Framebuffer image(w,h);
    for(int y=0;y<h;++y) for(int x=0;x<w;++x) {
        int r=number(input),g=number(input),b=number(input);
        require(r>=0&&r<=255&&g>=0&&g<=255&&b>=0&&b<=255);
        image.set_pixel(x,y,{static_cast<unsigned char>(r),static_cast<unsigned char>(g),static_cast<unsigned char>(b)});
    }
    return image;
}
}
