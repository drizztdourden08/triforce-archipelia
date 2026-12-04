// Archipelia: the Randomizer page's cursor moves: the sidebar's entry, Up and Down through the lines and across the pages, the
// previous and next section
#include "rando_internal.h"

namespace ap::rando {
namespace {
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

/// Onto the first page from `from` in dir that has a line to rest on, at its first line (dir 1) or its last (dir -1), the focus
/// staying on the settings; false where none has. last_section: land on that page's last section's first line
bool cross_from(RState& s, int from, int dir, bool last_section = false) {
    const int was = s.side, was_sel = s.sel;
    for (int to = from; to >= 0 && to < (int)s.entries.size(); to += dir) {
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
}

int next_pick(const RState& s, int from, int dir) {
    const int n = (int)s.lines.size();
    for (int i = 1; i <= n; i++) {
        const int at = ((from + dir * i) % n + n) % n;
        if (s.lines[at].pick()) return at;
    }
    return from;
}

void set_side(RState& s, int to) {
    if (to == s.side) return;
    s.side = to, s.sel = 0, s.first = 0, s.follow = true, s.focus = Focus::Side;
    lines_build(s);
    s.sel = next_pick(s, -1, 1);
}

void move_line(RState& s, int dir) {
    const int at = pick_toward(s, s.sel, dir);
    if (at >= 0) return s.sel = at, sound(0);
    if (s.focus == Focus::Sub) {   // (a Multi's switches: round, as the sidebar)
        const int wrap = next_pick(s, s.sel, dir);
        if (wrap != s.sel) s.sel = wrap, sound(0);
        return;
    }
    // (off the page's end: onto the next page's; off the last page's, round to the first page's, as every list of both pages)
    const int n = (int)s.entries.size();
    if (cross_from(s, s.side + dir, dir) || cross_from(s, dir > 0 ? 0 : n - 1, dir)) sound(0);
}

void jump_section(RState& s, int dir) {
    if (s.focus != Focus::Settings) return;
    const int h = header_at_or_before(s, s.sel);
    if (dir > 0) {
        int next = h + 1;
        while (next < (int)s.lines.size() && !s.lines[next].header) next++;
        const int at = next < (int)s.lines.size() ? section_first(s, next) : -1;
        if (at >= 0) s.sel = at, sound(0);
        else if (cross_from(s, s.side + 1, 1)) sound(0);
        return;
    }
    const int own = section_first(s, h);
    if (own >= 0 && own < s.sel) return s.sel = own, sound(0);
    const int prev = h > 0 ? header_at_or_before(s, h - 1) : -1;
    const int at = prev >= 0 ? section_first(s, prev) : -1;
    if (at >= 0) s.sel = at, sound(0);
    else if (cross_from(s, s.side - 1, -1, true)) sound(0);
}
}
