// Archipelia: what the Tracker's marks and colours mean: a row's status mark (the list draws the same one) and the legend
// under the left column: each status with its mark and its name in the colour its rows have, then the two item plates
#include "trk_page_state.h"

namespace ap::trk {
void mark(ui::Ctx& c, Access a, ImVec2 m) {
    const float r = ui::lu(c, 16);
    if (a == Access::Available) ui::diamond(c, m, r, ui::kGoldHi);
    else if (a == Access::Locked) ui::diamond(c, m, r, ui::alpha(ui::kSoft, 0.5f));
    else if (a == Access::Checked) {
        const ImVec2 p0(m.x - r, m.y), p1(m.x - r * 0.3f, m.y + r * 0.7f), p2(m.x + r, m.y - r * 0.8f);
        c.d->AddLine(p0, p1, ui::kSoft, ui::lu(c, 7)), c.d->AddLine(p1, p2, ui::kSoft, ui::lu(c, 7));
    }
}

float hint_mark(ui::Ctx& c, ImVec2 right_mid) {
    const float px = ui::lu(c, 30);
    ui::text_mid_right(c, c.f.strong, px, right_mid.x, right_mid.y, ui::kGoldHi, "Hint");
    return ui::size_of(c.f.strong, px, "Hint").x;
}

ImU32 name_ink(Access a) {
    return a == Access::Checked ? ui::alpha(ui::kSoft, 0.7f) : a == Access::Locked ? ui::kSoft : ui::kInk;
}

float draw_legend(ui::Ctx& c, float x0, float x1, float top, float k) {
    struct Status { Access access; const char* text; };
    const Status states[] = {{Access::Available, "Can be reached now"}, {Access::Locked, "Not reachable yet"}, {Access::Checked, "Already checked"}};
    const float cap = ui::lu(c, 64 * k), step = ui::lu(c, 50 * k), px = ui::lu(c, 38 * ui::kType * k), pad = ui::lu(c, 30);
    const float mark_x = x0 + pad + ui::lu(c, 30), text_x = x0 + pad + ui::lu(c, 84), text_w = x1 - text_x;
    ui::text_mid(c, c.f.strong, ui::lu(c, 50 * k), x0 + pad, top + cap * 0.55f, ui::kGoldHi, "Legend");
    float my = top + cap + step * 0.5f;
    for (const Status& s : states) {
        mark(c, s.access, ImVec2(mark_x, my));
        ui::text_mid_fit(c, c.f.body, px, text_x, my, name_ink(s.access), s.text, text_w);
        my += step;
    }
    for (const bool gold : {true, false}) {
        const float w = ui::lu(c, 30 * k), h = ui::lu(c, 20 * k);
        ui::value_plate(c, ImVec2(mark_x - w, my - h), ImVec2(mark_x + w, my + h), gold);
        ui::text_mid_fit(c, c.f.body, px, text_x, my, ui::kInk, gold ? "Progress item" : "Other item", text_w);
        my += step;
    }
    return my - step * 0.5f;   // (the y under it)
}
}
