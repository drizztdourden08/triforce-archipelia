// Archipelia: the lobby session (steps 3 to 5): the lobby's facts, the status, the seed's sub-stage rows, Playing
#include <sstream>
#include "ap_join_draft.h"
#include "ap_lobby_ids.h"
#include "ap_screens.h"

namespace ap {
namespace {
std::string hint_line(const HintRow& h) {
    std::string t = h.item + ": " + h.finder + " > " + h.receiver;
    if (!h.location.empty()) t += "  (" + h.location + ")";
    else if (!h.entrance.empty()) t += "  (" + h.entrance + ")";
    return t + (h.found ? "  [found]" : "");
}

void facts(State& s, const ApView& v) {
    const JoinDraft& d = join_draft();
    const std::string server = detect_auto(s.st) ? d.pick.server : draft_address(d, s.st);
    const std::string lobby = !d.pick.name.empty() ? d.pick.name : v.check.name;   // (the token is never shown)
    if (!server.empty()) add(s, Row::Info, "Server: " + server, "", 0);
    if (!lobby.empty()) add(s, Row::Info, "Lobby: " + lobby, "", 0);
    add(s, Row::Info, "Name: " + s.st.slot, "", 0);
    if (!v.room.empty()) add(s, Row::Info, "Room: " + v.room, "", 0);
}

void stage_rows(State& s, const ApView& v) {
    switch (v.stage) {
    case Stage::Joining: add(s, Row::Info, "Joining the lobby...", "", 0); break;
    case Stage::Waiting:
        add(s, Row::Info, v.approval_needed ? "Waiting for the host to approve you" : "Waiting for the host", "", 0);
        break;
    case Stage::Ready: add(s, Row::Info, "You are ready: the game starts when everyone is", "", 0); break;
    case Stage::Restart:
        add(s, Row::Info, "The seed is built. The game restarts to load it", "", 0);
        add(s, Row::Button, "Restart now", "", LS_RESTART);
        break;
    case Stage::Linking:
        add(s, Row::Info, "This slot has been played before on this seed", "", 0);
        add(s, Row::Button, "Keep the progress", "", LS_KEEP);
        add(s, Row::Button, "Start fresh", "", LS_FRESH);
        break;
    case Stage::Playing:
        add(s, Row::Info, "Checks " + std::to_string(v.checked) + " of " + std::to_string(v.total) + (v.goal ? "  (goal done)" : ""), "", 0);
        if (!v.game_state.empty()) add(s, Row::Info, "Game: " + v.game_state, "", 0);
        add(s, Row::Toggle, "Pause", "", LS_PAUSE, v.paused);
        add(s, Row::Toggle, "DeathLink", "", LS_DEATHLINK, s.st.deathlink);
        add(s, Row::Field, "Say", "", PLAY_SAY);
        add(s, Row::Field, "Skip a stuck record", "", PLAY_SKIP);
        break;
    default: break;   // Fetching, Building, Connecting, Failed: the status line says it
    }
}

void side_pane(State& s, const ApView& v, int step) {
    if (!v.error.empty()) s.side_title = "Problem", s.side.push_back(v.error);
    if (!v.build_log.empty()) {
        s.side_title = "Build";
        std::istringstream in(v.build_log);
        for (std::string line; std::getline(in, line);) s.side.push_back(line);
    }
    if (step != 5) return;
    s.side_title = "Console", s.side.clear();
    const size_t first = v.hints.size() > 8 ? v.hints.size() - 8 : 0;
    for (size_t i = first; i < v.hints.size(); i++) s.side.push_back("Hint  " + hint_line(v.hints[i]));
    for (const std::string& line : v.console) s.side.push_back(line);
}
}

void lobby_rows(State& s, const ApView& v, int step) {
    s.rows.clear(), s.side.clear(), s.side_title.clear();
    facts(s, v);
    if (!v.status.empty()) add(s, Row::Info, v.status, "", 0);
    stage_rows(s, v);
    side_pane(s, v, step);
}

void lobby_act(State& s, const ApView& v, int id, int) {
    switch (id) {
    case LS_RESTART:
        if (const MenuHost* h = host(); h && h->restart) h->restart();
        break;
    case LS_KEEP: link(true); break;
    case LS_FRESH: link(false); break;
    case LS_PAUSE: pause(!v.paused); break;
    case LS_DEATHLINK: s.st.deathlink = !s.st.deathlink, save_settings(s), deathlink(s.st.deathlink); break;
    default: break;
    }
}
}
