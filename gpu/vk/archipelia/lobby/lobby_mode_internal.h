#pragma once

// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbyMode.cpp (our own code).
// The state lobby_mode.cpp and lobby_mode_resume.cpp share. Not a public header.

#ifdef __cplusplus

#include <string>
#include <vector>

#include "lobby_client.h"
#include "lobby_mode.h"

namespace Archipelia::Lobby::LobbyMode::Detail {

struct ModeState {
    LobbyClient client;
    std::string error;
    bool started = false;
    std::string address;     // the address of the running session
    std::string seatKey;     // SeatKey of the running session
    bool hadSeat = false;    // this session resumed a saved seat, or was welcomed and saved one
    JoinRequest last;
    std::vector<std::string> notices;
    int freshRejoins = 0;    // fresh joins started after resume-invalid, since the last time a lobby got to Ready
    bool failureHandled = false;
    bool rejoining = false;  // HandleFailedSession is starting a fresh join
};

ModeState& S();

// What a saved seat is filed under: the normalized lobby code, or "token:" and the start of the join token (the seat
// is bound to this lobby, and the whole token, which can join the lobby, is not written to disk for it).
// Empty when the reference is neither a code nor a join token.
std::string SeatKey(const LobbyRef& lobby);

void Notice(const std::string& text);
// Runs once per failed session: the fresh join after resume-invalid, the notices for a seat that was cleared.
void HandleFailedSession(const LobbyView& view);

} // namespace Archipelia::Lobby::LobbyMode::Detail

#endif // __cplusplus
