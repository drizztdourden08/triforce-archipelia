// Archipelia: the lobby screens: the games found, the address or code to join, waiting for the host, Ready
#include "ap_screens.h"

namespace ap {
void join_rows(State& s, const ApView& v) {
    s.rows.clear(), s.side.clear(), s.side_title.clear();
    switch (v.stage) {
    case Stage::Browsing:
        for (size_t i = 0; i < v.lobbies.size() && i < 49; i++) {   // (49: the ids of the rows after them)
            const LobbyRow& l = v.lobbies[i];
            add(s, Row::Button, l.name.empty() ? l.url : l.name,
                (l.lan ? "LAN  " : "") + l.host + "  " + std::to_string(l.players) + " players", JOIN_LOBBY + (int)i);
        }
        if (v.lobbies.empty()) add(s, Row::Info, "No game found yet", "", 0);
        add(s, Row::Field, "Address or code", s.join_text, JOIN_ADDRESS);
        add(s, Row::Button, "Join", "", JOIN_GO, false, s.join_text.empty());
        add(s, Row::Button, "Back", "", JOIN_BACK);
        break;
    case Stage::Joining:
        add(s, Row::Info, "Joining", "", 0);
        add(s, Row::Button, "Cancel", "", JOIN_LEAVE);
        break;
    case Stage::Waiting:
        add(s, Row::Info, v.approval_needed ? "Waiting for the host to approve you" : "Waiting for the host", "", 0);
        add(s, Row::Button, "Leave", "", JOIN_LEAVE);
        break;
    default:   // Ready
        add(s, Row::Toggle, "Ready", "", JOIN_READY, s.ready);
        add(s, Row::Info, "The game starts when everyone is ready", "", 0);
        add(s, Row::Button, "Leave", "", JOIN_LEAVE);
        break;
    }
    if (!v.error.empty()) s.side_title = "Problem", s.side.push_back(v.error);
}

void join_act(State& s, const ApView& v, int id, int) {
    if (id >= JOIN_LOBBY && id < JOIN_ADDRESS) {
        const size_t i = (size_t)(id - JOIN_LOBBY);
        if (i < v.lobbies.size()) join(v.lobbies[i].url);
        return;
    }
    switch (id) {
    case JOIN_ADDRESS: begin_edit(s, id, s.join_text, false); break;
    case JOIN_GO: if (!s.join_text.empty()) join(s.join_text); break;
    case JOIN_BACK: browse(false); break;
    case JOIN_READY: s.ready = !s.ready, ap::ready(s.ready); break;
    case JOIN_LEAVE: s.ready = false, leave(); break;
    default: break;
    }
}

void join_done(State& s, const ApView&) {
    if (s.edit.id == JOIN_ADDRESS) s.join_text = s.edit.text;
}
}
