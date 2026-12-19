#pragma once

#include "renzy/framebuffer.hpp"
#include "renzy/math.hpp"

#include <cstdint>
#include <vector>

namespace renzy {

struct Vertex {
    Vec2 position;
    Color color;
    double depth = 0;
    double inverse_w = 1;
    Vec2 uv{};
};

struct Vertex3D {
    Vec3 position;
    Color color;
    Vec2 uv{};
    Vec3 normal{};
};

enum class Shading { Flat, Smooth };

struct DirectionalLight {
    Vec3 toward_light{0, 0, 1};
    float ambient = 0.2f;
    float diffuse = 0.8f;
};

enum class CullMode { None, Back, Front };

struct RasterStats {
    std::uint64_t submitted = 0;
    std::uint64_t rasterized = 0;
    std::uint64_t pixels_written = 0;
    std::uint64_t depth_rejected = 0;
    std::uint64_t projection_rejected = 0;
    std::uint64_t clipped = 0;
    std::uint64_t culled = 0;
};

class Rasterizer {
public:
    explicit Rasterizer(Framebuffer& target) : target_(target) {}

    // Screen coordinates: x right, y down. Pixel centers at n + 0.5.
    // Both windings accepted. Shared edges use a top-left fill rule.
    void triangle(Vertex a, Vertex b, Vertex c);
    void triangle(Vec2 a, Vec2 b, Vec2 c, Color color);

    // Model-view-projection matrix maps the supplied vertices to clip space.
    // Clips against all six homogeneous frustum planes.
    // Front faces are counterclockwise in NDC.
    void triangle_3d(Vertex3D a, Vertex3D b, Vertex3D c,
                     const Mat4& mvp);

    // World-space lighting; model must be affine. Smooth uses Gouraud shading.
    void lit_triangle(Vertex3D a, Vertex3D b, Vertex3D c,
                      const Mat4& model, const Mat4& view_projection,
                      const DirectionalLight& light, Shading shading);

    // Explicit screen-space depth testing; intended for low-level rendering.
    void depth_triangle(Vertex a, Vertex b, Vertex c);

    void set_cull_mode(CullMode mode) noexcept { cull_mode_ = mode; }

    // Borrowed texture; caller retains ownership during rendering.
    void set_texture(const Framebuffer* texture) noexcept { texture_ = texture; }

    // Queue projected triangles; flush before reading or clearing the target.
    // Textures must remain alive and immutable until flush completes.
    void begin_batch();
    void flush(unsigned workers = 0);

    const RasterStats& stats() const noexcept { return stats_; }
    void reset_stats() noexcept { stats_ = {}; }

private:
    void rasterize(Vertex a, Vertex b, Vertex c, bool depth_test);
    struct Command { Vertex a,b,c; bool depth; const Framebuffer* texture; };
    std::vector<Command> commands_;
    bool batching_ = false;
    int row_begin_ = 0;
    int row_end_ = Framebuffer::max_dimension;
    CullMode cull_mode_ = CullMode::None;

    const Framebuffer* texture_ = nullptr;
    Framebuffer& target_;
    RasterStats stats_;
};

} // namespace renzy
