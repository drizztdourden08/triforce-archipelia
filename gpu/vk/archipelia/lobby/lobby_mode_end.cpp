// Archipelia: how the player's side ends a lobby session. Leave is the player's own leave (the only one that sends `leave`
// and clears the saved seat); Detach closes the session and keeps the seat (Back, Cancel, a failed join).
#include "../ap_log.h"
#include "lobby_mode_internal.h"
#include "lobby_seat.h"

namespace Archipelia::Lobby::LobbyMode {

using namespace Detail;

void Leave() {
    ModeState& s = S();
    if (s.started) {
        ap::log("sending leave to the lobby: the player chose to leave");
        s.client.Leave();
    }
    s.started = false;
    s.error.clear();
    s.notices.clear();
    if (Seat::Forget()) { // leaving ends the membership, with or without a running session
        ap::log("saved lobby seat cleared: the player chose to leave");
    }
}

void Detach() {
    ModeState& s = S();
    if (s.started) {
        ap::log("closing the lobby connection without leave: the saved seat stays");
        s.client.Detach();
    }
    s.started = false;
    s.error.clear();
    s.notices.clear();
}

} // namespace Archipelia::Lobby::LobbyMode
