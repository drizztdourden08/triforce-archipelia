// Archipelia: the Auto list of the Join lobby step: the servers' lines, the lobbies, the empty hint, Refresh
#include "ap_join_draft.h"
#include "ap_lobby_ids.h"
#include "ap_screens.h"

namespace ap {
namespace {
const char* admission_text(const std::string& a) { return a == "open" ? "open" : "host approval"; }

std::string row_value(const LobbyRow& l) {
    std::string t = l.server_name.empty() ? l.server : l.server_name;
    if (!l.engine_ap.empty()) t += " \xC2\xB7 AP " + l.engine_ap;
    return t + " \xC2\xB7 " + std::to_string(l.seats_free) + "/" + std::to_string(l.seats_total) + " free \xC2\xB7 " +
           admission_text(l.admission);
}

bool any_waiting(const ApView& v) {
    for (const ServerLine& l : v.servers)
        if (l.state == ServerLine::State::Waiting) return true;
    return false;
}
}

void join_list_rows(State& s, const ApView& v) {
    const JoinDraft& d = join_draft();
    for (const ServerLine& l : v.servers) {
        switch (l.state) {
        case ServerLine::State::Waiting: add(s, Row::Info, l.title + ": looking for lobbies...", "", 0); break;
        case ServerLine::State::Failed: add(s, Row::Info, l.title + ": " + l.text, "", 0); break;
        case ServerLine::State::Empty: add(s, Row::Info, l.title + ": no lobby open", "", 0); break;
        }
    }
    if (!v.scan_error.empty()) add(s, Row::Info, "Network: " + v.scan_error, "", 0);
    for (size_t i = 0; i < v.lobbies.size() && (int)i < kJoinPicks; i++) {
        const LobbyRow& l = v.lobbies[i];
        const bool picked = !d.pick.token.empty() && l.token == d.pick.token;
        add(s, Row::Button, (picked ? "> " : "") + l.name, row_value(l), JL_PICK + (int)i, picked, !l.joinable);
    }
    if (v.lobbies.empty() && !any_waiting(v)) {
        if (s.st.lobby_where == LobbyWhere::Local) {
            add(s, Row::Info, "No Archipelia server answers on this computer (port " + std::to_string(s.st.local_port) + ").", "", 0);
        } else {
            add(s, Row::Info, "No Archipelia server heard on this network yet. Is the server running here?", "", 0);
            add(s, Row::Info, "Windows may ask to let the game use the network. Or use Manual.", "", 0);
        }
    }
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
