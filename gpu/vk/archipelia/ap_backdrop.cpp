// Archipelia: the dark column behind our two pages (ap_backdrop.h)
#include <algorithm>
#include "ap_backdrop.h"

namespace ap {
namespace {
// (layout units from the middle) The farthest the game's own Options screen draws under our page: its caption plate ends at 1850
// (vk_menu.cpp columns, hx1), bleeds 252 past it (caption, help_box), and ui::box's soft rim reaches 82 past that. Its list's column
// starts at -1850 (kListX - 1120) with its slider at -1832 (page_slider_x), inside the same reach on the left
constexpr float kGameReach = 1850 + 252 + 82;

/// The column's opaque middle covers o0..o1 (pixels): the texture's x0..x1 around it, its soft edges outside
void around(float o0, float o1, float* x0, float* x1) {
    const float w = (o1 - o0) / (ui::kColumnOpaque1 - ui::kColumnOpaque0);
    *x0 = o0 - w * ui::kColumnOpaque0, *x1 = *x0 + w;
}

/// The texture's opaque middle ends a little above the window's foot (texel 1380 of 1440 down): the strip under it, where the
/// game's list goes on, covered with the last opaque texels stretched down (as ui::column_bg's inner mode does)
void foot(ui::Ctx& c, float x0, float x1, float o0, float o1) {
    const ui::Art* t = ui::skin("SystemBg_05");
    if (!t) return;
    const float top = ui::at(c, 0, 1240 + 2500).y, bottom = ui::at(c, 0, 1240 - 2500).y;   // (as ui::column_bg places it)
    const float y = std::min(c.h, top + (bottom - top) * ui::kColumnOpaque1);
    if (y >= c.h) return;
    c.d->PushClipRect(ImVec2(std::max(0.0f, o0), y), ImVec2(std::min(c.w, o1), c.h), true);
    c.d->AddImage(t->tex->GetTexRef(), ImVec2(x0, y), ImVec2(x1, c.h), ImVec2(0, 1370.0f / 1440), ImVec2(1, 1380.0f / 1440));
    c.d->PopClipRect();
}
}

void backdrop_draw(ui::Ctx& c) {
    const Bounds b = page_bounds(c);
    if (!c.over_game) return ui::column_bg(c, b.back0, b.back1);
    const float o0 = std::min(b.back0, ui::at(c, -kGameReach, 0).x), o1 = std::max(b.back1, ui::at(c, kGameReach, 0).x);
    float x0, x1;
    around(o0, o1, &x0, &x1);
    ui::column_bg(c, x0, x1);   // (whole: the game's own column lies inside our opaque middle, so its soft edges are not darkened twice)
    foot(c, x0, x1, o0, o1);
}
}
