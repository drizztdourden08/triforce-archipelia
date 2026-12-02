// Archipelia: the Auto list of the Join lobby step: the "Lobbies" heading, a button per lobby (or "No lobby found"), Refresh
#include "ap_join_draft.h"
#include "ap_lobby_ids.h"
#include "ap_screens.h"

namespace ap {
namespace {
std::string free_text(const LobbyRow& l) { return std::to_string(l.seats_free) + "/" + std::to_string(l.seats_total) + " free"; }

bool any_waiting(const ApView& v) {
    for (const ServerLine& l : v.servers)
        if (l.state == ServerLine::State::Waiting) return true;
    return false;
}
}

void join_list_rows(State& s, const ApView& v) {
    const JoinDraft& d = join_draft();
    add(s, Row::Heading, "Lobbies", "", 0);
    for (size_t i = 0; i < v.lobbies.size() && (int)i < kJoinPicks; i++) {
        const LobbyRow& l = v.lobbies[i];
        const bool picked = !d.pick.token.empty() && l.token == d.pick.token;
        add(s, Row::Button, l.name, free_text(l), JL_PICK + (int)i, picked, !l.joinable);
    }
    if (v.lobbies.empty()) add(s, Row::Info, any_waiting(v) ? "Looking for lobbies..." : "No lobby found", "", 0);
    add(s, Row::Button, "Refresh", v.scanning ? "scanning" : "", JL_REFRESH);
}

bool join_list_act(State& s, const ApView& v, int id) {
    if (id == JL_REFRESH) { browse(false), browse(true); return true; }
    if (id < JL_PICK || id >= JL_PICK + kJoinPicks) return false;
    const size_t i = (size_t)(id - JL_PICK);
    if (i >= v.lobbies.size() || !v.lobbies[i].joinable) return true;
    JoinDraft& d = join_draft();
    d.pick.server = v.lobbies[i].server, d.pick.token = v.lobbies[i].token, d.pick.name = v.lobbies[i].name;
    (void)s;
    return true;
}
}
