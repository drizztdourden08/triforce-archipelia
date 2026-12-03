// Archipelia: the Join step's lobby list input: Right from the content enters it, Up and Down move, Confirm picks, Left or Back leave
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

/// Right from a row that does not step a value (a field, a heading's neighbour) enters the list
bool enters(const State& s) {
    if (s.sel < 0 || s.sel >= (int)s.rows.size()) return false;
    const Row& r = s.rows[(size_t)s.sel];
    return r.place == Row::List && r.kind != Row::Cycle && r.kind != Row::Toggle;
}
}

bool list_tick(State& s, const ApView& v, const Input& in) {
    if (!s.list_on) return s.list_focus = false;
    const int n = (int)s.lobbies.size();
    s.list_cur = std::max(-1, std::min(s.list_cur, n - 1));
    if (in.mouse) {
        const int at = hit(s, in.mx, in.my);
        if (in.wheel && inside(s.list_box, in.mx, in.my)) s.list_first = std::max(0, s.list_first - in.wheel);
        if (at != -2 && (in.moved || in.press[7]) && (!s.list_focus || at != s.list_cur)) s.list_focus = true, s.list_cur = at, sound(0);
        if (at != -2 && in.press[7]) return activate(s, v), true;
    }
    if (!s.list_focus) {
        if (!in.press[4] || !enters(s)) return false;
        s.list_focus = true, s.list_cur = n ? 0 : -1;
        for (int i = 0; i < n; i++) if (s.lobbies[(size_t)i].picked) s.list_cur = i;
        return sound(0), true;
    }
    if (in.press[1]) s.list_cur = std::max(-1, s.list_cur - 1), sound(0);
    else if (in.press[2]) s.list_cur = std::min(n - 1, s.list_cur + 1), sound(0);
    else if (in.press[7]) activate(s, v);
    else if (in.press[3] || in.press[5]) s.list_focus = false, s.back_taken = in.press[5], sound(2);
    return true;
}
}
