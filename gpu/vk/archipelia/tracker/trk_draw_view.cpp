// Archipelia: the Tracker's layout switch for the mouse, in the live line: two plates, List and Cards, the shown one in gold.
// (The left column has no room for a group of its own: Filter, Group by and the legend fill it. A, below, switches it too)
#include "trk_page_state.h"

namespace ap::trk {
float draw_view_toggle(ui::Ctx& c, PState& s, float right, float my) {
    const char* const names[2] = {"List", "Cards"};
    const float w = ui::lu(c, 150), h = ui::lu(c, 62), gap = ui::lu(c, 14), px = ui::lu(c, 38 * ui::kType);
    for (int i = 1; i >= 0; i--) {
        const float x1 = right - (1 - i) * (w + gap), x0 = x1 - w;
        const ImVec2 a(x0, my - h * 0.5f), b(x1, my + h * 0.5f);
        const bool chosen = (int)s.layout == i;
        ui::plate(c, a, b, s.hover_view == i, true);
        if (chosen) c.d->AddRectFilled(ImVec2(a.x + ui::lu(c, 24), b.y - ui::lu(c, 9)), ImVec2(b.x - ui::lu(c, 24), b.y - ui::lu(c, 4)), ui::kGoldHi);
        ui::text_mid_centre(c, c.f.strong, px, (x0 + x1) * 0.5f, my - ui::lu(c, 2), chosen ? ui::kGoldHi : ui::kInk, names[i]);
        s.view_rects[i] = ImVec4(a.x, a.y, b.x, b.y);
    }
    return right - 2 * w - gap;
}
}
