// Archipelia: the panels of the lobby and server sessions (steps 4-6 and the server's Playing), shared by their screens
#pragma once
#include "ap_screens.h"
namespace ap {
/// The lobby's name, Server, Name, Room, "Your worlds" with one item per slot of ours, the others' counts (ap_lobby_panel.cpp)
void lobby_panel(State& s, const ApView& v);
/// The Connect-mode facts: Server, Name, Patch (ap_screen_connect.cpp)
void server_panel(State& s, const ApView& v);
/// The hints and the console as log lines, the panel a console (ap_screen_play.cpp)
void panel_play(State& s, const ApView& v);
}
