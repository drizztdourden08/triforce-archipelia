// Archipelia: the Randomizer tab's page drawn: the sidebar at the left, the sections' lines at the right, the warning over them, the tip under
#include <algorithm>
#include "rando_page.h"
#include "../ap_screens.h"
#include "rando_internal.h"

namespace ap::rando {
namespace {
float line_h(const ui::Ctx& c, const Line& l) { return l.header ? ui::lu(c, 76) : ui::lu(c, 112); }

/// The sidebar: a caption where the heading changes, an entry each; the chosen one marked, the cursor on it while the sidebar has focus
void draw_side(ui::Ctx& c, RState& s, float x0, float x1, float top, float bottom) {
    const float sc = c.s, eh = ui::lu(c, 100), ch = ui::lu(c, 64), gap = 6 * sc;
    const int n = (int)s.entries.size();
    s.side_rects.assign(n, ImVec4(0, 0, 0, 0));
    auto cap = [&](int i) { return i > 0 && s.entries[i].heading != s.entries[i - 1].heading; };
    auto height = [&](int i) { return eh + gap + (cap(i) ? ch : 0); };
    if (s.side < s.side_first) s.side_first = s.side;
    for (;;) {   // (the chosen entry shown whole: the first moves down until it fits)
        float y = 0;
        for (int i = s.side_first; i <= s.side; i++) y += height(i);
        if (y <= bottom - top || s.side_first >= s.side) break;
        s.side_first++;
    }
    float y = top;
    for (int i = s.side_first; i < n && y + height(i) <= bottom; i++) {
        if (cap(i)) {
            ui::text_mid(c, c.f.strong, 20 * sc, x0 + ui::lu(c, 30), y + ch * 0.5f, ui::kGoldHi, s.entries[i].heading.c_str());
            y += ch;
        }
        const ImVec2 a(x0, y), b(x1, y + eh);
        s.side_rects[i] = ImVec4(a.x, a.y, b.x, b.y);
        Row r;
        r.kind = Row::Button, r.label = s.entries[i].title;
        draw_row(c, r, a, b, i == s.side && s.focus == Focus::Side);
        if (i == s.side) c.d->AddRectFilled(ImVec2(a.x - 10 * sc, a.y + 8 * sc), ImVec2(a.x - 4 * sc, b.y - 8 * sc), ui::kGoldHi);   // (the page shown)
        y += eh + gap;
    }
}

/// The page's warning in a box at the top of the pane; the y below it
float draw_warning(ui::Ctx& c, const std::string& text, float x0, float x1, float top) {
    if (text.empty()) return top;
    const float px = 19 * c.s, pad = ui::lu(c, 36), w = x1 - x0 - 2 * pad;
    const float h = ui::para(c, c.f.body, px, ImVec2(0, 0), ui::kInk, text.c_str(), w, false) + 2 * pad;
    ui::box(c, ImVec2(x0, top), ImVec2(x1, top + h));
    ui::para(c, c.f.body, px, ImVec2(x0 + pad, top + pad), ui::kGoldHi, text.c_str(), w);
    return top + h + 14 * c.s;
}

/// The tip of the line the cursor is on, in a box at the bottom of the pane
void draw_tip(ui::Ctx& c, const std::string& tip, float x0, float x1, float top, float bottom) {
    if (tip.empty()) return;
    const float px = 18 * c.s, pad = ui::lu(c, 36);
    ui::box(c, ImVec2(x0, top), ImVec2(x1, bottom));
    ui::para(c, c.f.body, px, ImVec2(x0 + pad, top + pad * 0.7f), ui::kInk, tip.c_str(), x1 - x0 - 2 * pad);
}

/// The lines from s.first, the cursor kept in view; their rects kept for the mouse
void draw_lines(ui::Ctx& c, RState& s, float x0, float x1, float top, float bottom) {
    const int n = (int)s.lines.size();
    const float gap = 8 * c.s;
    s.rects.assign(n, ImVec4(0, 0, 0, 0));
    if (!n) return;
    auto room = [&](int from, int to) { float y = 0; for (int i = from; i <= to; i++) y += line_h(c, s.lines[i]) + gap; return y <= bottom - top; };
    s.first = std::clamp(s.first, 0, n - 1);
    if (s.sel < s.first) s.first = s.sel;
    while (s.first < s.sel && !room(s.first, s.sel)) s.first++;
    if (s.first == s.sel && s.sel > 0 && s.lines[s.sel - 1].header) s.first = s.sel - 1;   // (its section's header with it)
    float y = top;
    for (int i = s.first; i < n && y + line_h(c, s.lines[i]) <= bottom; i++) {
        const Line& l = s.lines[i];
        const ImVec2 a(x0, y), b(x1, y + line_h(c, l));
        if (l.header) ui::text_mid(c, c.f.strong, 22 * c.s, a.x + ui::lu(c, 30), (a.y + b.y) * 0.5f, ui::kGoldHi, l.row.label.c_str());
        else s.rects[i] = ImVec4(a.x, a.y, b.x, b.y), draw_row(c, l.row, a, b, i == s.sel && s.focus != Focus::Side && !s.edit.on);
        y += line_h(c, l) + gap;
    }
}

void draw_prompts(ui::Ctx& c, const RState& s) {
    static const ui::Prompt side[] = {{ui::kUpDown, "Choose"}, {ui::kConfirm, "Open"}, {ui::kTabs, "Category"}, {ui::kBack, "Back"}};
    static const ui::Prompt list[] = {{ui::kUpDown, "Choose"}, {ui::kLeftRight, "Change"}, {ui::kConfirm, "Select"}, {ui::kBack, "Sidebar"}};
    static const ui::Prompt typing[] = {{ui::kConfirm, "Done"}, {ui::kBack, "Cancel"}};
    if (s.edit.on) ui::prompt_bar(c, typing, 2);
    else if (s.focus == Focus::Side) ui::prompt_bar(c, side, 4);
    else ui::prompt_bar(c, list, 4);
}
}

void page_draw(ui::Ctx& c) {
    RState& s = rstate();
    const float sc = c.s, top = ui::banner_height(c) + 18 * sc, bottom = ui::prompt_bar_top(c) - 10 * sc;
    const float sx0 = ui::at(c, -1740, 0).x, sx1 = ui::at(c, -1080, 0).x, px0 = ui::at(c, -1000, 0).x, px1 = ui::at(c, 1800, 0).x;
    if (!s.view || !s.snap.loaded) {
        ui::text_mid_centre(c, c.f.body, ui::lu(c, 54 * ui::kType), c.w * 0.5f, top + 60 * sc, ui::kSoft, s.view ? "Loading" : "The randomizer is not available yet");
    } else {
        draw_side(c, s, sx0, sx1, top, bottom);
        const float tip_h = ui::lu(c, 270), lines_top = draw_warning(c, warning_of(s), px0, px1, top);
        draw_lines(c, s, px0, px1, lines_top, bottom - tip_h - 14 * sc);
        const bool on_line = s.focus != Focus::Side && s.sel >= 0 && s.sel < (int)s.lines.size();
        draw_tip(c, on_line ? s.lines[s.sel].tip : std::string(), px0, px1, bottom - tip_h, bottom);
        if (s.edit.on) draw_edit(c, s.edit, s.kbd);
    }
    draw_prompts(c, s);
}
}
