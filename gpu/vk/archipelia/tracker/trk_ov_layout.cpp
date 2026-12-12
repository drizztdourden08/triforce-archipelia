// Archipelia: the on-screen tracker's layout (see trk_ov_layout.h)
#include "trk_ov_layout.h"
#include <algorithm>
#include <cmath>

namespace ap::trk::ov {
Span hud_span(bool edges, float pic_x, float pic_w, float pic_h, float grid_x, float grid_w) {
    if (!edges || pic_w <= 0 || pic_h <= 0) return Span{grid_x, grid_x + grid_w};
    const float ratio = pic_w / pic_h, widest = 12.0f / 5.0f, surround = 48.0f / 9.0f;
    if (ratio >= surround * 0.99f) return Span{grid_x, grid_x + grid_w};
    if (ratio <= widest) return Span{pic_x, pic_x + pic_w};
    const float w = pic_h * widest, x0 = pic_x + (pic_w - w) * 0.5f;
    return Span{x0, x0 + w};
}

namespace {
/// a HUD group's frame, hw x hh either side of (cx, cy) in the game's own place, where its Custom place puts it
Box group_frame(float cx, float cy, float hw, float hh, bool custom, int x, int y, int scale, float ex, float half_x) {
    float fx = x / 100.0f, fy = y / 100.0f, k = scale / 100.0f;
    if (!custom || (x == 0 && y == 0 && scale == 100) || std::fabs(fx) > 0.15f || std::fabs(fy) > 0.15f || k < 0.75f || k > 1.25f) k = 1, fx = fy = 0;
    const float lx = std::max(0.0f, half_x * 0.99f - hw * k), ly = std::max(0.0f, 1080.0f * 0.99f - hh * k);
    const float mx = std::min(lx, std::max(-lx, cx + ex + 2.0f * half_x * fx)), my = std::min(ly, std::max(-ly, cy + 2.0f * 1080.0f * fy));
    return Box{mx - hw * k, my - hh * k, mx + hw * k, my + hh * k};
}
}

Box minimap_box(bool custom, int x, int y, int scale, float ex, float half_x) {
    return group_frame(1530.0f, -700.0f, 330.0f, 340.0f, custom, x, y, scale, ex, half_x);
}

Box item_frame(bool custom, int x, int y, int scale, float ex, float half_x) {
    return group_frame(1626.0f, 822.0f, 161.5f, 209.0f, custom, x, y, scale, ex, half_x);
}

Placed under_items(const Box& f) {
    const float k = (f.x1 - f.x0) / 323.0f;
    return Placed{(f.x0 + f.x1) * 0.5f + 123.0f * k, f.y0 - 44.0f};   // (44: half the digits' height and a small gap)
}

Placed beside_items(const Box& f) {
    const float k = (f.x1 - f.x0) / 323.0f;
    return Placed{(f.x0 + f.x1) * 0.5f - 123.0f * k - 18.0f * k, (f.y0 + f.y1) * 0.5f + 123.0f * k};   // (the box's middle is the frame's, its sides 123 out)
}

namespace {
float width_of(const Block& b, float cell, float gap, float s) { return (b.cols * cell + (b.cols - 1) * gap) * s; }
float height_of(const Block& b, float cell, float gap, float s) { return (b.rows * cell + (b.rows - 1) * gap) * s; }

bool pack(const std::vector<Block>& blocks, float area_w, float area_h, float cell, float gap, float sep, float s, std::vector<Placed>& at) {
    at.assign(blocks.size(), Placed{});
    float x = 0, col_w = 0, used = 0;
    bool fits = true;
    for (size_t i = 0; i < blocks.size(); i++) {
        const float w = width_of(blocks[i], cell, gap, s), h = height_of(blocks[i], cell, gap, s);
        if (used > 0 && used + h > area_h + 0.01f) x += col_w + sep * s, col_w = 0, used = 0;   // (a full column: the next one)
        at[i] = Placed{x, area_h - used - h};
        used += h + sep * s, col_w = std::max(col_w, w);
        if (x + w > area_w + 0.01f || h > area_h + 0.01f) fits = false;
    }
    return fits;
}
}

Plan plan(const std::vector<Block>& blocks, float area_w, float area_h, float cell, float gap, float sep) {
    Plan p;
    for (float s = 1.0f;; s *= 0.94f) {
        p.scale = std::max(s, kMinScale);
        p.fits = pack(blocks, area_w, area_h, cell, gap, sep, p.scale, p.at);
        if (p.fits || s <= kMinScale) break;
    }
    return p;
}
}
