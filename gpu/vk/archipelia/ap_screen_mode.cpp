// Archipelia: step 1, Connection: Rejoin the saved room, an Archipelia lobby or an Archipelago server (8xx), three radios of one group.
// Choosing one only selects it; the step's Next button acts on it (ap_action.cpp). The choice of mode is made here, never in a session
#include "ap_screens.h"

namespace ap {
namespace {
void explain_rejoin(State& s, bool lobby, bool usable) {
    s.panel.title = lobby ? "Rejoin the saved seat" : "Reconnect to the saved server";
    if (!usable) {   // (shown but dim: say why it cannot be chosen)
        pan(s, PanelLine::Heading, "Not available");
        pan(s, PanelLine::Text, "No saved seat for this seed: this computer has no lobby seat or server to go back to. Join the room again from the Archipelia lobby or an Archipelago server; your save file stays bound to its seed.");
        return;
    }
    pan(s, PanelLine::Text, "Goes back to the room you were in, with the same seed and the same save file. No new seed is made.");
    pan(s, PanelLine::Heading, "How it works");
    if (lobby)
        pan(s, PanelLine::Text, "An earlier run saved your seat: the lobby's address and the lobby code (in seats.json). Rejoin reconnects to that same room.");
    else
        pan(s, PanelLine::Text, "An earlier run saved the server's address and your slot. Rejoin reconnects to that same room.");
    pan(s, PanelLine::Text, "The items other players sent you arrive, and the checks you made while offline are sent.");
    pan(s, PanelLine::Text, "Your save file stays the one bound to that seed. A restart after a build rejoins by itself.");
    if (lobby) pan(s, PanelLine::Text, "If the lobby no longer knows the seat (its server restarted), the seat is cleared and you join again from the Join step.");
    pan(s, PanelLine::Text, "With \"Auto reconnect\" On in Options (the default), the game does this by itself at every launch; use this choice when that failed or the connection was lost.");
}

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

bool rejoin_chosen(const State& s, const ApView& v) {
    return s.info.step == 1 && v.can_rejoin && ((v.seed_offline && !s.conn_touched) || s.rejoin_pick);   // (preselected only while a seed waits; otherwise only when picked)
}

void connection_rows(State& s, const ApView& v) {
    const bool lobby = s.st.mode == Mode::Lobby, rejoin = rejoin_chosen(s, v);
    if (v.seed_offline) add(s, Row::Status, "Not connected to the multiworld room: your checks are sent when you rejoin.", "", 0), s.rows.back().say = Say::Warn;
    add(s, Row::Heading, "How to connect", "", 0);   // (the radios are a titled group)
    if (v.seed_offline || v.can_rejoin) {   // (a saved seat or server: shown whenever there is one, dim when it cannot be used)
        add(s, Row::Choice, lobby ? "Rejoin the saved seat" : "Reconnect to the saved server",
            "Go back to the room you were in, with the same seed and save.", CONN_REJOIN, rejoin, !v.can_rejoin);
    }
    add(s, Row::Choice, "Archipelia lobby", "Join a lobby on this computer, your network or the internet. The host builds the seed.", CONN_LOBBY, lobby && !rejoin);
    add(s, Row::Choice, "Archipelago server", "Connect to a running Archipelago room with a seed you were given.", CONN_SERVER, !lobby && !rejoin);
    const bool on_choice = s.sel >= 0 && s.sel < (int)s.rows.size() && s.rows[s.sel].kind == Row::Choice;   // (that one is explained)
    const int at = on_choice ? s.rows[s.sel].id : 0;
    if (at == CONN_REJOIN) explain_rejoin(s, lobby, v.can_rejoin);
    else explain(s, on_choice ? at == CONN_LOBBY : lobby);
}

void connection_act(State& s, const ApView& v, int id, int dir) {
    if (dir) return;   // (Left and Right do nothing here)
    s.failed_note.clear();
    if (id == CONN_REJOIN) {
        if (v.can_rejoin) s.conn_touched = true, s.rejoin_pick = true;   // (chosen only: Next rejoins)
        return;
    }
    if (id == CONN_LOBBY || id == CONN_SERVER) {
        s.st.mode = id == CONN_LOBBY ? Mode::Lobby : Mode::Server;
        s.conn_touched = true, s.rejoin_pick = false, save_settings(s);   // (chosen only: Next goes on)
    }
}
}
