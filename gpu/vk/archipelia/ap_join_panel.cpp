// Archipelia: the Join lobby step's panel: the lobby under the cursor, else the one picked, else the check; or why the list is empty
#include "ap_join_draft.h"
#include "ap_lobby_ids.h"
#include "ap_screens.h"

namespace ap {
namespace {
using Tone = PanelLine::Tone;

const char* admission_text(const std::string& a) { return a == "open" ? "Open" : "Host approval"; }

std::string seats_text(int free_seats, int total) { return std::to_string(free_seats) + " of " + std::to_string(total); }

/// The lobby row the cursor is on, else the picked one, else the first listed; -1 when none is listed
int shown_lobby(const State& s, const ApView& v) {
    if (s.sel >= 0 && s.sel < (int)s.rows.size()) {
        const int id = s.rows[(size_t)s.sel].id;
        if (id >= JL_PICK && id < JL_PICK + kJoinPicks && (size_t)(id - JL_PICK) < v.lobbies.size()) return id - JL_PICK;
    }
    const JoinDraft& d = join_draft();
    for (size_t i = 0; i < v.lobbies.size(); i++)
        if (!d.pick.token.empty() && v.lobbies[i].token == d.pick.token) return (int)i;
    return v.lobbies.empty() ? -1 : 0;   // (a settings row under the cursor: the first listed lobby)
}

void check_lines(State& s, const LobbyCheckView& c) {
    if (c.state == LobbyCheckView::State::Checking) pan(s, PanelLine::Fact, "Check", "checking...", Tone::Wait);
    else if (c.state == LobbyCheckView::State::Failed) pan(s, PanelLine::Text, c.error, "", Tone::Bad);
}

void lobby_facts(State& s, const std::string& server, const std::string& ap_version, int free_seats, int total,
                 const std::string& admission) {
    if (!server.empty()) pan(s, PanelLine::Fact, "Server", server);
    if (!ap_version.empty()) pan(s, PanelLine::Fact, "Archipelago", ap_version);
    pan(s, PanelLine::Fact, "Seats free", seats_text(free_seats, total));
    pan(s, PanelLine::Fact, "Joining", admission_text(admission));
}

/// Why no lobby is listed: each browsed server's state, then one paragraph per source
void empty_lines(State& s, const ApView& v) {
    pan(s, PanelLine::Heading, "No lobby found");
    bool waiting = false;
    for (const ServerLine& l : v.servers) {
        switch (l.state) {
        case ServerLine::State::Waiting: pan(s, PanelLine::Item, l.title, "looking...", Tone::Wait), waiting = true; break;
        case ServerLine::State::Failed: pan(s, PanelLine::Item, l.title, l.text, Tone::Bad); break;
        case ServerLine::State::Empty: pan(s, PanelLine::Item, l.title, "no lobby open"); break;
        }
    }
    if (!v.scan_error.empty()) pan(s, PanelLine::Text, v.scan_error, "", Tone::Bad);
    if (waiting) return;
    if (s.st.lobby_where == LobbyWhere::Local)
        pan(s, PanelLine::Text, "No Archipelia server answers on this computer (port " + std::to_string(s.st.local_port) +
                                    "). Open Archipelia: its lobby server must be running (Archipelia > Servers).");
    else if (s.st.lobby_where == LobbyWhere::Lan) {
        pan(s, PanelLine::Text, "No Archipelia server heard on this network yet. Is the server running on this network?");
        pan(s, PanelLine::Text, "Windows may ask to let the game use the network: allow it. Or use Manual.");
    }
}
}

void join_panel(State& s, const ApView& v) {
    s.panel = Panel();
    if (!v.error.empty()) pan(s, PanelLine::Text, v.error, "", Tone::Bad);
    const bool aut = detect_auto(s.st);
    const int i = aut ? shown_lobby(s, v) : -1;
    const LobbyCheckView& c = v.check;
    if (i >= 0) {
        const LobbyRow& l = v.lobbies[(size_t)i];
        s.panel.title = l.name;
        lobby_facts(s, l.server_name.empty() ? l.server : l.server_name, l.engine_ap, l.seats_free, l.seats_total, l.admission);
        if (!join_draft().pick.token.empty() && join_draft().pick.token == l.token) check_lines(s, c);
    } else if (aut && v.lobbies.empty()) {
        empty_lines(s, v);
        return;
    } else if (c.state == LobbyCheckView::State::Ok) {
        s.panel.title = c.name.empty() ? "Lobby" : c.name;
        lobby_facts(s, "", c.engine_ap, c.seats_free, c.seats_total, c.admission);
    } else if (c.state != LobbyCheckView::State::Idle) {
        s.panel.title = "Lobby";
        check_lines(s, c);
    }
    if (v.saved_seat) pan(s, PanelLine::Fact, "Saved seat", "yes");
}
}
