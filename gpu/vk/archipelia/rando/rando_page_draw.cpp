// Archipelia: the Randomizer tab's page drawn: the sidebar at the left, the sections' lines at the right, the warning over them, the help panel at the far right
#include <algorithm>
#include "rando_page.h"
#include "../ap_panel_draw.h"
#include "../ap_scrollbar.h"
#include "../ap_screens.h"
#include "rando_internal.h"
#include "rando_layout.h"

namespace ap::rando {
namespace {
/// A line's height in the pane w wide: a header's own; a row's from the shared row code (an Info as tall as the lines its text wraps to)
float line_h(ui::Ctx& c, const Line& l, float w) { return l.header ? ui::lu(c, 76) : row_height(c, l.row, 0, w); }

/// The sidebar: a caption where the heading changes (its own line, above its entries), an entry each; the chosen one marked, the
/// cursor on it while the sidebar has focus. Too many for the height: it scrolls, the chosen entry whole
void draw_side(ui::Ctx& c, RState& s, float x0, float x1, float top, float bottom) {
    const float sc = c.s, eh = ui::lu(c, 100), ch = ui::lu(c, 84), gap = 6 * sc;
    const int n = (int)s.entries.size();
    s.side_rects.assign(n, ImVec4(0, 0, 0, 0));
    auto cap = [&](int i) { return !s.entries[i].heading.empty() && (i == s.side_first || s.entries[i].heading != s.entries[i - 1].heading); };
    auto height = [&](int i) { return eh + gap + (cap(i) ? ch : 0); };
    s.side_first = std::clamp(s.side_first, 0, std::max(n - 1, 0));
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
            ui::text_mid(c, c.f.strong, ui::lu(c, 50), x0 + ui::lu(c, 30), y + ch * 0.55f, ui::kGoldHi, s.entries[i].heading.c_str());
            y += ch;
        }
        const ImVec2 a(x0, y), b(x1, y + eh);
        s.side_rects[i] = ImVec4(a.x, a.y, b.x, b.y);
        Row r;
        r.kind = Row::Button, r.label = s.entries[i].title;
        draw_row(c, r, a, b, (i == s.side && s.focus == Focus::Side) || i == s.side_hover);   // (the pointer's entry lit: a click chooses it)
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

/// A section's header at y; the line's rect is a..b
void draw_header(ui::Ctx& c, const Line& l, float x0, float y, float h) {
    ui::text_mid(c, c.f.strong, 22 * c.s, x0 + ui::lu(c, 30), y + h * 0.5f, ui::kGoldHi, l.row.label.c_str());
}

/// The lines from s.first, the cursor and its section's header kept in view; their rects kept for the mouse. Scrolled past a
/// header, the header of the section holding the first line shown is pinned at the top; a scroll bar when the list is longer
void draw_lines(ui::Ctx& c, RState& s, const Bounds& bd, float top, float bottom) {
    const int n = (int)s.lines.size();
    const float gap = 8 * c.s, x0 = bd.pane0, x1 = bd.pane1, w = x1 - x0;
    s.rects.assign(n, ImVec4(0, 0, 0, 0));
    if (!n) return;
    auto header_of = [&](int i) { while (i >= 0 && !s.lines[i].header) i--; return i; };   // (-1: none)
    auto pin = [&](int first) { return s.lines[first].header || header_of(first) < 0 ? 0.0f : line_h(c, s.lines[header_of(first)], w) + gap; };
    auto room = [&](int from, int to) {
        float y = pin(from);
        for (int i = from; i <= to; i++) y += line_h(c, s.lines[i], w) + gap;
        return y <= bottom - top;
    };
    s.first = std::clamp(s.first, 0, n - 1);
    if (s.sel < s.first) s.first = s.sel;
    while (s.first < s.sel && !room(s.first, s.sel)) s.first++;
    if (s.first == s.sel && s.sel > 0 && s.lines[s.sel - 1].header) s.first = s.sel - 1;   // (its section's header with it)
    float y = top;
    const int hp = s.lines[s.first].header ? -1 : header_of(s.first);
    if (hp >= 0) draw_header(c, s.lines[hp], x0, y, line_h(c, s.lines[hp], w)), y += pin(s.first);
    const float view_top = y;
    int last = s.first;
    for (int i = s.first; i < n && y + line_h(c, s.lines[i], w) <= bottom; i++) {
        const Line& l = s.lines[i];
        const ImVec2 a(x0, y), b(x1, y + line_h(c, l, w));
        if (l.header) draw_header(c, l, x0, y, line_h(c, l, w));
        else s.rects[i] = ImVec4(a.x, a.y, b.x, b.y), draw_row(c, l.row, a, b, i == s.sel && s.focus != Focus::Side && !s.edit.on);
        y += line_h(c, l, w) + gap, last = i;
    }
    if (s.first == 0 && last == n - 1) return;   // (all of it shown)
    float before = 0, total = 0;
    for (int i = 0; i < n; i++) {
        if (i == s.first) before = total;
        total += line_h(c, s.lines[i], w) + gap;
    }
    scrollbar_draw(c, bd.bar0, bd.bar1, top, bottom, before, std::min(y - view_top, total), total);
}

void draw_prompts(ui::Ctx& c, const RState& s) {
    static const ui::Prompt side[] = {{ui::kUpDown, "Choose"}, {ui::kConfirm, "Open"}, {ui::kTabs, "Category"}, {ui::kBack, "Back"}};
    static const ui::Prompt list[] = {{ui::kUpDown, "Choose"}, {ui::kLeftRight, "Change"}, {ui::kPrevSect, "Prev section"}, {ui::kNextSect, "Next section"},
                                      {ui::kConfirm, "Select"}, {ui::kBack, "Sidebar"}};
    static const ui::Prompt typing[] = {{ui::kConfirm, "Done"}, {ui::kBack, "Cancel"}};
    if (s.edit.on) ui::prompt_bar(c, typing, 2);
    else if (s.focus == Focus::Side) ui::prompt_bar(c, side, 4);
    else ui::prompt_bar(c, list, 6);
}
}

void page_draw(ui::Ctx& c) {
    RState& s = rstate();
    const float sc = c.s, top = ui::banner_height(c) + 18 * sc, bottom = ui::prompt_bar_top(c) - 10 * sc;
    const Bounds bd = bounds(c);
    if (!s.view || !s.snap.loaded) {
        ui::text_mid_centre(c, c.f.body, ui::lu(c, 54 * ui::kType), c.w * 0.5f, top + 60 * sc, ui::kSoft, s.view ? "Loading" : "The randomizer is not available yet");
    } else {
        draw_side(c, s, bd.side0, bd.side1, top, bottom);
        const float lines_top = draw_warning(c, warning_of(s), bd.pane0, bd.pane1, top);
        draw_lines(c, s, bd, lines_top, bottom);
        HelpFocus hf;
        Panel help = help_panel(c, s, bd.panel1 - bd.panel0 - 2 * ui::lu(c, space::kBoxSide), bottom - top, &hf);   // (what the line means, its choices)
        if (hf.key != s.help_key) s.help_key = hf.key, s.help_scroll = hf.follow;   // (about something new: its highlighted entry in view)
        help.scroll = s.help_scroll;
        PanelScroll ps;
        panel_draw(c, help, bd.panel0, top, bd.panel1, bottom, &ps);
        s.help_max = ps.max, s.help_scroll = std::min(s.help_scroll, ps.max);   // (what the input scrolls by)
        s.help_rect = ImVec4(bd.panel0, top, bd.panel1, bottom);
        if (s.edit.on) draw_edit(c, s.edit, s.kbd);
    }
    draw_prompts(c, s);
}
}
