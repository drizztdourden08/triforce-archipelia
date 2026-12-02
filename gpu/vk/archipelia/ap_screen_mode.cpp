// Archipelia: step 1, Connection: an Archipelia lobby or an Archipelago server (8xx); the choice is made here and never in a session
#include "ap_screens.h"

namespace ap {
namespace {
void explain(State& s, bool lobby) {
    s.panel.title = lobby ? "Archipelia lobby" : "Archipelago server";
    if (lobby) {
        pan(s, PanelLine::Text, "A lobby is a room the Archipelia app hosts. You pick a seat and the host builds the seed for everyone.");
        pan(s, PanelLine::Text, "Lobbies on this computer or your network are found by themselves. A remote one needs its address and code.");
    } else {
        pan(s, PanelLine::Text, "Connect to an Archipelago room that is already running, with a seed you were given.");
        pan(s, PanelLine::Text, "You need the server address, your slot name (and the password, if the room has one), and the patch for your world.");
    }
}
}

void connection_rows(State& s, const ApView& v) {
    const bool lobby = s.st.mode == Mode::Lobby;
    if (v.seed_offline) {   // a seed is on and no room is connected: its checks wait for the rejoin
        add(s, Row::Info, "Not connected to the multiworld room: your checks are sent when you rejoin.", "", 0);
        add(s, Row::Button, lobby ? "Rejoin the saved seat" : "Connect with the saved server", "", CONN_REJOIN, false, !v.can_rejoin);
    }
    add(s, Row::Choice, "Archipelia lobby", "Join a lobby on this computer, your network or the internet. The host builds the seed.", CONN_LOBBY, lobby);
    add(s, Row::Choice, "Archipelago server", "Connect to a running Archipelago room with a seed you were given.", CONN_SERVER, !lobby);
    const bool on_choice = s.sel >= 0 && s.sel < (int)s.rows.size() && s.rows[s.sel].kind == Row::Choice;   // (that one is explained)
    explain(s, on_choice ? s.rows[s.sel].id == CONN_LOBBY : lobby);
}

void connection_act(State& s, const ApView& v, int id, int dir) {
    if (dir) return;   // (Left and Right do nothing here)
    s.failed_note.clear();
    if (id == CONN_REJOIN) { if (v.can_rejoin) rejoin(); return; }
    if (id == CONN_LOBBY || id == CONN_SERVER) {
        s.st.mode = id == CONN_LOBBY ? Mode::Lobby : Mode::Server;
        s.pre_join = Pre::Options, save_settings(s);
    }
}
}
