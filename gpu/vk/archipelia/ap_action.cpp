// Archipelia: the action line: the buttons of each step at its right, the status at its left, and what they and Back do (6xx)
#include "ap_screens.h"

namespace ap {
namespace {
void put(State& s, int id, const char* label, bool dim = false, bool danger = false) {
    Row r;
    r.kind = Row::Button, r.place = Row::Action, r.id = id, r.label = label, r.dim = dim, r.danger = danger;
    s.rows.push_back(std::move(r));
}

/// A server attempt in flight: "Connecting to <address>..." is the status, with Cancel
bool connecting_server(const State& s, const ApView& v) { return s.st.mode == Mode::Server && v.stage == Stage::Connecting && v.room.empty(); }

/// The line at the left: only a problem, else what the step still needs (the content shows the stage)
void status_for(State& s, const ApView& v, const std::string& missing) {
    s.status_bad = true;
    if (!v.error.empty()) s.status = v.error;
    else if (!s.failed_note.empty()) s.status_bad = false, s.status = "";   // (the note is the content's status callout, ap_page_rows.cpp: not repeated here)
    else if (s.info.in_session) s.status_bad = false, s.status = connecting_server(s, v) ? v.status : "";
    else s.status_bad = false, s.status = missing;
}
}

void action_rows(State& s, const ApView& v) {
    const bool lobby = s.st.mode == Mode::Lobby;
    std::string missing;
    if (s.info.step == 1) put(s, ACT_NEXT, rejoin_chosen(s, v) ? "Rejoin" : "Next");
    else if (s.info.in_session) {
        if (connecting_server(s, v)) put(s, ACT_CANCEL, "Cancel");
        else if (!lobby) put(s, ACT_DISCONNECT, "Disconnect", false, true);
        else if (v.stage == Stage::Joining) put(s, ACT_CANCEL, "Cancel");
        else put(s, ACT_LEAVE, "Leave lobby", false, true);
    } else if (s.info.step == 2) put(s, ACT_BACK, "Back"), put(s, ACT_NEXT, "Next");
    else {
        put(s, ACT_BACK, "Back");
        if (lobby) put(s, ACT_JOIN, "Join lobby", !join_ready(s, v, missing));
        else {
            if (s.st.server.empty()) missing = "Enter the server address.";
            put(s, ACT_CONNECT, "Connect", !missing.empty());
        }
    }
    status_for(s, v, missing);
}

bool back_pressed(State& s, const ApView& v) {
    const bool lobby = s.st.mode == Mode::Lobby;
    if (!s.info.in_session) {
        if (s.info.step == 1) return false;   // (the menu leaves the tab)
        if (!lobby && v.stage == Stage::Failed) disconnect();   // (the failure is cleared with the step)
        s.pre_join = s.info.step == 3 ? Pre::Options : Pre::Connection;
        return true;
    }
    if (lobby && v.stage == Stage::Joining) return cancel_join(),s.pre_join = Pre::Join, true;
    if (connecting_server(s, v)) return disconnect(), s.pre_join = Pre::Join, true;
    return false;
}

void action_act(State& s, const ApView& v, int id, int) {
    s.failed_note.clear();
    std::string missing;
    switch (id) {
    case ACT_NEXT:
        if (s.info.step == 1 && rejoin_chosen(s, v)) rejoin();   // (the Connection step's Rejoin radio: the saved room, no Options step)
        else s.pre_join = s.info.step == 1 ? Pre::Options : Pre::Join;
        break;
    case ACT_BACK: back_pressed(s, v); break;
    case ACT_JOIN: if (join_ready(s, v, missing)) join_go(s, v); break;
    case ACT_CONNECT: if (!s.st.server.empty()) connect(); break;
    case ACT_CANCEL: if (s.st.mode == Mode::Lobby) cancel_join(); else disconnect(); s.pre_join = Pre::Join; break;
    case ACT_LEAVE: leave(), s.pre_join = Pre::Join; break;
    case ACT_DISCONNECT: disconnect(), s.pre_join = Pre::Join; break;
    default: break;
    }
}

bool section_open(const State& s, int dir) {
    if (s.info.in_session) return false;
    const int want = dir < 0 ? ACT_BACK : ACT_NEXT;
    for (const Row& r : s.rows)
        if (r.place == Row::Action && r.id == want) return true;
    return false;
}

bool section_step(State& s, const ApView& v, const Input& in) {
    if (!in.sect_prev && !in.sect_next) return false;
    const int dir = in.sect_prev ? -1 : 1;
    if (!section_open(s, dir)) return false;
    action_act(s, v, dir < 0 ? ACT_BACK : ACT_NEXT, 0), sound(dir < 0 ? 2 : 1);
    return true;
}
}
