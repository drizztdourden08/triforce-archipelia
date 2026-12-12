// Archipelia: the Tracker page's "On screen" list (docs/archipelia/tracker.md, On-screen overlay): one row a category of the
// overlay, under the legend. The pad button R3 (or O) puts the cursor in it: Up and Down move, A toggles, B or R3 goes back to
// the list. The mouse clicks the rows. A toggle takes effect at once (trk_ov_settings.h saves it)
#include <algorithm>
#include "trk_ov_settings.h"
#include "trk_page_state.h"

namespace ap {
void sound(int which);   // (ap_screens.h: the host's; 0 move, 1 accept, 2 back)
}

namespace ap::trk {
bool options_tick(PState& s, const PageInput& p, bool& changed) {
    const Input& in = p.in;
    if (p.options) {
        s.opt_cur = s.opt_cur < 0 ? 0 : -1;
        sound(s.opt_cur < 0 ? 2 : 1), changed = true;
        return s.opt_cur >= 0;
    }
    if (s.opt_cur < 0) return false;
    const int was = s.opt_cur;
    if (in.press[1]) s.opt_cur = std::max(0, s.opt_cur - 1);
    if (in.press[2]) s.opt_cur = std::min(ov::kCats - 1, s.opt_cur + 1);
    if (in.press[15]) s.opt_cur = 0;
    if (in.press[16]) s.opt_cur = ov::kCats - 1;
    if (s.opt_cur != was) sound(0), changed = true;
    if (in.press[7] && !p.click) ov::set(s.opt_cur, !ov::on(s.opt_cur)), sound(1), changed = true;   // (a click's press is the pointer's)
    if (in.press[5]) s.opt_cur = -1, s.back_taken = true, sound(2), changed = true;
    if (in.mouse) changed |= options_pointer(s, (float)in.mx, (float)in.my, p.click);
    return true;
}

bool options_pointer(PState& s, float x, float y, bool click) {
    int hover = -1;
    for (int i = 0; i < ov::kCats; i++)
        if (inside(s.opt_rects[i], x, y)) hover = i;
    bool changed = hover != s.opt_hover;
    s.opt_hover = hover;
    if (click && hover >= 0) ov::set(hover, !ov::on(hover)), s.opt_cur = hover, sound(1), changed = true;
    return changed;
}

float draw_options(ui::Ctx& c, PState& s, float x0, float x1, float top, float k) {
    const float cap = ui::lu(c, 64 * k), h = ui::lu(c, 48 * k), step = ui::lu(c, 54 * k), pad = ui::lu(c, 30);
    ui::text_mid(c, c.f.strong, ui::lu(c, 50 * k), x0 + pad, top + cap * 0.55f, ui::kGoldHi, "On screen");
    float y = top + cap;
    for (int i = 0; i < ov::kCats; i++, y += step) {
        const bool cursor = s.opt_cur == i, hover = s.opt_hover == i, on = ov::on(i);
        const ImVec2 a(x0, y), b(x1, y + h);
        ui::plate(c, a, b, hover || cursor, true);
        if (cursor) c.d->AddRectFilled(ImVec2(a.x - 10 * c.s, a.y + 6 * c.s), ImVec2(a.x - 4 * c.s, b.y - 6 * c.s), ui::kGoldHi);
        const float my = y + h * 0.5f, side = h * 0.5f, bx = x1 - pad - side;
        ui::text_mid_fit(c, c.f.body, ui::lu(c, 38 * ui::kType * k), x0 + pad, my, cursor ? ui::kGoldHi : ui::kInk, ov::label(i), bx - x0 - pad * 2);
        c.d->AddRect(ImVec2(bx, my - side * 0.5f), ImVec2(bx + side, my + side * 0.5f), on ? ui::kGoldHi : ui::kSoft, 0, 0, std::max(1.0f, c.s * 0.8f));
        if (on) {   // (the tick of a checked row, as the list's)
            const ImVec2 p0(bx + side * 0.2f, my), p1(bx + side * 0.42f, my + side * 0.28f), p2(bx + side * 0.82f, my - side * 0.28f);
            c.d->AddLine(p0, p1, ui::kGoldHi, ui::lu(c, 6 * k)), c.d->AddLine(p1, p2, ui::kGoldHi, ui::lu(c, 6 * k));
        }
        s.opt_rects[i] = ImVec4(a.x, a.y, b.x, b.y);
    }
    return y;
}
}
