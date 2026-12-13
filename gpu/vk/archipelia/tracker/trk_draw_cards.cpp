// Archipelia: the Tracker's cards (docs/archipelia/tracker.md, Cards): the same sections and headings as the list, each
// section's locations as a grid of cards, the item's picture large at the top of each, under it the item's name, the
// location's name (two lines), and whose item it is when not ours. The game's plates and fonts; trk_picture.cpp the picture
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "../ap_scrollbar.h"
#include "trk_items_shown.h"
#include "trk_page_state.h"
#include "trk_shown_name.h"

namespace ap::trk {
namespace {
struct Grid { int cols; float w, h, gap; };   // (pixels, but cols)
struct VRow { int line; int count; };         // a grid row: its first line and its cards; count 0: a heading

float units(const ui::Ctx& c, float v) { return ui::lu(c, v); }

Grid grid_of(const ui::Ctx& c, float x0, float x1) {
    const float gap = units(c, 40), want = units(c, 450);   // (5 cards in the pane at 16:9, more on a wider screen)
    Grid g;
    g.cols = std::clamp((int)std::lround((x1 - x0 + gap) / (want + gap)), 3, 8);
    g.gap = gap, g.w = (x1 - x0 - gap * (g.cols - 1)) / g.cols, g.h = units(c, 386);
    return g;
}

/// text centred on cx, cut to w with an ellipsis
void centred(ui::Ctx& c, ImFont* font, float px, float cx, float y, ImU32 col, const std::string& t, float w) {
    std::string out;
    const float dw = ui::fit_text(t.c_str(), font, px, w, &out);
    if (!out.empty()) c.d->AddText(font, px, ImVec2(cx - dw * 0.5f, ui::mid_top(font, px, y)), col, out.c_str());
}

/// a name over at most two lines: the words that fit the first line, the rest cut to the second
void two_lines(ui::Ctx& c, ImFont* font, float px, float cx, float y, float step, ImU32 col, const std::string& t, float w) {
    const char* p = t.c_str();
    const char* end = p + t.size();
    const char* cut = font->CalcWordWrapPosition(px, p, end, w);
    if (cut == p) for (cut = p + 1; cut < end && ((unsigned char)*cut & 0xC0) == 0x80;) cut++;
    const char* rest = cut;
    while (rest < end && *rest == ' ') rest++;
    centred(c, font, px, cx, y, col, std::string(p, cut), w);
    if (rest < end) centred(c, font, px, cx, y + step, col, std::string(rest, end), w);
}

void card(ui::Ctx& c, const Loc& l, ImVec2 a, ImVec2 b) {
    const bool done = l.access == Access::Checked, gold = l.progression && !done;
    const ImU32 ink = gold ? ui::kValueOnInk : done ? ui::kSoft : ui::kInk, sub = gold ? ui::kValueOnInk : ui::kSoft;
    const float cx = (a.x + b.x) * 0.5f, pad = units(c, 16), w = b.x - a.x - 2 * pad, side = std::min(units(c, 212), b.x - a.x - units(c, 24));
    ui::value_plate(c, a, b, gold, done ? 0.6f : 1.0f);
    const ImVec2 top(cx - side * 0.5f, a.y + units(c, 14));
    picture(c, l, top, ImVec2(top.x + side, top.y + side), done, ink);
    const std::string item = l.item.empty() ? "-" : l.item;
    const float big = units(c, 38), wide = ui::size_of(c.f.strong, big, item.c_str()).x;   // (a long name smaller, then cut)
    centred(c, c.f.strong, std::max(big * 0.75f, std::min(big, big * w / std::max(wide, 1.0f))), cx, a.y + units(c, 256), ink, item, w);
    two_lines(c, c.f.body, units(c, 31), cx, a.y + units(c, 294), units(c, 33), sub, shown_name(l.name), w);
    if (!l.own && !l.player.empty()) centred(c, c.f.body, units(c, 29), cx, a.y + units(c, 362), sub, l.player, w);
    if (l.hinted && !l.checked) hint_mark(c, ImVec2(b.x - units(c, 70), a.y + units(c, 30)));
    if (l.access != Access::Unknown) {   // (the status mark in the corner, on a dark disc: the orange plate hides a gold mark)
        const ImVec2 m(b.x - units(c, 30), a.y + units(c, 30));
        c.d->AddCircleFilled(m, units(c, 24), ui::alpha(ui::kValue, 0.85f));
        mark(c, l.access, m);
    }
}
}

void draw_cards(ui::Ctx& c, PState& s, float x0, float x1, float bar0, float bar1, float top, float bottom) {
    const int n = (int)s.lines.size();
    const Grid g = grid_of(c, x0, x1);
    Loc masked;   // (a card's location with its item hidden)
    const float hh = units(c, 96), gap = 6 * c.s, room = bottom - top;
    s.cols = g.cols, s.line_rects.assign(n, ImVec4()), s.list_rect = ImVec4(x0, top, bar1, bottom);
    s.shown = std::max(1, (int)(room / (g.h + gap)));
    std::vector<VRow> vr;   // (the grid's rows: a heading, or up to cols cards of one section)
    int vsel = -1;
    for (int i = 0; i < n;) {
        int cnt = 0;
        while (!s.lines[i].header && i + cnt < n && !s.lines[i + cnt].header && cnt < g.cols) cnt++;
        if (s.sel >= i && s.sel < i + cnt) vsel = (int)vr.size();
        vr.push_back({i, cnt});
        i += cnt ? cnt : 1;
    }
    const int nv = (int)vr.size();
    s.units = nv;
    if (!nv) return;
    const auto height = [&](int v) { return (vr[v].count ? g.h : hh) + gap; };
    s.first = std::clamp(s.first, 0, nv - 1);
    if (s.follow && vsel >= 0) {   // (the cursor's row in view, its heading too when it is the section's first)
        const int want = vsel > 0 && !vr[vsel - 1].count ? vsel - 1 : vsel;
        if (want < s.first) s.first = want;
        for (;;) {
            float used = 0;
            for (int v = s.first; v <= vsel; v++) used += height(v);
            if (used <= room || s.first >= vsel) break;
            s.first++;
        }
    }
    float rest = 0;   // (a shorter list than before, or its end: scrolled back until the rows fill the pane)
    for (int v = s.first; v < nv; v++) rest += height(v);
    while (s.first > 0 && rest + height(s.first - 1) - gap <= room) rest += height(--s.first);
    float y = top, before = 0, total = 0;
    for (int v = 0; v < nv; v++) total += height(v), before += v < s.first ? height(v) : 0;
    ImVec4 chosen;
    int last = s.first;
    for (int v = s.first; v < nv && y + height(v) - gap <= bottom; v++, y += height(v - 1)) {
        last = v;
        if (!vr[v].count) {
            draw_heading(c, s.sections[s.lines[vr[v].line].section], x0, x1, y, hh);
            continue;
        }
        for (int k = 0; k < vr[v].count; k++) {
            const int i = vr[v].line + k;
            const ImVec2 a(x0 + k * (g.w + g.gap), y), b(a.x + g.w, y + g.h);
            card(c, as_shown(s.snap.locs[s.lines[i].loc], s.items, masked), a, b);
            s.line_rects[i] = ImVec4(a.x, a.y, b.x, b.y);
            if (i == s.sel) chosen = s.line_rects[i];
        }
    }
    if (chosen.z > chosen.x) ui::cursor(c, ImVec2(chosen.x, chosen.y), ImVec2(chosen.z, chosen.w), c.pulse);   // (over the next cards' edges)
    s.shown = std::max(1, last - s.first + 1);
    scrollbar_draw(c, bar0, bar1, top, bottom, before, room, total);
}
}
