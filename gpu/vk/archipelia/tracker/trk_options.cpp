// Archipelia: the Tracker page's options, under the legend (docs/archipelia/tracker.md): whether the items under the checks are
// always shown (trk_items_shown.h), then "On screen", one row a category of the overlay (trk_ov_settings.h), and its "Counters",
// two a line. The pad button R3 (or O) puts the cursor in them: Up and Down move, Left and Right too in the counters, A toggles, B or R3 goes back to the list. The mouse clicks the rows. A
// toggle takes effect at once and is saved
#include <algorithm>
#include "trk_items_shown.h"
#include "trk_ov_settings.h"
#include "trk_page_state.h"

namespace ap {
void sound(int which);   // (ap_screens.h: the host's; 0 move, 1 accept, 2 back)
}

namespace ap::trk {
namespace {
static_assert(kOptRows == 1 + ov::kCats);
constexpr int kPairs = 1 + ov::kRupees;   // (the first of the counters: from it on two rows a line)

const char* row_label(int i) { return i == 0 ? "Always shown" : ov::label(i - 1); }
bool row_on(int i) { return i == 0 ? items_always() : ov::on(i - 1); }
void row_toggle(int i) {
    if (i == 0) items_always_set(!items_always());
    else ov::set(i - 1, !ov::on(i - 1));
    sound(1);
}

/// the cursor's row one line up (dir -1) or down (1): in the counters' second column it stays in it
int row_by_line(int i, int dir) {
    if (dir < 0) return i < kPairs ? std::max(0, i - 1) : i < kPairs + 2 ? kPairs - 1 : i - 2;
    if (i < kPairs) return i + 1;
    return i + 2 < kOptRows ? i + 2 : i;
}
/// to the line's other row, when there is one
int row_across(int i, int dir) {
    const int to = i + dir;
    return i >= kPairs && to < kOptRows && ((i - kPairs) & 1) == (dir > 0 ? 0 : 1) ? to : i;
}
}

bool options_tick(PState& s, const PageInput& p, bool& changed) {
    const Input& in = p.in;
    if (p.options) {
        s.opt_cur = s.opt_cur < 0 ? 0 : -1;
        sound(s.opt_cur < 0 ? 2 : 1), changed = true;
        return s.opt_cur >= 0;
    }
    if (s.opt_cur < 0) return false;
    const int was = s.opt_cur;
    if (in.press[1]) s.opt_cur = row_by_line(s.opt_cur, -1);
    if (in.press[2]) s.opt_cur = row_by_line(s.opt_cur, 1);
    if (in.press[3]) s.opt_cur = row_across(s.opt_cur, -1);
    if (in.press[4]) s.opt_cur = row_across(s.opt_cur, 1);
    if (in.press[15]) s.opt_cur = 0;
    if (in.press[16]) s.opt_cur = kOptRows - 1;
    if (s.opt_cur != was) sound(0), changed = true;
    if (in.press[7] && !p.click) row_toggle(s.opt_cur), changed = true;   // (a click's press is the pointer's)
    if (in.press[5]) s.opt_cur = -1, s.back_taken = true, sound(2), changed = true;
    if (in.mouse) changed |= options_pointer(s, (float)in.mx, (float)in.my, p.click);
    return true;
}

bool options_pointer(PState& s, float x, float y, bool click) {
    int hover = -1;
    for (int i = 0; i < kOptRows; i++)
        if (inside(s.opt_rects[i], x, y)) hover = i;
    bool changed = hover != s.opt_hover;
    s.opt_hover = hover;
    if (click && hover >= 0) row_toggle(hover), s.opt_cur = hover, changed = true;
    return changed;
}

float draw_options(ui::Ctx& c, PState& s, float x0, float x1, float top, float k) {
    const float cap = ui::lu(c, 64 * k), h = ui::lu(c, 48 * k), step = ui::lu(c, 54 * k), pad = ui::lu(c, 30);
    // (the plates first: a row is lower than its text's line, and the next plate would cut the text's foot off)
    const float mid = (x0 + x1) * 0.5f, half_gap = ui::lu(c, 5);
    float y = top + cap, screen = y, counters = y;
    for (int i = 0; i < kOptRows; i++) {
        if (i == 1) screen = y + ui::lu(c, 20 * k), y = screen + cap;
        if (i == kPairs) counters = y + ui::lu(c, 20 * k), y = counters + cap;
        const bool pair = i >= kPairs, second = pair && ((i - kPairs) & 1);
        const bool cursor = s.opt_cur == i;
        const ImVec2 a(second ? mid + half_gap : x0, y), b(pair && !second ? mid - half_gap : x1, y + h);
        ui::plate(c, a, b, s.opt_hover == i || cursor, true);
        if (cursor) c.d->AddRectFilled(ImVec2(a.x - 10 * c.s, a.y + 6 * c.s), ImVec2(a.x - 4 * c.s, b.y - 6 * c.s), ui::kGoldHi);
        s.opt_rects[i] = ImVec4(a.x, a.y, b.x, b.y);
        if (!pair || second || i == kOptRows - 1) y += step;
    }
    const auto heading = [&](float at, const char* text) { ui::text_mid(c, c.f.strong, ui::lu(c, 50 * k), x0 + pad, at + cap * 0.55f, ui::kGoldHi, text); };
    heading(top, "Items in the checks"), heading(screen, "On screen"), heading(counters, "Counters");
    for (int i = 0; i < kOptRows; i++) {
        const float my = s.opt_rects[i].y + h * 0.5f, side = h * 0.5f, rx = s.opt_rects[i].x, bx = s.opt_rects[i].z - pad - side;
        const bool on = row_on(i);
        ui::text_mid_fit(c, c.f.body, ui::lu(c, 38 * ui::kType * k), rx + pad, my, s.opt_cur == i ? ui::kGoldHi : ui::kInk, row_label(i), bx - rx - pad * 2);
        c.d->AddRect(ImVec2(bx, my - side * 0.5f), ImVec2(bx + side, my + side * 0.5f), on ? ui::kGoldHi : ui::kSoft, 0, 0, std::max(1.0f, c.s * 0.8f));
        if (!on) continue;
        const ImVec2 p0(bx + side * 0.2f, my), p1(bx + side * 0.42f, my + side * 0.28f), p2(bx + side * 0.82f, my - side * 0.28f);   // (the tick, as the list's)
        c.d->AddLine(p0, p1, ui::kGoldHi, ui::lu(c, 6 * k)), c.d->AddLine(p1, p2, ui::kGoldHi, ui::lu(c, 6 * k));
    }
    return y;
}
}
