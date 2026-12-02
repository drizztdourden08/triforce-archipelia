// Archipelia: the Join lobby step (2): Lobby on, Detection, Name, the Auto list or the Manual fields, the lobby line, the seat
#include "ap_join_draft.h"
#include "ap_lobby_ids.h"
#include "ap_screens.h"

namespace ap {
namespace {
const char* where_text(LobbyWhere w) { return w == LobbyWhere::Local ? "Local" : w == LobbyWhere::Lan ? "LAN" : "Remote"; }

int step_of_enum(int now, int dir, int count) { return (now + (dir ? dir : 1) + count) % count; }

std::string check_line(const LobbyCheckView& c) {
    std::string t = c.name.empty() ? "Lobby" : c.name;
    if (!c.engine_ap.empty()) t += ", AP " + c.engine_ap;
    t += ", " + std::to_string(c.seats_free) + " of " + std::to_string(c.seats_total) + " seats free, ";
    return t + (c.admission == "open" ? "open" : "host approval");
}

void lobby_line(State& s, const ApView& v) {
    const LobbyCheckView& c = v.check;
    if (c.state == LobbyCheckView::State::Checking) add(s, Row::Info, "Checking the lobby...", "", 0);
    else if (c.state == LobbyCheckView::State::Ok) add(s, Row::Info, check_line(c), "", 0);
    else if (c.state == LobbyCheckView::State::Failed) add(s, Row::Info, "Lobby: " + c.error, "", 0);
}

void seat_rows(State& s, const ApView& v) {
    JoinDraft& d = join_draft();
    if (v.check.state == LobbyCheckView::State::Ok && !v.check.free_seats.empty()) {
        bool known = d.seat.empty();
        for (const std::string& f : v.check.free_seats) known = known || f == d.seat;
        if (!known) d.seat.clear();
        add(s, Row::Cycle, "Seat", d.seat.empty() ? "Any free seat" : d.seat, JL_SEAT);
    }
    if (v.saved_seat) {
        add(s, Row::Info, "A seat is saved for this lobby", "", 0);
        add(s, Row::Button, "Forget saved seat", "", JL_FORGET);
    }
}

void side_pane(State& s, const ApView& v) {
    const JoinDraft& d = join_draft();
    if (!v.error.empty()) s.side_title = "Problem", s.side.push_back(v.error);
    else if (!v.scan_error.empty()) s.side_title = "Network", s.side.push_back(v.scan_error);
    else if (v.check.state == LobbyCheckView::State::Ok) {
        s.side_title = d.pick.name.empty() ? "Lobby" : d.pick.name;
        s.side.push_back(check_line(v.check));
    }
}
}

void join_rows(State& s, const ApView& v) {
    s.rows.clear(), s.side.clear(), s.side_title.clear();
    JoinDraft& d = join_draft();
    draft_sync(d, s.st), draft_follow(d, v);
    const bool remote = s.st.lobby_where == LobbyWhere::Remote, aut = detect_auto(s.st);
    add(s, Row::Cycle, "Lobby on", where_text(s.st.lobby_where), JL_WHERE);
    add(s, Row::Cycle, "Detection", aut ? "Auto" : "Manual", JL_DETECT, false, remote);
    add(s, Row::Field, "Name", s.st.slot, JL_NAME);
    if (aut) join_list_rows(s, v);
    else join_manual_rows(s);
    lobby_line(s, v);
    seat_rows(s, v);
    side_pane(s, v);
    draft_send(d, s.st);
}

void join_act(State& s, const ApView& v, int id, int dir) {
    JoinDraft& d = join_draft();
    switch (id) {
    case JL_WHERE:
        s.st.lobby_where = (LobbyWhere)step_of_enum((int)s.st.lobby_where, dir, 3);
        draft_clear_pick(d), save_settings(s);
        return;
    case JL_DETECT:
        if (s.st.lobby_where == LobbyWhere::Remote) return;
        s.st.lobby_detect = s.st.lobby_detect == LobbyDetect::Auto ? LobbyDetect::Manual : LobbyDetect::Auto;
        draft_clear_pick(d), save_settings(s);
        return;
    case JL_NAME: begin_edit(s, id, s.st.slot, false); return;
    case JL_SEAT: {
        const std::vector<std::string>& f = v.check.free_seats;
        int i = -1;
        for (size_t k = 0; k < f.size(); k++) if (f[k] == d.seat) i = (int)k;
        i = step_of_enum(i + 1, dir, (int)f.size() + 1) - 1;   // (-1: any free seat)
        d.seat = i < 0 ? "" : f[(size_t)i];
        return;
    }
    case JL_FORGET: forget_seat(); return;
    default: break;
    }
    if (!join_list_act(s, v, id)) join_manual_act(s, id);
}

void join_done(State& s, const ApView&) {
    if (join_manual_done(s)) return;
    if (s.edit.id != JL_NAME) return;
    s.st.slot = s.edit.text, save_settings(s);
}

bool join_ready(const State& s, const ApView& v, std::string& missing) {
    const JoinDraft& d = join_draft();
    if (detect_auto(s.st)) {
        if (d.pick.token.empty()) {
            missing = "Pick a lobby from the list, or switch to Manual and type a lobby code.";
            return false;
        }
    } else {
        if (s.st.lobby_where != LobbyWhere::Local && draft_address(d, s.st).empty()) {
            missing = "Enter the server address.";
            return false;
        }
        if (!code_valid(s.st.lobby_code)) {
            missing = "Enter the lobby code (8 letters and digits, like K7QM-4XT2).";
            return false;
        }
    }
    if (s.st.slot.empty()) {
        missing = "Enter your player name.";
        return false;
    }
    (void)v;
    return true;
}

void join_go(State& s, const ApView& v) {
    std::string missing;
    if (!join_ready(s, v, missing)) return;
    join_lobby(draft_target(join_draft(), s.st));
}
}
