// Archipelia: the Playing screen: the room's status, Pause, DeathLink, the console with a box to say something in, the hints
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

void play_rows(State& s, const ApView& v) {
    s.rows.clear(), s.side.clear(), s.side_title.clear();
    add(s, Row::Info, v.room.empty() ? v.slot : v.room + "  as  " + v.slot, "", 0);
    add(s, Row::Info, "Checks " + std::to_string(v.checked) + " of " + std::to_string(v.total) + (v.goal ? "  (goal done)" : ""), "", 0);
    if (!v.game_state.empty()) add(s, Row::Info, "Game: " + v.game_state, "", 0);
    add(s, Row::Toggle, "Pause", "", PLAY_PAUSE, v.paused);
    add(s, Row::Toggle, "DeathLink", "", PLAY_DEATHLINK, s.st.deathlink);
    add(s, Row::Field, "Say", "", PLAY_SAY);
    add(s, Row::Field, "Skip a stuck record", "", PLAY_SKIP);
    add(s, Row::Button, "Disconnect", "", PLAY_DISCONNECT);
    s.side_title = "Console";
    const size_t first = v.hints.size() > 8 ? v.hints.size() - 8 : 0;   // (read only: a hint's status changes are not followed here)
    for (size_t i = first; i < v.hints.size(); i++) s.side.push_back("Hint  " + hint_line(v.hints[i]));
    for (const std::string& line : v.console) s.side.push_back(line);
}

void play_act(State& s, const ApView& v, int id, int) {
    switch (id) {
    case PLAY_PAUSE: pause(!v.paused); break;
    case PLAY_DEATHLINK: s.st.deathlink = !s.st.deathlink, save_settings(s), deathlink(s.st.deathlink); break;
    case PLAY_SAY: begin_edit(s, id, "", false); break;
    case PLAY_SKIP: begin_edit(s, id, "", false); break;
    case PLAY_DISCONNECT: disconnect(); break;
    default: break;
    }
}

void play_done(State& s, const ApView&) {
    if (s.edit.text.empty()) return;
    if (s.edit.id == PLAY_SAY) say(s.edit.text);
    else if (s.edit.id == PLAY_SKIP) skip(s.edit.text, true);
}
}
