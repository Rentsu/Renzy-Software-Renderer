#pragma once
#include "renzy/rasterizer.hpp"
#include <array>
#include <istream>
#include <vector>
namespace renzy {
using Triangle = std::array<Vertex3D, 3>;
std::vector<Triangle> load_obj(std::istream& input);
Framebuffer load_ppm(std::istream& input);
}
