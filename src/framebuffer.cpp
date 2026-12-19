#include "renzy/framebuffer.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <fstream>
#include <stdexcept>

namespace renzy {

Framebuffer::Framebuffer(int width, int height)
    : width_(width), height_(height) {
    if (width < 1 || height < 1 ||
        width > max_dimension || height > max_dimension) {
        throw std::invalid_argument("Invalid framebuffer dimensions");
    }

    pixels_.resize(static_cast<std::size_t>(width) * height);
    depth_.resize(pixels_.size());
    clear_depth();
}

void Framebuffer::clear(Color color) {
    std::fill(pixels_.begin(), pixels_.end(), color);
    clear_depth();
}

bool Framebuffer::set_pixel(int x, int y, Color color) noexcept {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) {
        return false;
    }

    pixels_[static_cast<std::size_t>(y) * width_ + x] = color;
    return true;
}

Color Framebuffer::pixel(int x, int y) const {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) {
        throw std::out_of_range("Pixel outside framebuffer");
    }

    return pixels_[static_cast<std::size_t>(y) * width_ + x];
}

void Framebuffer::clear_depth() noexcept {
    std::fill(depth_.begin(), depth_.end(),
              std::numeric_limits<float>::infinity());
}

float Framebuffer::depth(int x, int y) const {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) {
        throw std::out_of_range("Depth outside framebuffer");
    }
    return depth_[static_cast<std::size_t>(y) * width_ + x];
}

bool Framebuffer::depth_test_and_write(int x, int y, double depth,
                                       Color color) noexcept {
    if (x < 0 || y < 0 || x >= width_ || y >= height_ ||
        !std::isfinite(depth) || depth < 0 || depth > 1) {
        return false;
    }

    const auto index = static_cast<std::size_t>(y) * width_ + x;
    const auto candidate = static_cast<float>(depth);
    if (candidate >= depth_[index]) {
        return false;
    }

    depth_[index] = candidate;
    pixels_[index] = color;
    return true;
}

void Framebuffer::save_ppm(const std::string& path) const {
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        throw std::runtime_error("Cannot open output image");
    }

    out << "P6\n" << width_ << ' ' << height_ << "\n255\n";

    // Serialize channels explicitly rather than relying on struct padding.
    std::vector<std::uint8_t> row(static_cast<std::size_t>(width_) * 3);
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            const Color c = pixel(x, y);
            row[3 * x] = c.r;
            row[3 * x + 1] = c.g;
            row[3 * x + 2] = c.b;
        }

        out.write(reinterpret_cast<const char*>(row.data()),
                  static_cast<std::streamsize>(row.size()));
    }

    out.close();
    if (!out) {
        throw std::runtime_error("Failed to write output image");
    }
}

} // namespace renzy
