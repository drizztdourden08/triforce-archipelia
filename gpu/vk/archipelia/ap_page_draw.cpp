// Archipelia: the menu tab's page drawn (docs/archipelia/tab-design.md 4.3): the connection row on top, the stepper at the left,
// the step's title and rows, the pane (console, hints, build log) at the right, the action line under them
#include <algorithm>
#include "ap_row_draw.h"
#include "ap_screens.h"
#include "ap_stepper_draw.h"

namespace ap {
namespace {
void draw_side(ui::Ctx& c, const State& s, float top, float bottom) {
    const float sc = c.s, px = 17 * sc, line = 23 * sc;
    const ImVec2 a(ui::at(c, 600, 0).x, top), b(ui::at(c, 1800, 0).x, bottom);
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

/// The rows of one place, stacked from y at x0..x1 (the List rows scrolled so the cursor shows); the y after them
float draw_place(ui::Ctx& c, State& s, Row::Place place, float x0, float x1, float y, float bottom, float rh, float gap) {
    const int n = (int)s.rows.size();
    std::vector<int> at;
    for (int i = 0; i < n; i++)
        if (s.rows[i].place == place) at.push_back(i);
    const int visible = std::max(1, (int)((bottom - y + gap) / (rh + gap)));
    if (place == Row::List) {
        const auto p = std::find(at.begin(), at.end(), s.sel);
        const int pos = p == at.end() ? -1 : (int)(p - at.begin());
        if (pos >= 0 && pos < s.first) s.first = pos;
        if (pos >= s.first + visible) s.first = pos - visible + 1;
        s.first = std::max(0, std::min(s.first, std::max(0, (int)at.size() - visible)));
    }
    const int from = place == Row::List ? s.first : 0;
    for (int k = from; k < (int)at.size() && k < from + visible; k++) {
        const ImVec2 a(x0, y), b(x1, y + rh);
        s.rects[at[k]] = ImVec4(a.x, a.y, b.x, b.y);
        draw_row(c, s.rows[at[k]], a, b, at[k] == s.sel && !s.edit.on);
        y += rh + gap;
    }
    return y;
}

/// The action line: the status wrapped at the left, the Action rows side by side at the right
void draw_action(ui::Ctx& c, State& s, float x0, float x1, float y0, float y1) {
    const float bw = ui::lu(c, 400), gap = 12 * c.s, mid = (y0 + y1) * 0.5f;
    float right = x1;
    for (int i = (int)s.rows.size() - 1; i >= 0; i--) {
        if (s.rows[i].place != Row::Action) continue;
        const ImVec2 a(right - bw, mid - ui::lu(c, 45)), b(right, mid + ui::lu(c, 45));
        s.rects[i] = ImVec4(a.x, a.y, b.x, b.y);
        draw_row(c, s.rows[i], a, b, i == s.sel && !s.edit.on);
        right = a.x - gap;
    }
    const float px = ui::lu(c, 46 * ui::kType), w = right - x0 - gap;
    const ImU32 col = s.status_bad ? ui::rgba(255, 140, 120) : ui::kInk;
    const float h = ui::para(c, c.f.body, px, ImVec2(x0, y0), col, s.status.c_str(), w, false);
    ui::para(c, c.f.body, px, ImVec2(x0, std::max(y0, mid - h * 0.5f)), col, s.status.c_str(), w);
}

void draw_frame(ui::Ctx& c, State& s, float top, float bottom) {
    const float sc = c.s, gap = 8 * sc, rh = ui::lu(c, 96);
    const float x0 = ui::at(c, -1740, 0).x, xr = ui::at(c, 1800, 0).x, cx0 = ui::at(c, -1120, 0).x, cx1 = ui::at(c, 560, 0).x;
    s.rects.assign(s.rows.size(), ImVec4(0, 0, 0, 0));
    float y = draw_place(c, s, Row::Top, x0, cx1, top, bottom, rh, gap);
    c.d->AddRectFilled(ImVec2(x0, y), ImVec2(xr, y + 2 * sc), ui::kSeparator);
    const float body = y + 14 * sc, act_top = bottom - ui::lu(c, 120), box_top = body + ui::lu(c, 90);
    stepper_draw(c, s, x0, ui::at(c, -1180, 0).x, body);
    ui::text_mid(c, c.f.strong, 26 * sc, cx0, body + ui::lu(c, 40), ui::kGoldHi, step_title(s.st.mode, s.info.step));
    ui::box(c, ImVec2(cx0 - ui::lu(c, 20), box_top), ImVec2(cx1 + ui::lu(c, 20), act_top - gap));
    draw_place(c, s, Row::List, cx0, cx1, box_top + gap, act_top - gap * 2, rh, gap);
    if (!s.side.empty()) draw_side(c, s, box_top, act_top - gap);
    draw_action(c, s, cx0, xr, act_top, bottom);
    if (s.edit.on) draw_edit(c, s.edit, s.kbd);
}
}

void page_draw(ui::Ctx& c) {
    State& s = state();
    const float sc = c.s, top = ui::banner_height(c) + 18 * sc, bottom = ui::prompt_bar_top(c) - 10 * sc;
    const float mid = (ui::at(c, -1740, 0).x + ui::at(c, 1800, 0).x) * 0.5f;
    const bool unavailable = !host() || !available(host()->game_folder) || !page_started();
    if (unavailable) ui::text_mid_centre(c, c.f.body, ui::lu(c, 54 * ui::kType), mid, top + 60 * sc, ui::kSoft, "Archipelia is not available yet");
    else if (s.loading) ui::text_mid_centre(c, c.f.body, ui::lu(c, 54 * ui::kType), mid, top + 60 * sc, ui::kSoft, "Loading");
    else draw_frame(c, s, top, bottom);
    static const ui::Prompt normal[] = {{ui::kUpDown, "Choose"}, {ui::kConfirm, "Select"}, {ui::kTabs, "Category"}, {ui::kBack, "Back"}};
    static const ui::Prompt typing[] = {{ui::kConfirm, "Done"}, {ui::kBack, "Cancel"}};
    if (s.edit.on) ui::prompt_bar(c, typing, 2);
    else ui::prompt_bar(c, normal, 4);
}
}
