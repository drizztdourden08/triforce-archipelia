// Archipelia: which screen's rows the step shows, and what a row or a typed text does (dispatch by the id's hundreds)
#include "ap_screens.h"

namespace ap {
namespace {
bool has_rows_of(const State& s, int hundred) {
    for (const Row& r : s.rows)
        if (r.id / 100 == hundred) return true;
    return false;
}

/// A lobby step's rows: the lobby screen's own; if it left out the seed's or the Playing rows, they are added
void lobby_step_rows(State& s, const ApView& v) {
    lobby_rows(s, v, s.info.step);
    if (has_rows_of(s, 3) || has_rows_of(s, 4)) return;
    if (v.stage == Stage::Playing) play_rows(s, v);
    else seed_rows(s, v);
}

void server_step_rows(State& s, const ApView& v) {
    if (s.info.step == 2) connect_rows(s, v);
    else if (v.stage == Stage::Playing) play_rows(s, v);
    else seed_rows(s, v);
}

void top_row(State& s) {
    Row r;
    r.kind = Row::Cycle, r.place = Row::Top, r.id = OPT_MODE, r.dim = s.info.in_session;
    r.label = "Connection", r.value = s.st.mode == Mode::Lobby ? "Archipelia lobby" : "Archipelago server";
    s.rows.insert(s.rows.begin(), r);
}
}

void rows_for(State& s, const ApView& v) {
    s.rows.clear(), s.side.clear(), s.side_title.clear();
    const bool lobby = s.st.mode == Mode::Lobby;
    if (s.info.step == 1) options_rows(s, v);
    else if (!s.info.in_session && s.info.step == 2) lobby ? join_rows(s, v) : connect_rows(s, v);
    else lobby ? lobby_step_rows(s, v) : server_step_rows(s, v);
    top_row(s);
    action_rows(s, v);
}

void act(State& s, const ApView& v, int id, int dir) {
    switch (id / 100) {
    case 1: options_act(s, v, id, dir); break;
    case 2: join_act(s, v, id, dir); break;
    case 3: seed_act(s, v, id, dir); break;
    case 4: play_act(s, v, id, dir); break;
    case 5: lobby_act(s, v, id, dir); break;
    case 6: action_act(s, v, id, dir); break;
    case 7: connect_act(s, v, id, dir); break;
    default: break;
    }
}

void done(State& s, const ApView& v) {
    switch (s.edit.id / 100) {
    case 2: join_done(s, v); break;
    case 4: play_done(s, v); break;
    case 7: connect_done(s, v); break;
    default: break;
    }
}
}
