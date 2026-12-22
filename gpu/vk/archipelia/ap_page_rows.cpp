// Archipelia: which screen's rows the step shows, and what a row or a typed text does (dispatch by the id's hundreds)
#include "ap_screens.h"

namespace ap {
namespace {
/// A lobby step's rows: the lobby screen's own (it adds the seed's and the Playing rows itself)
void lobby_step_rows(State& s, const ApView& v) { lobby_rows(s, v, s.info.step); }

void server_step_rows(State& s, const ApView& v) {
    if (s.info.step == 3) connect_rows(s, v);
    else if (v.stage == Stage::Playing) play_rows(s, v);
    else seed_rows(s, v);
}
}

void rows_for(State& s, const ApView& v) {
    s.rows.clear(), s.panel = Panel{}, s.lobbies.clear(), s.list_empty = ListEmpty{}, s.list_on = false;
    if (s.sel != s.scroll_sel) s.scroll_sel = s.sel, s.view_scroll = 0;   // (each row's panel starts at its top)
    const bool lobby = s.st.mode == Mode::Lobby;
    if (s.info.step == 1) connection_rows(s, v);
    else if (s.info.step == 2) options_rows(s, v);
    else if (!s.info.in_session && s.info.step == 3) lobby ? join_rows(s, v) : connect_rows(s, v);
    else lobby ? lobby_step_rows(s, v) : server_step_rows(s, v);
    action_rows(s, v);
    s.panel.scroll = s.view_scroll;
    if (v.slot_taken) add(s, Row::Status, kSlotTaken, "", 0), s.rows.back().say = Say::Warn;
    // A note of our own (no patch chosen ...) is a status too: last, so no row's index moves when it comes and goes
    if (!s.failed_note.empty()) add(s, Row::Status, s.failed_note, "", 0), s.rows.back().say = Say::Bad;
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
    case 8: connection_act(s, v, id, dir); break;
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
