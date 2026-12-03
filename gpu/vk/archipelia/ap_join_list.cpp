// Archipelia: the Auto list of the Join lobby step: every lobby found, kept in State for the panel at the right; picking one; Refresh
#include "ap_join_draft.h"
#include "ap_lobby_ids.h"
#include "ap_screens.h"

namespace ap {
void join_list_fill(State& s, const ApView& v) {
    const JoinDraft& d = join_draft();
    for (size_t i = 0; i < v.lobbies.size() && (int)i < kJoinPicks; i++) {
        const LobbyRow& l = v.lobbies[i];
        LobbyItem it;
        it.name = l.name, it.free = std::to_string(l.seats_free) + "/" + std::to_string(l.seats_total) + " free";
        it.joinable = l.joinable, it.picked = !d.pick.token.empty() && l.token == d.pick.token;
        s.lobbies.push_back(std::move(it));
    }
    s.list_on = true, s.scanning = v.scanning;
    for (const ServerLine& l : v.servers) s.scanning = s.scanning || l.state == ServerLine::State::Waiting;   // (a server still being asked is waiting too: the spinner)
    s.panel.title = "Lobbies";
    if (v.lobbies.empty()) join_empty_panel(s, v);
}

void join_pick(State&, const ApView& v, int i) {
    if (i < 0 || (size_t)i >= v.lobbies.size() || !v.lobbies[(size_t)i].joinable) return;
    JoinDraft& d = join_draft();
    d.pick.server = v.lobbies[(size_t)i].server, d.pick.token = v.lobbies[(size_t)i].token, d.pick.name = v.lobbies[(size_t)i].name;
}

void join_refresh() { browse(false), browse(true); }
}
