// Archipelia: the Tracker's list: a heading for each section (its name, its checked of total), then its rows: the location
// with its mark at the left, at the right the item there and whose it is ("-" when not known). The game's plates, fonts
// and icons (trk_icons.h: the item's, and the location's kind where the game has one)
#include <algorithm>
#include <string>
#include "../ap_scrollbar.h"
#include "trk_icon_names.h"
#include "trk_icons.h"
#include "trk_page_state.h"

namespace ap::trk {
namespace {
/// The row's mark: a gold diamond Available, a dim one Locked, a check Checked (drawn: tracker.md lists it as new), none Unknown
void mark(ui::Ctx& c, Access a, ImVec2 m) {
    const float r = ui::lu(c, 16);
    if (a == Access::Available) ui::diamond(c, m, r, ui::kGoldHi);
    else if (a == Access::Locked) ui::diamond(c, m, r, ui::alpha(ui::kDim, 0.8f));
    else if (a == Access::Checked) {
        const ImVec2 p0(m.x - r, m.y), p1(m.x - r * 0.3f, m.y + r * 0.7f), p2(m.x + r, m.y - r * 0.8f);
        c.d->AddLine(p0, p1, ui::kSoft, ui::lu(c, 7)), c.d->AddLine(p1, p2, ui::kSoft, ui::lu(c, 7));
    }
}

void heading(ui::Ctx& c, const Section& sec, float x0, float x1, float y, float h) {
    ui::separator(c, x0, x1, y + h * 0.18f);
    ui::text_mid(c, c.f.strong, ui::lu(c, 50), x0 + ui::lu(c, 30), y + h * 0.62f, ui::kGoldHi, sec.title.c_str());
    const std::string n = std::to_string(sec.checked) + " / " + std::to_string(sec.total);
    ui::text_mid_right(c, c.f.number ? c.f.number : c.f.body, ui::lu(c, 44), x1 - ui::lu(c, 30), y + h * 0.62f, ui::kSoft, n.c_str());
}

/// the game's icon `name` in a square of side `side` from x, centred on my; its width and a gap, 0 when none is drawn
float icon_at(ui::Ctx& c, const char* name, float x, float my, float side, bool dim) {
    const ui::Art* t = icon(name);
    if (!t) return 0;
    ui::image(c, t, ImVec2(x, my - side * 0.5f), ImVec2(x + side, my + side * 0.5f), ui::alpha(IM_COL32_WHITE, dim ? 0.45f : 1.0f));
    return side + ui::lu(c, 14);
}

/// the item there on its plate a..b: the game's icon, the item's name, whose it is when not ours
void value(ui::Ctx& c, const Loc& l, ImVec2 a, ImVec2 b, float side) {
    const bool done = l.access == Access::Checked, gold = l.progression && !done;
    const float my = (a.y + b.y) * 0.5f, pad = ui::lu(c, 30);
    const ImU32 ink = gold ? ui::kValueOnInk : done ? ui::kSoft : ui::kInk;
    ui::value_plate(c, a, b, gold);
    const std::string item = l.item.empty() ? "-" : l.item;
    // (an icon for our game's items only: another game's item is its own, whatever its name)
    const float ix = a.x + pad + (l.our_game ? icon_at(c, item_icon(l.item), a.x + pad, my, side, done) : 0);
    const float iw = b.x - ix - pad, px = ui::lu(c, 42 * ui::kType), wpx = ui::lu(c, 36);
    if (l.own || l.player.empty()) {
        ui::text_mid_fit(c, c.f.body, px, ix, my, ink, item.c_str(), iw);
        return;
    }
    const float ww = std::min(iw * 0.45f, ui::size_of(c.f.body, wpx, l.player.c_str()).x);
    ui::text_mid_fit(c, c.f.body, px, ix, my, ink, item.c_str(), iw - ww - pad);
    ui::text_mid_fit(c, c.f.body, wpx, b.x - pad - ww, my, gold ? ui::kValueOnInk : ui::kSoft, l.player.c_str(), ww);
}

/// one location; stacked (the narrow list beside the map): its item under its name, else at its right
void row(ui::Ctx& c, const Loc& l, float x0, float x1, float y, float h, bool sel, bool stacked) {
    const ImVec2 a(x0, y), b(x1, y + h);
    ui::plate(c, a, b, sel);
    if (sel) ui::cursor(c, a, b, c.pulse);
    const bool done = l.access == Access::Checked;
    const ImU32 ink = done ? ui::alpha(ui::kSoft, 0.7f) : l.access == Access::Locked ? ui::kSoft : ui::kInk;
    const float line = stacked ? h * 0.5f : h, my = y + line * 0.5f, pad = ui::lu(c, 30), in = ui::lu(c, 10);
    const float split = stacked ? x1 : x0 + (x1 - x0) * 0.55f, side = ui::lu(c, 64);
    mark(c, l.access, ImVec2(x0 + pad + ui::lu(c, 16), my));
    float name_x = x0 + pad + ui::lu(c, 60);
    name_x += icon_at(c, location_icon(l.name), name_x, my, side, done);
    ui::text_mid_fit(c, c.f.body, ui::lu(c, (stacked ? 40 : 46) * ui::kType), name_x, my, ink, l.name.c_str(), split - name_x - pad);
    value(c, l, ImVec2(stacked ? x0 + in : split, stacked ? y + line : y + in), ImVec2(x1 - in, y + h - in), ui::lu(c, 56));
}
}

void draw_rows(ui::Ctx& c, PState& s, float x0, float x1, float bar0, float bar1, float top, float bottom) {
    const int n = (int)s.lines.size();
    const bool stacked = s.group == Group::Map;
    const float rh = ui::lu(c, stacked ? 164 : 92), hh = ui::lu(c, 96), gap = 6 * c.s;
    s.line_rects.assign(n, ImVec4());
    s.list_rect = ImVec4(x0, top, bar1, bottom);
    const auto height = [&](int i) { return (s.lines[i].header ? hh : rh) + gap; };
    s.shown = std::max(1, (int)((bottom - top) / (rh + gap)));
    if (!n) return;
    s.first = std::clamp(s.first, 0, n - 1);
    if (s.follow) {   // (the cursor in view, its heading too when it is the section's first row)
        int want = s.sel > 0 && s.lines[s.sel - 1].header ? s.sel - 1 : s.sel;
        if (want < s.first) s.first = want;
        for (;;) {
            float used = 0;
            for (int i = s.first; i <= s.sel; i++) used += height(i);
            if (used <= bottom - top || s.first >= s.sel) break;
            s.first++;
        }
    }
    float y = top, before = 0, total = 0;
    for (int i = 0; i < n; i++) total += height(i), before += i < s.first ? height(i) : 0;
    int last = s.first;
    for (int i = s.first; i < n && y + height(i) - gap <= bottom; i++) {
        const Line& l = s.lines[i];
        if (l.header) heading(c, s.sections[l.section], x0, x1, y, hh);
        else row(c, s.snap.locs[l.loc], x0, x1, y, rh, i == s.sel, stacked);
        s.line_rects[i] = ImVec4(x0, y, x1, y + (l.header ? hh : rh));
        y += height(i), last = i;
    }
    s.shown = std::max(1, last - s.first + 1);
    scrollbar_draw(c, bar0, bar1, top, bottom, before, bottom - top, total);
}
}
