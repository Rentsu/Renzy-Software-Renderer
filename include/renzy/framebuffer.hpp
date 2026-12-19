#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace renzy {

struct Color {
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;

    bool operator==(Color other) const {
        return r == other.r && g == other.g && b == other.b;
    }
};

class Framebuffer {
public:
    static constexpr int max_dimension = 4096;

    Framebuffer(int width, int height);

    int width() const noexcept { return width_; }
    int height() const noexcept { return height_; }

    void clear(Color color);
    bool set_pixel(int x, int y, Color color) noexcept;
    Color pixel(int x, int y) const;

    // Depth is in [0, 1], smaller is nearer. Equal depth keeps the first pixel.
    bool depth_test_and_write(int x, int y, double depth,
                              Color color) noexcept;
    void clear_depth() noexcept;
    float depth(int x, int y) const;

    const std::vector<Color>& pixels() const noexcept {
        return pixels_;
    }

    // Binary PPM (P6), no external image library.
    void save_ppm(const std::string& path) const;

private:
    int width_;
    int height_;
    std::vector<Color> pixels_;
    std::vector<float> depth_;
};

} // namespace renzy
