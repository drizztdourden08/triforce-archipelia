// Archipelia: the Join step's lobby list input (the box under the rows): Down past the last row enters it (Refresh first), Up from
// Refresh goes back, Up and Down move, Confirm picks or refreshes, Back leaves; Down past the last lobby reaches the buttons
#include <algorithm>
#include "ap_join_draft.h"
#include "ap_screens.h"

namespace ap {
namespace {
bool inside(const ImVec4& r, int x, int y) { return x >= r.x && x <= r.z && y >= r.y && y <= r.w; }

/// What the pointer is on: a lobby's index, -1 the Refresh icon, -2 nothing
int hit(const State& s, int x, int y) {
    if (inside(s.refresh_rect, x, y)) return -1;
    for (size_t i = 0; i < s.list_rects.size(); i++)
        if (inside(s.list_rects[i], x, y)) return (int)i;
    return -2;
}

/// Confirm or a click on the cursor's entry: Refresh, or pick the lobby (it stays in the list, marked; the details follow)
void activate(State& s, const ApView& v) {
    if (s.list_cur < 0) join_refresh();
    else join_pick(s, v, s.list_cur);
    sound(1);
}

/// The next row in dir the cursor can rest on, without wrapping; -1 when there is none
int neighbour(const State& s, int dir) {
    for (int i = s.sel + dir; i >= 0 && i < (int)s.rows.size(); i += dir)
        if (row_selectable(s.rows[(size_t)i])) return i;
    return -1;
}

/// Whether Down from the cursor's row leaves the rows for the list (the row is the last of them), or Up does (it is the first button)
bool enters(const State& s, bool down) {
    if (s.sel < 0 || s.sel >= (int)s.rows.size()) return false;
    const int at = neighbour(s, down ? 1 : -1);
    const bool here = s.rows[(size_t)s.sel].place == Row::List;
    if (down) return here && (at < 0 || s.rows[(size_t)at].place != Row::List);
    return !here && at >= 0 && s.rows[(size_t)at].place == Row::List;
}

/// Down past the last lobby: the cursor goes to the first button; false when there is none
bool leave_down(State& s) {
    const int at = neighbour(s, 1);
    if (at < 0 || s.rows[(size_t)at].place == Row::List) return false;
    return s.list_focus = false, s.sel = at, true;
}
}

bool list_tick(State& s, const ApView& v, const Input& in) {
    if (!s.list_on) return s.list_focus = false;
    const int n = (int)s.lobbies.size();
    s.list_cur = std::max(-1, std::min(s.list_cur, n - 1));
    if (in.wheel && inside(s.list_box, in.mx, in.my)) s.list_first = std::max(0, s.list_first - in.wheel);   // (the pointer still: a wheel alone)
    if (in.mouse) {
        const int at = hit(s, in.mx, in.my);
        if (at != -2 && (in.moved || in.press[7]) && (!s.list_focus || at != s.list_cur)) s.list_focus = true, s.list_cur = at, sound(0);
        if (at != -2 && in.press[7]) return activate(s, v), true;
    }
    if (!s.list_focus) {
        const bool down = in.press[2], up = in.press[1];
        if (!(down || up) || !enters(s, down)) return false;
        s.list_focus = true, s.list_cur = down ? -1 : n - 1;
        return sound(0), true;
    }
    if (in.press[1]) {
        if (s.list_cur < 0) s.list_focus = false;   // (Up from Refresh: back to the rows, the cursor where it was)
        else s.list_cur--;
        sound(0);
    } else if (in.press[2]) {
        if (s.list_cur < n - 1) s.list_cur++, sound(0);
        else if (leave_down(s)) sound(0);
    } else if (in.press[7]) activate(s, v);
    else if (in.press[5]) s.list_focus = false, s.back_taken = true, sound(2);
    return true;
}
}
