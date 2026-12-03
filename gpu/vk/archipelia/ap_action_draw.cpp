// Archipelia: the action line drawn: the buttons at the right (Back and Next with their trigger glyphs), the status wrapped at the left
#include <algorithm>
#include "ap_content_draw.h"
#include "ap_trigger_draw.h"

namespace ap {
void action_draw(ui::Ctx& c, State& s, float x0, float x1, float y0, float y1) {
    const float bw = ui::lu(c, 400), gap = 12 * c.s, mid = (y0 + y1) * 0.5f;
    float right = x1;
    for (int i = (int)s.rows.size() - 1; i >= 0; i--) {
        if (s.rows[i].place != Row::Action) continue;
        const ImVec2 a(right - bw, mid - ui::lu(c, 45)), b(right, mid + ui::lu(c, 45));
        s.rects[i] = ImVec4(a.x, a.y, b.x, b.y);
        draw_row(c, s.rows[i], a, b, i == s.sel && !s.edit.on && !s.list_focus);
        if (s.rows[i].id == ACT_BACK || s.rows[i].id == ACT_NEXT) trigger_draw(c, s.rows[i].id == ACT_NEXT, a, b);
        right = a.x - gap;
    }
    const float px = ui::lu(c, 46 * ui::kType), w = right - x0 - ui::lu(c, 40);   // (the status ends before the buttons)
    const ImU32 col = s.status_bad ? ui::rgba(255, 140, 120) : ui::kInk;
    const float h = ui::para(c, c.f.body, px, ImVec2(x0, y0), col, s.status.c_str(), w, false);
    ui::para(c, c.f.body, px, ImVec2(x0, std::max(y0, mid - h * 0.5f)), col, s.status.c_str(), w);
}
}
