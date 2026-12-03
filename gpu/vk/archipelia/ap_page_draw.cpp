// Archipelia: the menu tab's page drawn (docs/archipelia/tab-design.md 5.2): the stepper at the left, the step's title and rows in a
// box (the Join step's lobby list in a second box under it), the panel in a box at the right, the action line under them; all inside the Randomizer's bounds (ap_layout.h)
#include <algorithm>
#include "ap_content_draw.h"
#include "ap_layout.h"
#include "ap_list_draw.h"
#include "ap_panel_draw.h"
#include "ap_stepper_draw.h"

namespace ap {
namespace {
void draw_frame(ui::Ctx& c, State& s, const Bounds& bd, float top, float bottom) {
    const float sc = c.s, gap = 8 * sc, pad = ui::lu(c, space::kCardSide), vpad = ui::lu(c, space::kCardTop);
    const float box_top = top + ui::lu(c, 140), act_top = bottom - ui::lu(c, 120), box_bot = act_top - gap;   // (the title has room under it)
    s.rects.assign(s.rows.size(), ImVec4(0, 0, 0, 0));
    stepper_draw(c, s, bd.side0, bd.side1, top);
    ui::text_mid(c, c.f.strong, 26 * sc, bd.cont0 + pad, top + ui::lu(c, 40), ui::kGoldHi, step_title(s.st.mode, s.info.step));
    // The Join step's Auto list: the rows' box on top (as tall as they are, at most 45 of a hundred of the height), the list under it
    float rows_bot = box_bot;
    if (s.list_on) rows_bot = std::min(box_top + 2 * vpad + content_height(c, s, bd.cont1 - bd.cont0 - 2 * pad), box_top + (box_bot - box_top) * 0.45f);
    ui::box(c, ImVec2(bd.cont0, box_top), ImVec2(bd.cont1, rows_bot));
    content_draw(c, s, bd.cont0 + pad, bd.cont1 - pad, box_top + vpad, rows_bot - vpad);
    if (s.list_on) list_draw(c, s, bd.cont0, rows_bot + gap, bd.cont1, box_bot);
    PanelScroll ps;
    panel_draw(c, s.panel, bd.panel0, box_top, bd.panel1, box_bot, &ps);
    s.panel_max = ps.max, s.panel_page = ps.page;   // (what the input scrolls by; the draw clamps the scroll itself)
    s.view_scroll = std::min(s.view_scroll, ps.max);
    const float edge = ui::lu(c, 50);   // (the status starts as far in from the container's left edge as the buttons end from the panel's right)
    action_draw(c, s, bd.cont0 + edge, bd.panel1 - edge, act_top, bottom);
    if (s.edit.on) draw_edit(c, s.edit, s.kbd);
}
}

void page_draw(ui::Ctx& c) {
    State& s = state();
    const float sc = c.s, top = ui::banner_height(c) + 18 * sc, bottom = ui::prompt_bar_top(c) - 10 * sc;
    const Bounds bd = page_bounds(c);
    const float mid = (bd.back0 + bd.back1) * 0.5f;
    const bool unavailable = !host() || !available(host()->game_folder) || !page_started();
    if (unavailable) ui::text_mid_centre(c, c.f.body, ui::lu(c, 54 * ui::kType), mid, top + 60 * sc, ui::kSoft, "Archipelia is not available yet");
    else if (s.loading) ui::text_mid_centre(c, c.f.body, ui::lu(c, 54 * ui::kType), mid, top + 60 * sc, ui::kSoft, "Loading");
    else draw_frame(c, s, bd, top, bottom);
    static const ui::Prompt normal[] = {{ui::kUpDown, "Choose"}, {ui::kConfirm, "Select"}, {ui::kTabs, "Category"}, {ui::kBack, "Back"}};
    const ui::Prompt scroll[] = {{ui::kUpDown, "Choose"}, {ui::kConfirm, "Select"}, {ui::kTabs, "Category"}, {ui::kBack, "Back"},
                                 {ui::kKey, "Scroll", c.pad ? "R-stick" : "PgUp PgDn"}};   // (only while the panel is taller than its box)
    static const ui::Prompt typing[] = {{ui::kConfirm, "Done"}, {ui::kBack, "Cancel"}};
    if (s.edit.on) ui::prompt_bar(c, typing, 2);
    else if (s.panel_max > 0 && !unavailable && !s.loading) ui::prompt_bar(c, scroll, 5);
    else ui::prompt_bar(c, normal, 4);
}
}
