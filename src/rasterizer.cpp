#include "renzy/rasterizer.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>
#include <vector>
#ifndef RENZY_SINGLE_THREAD
#include <thread>
#endif
#include <stdexcept>
#include <system_error>

namespace renzy {
namespace {

// Evaluate in double precision to avoid overflow for large float coordinates.
double edge(Vec2 a, Vec2 b, double x, double y) {
    return (static_cast<double>(b.x) - a.x) * (y - a.y) -
           (static_cast<double>(b.y) - a.y) * (x - a.x);
}

bool finite(Vec2 p) {
    return std::isfinite(p.x) && std::isfinite(p.y);
}

bool top_left(Vec2 a, Vec2 b) {
    return b.y < a.y || (b.y == a.y && b.x > a.x);
}

bool inside(double value, bool inclusive) {
    return value > 0 || (value == 0 && inclusive);
}

std::uint8_t channel(double value) {
    return static_cast<std::uint8_t>(
        std::lround(std::clamp(value, 0.0, 255.0))
    );
}

} // namespace

void Rasterizer::triangle(Vec2 a, Vec2 b, Vec2 c, Color color) {
    triangle({a, color}, {b, color}, {c, color});
}

void Rasterizer::triangle(Vertex a, Vertex b, Vertex c) {
    ++stats_.submitted;
    rasterize(a, b, c, false);
}

void Rasterizer::depth_triangle(Vertex a, Vertex b, Vertex c) {
    ++stats_.submitted;
    rasterize(a, b, c, true);
}

namespace {
struct ClipVertex {
    double x, y, z, w;
    double r, g, b, u, v;
};

double distance(const ClipVertex& v, int plane) {
    switch (plane) {
        case 0: return v.w + v.x;
        case 1: return v.w - v.x;
        case 2: return v.w + v.y;
        case 3: return v.w - v.y;
        case 4: return v.w + v.z;
        default: return v.w - v.z;
    }
}

ClipVertex intersect(const ClipVertex& a, const ClipVertex& b,
                     double da, double db) {
    // Symmetric weighted interpolation keeps shared edges consistent.
    const double t = std::abs(da) / (std::abs(da) + std::abs(db));
    const double u = std::abs(db) / (std::abs(da) + std::abs(db));
    return {u*a.x+t*b.x, u*a.y+t*b.y, u*a.z+t*b.z, u*a.w+t*b.w,
            u*a.r+t*b.r, u*a.g+t*b.g, u*a.b+t*b.b, u*a.u+t*b.u, u*a.v+t*b.v};
}
} // namespace

void Rasterizer::triangle_3d(Vertex3D a, Vertex3D b, Vertex3D c,
                             const Mat4& mvp) {
    ++stats_.submitted;
    std::vector<ClipVertex> polygon;
    polygon.reserve(10);
    for (const auto& v : {a, b, c}) {
        const auto p = mvp.transform({v.position.x, v.position.y,
                                      v.position.z, 1});
        if (!std::isfinite(p.x) || !std::isfinite(p.y) ||
            !std::isfinite(p.z) || !std::isfinite(p.w)) {
            ++stats_.projection_rejected;
            return;
        }
        polygon.push_back({p.x, p.y, p.z, p.w,
            double(v.color.r), double(v.color.g), double(v.color.b), v.uv.x, v.uv.y});
    }
    bool changed = false;
    for (int plane = 0; plane < 6 && !polygon.empty(); ++plane) {
        std::vector<ClipVertex> output;
        output.reserve(10);
        auto prev = polygon.back();
        double dp = distance(prev, plane);
        for (const auto& cur : polygon) {
            const double dc = distance(cur, plane);
            if ((dp < 0) != (dc < 0)) {
                output.push_back(intersect(prev, cur, dp, dc));
            }
            if (dc >= 0) output.push_back(cur);
            else changed = true;
            prev = cur;
            dp = dc;
        }
        polygon.swap(output);
    }
    if (polygon.size() < 3) {
        ++stats_.projection_rejected;
        return;
    }
    if (changed) ++stats_.clipped;
    std::vector<Vertex> projected;
    projected.reserve(polygon.size());
    for (const auto& v : polygon) {
        if (v.w <= 0) {
            ++stats_.projection_rejected;
            return;
        }
        const double inv = 1 / v.w;
        projected.push_back({
            {float((std::clamp(v.x*inv, -1.0, 1.0)+1)*target_.width()*0.5),
             float((1-std::clamp(v.y*inv, -1.0, 1.0))*target_.height()*0.5)},
            {channel(v.r), channel(v.g), channel(v.b)},
            std::clamp(v.z*inv*0.5+0.5, 0.0, 1.0), inv, {float(v.u), float(v.v)}});
    }
    for (std::size_t i = 1; i + 1 < projected.size(); ++i) {
        const auto& x = projected[0];
        const auto& y = projected[i];
        const auto& z = projected[i+1];
        const double area = edge(x.position, y.position, z.position.x,
                                 z.position.y);
        if (area == 0) continue;
        if ((cull_mode_ == CullMode::Back && area > 0) ||
            (cull_mode_ == CullMode::Front && area < 0)) {
            ++stats_.culled;
            continue;
        }
        rasterize(x, y, z, true);
    }
}

void Rasterizer::rasterize(Vertex a, Vertex b, Vertex c,
                           bool depth_test) {
    if (batching_) {
        if (texture_ == &target_) throw std::invalid_argument("Batch texture aliases target");
        commands_.push_back({a,b,c,depth_test,texture_});
        return;
    }
    if (!finite(a.position) || !finite(b.position) ||
        !finite(c.position)) {
        return;
    }

    if (depth_test) {
        for (const Vertex& v : {a, b, c}) {
            if (!std::isfinite(v.depth) || v.depth < 0 || v.depth > 1 ||
                !std::isfinite(v.inverse_w) || v.inverse_w <= 0) {
                return;
            }
        }
    }

    double area = edge(a.position, b.position, c.position.x,
                       c.position.y);
    if (area == 0) {
        return;
    }

    if (area < 0) {
        std::swap(b, c);
        area = -area;
    }

    // Clamp before conversion to integers, including extreme coordinates.
    const double min_x = std::max(0.0, std::ceil(
        static_cast<double>(std::min({
            a.position.x, b.position.x, c.position.x
        })) - 0.5));
    const double max_x = std::min(target_.width() - 1.0, std::floor(
        static_cast<double>(std::max({
            a.position.x, b.position.x, c.position.x
        })) - 0.5));
    const double min_y = std::max(double(row_begin_), std::ceil(
        static_cast<double>(std::min({
            a.position.y, b.position.y, c.position.y
        })) - 0.5));
    const double max_y = std::min(double(std::min(target_.height(), row_end_)-1), std::floor(
        static_cast<double>(std::max({
            a.position.y, b.position.y, c.position.y
        })) - 0.5));

    if (min_x > max_x || min_y > max_y) {
        return;
    }

    const bool ab = top_left(a.position, b.position);
    const bool bc = top_left(b.position, c.position);
    const bool ca = top_left(c.position, a.position);
    const double inverse_area = 1.0 / area;

    const double max_w = depth_test
        ? std::max({a.inverse_w, b.inverse_w, c.inverse_w}) : 1.0;
    const double inv_a = depth_test ? a.inverse_w / max_w : 1.0;
    const double inv_b = depth_test ? b.inverse_w / max_w : 1.0;
    const double inv_c = depth_test ? c.inverse_w / max_w : 1.0;

    bool wrote = false;
    for (int y = static_cast<int>(min_y); y <= max_y; ++y) {
        for (int x = static_cast<int>(min_x); x <= max_x; ++x) {
            const double px = x + 0.5;
            const double py = y + 0.5;
            const double e0 = edge(b.position, c.position, px, py);
            const double e1 = edge(c.position, a.position, px, py);
            const double e2 = edge(a.position, b.position, px, py);

            if (!inside(e0, bc) || !inside(e1, ca) ||
                !inside(e2, ab)) {
                continue;
            }

            const double wa = e0 * inverse_area;
            const double wb = e1 * inverse_area;
            const double wc = e2 * inverse_area;
            // NDC depth interpolates linearly in screen space.
            const double depth = std::clamp(
                wa * a.depth + wb * b.depth + wc * c.depth, 0.0, 1.0);

            if (depth_test && static_cast<float>(depth) >= target_.depth(x,y)) {
                ++stats_.depth_rejected;
                continue;
            }
            // Normalize reciprocal W before weighting to avoid overflow
            // even for unusually large valid perspective attributes.
            const double aw = wa * inv_a;
            const double bw = wb * inv_b;
            const double cw = wc * inv_c;
            const double weight = depth_test ? aw + bw + cw : 1.0;
            if (weight <= 0 || !std::isfinite(weight)) {
                continue;
            }

            Color color{
                channel((aw * a.color.r + bw * b.color.r + cw * c.color.r) /
                        weight),
                channel((aw * a.color.g + bw * b.color.g + cw * c.color.g) /
                        weight),
                channel((aw * a.color.b + bw * b.color.b + cw * c.color.b) /
                        weight)
            };

            if (texture_ && depth_test) {
                const double u = (aw*a.uv.x + bw*b.uv.x + cw*c.uv.x)/weight;
                const double v = (aw*a.uv.y + bw*b.uv.y + cw*c.uv.y)/weight;
                if (!std::isfinite(u) || !std::isfinite(v)) continue;
                const int tx = std::min(texture_->width()-1, int(std::clamp(u,0.0,1.0)*texture_->width()));
                const int ty = std::min(texture_->height()-1, int((1-std::clamp(v,0.0,1.0))*texture_->height()));
                const auto tex = texture_->pixel(tx,ty);
                color = {channel(color.r*tex.r/255.0), channel(color.g*tex.g/255.0), channel(color.b*tex.b/255.0)};
            }
            if (depth_test) {
                if (!target_.depth_test_and_write(x, y, depth, color)) {
                    ++stats_.depth_rejected;
                    continue;
                }
            } else {
                target_.set_pixel(x, y, color);
            }
            ++stats_.pixels_written;
            wrote = true;
        }
    }

    if (wrote) {
        ++stats_.rasterized;
    }
}

void Rasterizer::begin_batch() {
    if (batching_) throw std::logic_error("Batch already active");
    commands_.clear();
    batching_ = true;
}

void Rasterizer::flush(unsigned workers) {
    if (!batching_) return;
    batching_ = false;
    if (commands_.empty()) return;
#ifdef RENZY_SINGLE_THREAD
    workers = 1;
#else
    if (!workers) {
        workers = std::max(1u, std::thread::hardware_concurrency());
    }
#endif
    workers = std::min({workers, 16u, unsigned(target_.height())});
    struct Result { RasterStats stats; std::vector<unsigned char> wrote; };
    std::vector<Result> results(workers);
    for (auto& r : results) r.wrote.resize(commands_.size());
    auto run = [&](unsigned i) {
        Rasterizer local(target_);
        local.row_begin_ = int(i * unsigned(target_.height()) / workers);
        local.row_end_ = int((i+1) * unsigned(target_.height()) / workers);
        for (std::size_t j=0; j<commands_.size(); ++j) {
            const auto& c = commands_[j];
            local.texture_ = c.texture;
            auto before = local.stats_.rasterized;
            local.rasterize(c.a,c.b,c.c,c.depth);
            results[i].wrote[j] = local.stats_.rasterized != before;
        }
        results[i].stats = local.stats_;
    };
#ifndef RENZY_SINGLE_THREAD
    std::vector<std::thread> threads;
    threads.reserve(workers-1);
    unsigned i=1;
    try { for (; i<workers; ++i) threads.emplace_back(run,i); }
    catch (const std::system_error&) { for (; i<workers; ++i) run(i); }
    run(0);
    for (auto& t : threads) t.join();
#else
    run(0);
#endif
    for (const auto& r : results) {
        stats_.pixels_written += r.stats.pixels_written;
        stats_.depth_rejected += r.stats.depth_rejected;
    }
    for (std::size_t j=0; j<commands_.size(); ++j) {
        for (const auto& r : results) if (r.wrote[j]) { ++stats_.rasterized; break; }
    }
    commands_.clear();
}

} // namespace renzy
