// Archipelia: the Playing screen: the checks as a sentence, Pause, DeathLink, Say, Skip; the hints and the console go to the panel
#include "ap_lobby_panel.h"
#include "ap_screens.h"

namespace ap {
namespace {
std::string hint_line(const HintRow& h) {
    std::string t = h.item + ": " + h.finder + " > " + h.receiver;
    if (!h.location.empty()) t += "  (" + h.location + ")";
    else if (!h.entrance.empty()) t += "  (" + h.entrance + ")";
    return t + (h.found ? "  [found]" : "");
}
}

void panel_play(State& s, const ApView& v) {
    s.panel.log = true;
    const size_t first = v.hints.size() > 8 ? v.hints.size() - 8 : 0;   // (read only: a hint's status changes are not followed here)
    for (size_t i = first; i < v.hints.size(); i++) pan(s, PanelLine::Log, "Hint  " + hint_line(v.hints[i]));
    for (const std::string& line : v.console) pan(s, PanelLine::Log, line);
}

void play_rows(State& s, const ApView& v) {
    if (v.link_lost) add(s, Row::Status, "Connection to the room lost. Trying again; your checks are kept.", "", 0), s.rows.back().say = Say::Bad;
    add(s, Row::Status, "Checks " + std::to_string(v.checked) + " of " + std::to_string(v.total) + (v.goal ? "  (goal done)" : ""), "", 0);
    s.rows.back().say = v.goal ? Say::Good : Say::Info;
    add(s, Row::Status, v.game_state.empty() ? "Playing as " + v.slot : "Game: " + v.game_state, "", 0);
    add(s, Row::Toggle, "Pause", "", PLAY_PAUSE, v.paused);
    add(s, Row::Toggle, "DeathLink", "", PLAY_DEATHLINK, s.st.deathlink);
    add(s, Row::Field, "Say", "", PLAY_SAY);
    add(s, Row::Field, "Skip a stuck record", "", PLAY_SKIP);
    if (s.st.mode != Mode::Server) return;   // (the lobby's screen draws its own panel)
    server_panel(s, v);
    panel_play(s, v);
}

void play_act(State& s, const ApView& v, int id, int) {
    switch (id) {
    case PLAY_PAUSE: pause(!v.paused); break;
    case PLAY_DEATHLINK: s.st.deathlink = !s.st.deathlink, save_settings(s), deathlink(s.st.deathlink); break;
    case PLAY_SAY: begin_edit(s, id, "", false); break;
    case PLAY_SKIP: begin_edit(s, id, "", false); break;
    default: break;
    }
}

void play_done(State& s, const ApView&) {
    if (s.edit.text.empty()) return;
    if (s.edit.id == PLAY_SAY) say(s.edit.text);
    else if (s.edit.id == PLAY_SKIP) skip(s.edit.text, true);
}
}
