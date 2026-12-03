// Archipelia: the Join lobby step's "Lobby details" as the panel's lines (the lobby picked, or the Manual check) and the empty list's empty state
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

std::string servers_text(int n) { return std::to_string(n) + (n == 1 ? " Archipelia server" : " Archipelia servers"); }

/// Why nothing was found on this computer: no lobby open, the server's own failure, or no server there
std::string local_why(const State& s, int empty, const ServerLine* fail) {
    if (empty) return "Archipelia's lobby server on this computer has no lobby open. Create one in Archipelia, then refresh.";
    if (fail && !fail->unreachable) return fail->text;
    return "Archipelia's lobby server is not running on this computer (port " + std::to_string(s.st.local_port) +
           "). Start it in Archipelia > Servers, then refresh.";
}

/// Why nothing was found on the network: no server heard, or every one heard has no lobby open or did not answer
std::string lan_why(const ApView& v, int empty, int failed) {
    if (v.servers.empty()) return "No Archipelia server was heard on this network. Start one, let the game use the network if Windows asks, or set Detection to Manual.";
    if (!failed) return servers_text(empty) + " on this network, none with a lobby open. Create one in Archipelia, then refresh.";
    return servers_text(empty + failed) + " heard on this network: " + std::to_string(empty) + " with no lobby open, " +
           std::to_string(failed) + " not answering. Refresh to look again.";
}
}

/// With no lobby found: one empty state in the list's box that says once why (no list of sources, no second callout)
void join_empty_panel(State& s, const ApView& v) {
    ListEmpty& e = s.list_empty;
    int waiting = 0, empty = 0, failed = 0;
    const ServerLine* fail = nullptr;
    for (const ServerLine& l : v.servers) {
        if (l.state == ServerLine::State::Waiting) waiting++;
        else if (l.state == ServerLine::State::Empty) empty++;
        else if (++failed == 1) fail = &l;   // (the first failure speaks for a lone server)
    }
    if (waiting) { e.title = "Looking for lobbies..."; return; }   // (the spinner turns in the Refresh plate)
    e.title = "No lobby found";
    if (!v.scan_error.empty()) e.text = v.scan_error, e.bad = true;
    else if (s.st.lobby_where == LobbyWhere::Lan) e.text = lan_why(v, empty, failed);
    else if (v.servers.empty()) e.text = "Refresh to look for lobbies.";
    else if (s.st.lobby_where == LobbyWhere::Local) e.text = local_why(s, empty, fail), e.bad = fail && !fail->unreachable;
    else e.text = fail ? fail->text : "The server has no lobby open.", e.bad = fail != nullptr;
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
