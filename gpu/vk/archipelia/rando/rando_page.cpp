// Archipelia: the Randomizer tab's page: its state, opening, and one tick of input (rows: rando_rows.cpp, drawing: rando_page_draw.cpp)
#include <algorithm>
#include "rando_page.h"
#include "../ap_screens.h"
#include "rando_internal.h"

namespace ap::rando {
namespace {
RState g_state;

/// The next line the cursor can rest on from `from` in dir, wrapping; `from` when there is none
int next_pick(const RState& s, int from, int dir) {
    const int n = (int)s.lines.size();
    for (int i = 1; i <= n; i++) {
        const int at = ((from + dir * i) % n + n) % n;
        if (s.lines[at].pick()) return at;
    }
    return from;
}

/// The next line the cursor can rest on from `from` in dir, no wrapping; -1 when there is none
int pick_toward(const RState& s, int from, int dir) {
    for (int i = from + dir; i >= 0 && i < (int)s.lines.size(); i += dir)
        if (s.lines[i].pick()) return i;
    return -1;
}

/// The first line that can hold the cursor of a section: the first pick after the header at `h` (-1: of the page)
int section_first(const RState& s, int h) {
    for (int i = h + 1; i < (int)s.lines.size() && !s.lines[i].header; i++)
        if (s.lines[i].pick()) return i;
    return -1;
}

int header_at_or_before(const RState& s, int i) {
    while (i >= 0 && !s.lines[i].header) i--;
    return i;
}

bool inside(const ImVec4& r, int x, int y) { return x >= r.x && x <= r.z && y >= r.y && y <= r.w; }

void set_side(RState& s, int to) {
    if (to == s.side) return;
    s.side = to, s.sel = 0, s.first = 0, s.focus = Focus::Side;
    lines_build(s);
    s.sel = next_pick(s, -1, 1);
}

/// Onto the next page (dir 1) at its first line or the previous (dir -1) at its last, the focus staying on the settings; false at the
/// ends of the sidebar and where no page past has a line to rest on. last_section: land on the page's last section's first line
bool cross_page(RState& s, int dir, bool last_section = false) {
    const int was = s.side, was_sel = s.sel;
    for (int to = s.side + dir; to >= 0 && to < (int)s.entries.size(); to += dir) {
        set_side(s, to);
        const int at = dir > 0 ? pick_toward(s, -1, 1) : pick_toward(s, (int)s.lines.size(), -1);
        if (at >= 0) {
            s.focus = Focus::Settings;
            s.sel = last_section ? section_first(s, header_at_or_before(s, at)) : at;
            if (s.sel < 0) s.sel = at;
            return true;
        }
    }
    set_side(s, was), s.focus = Focus::Settings, s.sel = was_sel;   // (nowhere to go: where it was)
    return false;
}

/// Up and Down: the next line the cursor can rest on; off the page's end, onto the next page's (the sidebar follows); no wrap
void step(RState& s, int dir) {
    const int at = pick_toward(s, s.sel, dir);
    if (at >= 0) s.sel = at, sound(0);
    else if (s.focus == Focus::Settings && cross_page(s, dir)) sound(0);
}

/// The section buttons: to the next section's first line, or (back) to the top of this one, then the previous section's, across pages
void jump_section(RState& s, int dir) {
    if (s.focus != Focus::Settings) return;
    const int h = header_at_or_before(s, s.sel);
    if (dir > 0) {
        int next = h + 1;
        while (next < (int)s.lines.size() && !s.lines[next].header) next++;
        const int at = next < (int)s.lines.size() ? section_first(s, next) : -1;
        if (at >= 0) s.sel = at, sound(0);
        else if (cross_page(s, 1)) sound(0);
        return;
    }
    const int own = section_first(s, h);
    if (own >= 0 && own < s.sel) return s.sel = own, sound(0);
    const int prev = h > 0 ? header_at_or_before(s, h - 1) : -1;
    const int at = prev >= 0 ? section_first(s, prev) : -1;
    if (at >= 0) s.sel = at, sound(0);
    else if (cross_page(s, -1, true)) sound(0);
}

/// The typed string: characters typed or pasted, the on-screen keyboard's keys, Confirm to import, Back to drop it
void tick_edit(RState& s, const Input& in, const std::string& typed) {
    bool finish = false;
    const bool cancel = in.press[5];
    if (!typed.empty()) edit_type(s.edit, typed), s.kbd.open = false;
    if (!cancel && s.kbd.open && host() && host()->keyboard_key) {
        const int k = host()->keyboard_key(s.kbd, in.press, in.mouse, in.mx, in.my);
        if (k == KEY_ACTION) finish = true;
        else if (k != KEY_NONE && edit_key(s.edit, k)) sound(0);
    } else if (!cancel && !s.kbd.open && in.press[7]) finish = true;
    if (finish) done_import(s);
    if (finish || cancel) s.edit.on = false, s.text.store(false, std::memory_order_relaxed), s.back_taken = cancel, sound(finish ? 1 : 2);
}

/// The pointer: over an entry of the sidebar it only lights it, a left click chooses it (as Triforce's tabs: hover highlights, click
/// switches); over a line of the pane the cursor goes there (as Triforce's own rows)
void tick_mouse(RState& s, const Input& in, int& under) {
    under = -1;
    s.side_hover = -1;
    for (int i = 0; i < (int)s.side_rects.size(); i++)
        if (inside(s.side_rects[i], in.mx, in.my) && i < (int)s.entries.size()) {
            s.side_hover = i;
            if (!in.press[7]) return;
            if (i != s.side) s.focus = Focus::Side, set_side(s, i), sound(0);
            else if (s.focus == Focus::Side) under = 0;   // (a click on the page shown, the sidebar having focus: into its settings)
            else s.focus = Focus::Side, sound(0);
            return;
        }
    for (int i = 0; i < (int)s.lines.size() && i < (int)s.rects.size(); i++)
        if (s.lines[i].pick() && inside(s.rects[i], in.mx, in.my)) {
            under = i;
            if (s.focus == Focus::Side) s.focus = Focus::Settings;
            if (i != s.sel) s.sel = i, sound(0);
            return;
        }
}

void tick_side(RState& s, const Input& in, bool clicked) {
    const int n = (int)s.entries.size();
    if (in.press[1] || in.press[2]) set_side(s, ((s.side + (in.press[2] ? 1 : -1)) % n + n) % n), sound(0);
    const bool go = in.press[4] || in.press[7] || clicked;
    if (go && next_pick(s, -1, 1) >= 0 && !s.lines.empty()) {
        s.focus = Focus::Settings, s.sel = next_pick(s, -1, 1), sound(1);
    }
}

void tick_lines(RState& s, const Input& in, bool clicked) {
    const bool sub = s.focus == Focus::Sub;
    if (in.press[5] || (in.press[3] && (sub || !steppable(s.lines[s.sel])))) {   // (Back, or Left where it steps nothing: out)
        s.focus = sub ? Focus::Settings : Focus::Side, s.back_taken = in.press[5], s.first = 0, sound(2);
        if (sub) {   // (the cursor back on the Multi it was opened from)
            lines_build(s), s.sel = 0;
            for (int i = 0; i < (int)s.lines.size(); i++)
                if (s.lines[i].id == s.sub && s.lines[i].option.empty()) s.sel = i;
        }
        return;
    }
    if (in.press[1] || in.press[2]) step(s, in.press[2] ? 1 : -1);
    if (in.sect_prev || in.sect_next) jump_section(s, in.sect_next ? 1 : -1);
    if (in.press[7] || clicked) line_act(s, 0);
    else if (in.press[3] || in.press[4]) line_act(s, in.press[3] ? -1 : 1);
}
}

RState& rstate() { return g_state; }
void sound(int which) { if (host() && host()->sound) host()->sound(which); }
void page_set_view(View* v) { g_state.view = v; }
bool page_text_wanted() { return g_state.text.load(std::memory_order_relaxed); }
bool page_back_taken() { return g_state.back_taken; }

void page_open() {
    RState& s = g_state;
    s.side = 0, s.side_first = 0, s.first = 0, s.sel = 0, s.focus = Focus::Side, s.sub.clear(), s.edit.on = false;
    s.text.store(false, std::memory_order_relaxed);
}

bool page_tick(const Input& in) {
    RState& s = g_state;
    s.back_taken = false;
    if (!s.view) return false;
    s.snap = s.view->snapshot();
    if (!s.snap.loaded) return s.entries.clear(), s.lines.clear(), s.edit.on = false, s.text.store(false, std::memory_order_relaxed), true;
    const std::string typed = host() && host()->take_typed ? host()->take_typed() : std::string();
    entries_build(s);
    s.side = std::min(s.side, (int)s.entries.size() - 1);
    if (s.focus == Focus::Sub && !setting_of(s, s.sub)) s.focus = Focus::Settings;   // (a dependency hid it)
    lines_build(s);
    if (s.sel < 0 || s.sel >= (int)s.lines.size() || !s.lines[s.sel].pick()) s.sel = next_pick(s, -1, 1);
    if (s.lines.empty()) s.sel = 0;
    if (s.edit.on) return tick_edit(s, in, typed), true;
    help_scroll_tick(s, in);
    int under = -1;
    if (in.mouse) tick_mouse(s, in, under);
    else if (in.press[1] || in.press[2] || in.press[3] || in.press[4]) s.side_hover = -1;   // (the keys take over from the pointer)
    const bool clicked = in.mouse && in.press[7] && under >= 0 && s.focus != Focus::Side;
    if (s.focus == Focus::Side) tick_side(s, in, in.mouse && in.press[7] && under >= 0);
    else if (!s.lines.empty()) tick_lines(s, in, clicked);
    else if (in.press[5] || in.press[3]) s.focus = Focus::Side, s.back_taken = in.press[5];
    return true;
}
}
