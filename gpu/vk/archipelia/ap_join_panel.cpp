// Archipelia: the Join lobby step's "Lobby details" as the panel's lines (the lobby picked, or the Manual check) and the empty list's own lines
#include "ap_join_draft.h"
#include "ap_lobby_ids.h"
#include "ap_screens.h"

namespace ap {
namespace {
using Tone = PanelLine::Tone;

const char* admission_text(const std::string& a) { return a == "open" ? "Open" : "Host approval"; }

std::string seats_text(int free_seats, int total) { return std::to_string(free_seats) + " of " + std::to_string(total); }

/// The lobby picked in the list (Auto): its index in v.lobbies; -1 when none
int picked_lobby(const ApView& v) {
    const JoinDraft& d = join_draft();
    for (size_t i = 0; i < v.lobbies.size(); i++)
        if (!d.pick.token.empty() && v.lobbies[i].token == d.pick.token) return (int)i;
    return -1;
}

/// The check's state as a line: checking, or why it failed (Auto: the lobby picked is checked too)
void check_lines(State& s, const LobbyCheckView& c) {
    if (c.state == LobbyCheckView::State::Checking) pan(s, PanelLine::Status, "Checking the lobby", "", Tone::Wait);
    else if (c.state == LobbyCheckView::State::Failed) pan(s, PanelLine::Status, c.error, "", Tone::Bad);
}

void fact(State& s, const std::string& label, const std::string& value) { pan(s, PanelLine::Fact, label, value); }

void lobby_facts(State& s, const std::string& name, const std::string& server, const std::string& ap_version, int free_seats,
                 int total, const std::string& admission) {
    if (!name.empty()) fact(s, "Lobby", name);
    if (!server.empty()) fact(s, "Server", server);
    if (!ap_version.empty()) fact(s, "Archipelago", ap_version);
    fact(s, "Seats free", seats_text(free_seats, total));
    fact(s, "Joining", admission_text(admission));
}

/// The lobby picked in the list (Auto) or checked (Manual) as lines
void detail_lines(State& s, const ApView& v) {
    const LobbyCheckView& c = v.check;
    if (detect_auto(s.st)) {
        const int i = picked_lobby(v);
        if (i < 0) pan(s, PanelLine::Status, "No lobby selected. Pick one in the list.");
        else {
            const LobbyRow& l = v.lobbies[(size_t)i];
            lobby_facts(s, l.name, l.server_name.empty() ? l.server : l.server_name, l.engine_ap, l.seats_free, l.seats_total, l.admission);
            check_lines(s, c);
        }
    } else if (c.state == LobbyCheckView::State::Ok) {
        lobby_facts(s, c.name, "", c.engine_ap, c.seats_free, c.seats_total, c.admission);
    } else if (c.state == LobbyCheckView::State::Idle) {
        pan(s, PanelLine::Text, "Enter the lobby code to see the lobby's details.");
    } else check_lines(s, c);
    if (v.saved_seat) fact(s, "Saved seat", "yes");
}

/// A line of the empty list's own lines (State::list_lines)
void lpan(State& s, PanelLine::Kind kind, const std::string& label, const std::string& value = "", Tone tone = Tone::Normal) { pan_to(s.list_lines, kind, label, value, tone); }
}

/// With no lobby found: why, per source, inside the list's box
void join_empty_panel(State& s, const ApView& v) {
    lpan(s, PanelLine::Heading, "No lobby found");
    bool waiting = false;
    for (const ServerLine& l : v.servers) {
        switch (l.state) {
        case ServerLine::State::Waiting: lpan(s, PanelLine::Item, l.title, "looking...", Tone::Wait), waiting = true; break;
        case ServerLine::State::Failed: lpan(s, PanelLine::Item, l.title, l.text, Tone::Bad); break;
        case ServerLine::State::Empty: lpan(s, PanelLine::Item, l.title, "no lobby open"); break;
        }
    }
    if (!v.scan_error.empty()) lpan(s, PanelLine::Status, v.scan_error, "", Tone::Bad);
    if (waiting) return;
    if (s.st.lobby_where == LobbyWhere::Local)
        lpan(s, PanelLine::Status, "No Archipelia server answers on this computer (port " + std::to_string(s.st.local_port) +
                                      "). Open Archipelia: its lobby server must be running (Archipelia > Servers).", "", Tone::Wait);
    else if (s.st.lobby_where == LobbyWhere::Lan) {
        lpan(s, PanelLine::Status, "No Archipelia server heard on this network yet. Is the server running on this network?", "", Tone::Wait);
        lpan(s, PanelLine::Text, "Windows may ask to let the game use the network: allow it. Or use Manual.");
    }
}

void join_check_panel(State& s, const ApView& v) {
    s.panel.title = "Lobby details";
    pan(s, PanelLine::Text, "Detection is Manual: the lobby is looked up from its address and code.");
    detail_lines(s, v);
}

void join_details(State& s, const ApView& v) {
    s.panel.title = "Lobby details";
    detail_lines(s, v);
}
}
