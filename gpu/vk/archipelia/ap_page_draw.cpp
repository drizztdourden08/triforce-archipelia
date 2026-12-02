// Archipelia: the menu tab's page drawn: the list of rows at the left, the pane (console, hints, build log) at the right
#include <algorithm>
#include "ap_row_draw.h"
#include "ap_screens.h"

namespace ap {
namespace {
void draw_side(ui::Ctx& c, const State& s, float top, float bottom) {
    const float sc = c.s, px = 17 * sc, line = 23 * sc;
    const ImVec2 a(ui::at(c, 470, 0).x, top), b(ui::at(c, 1800, 0).x, bottom);
    ui::box(c, a, b);
    const float x = a.x + ui::lu(c, 60), w = b.x - a.x - 2 * ui::lu(c, 60);
    ui::text_mid(c, c.f.strong, 20 * sc, x, a.y + ui::lu(c, 70), ui::kGoldHi, s.side_title.c_str());
    const float y0 = a.y + ui::lu(c, 70) + 28 * sc;
    const int room = std::max(1, (int)((b.y - ui::lu(c, 50) - y0) / line));
    const int first = std::max(0, (int)s.side.size() - room);   // (the newest lines: as a console shows)
    std::string t;
    for (int i = first; i < (int)s.side.size(); i++) {
        ui::fit_text(s.side[i].c_str(), c.f.body, px, w, &t);
        ui::text_mid(c, c.f.body, px, x, y0 + (i - first) * line + line * 0.5f, ui::kInk, t.c_str());
    }
}
}

void page_draw(ui::Ctx& c) {
    State& s = state();
    const float sc = c.s, top = ui::banner_height(c) + 18 * sc, bottom = ui::prompt_bar_top(c) - 10 * sc;
    const float x0 = ui::at(c, -1740, 0).x, x1 = ui::at(c, 290, 0).x;
    const bool unavailable = !host() || !available(host()->game_folder) || !page_started();
    if (unavailable) {
        ui::text_mid_centre(c, c.f.body, ui::lu(c, 54 * ui::kType), (x0 + x1) * 0.5f, top + 60 * sc, ui::kSoft, "Archipelia is not available yet");
    } else if (s.loading) {
        ui::text_mid_centre(c, c.f.body, ui::lu(c, 54 * ui::kType), (x0 + x1) * 0.5f, top + 60 * sc, ui::kSoft, "Loading");
    } else {
        const float rh = ui::lu(c, 124), gap = 8 * sc;
        const int visible = std::max(1, (int)((bottom - top) / (rh + gap))), n = (int)s.rows.size();
        const int first = s.sel < visible ? 0 : s.sel - visible + 1;
        s.rects.assign(n, ImVec4(0, 0, 0, 0));
        for (int i = first; i < n && i < first + visible; i++) {
            const ImVec2 a(x0, top + (i - first) * (rh + gap)), b(x1, a.y + rh);
            s.rects[i] = ImVec4(a.x, a.y, b.x, b.y);
            draw_row(c, s.rows[i], a, b, i == s.sel && !s.edit.on);
        }
        if (!s.side.empty()) draw_side(c, s, top, bottom);
        if (s.edit.on) draw_edit(c, s.edit, s.kbd);
    }
    static const ui::Prompt normal[] = {{ui::kUpDown, "Choose"}, {ui::kConfirm, "Select"}, {ui::kTabs, "Category"}, {ui::kBack, "Back"}};
    static const ui::Prompt typing[] = {{ui::kConfirm, "Done"}, {ui::kBack, "Cancel"}};
    if (s.edit.on) ui::prompt_bar(c, typing, 2);
    else ui::prompt_bar(c, normal, 4);
}
}
