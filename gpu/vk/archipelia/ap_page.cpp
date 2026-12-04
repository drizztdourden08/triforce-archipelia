// Archipelia: the menu tab's page: its state, opening, and one tick of input (drawing: ap_page_draw.cpp, rows: ap_page_rows.cpp)
#include "ap_build.h"
#include "ap_paths.h"
#include "ap_screens.h"
#include "ap_stepper_draw.h"
#include <atomic>

namespace ap {
namespace {
const MenuHost* g_host = nullptr;
State g_state;
std::atomic<bool> g_text{false};   // (a field is being typed into: the host sends the typed characters)
bool g_started = false;
bool g_take_settings = false;      // (page_open: st is taken from the service once it has loaded them)

/// A row the cursor can rest on: not a line of text, not a heading
bool selectable(const Row& r) { return row_selectable(r); }

/// The next row a choice can rest on (not a line of text) from `from` in dir, wrapping; `from` when there is none
int next(const State& s, int from, int dir) {
    const int n = (int)s.rows.size();
    for (int i = 1; i <= n; i++) {
        const int at = ((from + dir * i) % n + n) % n;
        if (selectable(s.rows[at])) return at;
    }
    return from;
}

/// The first row a step rests on: the first selectable one
int first_choice(const State& s) {
    return next(s, -1, 1);
}

/// A field being typed into: the characters typed, the on-screen keyboard's keys, Confirm to keep the text, Back to drop it
void tick_edit(State& s, const ApView& v, const Input& in, const std::string& typed) {
    bool finish = false, cancel = in.press[5];
    if (!typed.empty()) edit_type(s.edit, typed), s.kbd.open = false;   // (a keyboard's player has no use for the on-screen one)
    if (!cancel && s.kbd.open && g_host->keyboard_key) {
        const int k = g_host->keyboard_key(s.kbd, in.press, in.mouse, in.mx, in.my);
        if (k == KEY_ACTION) finish = true;
        else if (k != KEY_NONE && edit_key(s.edit, k)) sound(0);
    } else if (!cancel && !s.kbd.open && in.press[7]) finish = true;
    if (finish) done(s, v);
    if (finish || cancel) {
        s.edit.on = false, s.back_taken = cancel, g_text.store(false, std::memory_order_relaxed), sound(finish ? 1 : 2);
    }
}

/// The step follows the view; the Join step is browsed in lobby mode; a failed join puts the page on the Join step
void follow_view(State& s, const ApView& v) {
    if (v.join_failed && !s.prev_failed) s.pre_join = Pre::Join;
    s.prev_failed = v.join_failed;
    s.info = step_of(s.st.mode, v, s.pre_join);
    const bool want = s.st.mode == Mode::Lobby && s.info.step == 3 && !s.info.in_session;
    if (want != s.browsing) s.browsing = want, browse(want);
}

/// Left and Right on an action button go to its neighbour; elsewhere they step a value
bool step_value(State& s, const ApView& v, int dir) {
    const Row& r = s.rows[s.sel];
    if (r.place == Row::Action) {
        const int to = s.sel + dir;
        if (to >= 0 && to < (int)s.rows.size() && s.rows[to].place == Row::Action && selectable(s.rows[to])) s.sel = to, sound(0);
        return true;
    }
    if (r.kind != Row::Cycle && r.kind != Row::Toggle) return false;
    act(s, v, r.id, dir), sound(0);
    return true;
}
}

State& state() { return g_state; }
const MenuHost* host() { return g_host; }
void sound(int which) { if (g_host && g_host->sound) g_host->sound(which); }
void page_set_host(const MenuHost* h) { g_host = h; }
bool page_text_wanted() { return g_text.load(std::memory_order_relaxed); }
bool page_back_taken() { return g_state.back_taken; }
bool page_started() { return g_started; }

void add(State& s, Row::Kind kind, const std::string& label, const std::string& value, int id, bool on, bool dim) {
    Row r;
    r.kind = kind, r.label = label, r.value = value, r.on = on, r.dim = dim, r.id = id;
    s.rows.push_back(std::move(r));
}

void save_settings(State& s) { set_settings(s.st); }

void begin_edit(State& s, int id, const std::string& now, bool secret) {
    s.edit.on = true, s.edit.id = id, s.edit.secret = secret, s.edit.text = now;
    s.kbd = Kbd{4, 8, true};   // (on the keyboard's last key, Done: a keyboard's Enter then keeps the text)
    g_text.store(true, std::memory_order_relaxed);
}

void page_boot() {
    // (a restart after a build, or a plain launch with a seed mod on: the service starts so it can rejoin, or say it did not)
    if (!g_host || g_started || !available(g_host->game_folder)) return;
    if (!reconnect_pending(g_host->game_folder) && active_seed_key(g_host->mods_folder).empty()) return;
    start(g_host->game_folder, g_host->mods_folder), g_started = true;
}

void page_open() {
    if (!g_host || !available(g_host->game_folder)) return;
    if (!g_started) start(g_host->game_folder, g_host->mods_folder), g_started = true;
    g_take_settings = true;
    g_state.sel = 0, g_state.first = 0, g_state.follow = true, g_state.shown_step = 0, g_state.edit.on = false, g_state.failed_note.clear();
    g_state.conn_touched = false, g_state.rejoin_pick = false, g_state.view_scroll = 0;   // (the Connection step's default again)
    g_state.browsing = false;   // (the Join step asks for browsing again)
    g_text.store(false, std::memory_order_relaxed);
}

bool page_tick(const Input& in) {
    State& s = g_state;
    s.back_taken = false;
    if (!g_host || !g_started) return false;
    const ApView v = view();
    s.loading = !v.loaded;
    if (s.loading) return s.rows.clear(), s.panel = Panel{}, s.edit.on = false, true;   // Archipelia: nothing to show or save before settings.ini is read
    if (g_take_settings) s.st = settings(), g_take_settings = false;
    const std::string typed = g_host->take_typed ? g_host->take_typed() : std::string();
    follow_view(s, v);
    rows_for(s, v);
    const int n = (int)s.rows.size();
    if (!n) return true;
    if (s.edit.on) return tick_edit(s, v, in, typed), true;
    // The screen's key: the Connection step keeps one (its Choice changes the mode: the cursor stays on the one chosen); an
    // attempt ended on the same step (Cancel, a failure) is a new screen too, so the cursor goes back to its top
    const int step_key = s.info.step == 1 ? 1 : (s.info.step * 2 + (int)s.st.mode) * 2 + (int)s.info.in_session;
    if (step_key != s.shown_step) {   // (a new step: the cursor at its top, the list and the settings back at their tops)
        s.shown_step = step_key, s.sel = first_choice(s), s.first = 0, s.follow = true, s.list_focus = false, s.list_cur = 0, s.list_first = 0, s.view_scroll = 0, s.panel_max = 0;
    }
    if (s.sel < 0 || s.sel >= n || !selectable(s.rows[s.sel])) s.sel = first_choice(s);
    if (section_step(s, v, in)) return true;
    if (in.mouse) s.step_hover = stepper_hit(s, (float)in.mx, (float)in.my);   // (the pointer's step is lit only)
    else if (in.press[1] || in.press[2] || in.press[3] || in.press[4]) s.step_hover = 0;
    if (in.mouse && in.press[7]) {   // (a click on the stepper's step 1 to 3, before a session: only a click chooses it)
        const int hit = stepper_hit(s, (float)in.mx, (float)in.my);
        if (hit) return s.pre_join = (Pre)hit, sound(1), true;
    }
    int under = -1;
    if (in.mouse)   // (the row under the pointer is chosen as it moves or clicks)
        for (int i = 0; i < n && i < (int)s.rects.size(); i++) {
            const ImVec4& r = s.rects[i];
            if (selectable(s.rows[i]) && in.mx >= r.x && in.mx <= r.z && in.my >= r.y && in.my <= r.w) under = i;
        }
    if (under >= 0 && in.moved) s.list_focus = false;
    panel_scroll(s, in), content_scroll(s, in);
    if (list_tick(s, v, in)) return true;
    if (in.press[5] && back_pressed(s, v)) return s.back_taken = true, sound(2), true;
    if (under >= 0 && under != s.sel) s.sel = under, sound(0);
    if (in.press[1] || in.press[2]) s.sel = next(s, s.sel, in.press[2] ? 1 : -1), sound(0);
    const Row r = s.rows[s.sel];   // (a copy: a row's action may rebuild them)
    const int dir = in.press[3] ? -1 : in.press[4] ? 1 : 0;
    if (in.press[7] && (!in.mouse || under >= 0)) act(s, v, r.id, 0), sound(1);
    else if (dir) step_value(s, v, dir);
    return true;
}
}
