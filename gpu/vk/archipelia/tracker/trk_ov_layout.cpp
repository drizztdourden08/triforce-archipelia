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

Box minimap_box(bool custom, int x, int y, int scale, float ex, float half_x) {
    const float cx = 1530.0f, cy = -700.0f, hw = 330.0f, hh = 340.0f;
    float fx = x / 100.0f, fy = y / 100.0f, k = scale / 100.0f;
    if (!custom || (x == 0 && y == 0 && scale == 100) || std::fabs(fx) > 0.15f || std::fabs(fy) > 0.15f || k < 0.75f || k > 1.25f) k = 1, fx = fy = 0;
    const float lx = std::max(0.0f, half_x * 0.99f - hw * k), ly = std::max(0.0f, 1080.0f * 0.99f - hh * k);
    const float mx = std::min(lx, std::max(-lx, cx + ex + 2.0f * half_x * fx)), my = std::min(ly, std::max(-ly, cy + 2.0f * 1080.0f * fy));
    return Box{mx - hw * k, my - hh * k, mx + hw * k, my + hh * k};
}

Box map_paper(const Box& m) {
    const float k = (m.x1 - m.x0) / 660.0f;
    return Box{m.x0 + 61.0f * k, m.y0 + 75.0f * k, m.x1 - 51.0f * k, m.y1 - 55.0f * k};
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
