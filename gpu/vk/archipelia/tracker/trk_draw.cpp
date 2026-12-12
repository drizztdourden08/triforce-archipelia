// Archipelia: the Tracker page drawn (docs/archipelia/tracker.md, UI; the mockups are a layout reference only): the header with
// the panel's pages, the live line and the counts under it, the filter and grouping column at the left, the list at the right,
// the prompts at the foot. The look is the game's own: its header, plates, fonts, separators, cursor and guides
#include <string>
#include "../ap_layout.h"
#include "trk_page.h"
#include "trk_page_state.h"
#include "trk_store.h"

namespace ap::trk {
namespace {
std::string ago(int64_t ms) {
    const int64_t s = ms / 1000;
    if (s < 5) return "updated just now";
    if (s < 60) return "updated " + std::to_string(s) + "s ago";
    return "updated " + std::to_string(s / 60) + " min ago";
}

/// Live, when the last change was, and at the right Available N and Checked X / Total; the y under it
float draw_live(ui::Ctx& c, const PState& s, float x0, float x1, float top) {
    const float h = ui::lu(c, 90), my = top + h * 0.5f, px = ui::lu(c, 44 * ui::kType);
    const bool live = s.snap.source != Source::None;
    ui::diamond(c, ImVec2(x0 + ui::lu(c, 30), my), ui::lu(c, 14), live ? ui::alpha(ui::kGoldHi, 0.6f + 0.4f * c.pulse) : ui::kDim);
    float x = x0 + ui::lu(c, 64);
    x += ui::text_mid(c, c.f.strong, px, x, my, live ? ui::kGoldHi : ui::kDim, live ? "Live" : "Not tracking") + ui::lu(c, 30);
    if (live) ui::text_mid(c, c.f.body, ui::lu(c, 40), x, my, ui::kSoft, ago(now_ms() - s.snap.updated_ms).c_str());
    const Counts& n = s.snap.counts;
    const std::string right = "Available " + std::to_string(n.available) + "     Checked " + std::to_string(n.checked) + " / " +
                              std::to_string(n.total);
    ui::text_mid_right(c, c.f.strong, px, x1, my, ui::kInk, right.c_str());
    ui::separator(c, x0, x1, top + h);
    return top + h + ui::lu(c, 24);
}

/// A note in a box (why access is not known, or why nothing is listed); the y under it
float draw_note(ui::Ctx& c, const std::string& text, float x0, float x1, float top) {
    if (text.empty()) return top;
    const float px = 19 * c.s, pad = ui::lu(c, space::kBoxSide), w = x1 - x0 - 2 * pad;
    const float h = ui::para(c, c.f.body, px, ImVec2(0, 0), ui::kInk, text.c_str(), w, false) + 2 * pad;
    ui::box(c, ImVec2(x0, top), ImVec2(x1, top + h));
    ui::para(c, c.f.body, px, ImVec2(x0 + pad, top + pad), ui::kGoldHi, text.c_str(), w);
    return top + h + ui::lu(c, space::kCardGap);
}

/// One entry of the left column: its plate, its name, its count at the right; the chosen one's gold bar
void entry(ui::Ctx& c, ImVec4& rect, float x0, float x1, float y, const char* name, const std::string& count, bool chosen, bool hover,
           bool dim) {
    const float h = ui::lu(c, 92);
    const ImVec2 a(x0, y), b(x1, y + h);
    ui::plate(c, a, b, hover, true);
    if (chosen) c.d->AddRectFilled(ImVec2(a.x - 10 * c.s, a.y + 8 * c.s), ImVec2(a.x - 4 * c.s, b.y - 8 * c.s), ui::kGoldHi);
    const ImU32 ink = dim ? ui::kDim : chosen ? ui::kGoldHi : ui::kInk;
    ui::text_mid(c, c.f.strong, ui::lu(c, 44 * ui::kType), x0 + ui::lu(c, 30), y + h * 0.5f, ink, name);
    if (!count.empty()) ui::text_mid_right(c, c.f.body, ui::lu(c, 42), x1 - ui::lu(c, 30), y + h * 0.5f, ui::kSoft, count.c_str());
    rect = ImVec4(a.x, a.y, b.x, b.y);
}

void draw_side(ui::Ctx& c, PState& s, float x0, float x1, float top) {
    const float cap = ui::lu(c, 84), step = ui::lu(c, 92) + 6 * c.s;
    const Counts& n = s.snap.counts;
    const int counts[4] = {n.available, n.locked, n.checked, n.total};
    float y = top;
    ui::text_mid(c, c.f.strong, ui::lu(c, 50), x0 + ui::lu(c, 30), y + cap * 0.55f, ui::kGoldHi, "Filter");
    y += cap;
    for (int i = 0; i < 4; i++, y += step)
        entry(c, s.filter_rects[i], x0, x1, y, filter_name((Filter)i), std::to_string(counts[i]), (int)s.filter == i, s.hover_filter == i, false);
    y += ui::lu(c, space::kHeadAbove) * 0.5f;
    ui::text_mid(c, c.f.strong, ui::lu(c, 50), x0 + ui::lu(c, 30), y + cap * 0.55f, ui::kGoldHi, "Group by");
    y += cap;
    for (int i = 0; i < 3; i++, y += step)
        entry(c, s.group_rects[i], x0, x1, y, group_name((Group)i), i < kGroupsNow ? "" : "soon", (int)s.group == i,
              s.hover_group == i && i < kGroupsNow, i >= kGroupsNow);
}

void draw_prompts(ui::Ctx& c) {
    const ui::Prompt list[] = {{ui::kUpDown, "Choose"}, {ui::kFaceY, "Filter", "F"}, {ui::kFaceX, "Group", "G"},
                               {ui::kTabs, "Pages"}, {ui::kBack, "Back"}};
    ui::prompt_bar(c, list, (int)(sizeof list / sizeof *list));
}
}

void header_draw(ui::Ctx& c) { draw_tabs(c, pstate()); }

void page_draw(ui::Ctx& c) {
    PState& s = pstate();
    const float sc = c.s, top = ui::banner_height(c) + 18 * sc, bottom = ui::prompt_bar_top(c) - 10 * sc;
    const Bounds bd = page_bounds(c);
    const float body = draw_live(c, s, bd.side0, bd.bar1, top);
    draw_side(c, s, bd.side0, bd.side1, body);
    std::string note = s.snap.status;
    if (s.snap.source == Source::None && note.empty()) note = "Join a room on the Archipelia tab, or switch a seed on with the Randomizer tab, and its checks show here.";
    else if (!s.lines.size() && note.empty()) note = "Nothing here with this filter.";
    const float rows_top = draw_note(c, note, bd.pane0, bd.pane1, body);
    if (s.group == Group::Map && s.snap.source != Source::None) {   // (the map at the left of the pane, the rows at its right)
        draw_map(c, s, bd.pane0, bd.cont1, rows_top, bottom);
        draw_rows(c, s, bd.panel0, bd.pane1, bd.bar0, bd.bar1, rows_top, bottom);
    } else draw_rows(c, s, bd.pane0, bd.pane1, bd.bar0, bd.bar1, rows_top, bottom);
    draw_prompts(c);
}
}
