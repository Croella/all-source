#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

// Per-area colour grading ("trigger_grade" brush volumes): how much of a volume's grade applies at
// a camera position. Header-only, so iw4r_mapload.dll (no core library) and the editor share it.
namespace gradevol {

// Outward plane: a point p is inside when n . p <= d.
struct Plane {
    float n[3];
    float d;
};
using Brush = std::vector<Plane>;

// How far `p` is inside the convex brush (negative: outside, by at least that much).
inline float insideDepth(const Brush& b, const float p[3]) {
    float depth = 1e30f;
    for (const Plane& pl : b) depth = std::min(depth, pl.d - (pl.n[0] * p[0] + pl.n[1] * p[1] + pl.n[2] * p[2]));
    return b.empty() ? -1e30f : depth;
}

// The volume's target weight (0..1): full once `blend` units inside its deepest brush.
inline float targetWeight(const std::vector<Brush>& brushes, float blend, const float p[3]) {
    float depth = -1e30f;
    for (const Brush& b : brushes) depth = std::max(depth, insideDepth(b, p));
    if (depth < 0) return 0;
    return blend > 0 ? std::min(1.0f, depth / blend) : 1.0f;
}

// Eases a weight towards its target over `seconds` (0 = at once).
inline float approach(float w, float target, float seconds, float dt) {
    if (seconds <= 0) return target;
    const float step = dt / seconds;
    return w < target ? std::min(target, w + step) : std::max(target, w - step);
}

// How sheltered a point is by the rain map (0 open .. 1 covered): the share of 5 x 5 samples within
// `radius` of p (x, y) whose cell's highest cover is above p's height less `margin`. M has x0, y0,
// cell, w, h and top (per cell, very low = open sky); outside the map counts as open.
template <class M>
inline float coverAbove(const M& m, const float p[3], float radius = 40, float margin = 8) {
    if (m.w <= 0 || m.h <= 0 || m.top.size() < static_cast<size_t>(m.w) * m.h) return 0;
    int covered = 0;
    for (int dy = -2; dy <= 2; dy++)
        for (int dx = -2; dx <= 2; dx++) {
            const double x = p[0] + dx * radius * 0.5, y = p[1] + dy * radius * 0.5;
            const int i = static_cast<int>((x - m.x0) / m.cell), j = static_cast<int>((y - m.y0) / m.cell);
            if (x < m.x0 || y < m.y0 || i >= m.w || j >= m.h) continue;
            covered += m.top[static_cast<size_t>(j) * m.w + i] > p[2] - margin;
        }
    return covered / 25.0f;
}

// out = lerp(out, lut, w) per byte (RGB8 tables of the same size).
inline void blendInto(std::vector<uint8_t>& out, const std::vector<uint8_t>& lut, float w) {
    if (w <= 0 || out.size() != lut.size()) return;
    const int wi = static_cast<int>(w * 256 + 0.5f);
    for (size_t i = 0; i < out.size(); i++) out[i] = static_cast<uint8_t>(out[i] + (((lut[i] - out[i]) * wi) >> 8));
}

}  // namespace gradevol
