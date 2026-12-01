// Archipelia: what a line of the Randomizer page does when chosen or stepped
#include <algorithm>
#include "rando_internal.h"

namespace ap::rando {
namespace {
/// The next option a choice can rest on (usable) from `from` in dir, wrapping; `from` when there is none
int next_option(const Setting& st, int from, int dir) {
    const int n = (int)st.options.size();
    for (int i = 1; i <= n; i++) {
        const int at = ((from + dir * i) % n + n) % n;
        if (st.options[at].usable) return at;
    }
    return from;
}

void step_choice(RState& s, const Setting& st, int dir) {
    if (st.options.empty()) return;
    const int to = next_option(st, st.chosen, dir ? dir : 1);
    if (to != st.chosen) s.view->set_value(st.id, st.options[to].id), sound(0);
}

/// Left and Right step by `step` inside min..max; Confirm steps up and wraps to min past max
void step_number(RState& s, const Setting& st, int dir) {
    const int step = std::max(1, st.step);
    int to = st.value + (dir ? dir : 1) * step;
    if (!dir && to > st.max) to = st.min;
    to = std::clamp(to, st.min, st.max);
    if (to != st.value) s.view->set_value(st.id, std::to_string(to)), sound(0);
}

void enter_sub(RState& s, const Line& l) {
    s.focus = Focus::Sub, s.sub = l.id, s.first = 0;
    lines_build(s);
    s.sel = 0;
    for (int i = 0; i < (int)s.lines.size(); i++)
        if (s.lines[i].pick()) { s.sel = i; break; }
    sound(1);
}

void act_setting(RState& s, const Line& l, int dir) {
    if (l.held) return;
    if (!l.option.empty()) {   // (a switch of a Multi's sub-list)
        const bool to = dir < 0 ? false : dir > 0 ? true : !l.row.on;   // (Left Off, Right On, Confirm flips)
        if (!l.row.dim && to != l.row.on) s.view->set_item(l.id, l.option, to), sound(0);
        return;
    }
    const Setting* st = setting_of(s, l.id);
    if (!st) return;
    switch (l.kind) {
    case Kind::Toggle: {   // (Left is Off and Right is On, as the switch is drawn; Confirm flips it)
        const bool to = dir < 0 ? false : dir > 0 ? true : !st->on;
        if (to != st->on) s.view->set_value(l.id, to ? "1" : "0"), sound(0);
        break;
    }
    case Kind::Choice: step_choice(s, *st, dir); break;
    case Kind::Number: step_number(s, *st, dir); break;
    case Kind::Multi: if (dir >= 0) enter_sub(s, l); break;
    case Kind::List: if (dir >= 0) s.view->open_picker(l.id), sound(1); break;
    }
}
}

bool steppable(const Line& l) {
    if (l.act != Act::Setting) return false;
    return !l.option.empty() || l.kind == Kind::Toggle || l.kind == Kind::Choice || l.kind == Kind::Number;
}

void line_act(RState& s, int dir) {
    if (s.sel < 0 || s.sel >= (int)s.lines.size() || !s.view) return;
    const Line l = s.lines[s.sel];
    switch (l.act) {
    case Act::Preset: s.view->apply_preset(l.id), sound(1); break;
    case Act::Copy: if (!l.row.dim) s.view->copy_string(), sound(1); break;
    case Act::Import: begin_import(s), sound(1); break;
    case Act::Setting: act_setting(s, l, dir); break;
    case Act::None: break;
    }
}

void begin_import(RState& s) {
    s.edit.on = true, s.edit.id = 1, s.edit.secret = false, s.edit.text.clear();
    s.kbd = Kbd{4, 8, true};   // (on the keyboard's last key, Done: a keyboard's Enter then keeps the text)
    s.text.store(true, std::memory_order_relaxed);
}

void done_import(RState& s) {
    if (s.view && !s.edit.text.empty()) s.view->import_string(s.edit.text);
}
}
