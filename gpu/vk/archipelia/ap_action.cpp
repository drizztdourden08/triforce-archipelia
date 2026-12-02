// Archipelia: the action line: the buttons of each step at its right, the status at its left, and what they and Back do (6xx)
#include "ap_screens.h"

namespace ap {
namespace {
void put(State& s, int id, const char* label, bool dim = false, bool danger = false) {
    Row r;
    r.kind = Row::Button, r.place = Row::Action, r.id = id, r.label = label, r.dim = dim, r.danger = danger;
    s.rows.push_back(std::move(r));
}

/// The line at the left: the problem, else the session's status, else what the step needs
void status_for(State& s, const ApView& v, bool lobby, const std::string& missing) {
    s.status_bad = true;
    if (!v.error.empty()) s.status = v.error;
    else if (!s.failed_note.empty()) s.status = s.failed_note;
    else {
        s.status_bad = false;
        if (s.info.in_session || v.stage != Stage::Options) s.status = v.status;
        else if (s.info.step == 1) s.status = "Check the Randomizer settings, then continue.";
        else if (!missing.empty()) s.status = missing;
        else s.status = lobby ? "Ready to join." : "Ready to connect.";
    }
}
}

void action_rows(State& s, const ApView& v) {
    const bool lobby = s.st.mode == Mode::Lobby;
    std::string missing;
    if (s.info.step == 1) put(s, ACT_NEXT, lobby ? "Next: Join lobby" : "Next: Connect");
    else if (!s.info.in_session) {
        put(s, ACT_BACK, "Back");
        if (lobby) put(s, ACT_JOIN, "Join lobby", !join_ready(s, v, missing));
        else {
            if (s.st.server.empty()) missing = "Enter the server address.";
            put(s, ACT_CONNECT, "Connect", !missing.empty());
        }
    } else if (!lobby) put(s, ACT_DISCONNECT, "Disconnect", false, true);
    else if (v.stage == Stage::Joining) put(s, ACT_CANCEL, "Cancel");
    else put(s, ACT_LEAVE, "Leave lobby", false, true);
    status_for(s, v, lobby, missing);
}

bool back_pressed(State& s, const ApView& v) {
    const bool lobby = s.st.mode == Mode::Lobby;
    if (!s.info.in_session) {
        if (s.info.step != 2) return false;   // (step 1: the menu leaves the tab)
        if (!lobby && v.stage == Stage::Failed) disconnect();   // (the failure is cleared with the step)
        s.pre_join = Pre::Options;
        return true;
    }
    if (lobby && v.stage == Stage::Joining) return leave(), s.pre_join = Pre::Join, true;
    return false;
}

void action_act(State& s, const ApView& v, int id, int) {
    s.failed_note.clear();
    std::string missing;
    switch (id) {
    case ACT_NEXT: s.pre_join = Pre::Join; break;
    case ACT_BACK: back_pressed(s, v); break;
    case ACT_JOIN: if (join_ready(s, v, missing)) join_go(s, v); break;
    case ACT_CONNECT: if (!s.st.server.empty()) connect(); break;
    case ACT_CANCEL: case ACT_LEAVE: leave(), s.pre_join = Pre::Join; break;
    case ACT_DISCONNECT: disconnect(), s.pre_join = Pre::Join; break;
    default: break;
    }
}
}
