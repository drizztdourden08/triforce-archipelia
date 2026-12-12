// Archipelia: the Tracker page's state and input (see trk_page.h)
#include <algorithm>
#include "../ap_log.h"
#include "trk_items_shown.h"
#include "trk_page.h"
#include "trk_page_state.h"
#include "trk_store.h"
#include "trk_view.h"

namespace ap {
void sound(int which);   // (ap_screens.h: the host's; 0 move, 1 accept, 2 back)
}

namespace ap::trk {
PState& pstate() {
    static PState s;
    return s;
}

bool row_line(const PState& s, int i) { return i >= 0 && i < (int)s.lines.size() && !s.lines[i].header; }

void rebuild(PState& s) {
    const int was = row_line(s, s.sel) ? s.lines[s.sel].loc : -1;
    s.sections = sections(s.snap.locs, s.filter, s.group);
    s.lines.clear();
    for (int k = 0; k < (int)s.sections.size(); k++) {
        s.lines.push_back(Line{true, k, -1});
        for (int r : s.sections[k].rows) s.lines.push_back(Line{false, k, r});
    }
    int at = -1;   // (the cursor stays on its location when it is still listed)
    for (int i = 0; i < (int)s.lines.size() && was >= 0; i++)
        if (s.lines[i].loc == was) at = i;
    s.sel = at >= 0 ? at : std::min(s.sel, (int)s.lines.size() - 1);
    if (!row_line(s, s.sel)) s.sel = s.lines.size() > 1 ? 1 : 0;
}

namespace {
/// the cursor `dir` rows on (headings skipped), at most to the ends
bool step(PState& s, int dir, int rows) {
    int at = s.sel;
    for (int k = 0; k < rows; k++) {
        int i = at + dir;
        while (i >= 0 && i < (int)s.lines.size() && !row_line(s, i)) i += dir;
        if (!row_line(s, i)) break;
        at = i;
    }
    if (at == s.sel) return false;
    s.sel = at, s.follow = true;
    sound(0);
    return true;
}

/// the cursor `rows` grid rows on (cards), at most to the ends
bool step_cards(PState& s, int dir, int rows) {
    int at = s.sel;
    for (int k = 0; k < rows; k++) {
        const int to = card_step(s, at, dir);
        if (to < 0) break;
        at = to;
    }
    if (at == s.sel) return false;
    s.sel = at, s.follow = true;
    sound(0);
    return true;
}

void set_layout(PState& s, Layout l) {   // (the cursor stays on its location: it is the same line; only the scroll starts again)
    s.layout = l, s.first = 0, s.follow = true;
    log(std::string("the Tracker's layout: ") + (l == Layout::Cards ? "cards" : "list"));
    sound(1);
}

void log_view(const PState& s, const char* when) {
    int rows = 0;
    for (const Section& k : s.sections) rows += (int)k.rows.size();
    log(std::string("the Tracker's ") + when + ": view " + group_name(s.group) + ", filter " + filter_name(s.filter) + ", " +
        std::to_string(rows) + " of " + std::to_string(s.snap.locs.size()) + " rows" + (s.snap.status.empty() ? "" : ": " + s.snap.status));
}

void set_filter(PState& s, int f) {
    s.filter = (Filter)((f + 4) % 4);
    rebuild(s), s.follow = true;
    log_view(s, "filter changed");
    sound(0);
}

void set_group(PState& s, int g) {   // (Region, Sphere)
    s.group = (Group)((g + kGroups) % kGroups);
    rebuild(s), s.follow = true;
    log_view(s, "view changed");
    sound(0);
}

bool pointer(PState& s, const Input& in, bool click) {
    const float x = (float)in.mx, y = (float)in.my;
    bool changed = options_pointer(s, x, y, click);
    int hf = -1, hg = -1, ht = -1, hv = -1;
    for (int i = 0; i < 4; i++) if (inside(s.filter_rects[i], x, y)) hf = i;
    for (int i = 0; i < kGroups; i++) if (inside(s.group_rects[i], x, y)) hg = i;
    for (int i = 0; i < kGameTabs; i++) if (inside(s.tab_rects[i], x, y)) ht = i;
    for (int i = 0; i < 2; i++) if (inside(s.view_rects[i], x, y)) hv = i;
    changed |= hf != s.hover_filter || hg != s.hover_group || ht != s.hover_tab || hv != s.hover_view;
    s.hover_filter = hf, s.hover_group = hg, s.hover_tab = ht, s.hover_view = hv;
    if (click && hv >= 0 && hv != (int)s.layout) set_layout(s, (Layout)hv), changed = true;
    if (click && hf >= 0 && hf != (int)s.filter) set_filter(s, hf), changed = true;
    if (click && hg >= 0 && hg != (int)s.group) set_group(s, hg), changed = true;
    if (click && ht >= 0) s.leave = true, s.leave_to = ht, changed = true;
    for (int i = 0; i < (int)s.line_rects.size(); i++) {
        if (!row_line(s, i) || !inside(s.line_rects[i], x, y) || i == s.sel) continue;
        if (in.moved || click) s.sel = i, s.follow = false, changed = true;
    }
    if (in.wheel && inside(s.list_rect, x, y)) {   // (the wheel scrolls the list, three lines a notch, a grid row in cards; the cursor stays where it is)
        const int last = std::max(0, scroll_total(s) - s.shown);
        s.first = std::clamp(s.first - in.wheel * (s.layout == Layout::Cards ? 1 : 3), 0, last), s.follow = false, changed = true;
    }
    return changed;
}
}

void page_open() {
    PState& s = pstate();
    s.snap = store().snapshot();
    s.sel = 0, s.first = 0, s.follow = true, s.leave = false; s.opt_cur = -1, s.items = items_always();
    rebuild(s);
    log_view(s, "page opens");
}

bool page_leave() { return pstate().leave; }
int page_leave_to() { return pstate().leave_to; }
bool page_back_taken() { return pstate().back_taken; }

bool page_tick(const PageInput& p) {
    PState& s = pstate();
    const Input& in = p.in;
    s.leave = false, s.back_taken = false;
    bool changed = false;
    if (store().version() != s.snap.version) s.snap = store().snapshot(), rebuild(s), changed = true;
    const bool options = options_tick(s, p, changed);
    if (const bool items = p.reveal || items_always(); items != s.items) s.items = items, changed = true;
    if (options) return changed;   // (the options have the pad: the list below waits)
    changed |= buy_tick(s, p);
    if (p.filter) set_filter(s, (int)s.filter + 1), changed = true;
    if (p.group) set_group(s, (int)s.group + 1), changed = true;
    if (in.press[7] && !p.click) set_layout(s, s.layout == Layout::List ? Layout::Cards : Layout::List), changed = true;   // (a click's press is the pointer's)
    if (s.layout == Layout::Cards) {   // (Up and Down a grid row, Left and Right a card; a page is the rows shown)
        if (in.press[1]) changed |= step_cards(s, -1, 1);
        if (in.press[2]) changed |= step_cards(s, 1, 1);
        if (in.press[3]) changed |= step(s, -1, 1);
        if (in.press[4]) changed |= step(s, 1, 1);
        if (in.sect_prev) changed |= step_cards(s, -1, std::max(1, s.shown - 1));
        if (in.sect_next) changed |= step_cards(s, 1, std::max(1, s.shown - 1));
    } else {
        if (in.press[1]) changed |= step(s, -1, 1);
        if (in.press[2]) changed |= step(s, 1, 1);
        if (in.sect_prev) changed |= step(s, -1, std::max(1, s.shown - 2));
        if (in.sect_next) changed |= step(s, 1, std::max(1, s.shown - 2));
    }
    if (in.press[15]) changed |= step(s, -1, (int)s.lines.size());   // (Home and End: the list's ends)
    if (in.press[16]) changed |= step(s, 1, (int)s.lines.size());
    if (in.stick) {   // (the right stick, held: scrolls the list a line a tick, the cursor where it is)
        const int last = std::max(0, scroll_total(s) - s.shown), to = std::clamp(s.first + in.stick, 0, last);
        if (to != s.first) s.first = to, s.follow = false, changed = true;
    }
    if (in.mouse) changed |= pointer(s, in, p.click);
    static int64_t shown_s = -1;   // (the live line's "updated Ns ago": drawn again as its second turns)
    if (const int64_t now_s = now_ms() / 1000; now_s != shown_s) shown_s = now_s, changed = true;
    return changed;
}
}
